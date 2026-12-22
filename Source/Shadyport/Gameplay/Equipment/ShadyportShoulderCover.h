#pragma once

#include "ShadyportCharacter.h"
#include "ShadyportShot.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace ShadyportShoulderCover
{
    // Lateral distance from the body axis to the held barrel. A fixed value keeps
    // sway and animation out of the damage, and stays inside the damage volume of the torso.
    inline constexpr double GunSide=14.;

    // An obstacle between the weapon and the aim point stops the shot up to this distance from the weapon.
    inline constexpr double BlockRange=350.;
    // Contacts closer than this to the aim point are the aim point itself.
    inline constexpr double SamePoint=3.16;

    // Fixed weapon position of a shoulder shot. The camera only selects the side.
    inline FVector Gun(const FVector& Eye,const FVector& Camera,const FVector& Right)
    {
        return Eye+Right*FMath::Clamp(FVector::DotProduct(Camera-Eye,Right),-GunSide,GunSide);
    }

    // The trail is always one straight segment that leaves the visible barrel. Scenery between the barrel
    // and the contact hides its own stretch of it: moving the start instead leaves the trail loose in the air.
    // A barrel already past the contact, poking through what stopped the shot, draws nothing.
    inline FVector TrailStart(const FVector& Barrel,const FVector& Contact,const FVector& Origin)
    {
        return FVector::DotProduct(Contact-Barrel,Contact-Origin)>0. ? Barrel : Contact;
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
        // Characters nearer than this to the origin stand behind the weapon and are not targets.
        double Skip=0.;
        // Something near the weapon stops the shot. Obstacle and Kind say what.
        bool bBlocked=false;
        // The obstruction sits below the sight: a car, or cover the raised line clears.
        bool Low=false;
        FHitResult Obstacle;
        uint8 Kind=0;

        // Direction the spread is applied to.
        FRotator Aim(const FRotator& View) const
        {
            return bBlocked && FVector::DistSquared(Origin,Goal)>1. ? (Goal-Origin).Rotation() : View;
        }
    };

    FPath Route(UWorld& World,const AShadyportCharacter& Shooter,const FVector& Eye,const FVector& Lens,
        const FRotator& View,double Reach,const FCollisionQueryParams& Query,double Age=0.);
}
