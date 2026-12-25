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
    const auto ClearFraction=[&](const FVector& From,const FVector& To,FVector* Normal=nullptr)
    {
        if (From.Equals(To)) return 1.;
        // Include contact at the exact endpoint. Otherwise a tangent can
        // report a clear diagonal but start the next sweep inside the wall.
        constexpr double Skin=.5;
        const double Length=(To-From).Size();
        const FVector Beyond=To+(To-From)*(Skin/Length);
        Query.bTraceComplex=false;
        double T=World.SweepSingleByChannel(Hit,From,Beyond,FQuat::Identity,ECC_Camera,Probe,Query) ? Hit.Time : 1.;
        if (Normal && T<1.) *Normal=Hit.ImpactNormal;
        Query.bTraceComplex=true;
        if (World.SweepSingleByChannel(Hit,From,Beyond,FQuat::Identity,ECC_Camera,Probe,Query) && Hit.Time<T)
        {
            T=Hit.Time;
            if (Normal) *Normal=Hit.ImpactNormal;
        }
        // Leave a small gap so the next sweep cannot start inside the wall
        // when the shoulder is sliding along it.
        return T<1. ? FMath::Max(0.,(T*(Length+Skin)-Skin)/Length) : 1.;
    };

    // Retract along the shot ray, so a rear wall or a beam cannot move the reticle.
    const FVector Forward=Look.Vector();
    const double Depth=FVector::DotProduct(Eye-Wanted,Forward);
    const FVector Across=Wanted+Forward*Depth-Eye;
    const FVector Right=FRotationMatrix(Look).GetUnitAxis(EAxis::Y);
    // A single ray gains the entire boom length when it clears the end
    // of a rear wall. Measure the lateral gap beyond the eye-to-shoulder
    // corridor before releasing depth. This depends only on geometry,
    // so the shot resolver and the view agree even on a reversal.
    const double Span=FMath::Abs(FVector::DotProduct(Across,Right))*.5;
    constexpr double Radius=14., Margin=70.;
    const FVector Mid=Eye+Across*.5;
    const FQuat Frame=Look.Quaternion();
    const auto Wide=FCollisionShape::MakeBox(FVector(Radius,Span+Radius+Margin,Radius));
    double Limit=Depth;
    for (bool Complex : {false,true})
    {
        Query.bTraceComplex=Complex;
        FHitResult Wall;
        if (!World.SweepSingleByChannel(Wall,Mid,Mid-Forward*Depth,Frame,ECC_Camera,Wide,Query)
            || Wall.bStartPenetrating || FMath::Abs(Wall.ImpactNormal.Z)>.2) continue;
        const double Back=FVector::DotProduct(Forward,Wall.ImpactNormal);
        const double Skew=FMath::Abs(FVector::DotProduct(Right,Wall.ImpactNormal));
        if (Back<.5 || Skew>=.35) continue;
        const double Clearance=(FMath::Min(FVector::DotProduct(Eye-Wall.ImpactPoint,Wall.ImpactNormal),
            FVector::DotProduct(Eye+Across-Wall.ImpactPoint,Wall.ImpactNormal))-Radius-.6)/Back;
        if (Clearance<=0. || Clearance>=Depth) continue;
        // Measure from the corridor towards the edge along the face itself.
        // A wall that already spans the corridor gives a zero gap.
        const FVector Tangent=FVector::CrossProduct(FVector::UpVector,Wall.ImpactNormal).GetSafeNormal();
        const FVector OnFace=Mid-Wall.ImpactNormal*FVector::DotProduct(Mid-Wall.ImpactPoint,Wall.ImpactNormal);
        const FQuat WallFrame=Wall.ImpactNormal.Rotation().Quaternion();
        const auto Strip=FCollisionShape::MakeBox(FVector(1.,Span+Radius,Radius));
        double Gap=Margin;
        for (double Sign : {-1.,1.})
        {
            FHitResult Edge;
            if (World.SweepSingleByChannel(Edge,OnFace,OnFace+Tangent*(Sign*Margin),WallFrame,ECC_Camera,Strip,Query))
                Gap=FMath::Min(Gap,Margin*Edge.Time);
        }
        const double Release=FMath::SmoothStep(0.,Margin,Gap);
        Limit=FMath::Min(Limit,FMath::Lerp(Clearance,Depth,FMath::Max(Release,FMath::SmoothStep(.12,.35,Skew))));
    }
    if (Limit<Depth)
    {
        const FVector Candidate=Eye+Across-Forward*Limit;
        if (ClearFraction(Eye,Eye+Across)>=1. && ClearFraction(Eye+Across,Candidate)>=1.
            && ClearFraction(Eye,Candidate)>=1.) return Candidate;
    }
    FVector Normal=FVector::ZeroVector;
    const double Diagonal=ClearFraction(Eye,Wanted,&Normal);
    // At grazing incidence a tiny change of clearance can move a parallel
    // sweep by the full boom length. Start progressively nearer the eye
    // as the wall turns towards the shoulder. A rear wall keeps the full offset.
    const double Facing=FMath::Max(0.,-FVector::DotProduct(Normal,Right)*FMath::Sign(Side));
    const double Slide=FMath::Square(Facing);
    const FVector StartOffset=Across*(1.-Slide);
    const FVector Shoulder=StartOffset*ClearFraction(Eye,Eye+StartOffset);
    const auto Retract=[&](const FVector& Shift)
    {
        const FVector Pivot=Eye+Shift;
        const double Reach=Depth*ClearFraction(Pivot,Pivot-Forward*Depth);
        const FVector Lens=Pivot-Forward*Reach;
        // A post can sit between the shoulder and the lens even with a clear aim ray.
        return Eye+(Lens-Eye)*ClearFraction(Eye,Lens);
    };
    FVector Lens;
    if (Slide>0.)
    {
        const FVector Pivot=Eye+Shoulder;
        const FVector End=Pivot+(Wanted-Pivot)*ClearFraction(Pivot,Wanted);
        Lens=Eye+(End-Eye)*ClearFraction(Eye,End);
    }
    else Lens=Retract(Shoulder);
    const double Reach=FVector::DotProduct(Eye-Lens,Forward);
    if (Diagonal>=1. && Reach<55.)
    {
        // Ease inward as a jamb cuts off the outer ray. Equal depth on a
        // flat rear wall must leave the aim ray unchanged.
        const FVector Inward=Right*(.5*FVector::DotProduct(Shoulder,Right));
        const FVector Inner=Retract(Shoulder-Inward);
        const double Gain=FVector::DotProduct(Lens-Inner,Forward);
        const double Weight=(1.-FMath::SmoothStep(15.,55.,Reach))*FMath::SmoothStep(0.,35.,Gain);
        if (Weight>0.)
        {
            const FVector Candidate=Retract(Shoulder-Inward*Weight);
            const FVector Delta=Candidate-Lens;
            // Limit the release when the ray just clears the edge.
            const FVector End=Lens+Delta.GetClampedToMaxSize(Weight*(Depth+35.));
            Lens+=(End-Lens)*ClearFraction(Lens,End);
        }
    }
    // At an oblique wall the diagonal can collapse as well. Clear the
    // head above the selected shoulder, testing the ceiling and the post.
    const FVector Up=FRotationMatrix(Look).GetUnitAxis(EAxis::Z);
    const double Lateral=FMath::Abs(FVector::DotProduct(Lens-Eye,Right));
    const double Lift=(1.-FMath::SmoothStep(20.,36.,Lateral))*
        (1.-FMath::SmoothStep(55.,100.,FVector::DotProduct(Eye-Lens,Forward)))*
        FMath::Max(0.,38.-FVector::DotProduct(Lens-Eye,Up));
    if (Lift>0.)
    {
        const FVector Raised=Lens+Up*(Lift*ClearFraction(Lens,Lens+Up*Lift));
        if (ClearFraction(Eye,Raised)>=1.) return Raised;
    }
    return Lens;
}

FVector ShadyportPerspective::Focus(UWorld& World,const AActor* Ignore,const FVector& Camera,const FRotator& Look)
{
    const FVector End=Camera+Look.Vector()*20000.;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(ShadyportAimFocus),false,Ignore);
    FHitResult Hit;
    return World.LineTraceSingleByChannel(Hit,Camera,End,ECC_Visibility,Query) ? Hit.ImpactPoint : End;
}
