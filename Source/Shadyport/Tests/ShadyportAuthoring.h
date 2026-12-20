#pragma once

#include "CoreMinimal.h"
#include "Heists/HeistCatalog.h"
#include "Heists/Events/EventRules.h"
#include "Heists/HouseLayout.h"
#include "Heists/TierThreeLayout.h"
#include "Heists/TierFourLayout.h"
#include "ShadyportCity.h"
#include "ShadyportMaps.h"

// Heists, shops and quays are authored once and turned into each city. The probes speak the
// authored frame of the nearest piece, so one test script works on every map.
struct FShadyportAuthoring
{
    FTransform Pose=FTransform::Identity;
    FVector Origin=FVector::ZeroVector;

    FVector In(const FVector& World) const { return Pose.InverseTransformPosition(World)+Origin; }
    FVector Out(const FVector& Authored) const { return Pose.TransformPosition(Authored-Origin); }
    FVector Turn(const FVector& Offset) const { return Pose.TransformVector(Offset); }
    FRotator Face(double Yaw) const { return FRotator(0,Pose.Rotator().Yaw+Yaw,0); }

    static FShadyportAuthoring Site(const UWorld* World,int32 Site)
    {
        FShadyportAuthoring Frame;
        if (!ShadyportMaps::IsCity(World)) return Frame;
        Frame.Pose=ShadyportMaps::Site(World,Site,FVector::ZeroVector);
        Frame.Origin=Site==0 ? FHouseLayout::Floor() : Site>=35 ? FTierFourLayout::Floor(Site) :
            Site>=31 ? FTierThreeLayout::Floor(Site) : Frame.Pose.GetLocation();
        return Frame;
    }
    static FShadyportAuthoring Near(const UWorld* World,const FVector& Here)
    {
        FShadyportAuthoring Best;
        if (!ShadyportMaps::IsCity(World)) return Best;
        double Distance=TNumericLimits<double>::Max();
        for (int32 I=0;I<ShadyportMaps::Counters(World);++I)
        {
            const FTransform Shop=ShadyportMaps::Shop(World,I),Quay=ShadyportMaps::Quay(World,I);
            const double ToShop=FVector::DistSquared2D(Shop.TransformPosition(ShadyportCity::Market),Here);
            const double ToQuay=FVector::DistSquared2D(Quay.TransformPosition({15250,0,0}),Here);
            if (ToShop<Distance) { Best.Pose=Shop; Distance=ToShop; }
            if (ToQuay<Distance) { Best.Pose=Quay; Distance=ToQuay; }
        }
        for (int32 I=0;I<BahiaHeists::SiteCount;++I)
        {
            const bool Crate=I>=BahiaHeists::Events::FirstCrate && I<BahiaHeists::Events::FirstCrate+BahiaHeists::Events::Crates;
            if (Crate || !ShadyportMaps::HasSite(World,I)) continue;
            const auto Frame=Site(World,I);
            const double Next=FVector::DistSquared2D(Frame.Pose.GetLocation(),Here);
            if (Next<Distance) { Best=Frame; Distance=Next; }
        }
        return Best;
    }
};
