#include "FugaPerspective.h"
#include "Engine/World.h"

namespace
{
    FVector BoomOffset(float ShoulderAim,float Side)
    {
        return FVector(-FMath::Lerp(257.,171.,double(ShoulderAim)),
            FMath::Lerp(82.,65.,double(ShoulderAim))*Side,FMath::Lerp(21.,10.,double(ShoulderAim)));
    }
}

void FugaPerspective::FState::Update(float Dt,bool bFirst)
{
    const float Step=Dt/(bFirst ? .15f : .10f);
    Third=FMath::Clamp(Third+(bFirst ? -Step : Step),0.f,1.f);
}

void FugaPerspective::FState::Restore(bool bFirst)
{
    Third=bFirst ? 0.f : 1.f;
}

void FugaPerspective::FShoulder::Update(float Dt,float Preferred)
{
    Wanted=Preferred<0 ? -1.f : 1.f;
    constexpr float Seconds=.18f;
    Blend=FMath::FInterpConstantTo(Blend,Wanted,Dt,2.f/Seconds);
}

void FugaPerspective::FShoulder::Restore(float Preferred)
{
    Blend=Wanted=Preferred<0 ? -1.f : 1.f;
}

FVector FugaPerspective::Place(UWorld& World,const AActor* Ignore,const FVector& Eye,const FRotator& Look,
    float ThirdWeight,float ShoulderAim,FRotator& OutLook,float ShoulderHeightOffset,float Side)
{
    OutLook=Look;
    if (ThirdWeight<=0) return Eye;

    const FVector Offset=BoomOffset(ShoulderAim,Side);
    const FVector Wanted=Eye+(Look.RotateVector(Offset)+FVector(0,0,ShoulderHeightOffset))*ThirdWeight;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(FugaShoulder),false,Ignore);
    FHitResult Hit;
    if (World.SweepSingleByChannel(Hit,Eye,Wanted,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(12.f),Query))
    {
        // A very short boom in a corner would put the lens inside the head.
        if (Hit.bStartPenetrating || FVector::DistSquared(Hit.Location,Eye)<FMath::Square(88.)) return Eye;
        return Hit.Location;
    }

    return Wanted;
}

FVector FugaPerspective::Focus(UWorld& World,const AActor* Ignore,const FVector& Camera,const FRotator& Look)
{
    const FVector End=Camera+Look.Vector()*20000.;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(FugaAimFocus),false,Ignore);
    FHitResult Hit;
    return World.LineTraceSingleByChannel(Hit,Camera,End,ECC_Visibility,Query) ? Hit.ImpactPoint : End;
}
