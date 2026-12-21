#pragma once

#include "ShadyportCharacter.h"
#include "ShadyportShot.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace ShadyportShoulderCover
{
    // Lateral distance from the body axis to the held barrel. A fixed value keeps
    // sway and animation out of the damage, and stays inside the damage capsule.
    inline constexpr double GunSide=14.;

    // Every shoulder shot leaves from this line. The camera only selects the side.
    inline FVector Gun(const FVector& Eye,const FVector& Camera,const FVector& Right)
    {
        return Eye+Right*FMath::Clamp(FVector::DotProduct(Camera-Eye,Right),-GunSide,GunSide);
    }

    // Upper part of the damageable head, the highest point a crouched shooter exposes.
    FVector Crown(const AShadyportCharacter& Shooter);

    // Low cover blocks the eyes but leaves the head exposed. The line above the eyes must
    // be free too, so a full-height corner never opens through a leaning head.
    bool Over(UWorld& World,const AShadyportCharacter& Shooter,const FVector& Eye,const FVector& Target,
        const FCollisionQueryParams& Geometry,FVector& From,double Age=0.);

    // The trail is always one straight segment. A barrel hidden by scenery, or poking
    // through it, starts at its own depth on the real shot line instead of bending round.
    inline FVector TrailStart(UWorld& World,const AShadyportCharacter& Shooter,const FVector& Barrel,
        const FVector& Contact,const FVector& Origin)
    {
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(ShoulderTrail),false,&Shooter);
        FHitResult Edge;
        // Beside a wall the barrel is folded or drawn in, off the line of fire: draw the shot on the real one.
        if (Shooter.TuckBlend<.5f && Shooter.DrawIn<20.f && (!World.LineTraceSingleByChannel(Edge,Barrel,Contact,ECC_Visibility,Query) ||
            Cast<AShadyportCharacter>(Edge.GetActor()) ||
            Edge.Distance+1.>=FVector::Distance(Barrel,Contact))) return Barrel;
        return FMath::ClosestPointOnSegment(Barrel,Origin,Contact);
    }

    // Shot origin rebuilt from a replicated endpoint, for the trails of other players.
    inline FVector RemoteOrigin(UWorld& World,const AShadyportCharacter& Shooter,const FVector& Eye,
        const FVector& Contact,const FVector& Right,double Side)
    {
        const FVector From=Eye+Right*GunSide*Side;
        FCollisionQueryParams Geometry(SCENE_QUERY_STAT(RemoteTrail),false,&Shooter);
        for (TActorIterator<AShadyportCharacter> It(&World);It;++It) Geometry.AddIgnoredActor(*It);
        const FVector Short=Contact-(Contact-From).GetSafeNormal()*2.;
        FVector Top;
        return World.LineTraceTestByChannel(From,Short,ECC_Visibility,Geometry) &&
            Over(World,Shooter,From,Short,Geometry,Top) ? Top : From;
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
        // The obstruction sits below the sight: a car, or cover the raised line clears.
        bool Low=false;
    };

    bool ResolveView(UWorld& World,const AShadyportCharacter& Shooter,const FVector& Eye,const FVector& Lens,
        const FVector& Right,const FVector& End,const FCollisionQueryParams& Query,FHitResult& Hit,
        uint8& Kind,uint64& Address,FPath& Path,double Age=0.);
}
