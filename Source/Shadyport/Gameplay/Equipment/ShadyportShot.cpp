#include "ShadyportShot.h"
#include "ShadyportShoulderCover.h"
#include "ShadyportRewind.h"
#include "ShadyportCharacter.h"
#include "ShadyportContact.h"
#include "ShadyportCar.h"
#include "ShadyportBodyMesh.h"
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
    const FName ShotLegs(TEXT("legs"));
    // Damage volumes in cm. They follow the animated bones, not the movement capsule.
    constexpr double HeadRadius=14.5, TorsoRadius=26., LegsRadius=22.;

    struct FHeadVolume
    {
        FVector Centre;
        FQuat Rotation=FQuat::Identity;
    };

    FHeadVolume HeadVolume(const AShadyportCharacter& Runner)
    {
        if (Runner.Ride) return {Runner.SeatedHead(),Runner.Ride->GetActorQuat()};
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
                Pose.GetRotation()*Bind.GetRotation().Inverse()};
        }

        const FVector Origin=Runner.GetCapsuleComponent()->GetComponentLocation();
        const double Height=Runner.GetCharacterMovement()->IsCrouching() ? 74. : 80.;
        return {Origin+FVector(0,0,Height)};
    }

    // Axis of a capsule, without the rounded ends.
    struct FLimb { FVector Low=FVector::ZeroVector,High=FVector::ZeroVector; };
    struct FBodyVolume { FLimb Torso,Legs; };

    FBodyVolume BodyVolume(const AShadyportCharacter& Runner)
    {
        if (Runner.Ride) return {};
        const auto& Body=*Runner.GetMesh();
        const auto& Pose=Body.GetComponentSpaceTransforms();
        static const FName Names[]={TEXT("pelvis"),TEXT("spine_05"),TEXT("foot_l"),TEXT("foot_r")};
        FVector Bones[4];
        bool Posed=true;
        for (int32 I=0;I<4 && Posed;++I)
        {
            const int32 Index=Body.GetBoneIndex(Names[I]);
            Posed=Pose.IsValidIndex(Index);
            if (Posed) Bones[I]=Body.GetBoneTransform(Index).GetLocation();
        }
        if (!Posed)
        {
            const auto& C=*Runner.GetCapsuleComponent();
            const FVector Origin=C.GetComponentLocation();
            const double Half=C.GetScaledCapsuleHalfHeight();
            Bones[0]=Origin+FVector(0,0,.05*Half);
            Bones[1]=Origin+FVector(0,0,.48*Half);
            Bones[2]=Bones[3]=Origin-FVector(0,0,.9*Half);
        }
        // The legs are one capsule between the hips and the middle of the feet, 70% of that length.
        const FVector Feet=(Bones[2]+Bones[3])*.5;
        return {{Bones[0],Bones[1]},{FMath::Lerp(Feet,Bones[0],.15),FMath::Lerp(Feet,Bones[0],.85)}};
    }

    struct FShotPose
    {
        FTransform Capsule;
        FHeadVolume Head;
        FBodyVolume Body;
        double Radius,HalfHeight;
        TWeakObjectPtr<AShadyportCar> Ride;
        uint8 Seat;
        bool Crouched,Active;
    };

    FShotPose Capture(const AShadyportCharacter& Runner)
    {
        const auto& C=*Runner.GetCapsuleComponent();
        return {C.GetComponentTransform(),HeadVolume(Runner),BodyVolume(Runner),C.GetScaledCapsuleRadius(),
            C.GetScaledCapsuleHalfHeight(),Runner.Ride.Get(),Runner.RideSeat,!!Runner.bIsCrouched,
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
        for (FLimb FBodyVolume::* Part : {&FBodyVolume::Torso,&FBodyVolume::Legs})
        {
            (Result.Body.*Part).Low=FMath::Lerp((A.Body.*Part).Low,(B.Body.*Part).Low,T);
            (Result.Body.*Part).High=FMath::Lerp((A.Body.*Part).High,(B.Body.*Part).High,T);
        }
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

    double LimbFraction(const FLimb& Limb,double Radius,const FVector& Start,const FVector& Delta)
    {
        const FVector Axis=Limb.High-Limb.Low;
        const FVector Middle=(Limb.Low+Limb.High)*.5;
        const FQuat Upright=FQuat::FindBetweenNormals(Axis.GetSafeNormal(UE_SMALL_NUMBER,FVector::UpVector),FVector::UpVector);
        const FVector From=Upright.RotateVector(Start-Middle)/Radius;
        const FVector Travel=Upright.RotateVector(Delta)/Radius;
        const double Half=Axis.Size()*.5/Radius;
        return ShadyportRules::SegmentCapsule(From.X,From.Y,From.Z,Travel.X,Travel.Y,Travel.Z,-Half,Half);
    }

    // First contact with the body below the head, and the point its surface faces away from.
    double BodyFraction(const FShotPose& Runner,const FVector& Start,const FVector& Delta,bool& bLegs,FVector& Core)
    {
        bLegs=false;
        if (Runner.Ride.IsValid())
        {
            Core=Runner.Head.Centre-FVector(0,0,40);
            return EllipsoidFraction(Start,Delta,Core,Runner.Head.Rotation,FVector(15,22,30));
        }
        const double Torso=LimbFraction(Runner.Body.Torso,TorsoRadius,Start,Delta);
        const double Legs=LimbFraction(Runner.Body.Legs,LegsRadius,Start,Delta);
        bLegs=Legs>=0. && (Torso<0. || Legs<Torso);
        const double First=bLegs ? Legs : Torso;
        const FLimb& Limb=bLegs ? Runner.Body.Legs : Runner.Body.Torso;
        Core=FMath::ClosestPointOnSegment(Start+Delta*FMath::Max(0.,First),Limb.Low,Limb.High);
        return First;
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

ShadyportShot::FSightPoints ShadyportShot::SightPoints(const AShadyportCharacter& Runner)
{
    const FVector Head=HeadVolume(Runner).Centre;
    if (Runner.Ride) return {{Head,Head-FVector(0,0,40),Head-FVector(0,0,40)}};
    const FLimb Torso=BodyVolume(Runner).Torso;
    return {{Head,Torso.High,Torso.Low}};
}

bool ShadyportShot::IsHead(const FHitResult& Hit) { return Hit.BoneName==ShotHead; }
bool ShadyportShot::IsLegs(const FHitResult& Hit) { return Hit.BoneName==ShotLegs; }

void ShadyportShot::Resolve(UWorld* World,const FVector& Start,const FVector& End,FCollisionQueryParams Params,
                       FHitResult& Hit,uint8& Kind,uint64& Address,double SecondsAgo,double SkipRunners)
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
            Pose.Head={Past.TransformPosition(Local),Past.GetRotation()};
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
        const double Crown=EllipsoidFraction(Start,Delta,Head.Centre,FQuat::Identity,FVector(HeadRadius));
        bool bLegs=false;
        FVector Core;
        const double Body=BodyFraction(Candidate.Pose,Start,Delta,bLegs,Core);
        const bool bHead=Crown>=0. && (Body<0. || Crown<=Body);
        const double Fraction=bHead ? Crown : Body;
        if (Fraction<0. || Fraction>=First || Fraction*Length<SkipRunners) continue;

        First=Fraction;
        const FVector Point=Start+Delta*Fraction;
        const FVector Normal=(Point-(bHead ? Head.Centre : Core)).GetSafeNormal();
        Hit=FHitResult(Runner,Runner->GetCapsuleComponent(),Point,Normal);
        Hit.TraceStart=Start;
        Hit.TraceEnd=End;
        Hit.Time=float(Fraction);
        Hit.Distance=float(Length*Fraction);
        Hit.bBlockingHit=true;
        Hit.BoneName=bHead ? ShotHead : bLegs ? ShotLegs : NAME_None;
        Kind=ShadyportContact::Stone;
        Address=0;
    }
}

// Decide where a shot leaves from. The camera normally fires it, and passes cover the weapon
// would not clear. Only an obstacle close to the weapon stops it: the shot then leaves from the
// weapon and lands there. Spread is applied afterwards and never changes this decision.
ShadyportShoulderCover::FPath ShadyportShoulderCover::Route(UWorld& World,const AShadyportCharacter& Shooter,
    const FVector& Eye,const FVector& Lens,const FRotator& View,double Reach,const FCollisionQueryParams& Query,double Age)
{
    FPath Path;
    const FVector Look=View.Vector();
    Path.Origin=Lens;
    Path.Skip=FMath::Max(0.,FVector::DotProduct(Eye-Lens,Look));
    Path.Goal=Lens+Look*(Reach+Path.Skip);
    if (Lens.Equals(Eye)) return Path;

    FHitResult Sight;
    uint8 Kind=0;
    uint64 Address=0;
    ShadyportShot::Resolve(&World,Lens,Path.Goal,Query,Sight,Kind,Address,Age,Path.Skip);
    if (Sight.bBlockingHit) Path.Goal=Sight.ImpactPoint;

    // The gun line stays inside the body. Scenery inside that gap closes it.
    FCollisionQueryParams Geometry=Query;
    for (TActorIterator<AShadyportCharacter> It(&World);It;++It) Geometry.AddIgnoredActor(*It);
    FVector From=Gun(Eye,Lens,FRotationMatrix(View).GetUnitAxis(EAxis::Y));
    if (World.LineTraceTestByChannel(Eye,From,ECC_Visibility,Geometry)) From=Eye;

    const FVector Way=(Path.Goal-From).GetSafeNormal();
    ShadyportShot::Resolve(&World,From,Path.Goal+Way,Query,Path.Obstacle,Path.Kind,Address,Age);
    Path.bBlocked=Path.Obstacle.bBlockingHit && Path.Obstacle.Distance<BlockRange &&
        FVector::Distance(Path.Obstacle.ImpactPoint,Path.Goal)>SamePoint;
    if (!Path.bBlocked) return Path;
    Path.Origin=From;
    Path.Skip=0.;
    Path.Low=Cast<AShadyportCar>(Path.Obstacle.GetActor()) ||
        !World.LineTraceTestByChannel(FVector(From.X,From.Y,FMath::Max(From.Z,Lens.Z)),Path.Goal-Way*.1,ECC_Visibility,Geometry);
    return Path;
}
