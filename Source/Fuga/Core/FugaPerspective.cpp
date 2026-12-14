#include "FugaPerspective.h"
#include "Engine/World.h"

namespace
{
    FVector BoomOffset(float ShoulderAim,bool bReduced,float Side)
    {
        return FVector(-FMath::Lerp(bReduced ? 220. : 257.,171.,double(ShoulderAim)),
            FMath::Lerp(82.,65.,double(ShoulderAim))*Side,FMath::Lerp(21.,10.,double(ShoulderAim)));
    }
}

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

void FugaPerspective::FShoulder::Update(float Dt,bool bReduced,float Preferred,bool bAvoid,float PreferredRoom,float OtherRoom)
{
    Preferred=Preferred<0 ? -1.f : 1.f;
    if (Preferred!=LastPreferred || !bAvoid)
    {
        LastPreferred=Preferred;
        Wanted=Preferred;
        ClearFor=0;
    }
    else if (Wanted==Preferred)
    {
        if (PreferredRoom<.75f && OtherRoom>PreferredRoom+.2f) { Wanted=-Preferred; ClearFor=0; }
    }
    else
    {
        // Return once the chosen side has stayed open for a moment, or as soon as it is clearly better.
        ClearFor=PreferredRoom>=.95f ? ClearFor+Dt : 0.f;
        if (ClearFor>=.35f || PreferredRoom>OtherRoom+.2f) { Wanted=Preferred; ClearFor=0; }
    }
    const float Seconds=bReduced ? .05f : .18f;
    Blend=FMath::FInterpConstantTo(Blend,Wanted,Dt,2.f/Seconds);
}

void FugaPerspective::FShoulder::Restore(float Preferred)
{
    Blend=Wanted=LastPreferred=Preferred<0 ? -1.f : 1.f;
    ClearFor=0;
}

FVector FugaPerspective::Place(UWorld& World,const AActor* Ignore,const FVector& Eye,const FRotator& Look,
    float ThirdWeight,float ShoulderAim,bool bReduced,FRotator& OutLook,float ShoulderHeightOffset,float Side)
{
    OutLook=Look;
    if (ThirdWeight<=0) return Eye;

    const FVector Offset=BoomOffset(ShoulderAim,bReduced,Side);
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

float FugaPerspective::Room(UWorld& World,const AActor* Ignore,const FVector& Eye,const FRotator& Look,
    float ShoulderAim,bool bReduced,float ShoulderHeightOffset,float Side)
{
    const FVector Offset=BoomOffset(ShoulderAim,bReduced,Side);
    const FVector Wanted=Eye+Look.RotateVector(Offset)+FVector(0,0,ShoulderHeightOffset);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(FugaShoulderRoom),false,Ignore);
    FHitResult Hit;
    float Boom=1.f;
    FVector Lens=Wanted;
    if (World.SweepSingleByChannel(Hit,Eye,Wanted,FQuat::Identity,ECC_Camera,FCollisionShape::MakeSphere(12.f),Query))
    {
        if (Hit.bStartPenetrating) return 0.f;
        Boom=Hit.Time;
        Lens=Hit.Location;
    }
    // A corner just ahead of this shoulder hides what the reticle points at.
    constexpr double Sight=300.;
    const double Behind=FVector::DotProduct(Eye-Lens,Look.Vector());
    const FVector End=Lens+Look.Vector()*(Behind+Sight);
    const float Clear=World.LineTraceSingleByChannel(Hit,Lens,End,ECC_Visibility,Query) ?
        float(FMath::Clamp((Hit.Distance-Behind)/Sight,0.,1.)) : 1.f;
    return FMath::Min(Boom,Clear);
}
