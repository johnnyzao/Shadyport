#pragma once

#include "ShadyportCharacter.h"
#include "ShadyportShot.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"

namespace ShadyportShoulderCover
{
    // Stay inside the damage capsule at the top of its cylindrical section.
    // The camera selects the side, never the reach of the shooter's body.
    inline FVector ShoulderAtOffset(const AShadyportCharacter& Shooter,const FVector& Eye,const FVector& Right,double Offset)
    {
        const auto* Capsule=Shooter.GetCapsuleComponent();
        const double Radius=Capsule->GetScaledCapsuleRadius();
        const double Reach=FMath::Max(0.,Radius-1.);
        const double Side=FMath::Clamp(Offset,-Reach,Reach);
        const double Height=FMath::Min(Eye.Z-18.,Capsule->GetComponentLocation().Z+Capsule->GetScaledCapsuleHalfHeight()-Radius);
        return FVector(Eye.X,Eye.Y,Height)+Right*Side;
    }

    inline FVector Shoulder(const AShadyportCharacter& Shooter,const FVector& Eye,const FVector& Camera,const FVector& Right)
    {
        return ShoulderAtOffset(Shooter,Eye,Right,FVector::DotProduct(Camera-Eye,Right));
    }

    // A free barrel needs one segment. If the animated muzzle is recessed
    // behind cover, meet the exposed line just before the obstruction.
    inline FVector TrailJoin(UWorld& World,const AShadyportCharacter& Shooter,const FVector& Barrel,
        const FVector& Contact,const FVector& Eye,const FVector& Right,double Offset)
    {
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(ShoulderTrail),false,&Shooter);
        const auto Obstructed=[&](const FVector& Origin,FHitResult& Hit)
        {
            return World.LineTraceSingleByChannel(Hit,Origin,Contact,ECC_Visibility,Query)
                && !Cast<AShadyportCharacter>(Hit.GetActor())
                && Hit.Distance+1.<FVector::Distance(Origin,Contact);
        };
        FHitResult Edge,Body,Check;
        if (!Obstructed(Barrel,Edge)) return Barrel;
        const FVector From=Obstructed(Eye,Body) ? ShoulderAtOffset(Shooter,Eye,Right,Offset) : Eye;
        if (Obstructed(From,Check)) return Barrel;
        const FVector Direction=(Contact-From).GetSafeNormal();
        const double Depth=FVector::DotProduct(Barrel-From,Direction);
        for (double Share : {.92,.65,.35})
        {
            const double Along=Depth+Edge.Distance*Share;
            if (Along<=0. || Along>=FVector::Distance(From,Contact)-10.) continue;
            FVector Join=From+Direction*Along;
            // Borrow only lateral clearance. Dropping to shoulder height here
            // makes a level shot appear to dive into the ground.
            const FVector Span=Contact-Barrel;
            const double Progress=FVector::DotProduct(Join-Barrel,Span.GetSafeNormal2D()) /
                FMath::Max(1.,Span.Size2D());
            if (Progress<=0. || Progress>=1.) continue;
            Join.Z=FMath::Lerp(Barrel.Z,Contact.Z,Progress);
            if (!World.LineTraceTestByChannel(Barrel,Join,ECC_Visibility,Query) && !Obstructed(Join,Check))
                return Join;
        }
        return Barrel;
    }

    inline bool Lane(UWorld& World,const FVector& Eye,const FVector& From,const FVector& Target,
        const FHitResult& Obstacle,const FCollisionQueryParams& Params)
    {
        if (Obstacle.bStartPenetrating || FMath::Abs(Obstacle.ImpactNormal.Z)>.35 ||
            FVector::DistSquared2D(Eye,From)<1.) return false;
        return !World.LineTraceTestByChannel(Eye,From,ECC_Visibility,Params)
            && !World.LineTraceTestByChannel(From,Target,ECC_Visibility,Params);
    }

    struct FPath
    {
        FVector Origin,Goal;
        bool Shoulder;
    };

    bool ResolveView(UWorld& World,const AShadyportCharacter& Shooter,const FVector& Eye,const FVector& Lens,
        const FVector& Right,const FVector& End,const FCollisionQueryParams& Query,FHitResult& Hit,
        uint8& Kind,uint64& Address,FPath& Path,double Age=0.);
}
