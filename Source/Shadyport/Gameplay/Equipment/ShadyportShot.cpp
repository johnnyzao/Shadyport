#include "ShadyportShot.h"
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

    double EllipsoidFraction(const FVector& Start,const FVector& Delta,const FVector& Centre,
                             const FQuat& Rotation,const FVector& Radii)
    {
        const FVector From=Rotation.UnrotateVector(Start-Centre)/Radii;
        const FVector Travel=Rotation.UnrotateVector(Delta)/Radii;
        return ShadyportRules::SegmentEllipsoid(From.X,From.Y,From.Z,Travel.X,Travel.Y,Travel.Z);
    }

    double BodyFraction(const AShadyportCharacter& Runner,const FHeadVolume& Head,
                        const FVector& Start,const FVector& Delta)
    {
        if (Runner.Ride)
            return EllipsoidFraction(Start,Delta,Head.Centre-FVector(0,0,40),Head.Rotation,FVector(15,22,30));
        const auto& Capsule=*Runner.GetCapsuleComponent();
        const FVector Origin=Capsule.GetComponentLocation();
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

        const double Radius=Capsule.GetScaledCapsuleRadius();
        const double Axis=Capsule.GetScaledCapsuleHalfHeight()/Radius-1.;
        const FVector From=(Start+Delta*Enter-Origin)/Radius;
        const FVector Travel=Delta*(Leave-Enter)/Radius;
        const double Top=FMath::Max(Axis,(Shoulders-Origin.Z)/Radius-.55);
        const double Part=ShadyportRules::SegmentCapsule(From.X,From.Y,From.Z,Travel.X,Travel.Y,Travel.Z,-Axis,Top);
        if (Part<0.) return Throat;
        const double Torso=FMath::Lerp(Enter,Leave,Part);
        return Throat<0. ? Torso : FMath::Min(Throat,Torso);
    }
}

bool ShadyportShot::IsHead(const FHitResult& Hit) { return Hit.BoneName==ShotHead; }

void ShadyportShot::Resolve(UWorld* World,const FVector& Start,const FVector& End,FCollisionQueryParams Params,
                       FHitResult& Hit,uint8& Kind,uint64& Address)
{
    TArray<AShadyportCharacter*,TInlineAllocator<8>> Runners;
    for (TActorIterator<AShadyportCharacter> It(World);It;++It)
    {
        auto* Runner=*It;
        if (Params.GetIgnoredSourceObjects().Contains(Runner->GetUniqueID())) continue;
        Params.AddIgnoredActor(Runner);
        if (!Runner->Out() && Runner->Ride)
        {
            Runners.Add(Runner);
            continue;
        }
        if (Runner->Present() && Runner->GetActorEnableCollision() &&
            FVector::DistSquared(Runner->GetActorLocation(),FMath::ClosestPointOnSegment(
                Runner->GetActorLocation(),Start,End))<=FMath::Square(155.))
            Runners.Add(Runner);
    }

    // World and vehicle surfaces stay authoritative and block both body zones.
    ShadyportContact::Resolve(World,Start,End,Params,Hit,Kind,Address,/*AudioDetail=*/true);
    const FVector Delta=End-Start;
    const double Length=Delta.Size();
    if (Length<=UE_SMALL_NUMBER) return;
    double First=Hit.bBlockingHit ? Hit.Distance/Length : 1.+UE_SMALL_NUMBER;
    for (auto* Runner:Runners)
    {
        const auto Head=HeadVolume(*Runner);
        const double Crown=EllipsoidFraction(Start,Delta,Head.Centre,Head.Rotation,FVector(11.5,11.5,13.3)*Head.Scale);
        const double Body=BodyFraction(*Runner,Head,Start,Delta);
        const bool bHead=Crown>=0. && (Body<0. || Crown<=Body);
        const double Fraction=bHead ? Crown : Body;
        if (Fraction<0. || Fraction>=First) continue;

        First=Fraction;
        const FVector Point=Start+Delta*Fraction;
        const FVector Normal=(Point-(bHead ? Head.Centre : Runner->Ride ? Head.Centre-FVector(0,0,40) : Runner->GetActorLocation())).GetSafeNormal();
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
