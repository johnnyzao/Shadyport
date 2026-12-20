#pragma once

#include "HouseLayout.h"

struct FTierTwoLayout
{
    // Local geometry on every peer. The server owns the interactive actors.
    static void Build(UWorld* World, int32 Site, TArray<FVector>& Points)
    {
        Points.Reset();
        if (!World || Site<25 || Site>30) return;

        // Finished floors in world cm, including the 20 cm slab.
        const FVector Floors[]={
            {-14100,-9500,20}, {13300,13100,20}, {-24900,103300,423},
            {-3000,-4250,20}, {-18300,108700,416}, {-21000,77700,403}
        };
        const FTransform At=ShadyportMaps::Site(World,Site,Floors[Site-25]);
        // The narrow shop leaves a through lane beside the original fabric stall.
        const double X=Site==28 ? 210 : 600;
        const double Y=Site==25 ? 450 : 500;
        const FName Tag(*FString::Printf(TEXT("ShadyportTierTwo_%d"),Site));
        if (!EnsureShell(World,Tag,At,X,Y,Site)) return;

        // Index 1 faces west. All other furniture faces east.
        if (Site<=27)
        {
            Points.Add(At.TransformPosition(FVector(-500,-280,50))); // Desk
            Points.Add(At.TransformPosition(FVector(560,-280,50)));  // Bookcase / wall safe
            Points.Add(At.TransformPosition(FVector(-500,280,50)));  // Wardrobe
            Points.Add(At.TransformPosition(FVector(-570,0,50)));    // Alarm panel
        }
        else
        {
            // Fabric: register, shelf, stockroom locker.
            // Electronics: glass case, cabinet, camera server.
            // Pawn: register, glass case, gun cabinet.
            const double Offset=Site==28 ? 150 : 500;
            Points.Add(At.TransformPosition(FVector(-Offset,-300,50)));
            Points.Add(At.TransformPosition(FVector(Offset,0,50)));
            Points.Add(At.TransformPosition(FVector(-Offset,300,50)));
        }
    }

private:
    static bool EnsureShell(UWorld* World, FName Tag, const FTransform& At, double X, double Y, int32 Site)
    {
        for (TActorIterator<AActor> It(World); It; ++It)
            if (It->ActorHasTag(Tag)) return true;

        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
        if (!Cube) return false;
        FActorSpawnParameters Params;
        Params.ObjectFlags |= RF_Transient;
        auto* Shell=World->SpawnActor<AActor>(FVector::ZeroVector,FRotator::ZeroRotator,Params);
        if (!Shell) return false;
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
        Block({0,0,-10},{2*X,2*Y,20});
        Block({0,0,310},{2*X,2*Y,20});
        for (double Side : {-1.,1.})
        {
            Block({(X-10)*Side,0,150},{20,2*Y-40,300});
            // Two opposed 120 x 240 cm openings with leaves against the exterior.
            Block({-X/2-30,(Y-10)*Side,150},{X-60,20,300});
            Block({X/2+30,(Y-10)*Side,150},{X-60,20,300});
            Block({0,(Y-10)*Side,270},{120,20,60});
            Block({70*Side,(Y+60)*Side,120},{10,120,240});
            Block({0,(Y+30)*Side,-15},{160,60,10});
        }
        // Separate the bedroom or rear stock from the front without cutting the aisle.
        const double Height=Site<=28 ? 300 : 110;
        Block({-X/2-40,140,Height/2},{X-120,20,Height});
        Blocks->RegisterComponent();
        Shell->Tags.Add(Tag);
        return true;
    }
};
