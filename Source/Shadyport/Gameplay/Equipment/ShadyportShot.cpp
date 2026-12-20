#include "ShadyportShot.h"
#include "ShadyportRewind.h"
#include "ShadyportCharacter.h"
#include "ShadyportContact.h"
#include "ShadyportCar.h"
#include "AnimationRuntime.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
    const FName ShotHead(TEXT("head"));

    struct FHeadVolume
    {
        FVector Centre;
        FQuat Rotation=FQuat::Identity;
        double Scale=1.;
    };

    FHeadVolume HeadVolume(const AShadyportCharacter& Runner)
    {
        if (Runner.Ride) return {Runner.SeatedHead(),Runner.Ride->GetActorQuat(),1.};
        const auto& Body=*Runner.GetMesh();
        const auto* Mesh=Body.GetSkeletalMeshAsset();
        const int32 Index=Body.GetBoneIndex(ShotHead);
        if (Mesh && Body.GetComponentSpaceTransforms().IsValidIndex(Index))
        {
            const auto Bind=FAnimationRuntime::GetComponentSpaceTransformRefPose(Mesh->GetRefSkeleton(),Index);
            const auto Bounds=Mesh->GetImportedBounds();
            const double Scale=FMath::Clamp(Bounds.BoxExtent.Z/91.,.86,1.15);
            const auto Pose=Body.GetBoneTransform(Index);
            // Same centre as the clay head fitted to this skeleton in BuildHead.
            FVector Face=Bind.GetLocation();
            Face.Z=Bounds.Origin.Z+Bounds.BoxExtent.Z-11.2*Scale;
            return {Pose.TransformPosition(Bind.InverseTransformPosition(Face)),
                Pose.GetRotation()*Bind.GetRotation().Inverse(),Scale};
        }

        const FVector Origin=Runner.GetCapsuleComponent()->GetComponentLocation();
        const double Height=Runner.Sliding() ? 48. :
            Runner.GetCharacterMovement()->IsCrouching() ? 74. : 80.;
        return {Origin+FVector(0,0,Height)};
    }

    struct FShotPose
    {
        FTransform Capsule;
        FHeadVolume Head;
        double Radius,HalfHeight;
        TWeakObjectPtr<AShadyportCar> Ride;
        uint8 Seat;
        bool Crouched,Sliding,Active;
    };

    FShotPose Capture(const AShadyportCharacter& Runner)
    {
        const auto& C=*Runner.GetCapsuleComponent();
        return {C.GetComponentTransform(),HeadVolume(Runner),C.GetScaledCapsuleRadius(),
            C.GetScaledCapsuleHalfHeight(),Runner.Ride.Get(),Runner.RideSeat,!!Runner.bIsCrouched,Runner.Sliding(),
            Runner.Ride ? !Runner.Out() : Runner.Present() && Runner.GetActorEnableCollision()};
    }

    // Game-thread only. Limit sampling to 120 Hz so even a fast listen server keeps 300 ms.
    template<class Actor,class Pose> struct TShotHistory
    {
        struct FSample { double Time; Pose Value; };
        struct FRing
        {
            FSample Samples[40];
            int32 Next=0,Count=0;
        };
        TMap<TWeakObjectPtr<Actor>,TUniquePtr<FRing>> Rings;
        double Cleanup=0;
        void Record(Actor* Owner,const Pose& Value)
        {
            const double Now=Owner->GetWorld()->GetTimeSeconds();
            if (FPlatformTime::Seconds()>=Cleanup)
            {
                Cleanup=FPlatformTime::Seconds()+1.;
                for (auto It=Rings.CreateIterator();It;++It) if (!It.Key().IsValid()) It.RemoveCurrent();
            }
            auto& Buffer=Rings.FindOrAdd(Owner);
            if (!Buffer) Buffer=MakeUnique<FRing>();
            auto& R=*Buffer;
            if (R.Count && Now-R.Samples[(R.Next+39)%40].Time<1./120.) return;
            R.Samples[R.Next]={Now,Value};
            R.Next=(R.Next+1)%40;
            R.Count=FMath::Min(R.Count+1,40);
        }
        template<class Blend> Pose Read(Actor* Owner,double Age,Pose Current,Blend Mix) const
        {
            const auto* Buffer=Rings.Find(Owner);
            if (!Buffer || Age<=0.) return Current;
            const auto& R=**Buffer;
            const double Now=Owner->GetWorld()->GetTimeSeconds();
            const double At=Now-FMath::Min(Age,ShadyportRewind::MaxAge);
            double After=Now;
            for (int32 I=0;I<R.Count;++I)
            {
                const auto& S=R.Samples[(R.Next+39-I)%40];
                if (S.Time<=At)
                {
                    if (Now-S.Time>.30 || After<=S.Time) return Current;
                    return Mix(S.Value,Current,(At-S.Time)/(After-S.Time));
                }
                Current=S.Value;
                After=S.Time;
            }
            return Current;
        }
    };
    TShotHistory<AShadyportCharacter,FShotPose> RunnerHistory;
    TShotHistory<AShadyportCar,FTransform> CarHistory;

    FTransform BlendShotTransform(const FTransform& A,const FTransform& B,double T)
    {
        if (FVector::DistSquared(A.GetLocation(),B.GetLocation())>FMath::Square(600.)) return B;
        FTransform Result;
        Result.Blend(A,B,T);
        return Result;
    }
    FShotPose BlendShotPose(const FShotPose& A,const FShotPose& B,double T)
    {
        if (!A.Active || !B.Active || A.Ride!=B.Ride || A.Seat!=B.Seat ||
            FVector::DistSquared(A.Capsule.GetLocation(),B.Capsule.GetLocation())>FMath::Square(600.)) return B;
        auto Result=T<.5 ? A : B;
        Result.Capsule=BlendShotTransform(A.Capsule,B.Capsule,T);
        Result.Head.Centre=FMath::Lerp(A.Head.Centre,B.Head.Centre,T);
        Result.Head.Rotation=FQuat::Slerp(A.Head.Rotation,B.Head.Rotation,T);
        Result.HalfHeight=FMath::Lerp(A.HalfHeight,B.HalfHeight,T);
        Result.Radius=FMath::Lerp(A.Radius,B.Radius,T);
        return Result;
    }

    double EllipsoidFraction(const FVector& Start,const FVector& Delta,const FVector& Centre,
                             const FQuat& Rotation,const FVector& Radii)
    {
        const FVector From=Rotation.UnrotateVector(Start-Centre)/Radii;
        const FVector Travel=Rotation.UnrotateVector(Delta)/Radii;
        return ShadyportRules::SegmentEllipsoid(From.X,From.Y,From.Z,Travel.X,Travel.Y,Travel.Z);
    }

    double BodyFraction(const FShotPose& Runner,const FHeadVolume& Head,
                        const FVector& Start,const FVector& Delta)
    {
        if (Runner.Ride.IsValid())
            return EllipsoidFraction(Start,Delta,Head.Centre-FVector(0,0,40),Head.Rotation,FVector(15,22,30));
        const FVector Origin=Runner.Capsule.GetLocation();
        // Keep the full movement radius below the shoulders. Above it only
        // the narrow neck and animated head can be struck.
        const double Neck=Head.Centre.Z-9.*Head.Scale;
        const double Shoulders=Head.Centre.Z-16.*Head.Scale;
        const double Throat=EllipsoidFraction(Start,Delta,
            FVector(Head.Centre.X,Head.Centre.Y,Neck-4.*Head.Scale),FQuat::Identity,
            FVector(8.,8.,8.)*Head.Scale);
        double Enter=0., Leave=1.;
        if (Start.Z>Shoulders)
        {
            if (Delta.Z>=0.) return Throat;
            Enter=(Shoulders-Start.Z)/Delta.Z;
        }
        else if (Delta.Z>0.) Leave=FMath::Min(1.,(Shoulders-Start.Z)/Delta.Z);
        if (Enter>Leave) return Throat;

        const double Radius=Runner.Radius;
        const double Axis=Runner.HalfHeight/Radius-1.;
        const FVector From=(Start+Delta*Enter-Origin)/Radius;
        const FVector Travel=Delta*(Leave-Enter)/Radius;
        const double Top=FMath::Max(Axis,(Shoulders-Origin.Z)/Radius-.55);
        const double Part=ShadyportRules::SegmentCapsule(From.X,From.Y,From.Z,Travel.X,Travel.Y,Travel.Z,-Axis,Top);
        if (Part<0.) return Throat;
        const double Torso=FMath::Lerp(Enter,Leave,Part);
        return Throat<0. ? Torso : FMath::Min(Throat,Torso);
    }
}

void ShadyportRewind::Record(AShadyportCharacter* Runner) { RunnerHistory.Record(Runner,Capture(*Runner)); }
void ShadyportRewind::BodyFrame(AShadyportCharacter* Runner,double Age,FVector& Centre,FVector& Forward,double& Radius,double& HalfHeight)
{
    const auto Pose=RunnerHistory.Read(Runner,Age,Capture(*Runner),BlendShotPose);
    Centre=Pose.Capsule.GetLocation();
    Forward=Pose.Capsule.GetRotation().GetForwardVector();
    Radius=Pose.Radius;
    HalfHeight=Pose.HalfHeight;
}
void ShadyportRewind::Record(AShadyportCar* Car) { CarHistory.Record(Car,Car->GetActorTransform()); }
FTransform ShadyportRewind::Chassis(AShadyportCar* Car,double Age)
{
    return CarHistory.Read(Car,Age,Car->GetActorTransform(),BlendShotTransform);
}

bool ShadyportShot::IsHead(const FHitResult& Hit) { return Hit.BoneName==ShotHead; }

void ShadyportShot::Resolve(UWorld* World,const FVector& Start,const FVector& End,FCollisionQueryParams Params,
                       FHitResult& Hit,uint8& Kind,uint64& Address,double SecondsAgo)
{
    struct FCandidate { AShadyportCharacter* Actor; FShotPose Pose; };
    TArray<FCandidate,TInlineAllocator<8>> Runners;
    for (TActorIterator<AShadyportCharacter> It(World);It;++It)
    {
        auto* Runner=*It;
        if (Params.GetIgnoredSourceObjects().Contains(Runner->GetUniqueID())) continue;
        Params.AddIgnoredActor(Runner);
        if (Runner->Ride ? Runner->Out() : !Runner->Present() || !Runner->GetActorEnableCollision()) continue;
        if (SecondsAgo<=0 && !Runner->Ride && FVector::DistSquared(Runner->GetActorLocation(),
            FMath::ClosestPointOnSegment(Runner->GetActorLocation(),Start,End))>FMath::Square(155.)) continue;
        auto Pose=RunnerHistory.Read(Runner,SecondsAgo,Capture(*Runner),BlendShotPose);
        if (!Pose.Active || Pose.Ride.Get()!=Runner->Ride.Get() || (Runner->Ride && Pose.Seat!=Runner->RideSeat)) continue;
        if (Runner->Ride && SecondsAgo>0)
        {
            const auto Local=Runner->Ride->GetActorTransform().InverseTransformPosition(Runner->SeatedHead());
            const auto Past=ShadyportRewind::Chassis(Runner->Ride.Get(),SecondsAgo);
            Pose.Head={Past.TransformPosition(Local),Past.GetRotation(),1.};
        }
        Runners.Add(FCandidate{Runner,Pose});
    }

    // World and vehicle surfaces stay authoritative and block both body zones.
    ShadyportContact::Resolve(World,Start,End,Params,Hit,Kind,Address,/*AudioDetail=*/true,SecondsAgo);
    const FVector Delta=End-Start;
    const double Length=Delta.Size();
    if (Length<=UE_SMALL_NUMBER) return;
    double First=Hit.bBlockingHit ? Hit.Distance/Length : 1.+UE_SMALL_NUMBER;
    for (const auto& Candidate:Runners)
    {
        auto* Runner=Candidate.Actor;
        const auto& Head=Candidate.Pose.Head;
        if (SecondsAgo>0. && ShadyportRewind::Testing() && !Runner->IsBot())
        {
            const FVector Anchor=Runner->Ride ? Head.Centre : Candidate.Pose.Capsule.GetLocation();
            const FVector Live=Runner->Ride ? Runner->SeatedHead() : Runner->GetActorLocation();
            UE_LOG(LogTemp,Display,TEXT("REWIND_RAY past=%s live=%s ray=%s"),
                *Anchor.ToString(),*Live.ToString(),*FMath::ClosestPointOnSegment(Anchor,Start,End).ToString());
        }
        const double Crown=EllipsoidFraction(Start,Delta,Head.Centre,Head.Rotation,FVector(11.5,11.5,13.3)*Head.Scale);
        const double Body=BodyFraction(Candidate.Pose,Head,Start,Delta);
        const bool bHead=Crown>=0. && (Body<0. || Crown<=Body);
        const double Fraction=bHead ? Crown : Body;
        if (Fraction<0. || Fraction>=First) continue;

        First=Fraction;
        const FVector Point=Start+Delta*Fraction;
        const FVector Normal=(Point-(bHead ? Head.Centre : Runner->Ride ? Head.Centre-FVector(0,0,40) : Candidate.Pose.Capsule.GetLocation())).GetSafeNormal();
        Hit=FHitResult(Runner,Runner->GetCapsuleComponent(),Point,Normal);
        Hit.TraceStart=Start;
        Hit.TraceEnd=End;
        Hit.Time=float(Fraction);
        Hit.Distance=float(Length*Fraction);
        Hit.bBlockingHit=true;
        if (bHead) Hit.BoneName=ShotHead;
        Kind=ShadyportContact::Stone;
        Address=0;
    }
}
