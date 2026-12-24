#pragma once

#include "ShadyportScenery.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"

namespace ShadyportPoleTest
{
    // Resolve the placed instance on each peer. Never substitute a TestZone post.
    inline bool FindStreetPost(UWorld& World,const FVector& Target,FTransform& Found)
    {
        int32 Total=0,Blocking=0;
        bool Selected=false;
        for (TActorIterator<AShadyportScenery> It(&World);It;++It)
        {
            auto* Pieces=It->Pieces.Get();
            if (!Pieces || !Pieces->GetStaticMesh() || Pieces->GetStaticMesh()->GetFName()!=TEXT("SM_Street_Post")) continue;
            for (int32 I=0;I<Pieces->GetInstanceCount();++I)
            {
                ++Total;
                FTransform Pose;
                if (!Pieces->GetInstanceTransform(I,Pose,true)) continue;
                const bool Chosen=FVector::Dist2D(Target,Pose.GetLocation())<100.;
                const auto Check=[&](double Height,double Radius)
                {
                    const FVector P=Pose.TransformPosition(FVector(0,0,Height));
                    const FVector Side=Pose.TransformVector(FVector(0,45,0));
                    FHitResult Hit;
                    if (!World.LineTraceSingleByChannel(Hit,P+Side,P-Side,ECC_WorldDynamic) ||
                        Hit.GetActor()!=*It || !Hit.GetComponent() ||
                        FMath::Abs(Pose.InverseTransformPosition(Hit.ImpactPoint).Y-Radius)>1.) return false;
                    if (Chosen) Hit.GetComponent()->ComponentTags.AddUnique(TEXT("ChasePost"));
                    return true;
                };
                if (!Check(45.,19.5) || !Check(115.,8.5))
                {
                    UE_LOG(LogTemp,Error,TEXT("Street lamp missing vehicle collision at %s"),*Pose.GetLocation().ToString());
                    continue;
                }
                ++Blocking;
                if (Chosen) { Found=Pose; Selected=true; }
            }
        }
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK lamps map=%s placed=%d blocking=%d selected=%s"),
            *World.GetMapName(),Total,Blocking,*Found.GetLocation().ToString());
        return Selected && Total==Blocking;
    }
}
