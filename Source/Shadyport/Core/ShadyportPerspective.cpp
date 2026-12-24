#include "ShadyportPerspective.h"
#include "Engine/World.h"

namespace
{
    FVector BoomOffset(float ShoulderAim,float Side)
    {
        // Keep the approved framing. Exposure is checked by the shot resolver.
        return FVector(-FMath::Lerp(195.,90.,double(ShoulderAim)),
            FMath::Lerp(62.,64.,double(ShoulderAim))*Side,FMath::Lerp(12.,4.,double(ShoulderAim)));
    }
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
    float ShoulderAim,FRotator& OutLook,float ShoulderHeightOffset,float Side,bool bScope)
{
    OutLook=Look;
    const FVector Offset=bScope ? FVector::ZeroVector : BoomOffset(ShoulderAim,Side);
    const FVector Wanted=Eye+Look.RotateVector(Offset)+FVector(0,0,ShoulderHeightOffset);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(ShadyportShoulder),false,Ignore);
    FHitResult Hit;
    const auto Probe=FCollisionShape::MakeSphere(bScope ? 12.f : 14.f);
    if (bScope)
        return World.SweepSingleByChannel(Hit,Eye,Wanted,FQuat::Identity,ECC_Camera,Probe,Query) ? Eye : Wanted;

    // Check both the collision boxes and the trim protruding beyond them.
    const auto ClearFraction=[&](const FVector& From,const FVector& To)
    {
        if (From.Equals(To)) return 1.;
        Query.bTraceComplex=false;
        double T=World.SweepSingleByChannel(Hit,From,To,FQuat::Identity,ECC_Camera,Probe,Query) ? Hit.Time : 1.;
        Query.bTraceComplex=true;
        if (World.SweepSingleByChannel(Hit,From,To,FQuat::Identity,ECC_Camera,Probe,Query))
            T=FMath::Min(T,double(Hit.Time));
        return T;
    };

    // Retract along the shot ray, so a rear wall or a beam cannot move the reticle.
    const FVector Forward=Look.Vector();
    const double Depth=FVector::DotProduct(Eye-Wanted,Forward);
    const FVector Across=Wanted+Forward*Depth-Eye;
    const FVector Shoulder=Across*ClearFraction(Eye,Eye+Across);
    const auto Retract=[&](const FVector& Shift)
    {
        const FVector Pivot=Eye+Shift;
        const double Reach=Depth*ClearFraction(Pivot,Pivot-Forward*Depth);
        const FVector Lens=Pivot-Forward*Reach;
        // A post can sit between the shoulder and the lens even with a clear aim ray.
        return Eye+(Lens-Eye)*ClearFraction(Eye,Lens);
    };
    const FVector Outer=Retract(Shoulder);
    // A close door frame may only block the outer path. Keep the same shoulder
    // and move inward only if that actually restores room behind the character.
    constexpr double MinDepth=55.;
    if (FVector::DotProduct(Eye-Outer,Forward)<MinDepth)
    {
        const FVector Right=FRotationMatrix(Look).GetUnitAxis(EAxis::Y);
        const FVector Inner=Retract(Shoulder-Right*(.5*FVector::DotProduct(Shoulder,Right)));
        if (FVector::DotProduct(Eye-Inner,Forward)>=MinDepth) return Inner;
    }
    return Outer;
}

FVector ShadyportPerspective::Focus(UWorld& World,const AActor* Ignore,const FVector& Camera,const FRotator& Look)
{
    const FVector End=Camera+Look.Vector()*20000.;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(ShadyportAimFocus),false,Ignore);
    FHitResult Hit;
    return World.LineTraceSingleByChannel(Hit,Camera,End,ECC_Visibility,Query) ? Hit.ImpactPoint : End;
}
