#include "FugaPerspective.h"
#include "Engine/World.h"

void FugaPerspective::FState::Update(float Dt,bool bReduced,bool bFirst)
{
    const float Seconds=bFirst ? .15f : .10f;
    const float Step=Dt/(bReduced ? .05f : Seconds);
    Third=FMath::Clamp(Third+(bFirst ? -Step : Step),0.f,1.f);
}

void FugaPerspective::FState::Restore(bool bFirst)
{
    Third=bFirst ? 0.f : 1.f;
}

FVector FugaPerspective::Place(UWorld& World,const AActor* Ignore,const FVector& Eye,const FRotator& Look,
    float ThirdWeight,float ShoulderAim,bool bReduced,FRotator& OutLook,float ShoulderHeightOffset)
{
    OutLook=Look;
    if (ThirdWeight<=0) return Eye;

    const FVector Offset(-FMath::Lerp(bReduced ? 220. : 257.,171.,double(ShoulderAim)),
        FMath::Lerp(82.,65.,double(ShoulderAim)),FMath::Lerp(21.,10.,double(ShoulderAim)));
    const FVector Wanted=Eye+(Look.RotateVector(Offset)+FVector(0,0,ShoulderHeightOffset))*ThirdWeight;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(FugaShoulder),false,Ignore);
    FHitResult Hit;
    FVector Camera=Wanted;
    if (World.SweepSingleByChannel(Hit,Eye,Wanted,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(12.f),Query))
    {
        // A very short boom in a corner would put the lens inside the head.
        if (Hit.bStartPenetrating || FVector::DistSquared(Hit.Location,Eye)<FMath::Square(88.)) return Eye;
        Camera=Hit.Location;
    }

    // Keep the eye ray's target in the centre as the camera moves sideways.
    const FVector End=Eye+Look.Vector()*4500.;
    const FVector Target=World.LineTraceSingleByChannel(Hit,Eye,End,ECC_Visibility,Query) ? Hit.ImpactPoint : End;
    OutLook=(Target-Camera).Rotation();
    return Camera;
}
