#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "ShadyportMaps.h"

struct FHouseLayout
{
    // Gaia H1. World cm at the finished floor, 20 cm above the riverbank.
    static FVector Floor() { return FVector(-500,77500,403); }

    // One local static shell per world. Only the server spawns the replicated caches.
    static void BuildSmallHouse(UWorld* World, TArray<FVector>& OutPoints)
    {
        OutPoints.Reset();
        if (!World) return;
        const FTransform At=ShadyportMaps::Site(World,0,Floor());

        const FName Tag(TEXT("ShadyportSmallHouseH1"));
        for (TActorIterator<AActor> It(World); It; ++It)
        {
            if (It->ActorHasTag(Tag))
            {
                CacheCenters(At,OutPoints);
                return;
            }
        }

        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        if (!Cube) return;
        FActorSpawnParameters Params;
        Params.ObjectFlags |= RF_Transient;
        auto* Shell=World->SpawnActor<AActor>(FVector::ZeroVector,FRotator::ZeroRotator,Params);
        if (!Shell) return;

        // A movable base would replicate movement relative to a client-only actor.
        auto* Blocks=NewObject<UInstancedStaticMeshComponent>(Shell);
        Shell->SetRootComponent(Blocks);
        Blocks->SetMobility(EComponentMobility::Static);
        Blocks->SetRelativeTransform(At);
        Blocks->SetStaticMesh(Cube);
        if (auto* Material=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_floor.M_floor")))
            Blocks->SetMaterial(0,Material);
        Blocks->SetCollisionProfileName(TEXT("BlockAll"));
        Blocks->SetGenerateOverlapEvents(false);
        Blocks->SetCanEverAffectNavigation(false);

        auto Block=[Blocks](FVector Center, FVector Size)
        {
            Blocks->AddInstance(FTransform(FQuat::Identity,Center,Size/100.));
        };
        Block({0,0,-10},{800,700,20});  // slab
        Block({0,0,310},{800,700,20});  // roof
        Block({-390,0,150},{20,660,300});
        // East wall, including the sill and header of a 140 x 90 cm lookout.
        Block({390,-290,150},{20,80,300});
        Block({390,110,150},{20,440,300});
        Block({390,-180,60},{20,140,120});
        Block({390,-180,255},{20,140,90});

        // Opposite 120 x 240 cm openings. Leaves held open outside the escape path.
        for (double Side : {-1.,1.})
        {
            Block({-230,340*Side,150},{340,20,300});
            Block({230,340*Side,150},{340,20,300});
            Block({0,340*Side,270},{120,20,60});
            Block({70*Side,410*Side,120},{10,120,240});
            Block({0,380*Side,-15},{160,60,10});
        }
        Blocks->RegisterComponent();
        Shell->Tags.Add(Tag);
        CacheCenters(At,OutPoints);
    }

private:
    static void CacheCenters(const FTransform& At,TArray<FVector>& OutPoints)
    {
        // FieldCache centers, in HouseRules::Furniture order. Local cm.
        const FVector Offsets[]={
            {-300,-180,22}, // drawers
            {300,0,54},     // wardrobe
            {-300,180,22}   // small safe
        };
        for (const FVector& Offset : Offsets) OutPoints.Add(At.TransformPosition(Offset));
    }
};
