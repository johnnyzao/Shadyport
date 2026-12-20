#pragma once

#include "HouseLayout.h"
#include "ShadyportBahia.h"

struct FTierOneLayout
{
    // Called locally on both peers. The owning house alone spawns replicated caches.
    static void Build(UWorld* World, int32 Site, TArray<FVector>& Points)
    {
        Points.Reset();
        if (!World || Site<0 || Site>=15+ShadyportBahia::LootCount) return;
        if (Site==0)
        {
            FHouseLayout::BuildSmallHouse(World,Points);
            return;
        }
        if (Site>=15)
        {
            Points.Add(ShadyportMaps::Entries(World).LootSites[Site-15].Loot());
            return;
        }

        // Finished floors in world cm. Rooms have a 20 cm slab. ATMs stand on grade.
        const FVector Floors[]={
            {-6000,9000,20}, {-6000,-9000,20}, {-14400,78400,403},
            {-36000,101600,416}, {-17900,105000,416},
            {-12600,0,20}, {6500,77300,403}, {-27300,105100,423},
            {-13300,9500,20}, {8600,77700,403},
            {-8800,5700,0}, {14900,-2400,0}, {-14600,76400,383}, {-36100,105000,396}
        };
        const FTransform At=ShadyportMaps::Site(World,Site,Floors[Site-1]);
        const bool House=Site<6, Station=Site==9 || Site==10;
        const double HalfX=House ? 400 : Station ? 900 : 500;
        const double HalfY=House ? 350 : Site==10 ? 700 : 450;
        const FName Tag(*FString::Printf(TEXT("ShadyportTierOne_%d"),Site));
        if (!EnsureShell(World,Tag,At,HalfX,HalfY,Site)) return;
        if (Site>=11)
        {
            Points.Add(At.TransformPosition(FVector(0,0,50)));
            return;
        }
        if (House)
        {
            Points.Add(At.TransformPosition(FVector(-300,-180,22)));
            Points.Add(At.TransformPosition(FVector(300,0,54)));
            Points.Add(At.TransformPosition(FVector(-300,180,22)));
            return;
        }
        // Register near the front, display facing west, safe/workshop at the back.
        Points.Add(At.TransformPosition(FVector(-220,150-HalfY,50)));
        Points.Add(At.TransformPosition(FVector(HalfX-100,0,50)));
        Points.Add(At.TransformPosition(FVector(100-HalfX,HalfY-150,50)));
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
        if (Site>=11)
        {
            // ATM backing only. The interactive unit faces +X.
            Block({-50,0,100},{20,120,200});
        }
        else
        {
            Block({0,0,-10},{2*X,2*Y,20});
            Block({0,0,310},{2*X,2*Y,20});
            Block({10-X,0,150},{20,2*Y-40,300});
            // East wall split around the H1 lookout, y = [-250,-110].
            Block({X-10,-Y/2-115,150},{20,Y-270,300});
            Block({X-10,Y/2-65,150},{20,Y+90,300});
            Block({X-10,-180,60},{20,140,120});
            Block({X-10,-180,255},{20,140,90});
            for (double Side : {-1.,1.})
            {
                Block({-X/2-30,(Y-10)*Side,150},{X-60,20,300});
                Block({X/2+30,(Y-10)*Side,150},{X-60,20,300});
                Block({0,(Y-10)*Side,270},{120,20,60});
                Block({70*Side,(Y+60)*Side,120},{10,120,240});
                Block({0,(Y+30)*Side,-15},{160,60,10});
            }
            if (Site>=6)
            {
                // A short counter screens the rear cache without closing the central aisle.
                Block({-X/2-60,0,50},{X-160,60,100});
                if (Site>=9)
                    Block({-400,Y-140,150},{20,240,300}); // workshop partition
            }
        }
        Blocks->RegisterComponent();
        Shell->Tags.Add(Tag);
        return true;
    }
};
