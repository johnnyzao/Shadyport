#include "ShadyportPerspective.h"
#include "Engine/World.h"

namespace
{
    FVector BoomOffset(float ShoulderAim,float Side)
    {
        // Approved 17 Dec 2026 (study 2b): open-street framing, the head stays left of the reticle while aiming.
        return FVector(-FMath::Lerp(195.,90.,double(ShoulderAim)),
            FMath::Lerp(62.,64.,double(ShoulderAim))*Side,FMath::Lerp(12.,4.,double(ShoulderAim)));
    }
}

void ShadyportPerspective::FState::Update(float Dt,bool bFirst)
{
    const float Step=Dt/(bFirst ? .15f : .10f);
    Third=FMath::Clamp(Third+(bFirst ? -Step : Step),0.f,1.f);
}

void ShadyportPerspective::FState::Restore(bool bFirst)
{
    Third=bFirst ? 0.f : 1.f;
}

void ShadyportPerspective::FShoulder::Update(float Dt,float Preferred)
{
    Wanted=Preferred<0 ? -1.f : 1.f;
    constexpr float Seconds=.18f;
    Blend=FMath::FInterpConstantTo(Blend,Wanted,Dt,2.f/Seconds);
}

void ShadyportPerspective::FShoulder::Restore(float Preferred)
{
    Blend=Wanted=Preferred<0 ? -1.f : 1.f;
}

FVector ShadyportPerspective::Place(UWorld& World,const AActor* Ignore,const FVector& Eye,const FRotator& Look,
    float ThirdWeight,float ShoulderAim,FRotator& OutLook,float ShoulderHeightOffset,float Side)
{
    OutLook=Look;
    if (ThirdWeight<=0) return Eye;

    const FVector Offset=BoomOffset(ShoulderAim,Side);
    const FVector Wanted=Eye+(Look.RotateVector(Offset)+FVector(0,0,ShoulderHeightOffset))*ThirdWeight;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(ShadyportShoulder),false,Ignore);
    FHitResult Hit;
    if (World.SweepSingleByChannel(Hit,Eye,Wanted,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(12.f),Query))
    {
        // A very short boom in a corner would put the lens inside the head.
        if (Hit.bStartPenetrating || FVector::DistSquared(Hit.Location,Eye)<FMath::Square(88.)) return Eye;
        return Hit.Location;
    }

    return Wanted;
}

FVector ShadyportPerspective::Focus(UWorld& World,const AActor* Ignore,const FVector& Camera,const FRotator& Look)
{
    const FVector End=Camera+Look.Vector()*20000.;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(ShadyportAimFocus),false,Ignore);
    FHitResult Hit;
    return World.LineTraceSingleByChannel(Hit,Camera,End,ECC_Visibility,Query) ? Hit.ImpactPoint : End;
}
