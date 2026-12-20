#pragma once

#include "HouseLayout.h"

struct FTierThreeLayout
{
    // Finished floor centres in world cm. The yacht sits above the marina pontoon.
    static FVector Floor(int32 Site)
    {
        switch (Site)
        {
        case 31: return {-7400,77700,403};
        case 32: return {4300,4300,20};
        case 33: return {11800,0,20};
        case 34: return {-28400,113700,-25};
        default: return FVector::ZeroVector;
        }
    }

    // Thresholds at foot level. Security supplies moving leaves and cameras.
    static FVector Door(int32 Site, int32 Side)
    {
        if (Site==31 && Side==2) return Floor(Site)+FVector(0,-160,0);
        if (Site<31 || Site>34 || (Side!=0 && Side!=1)) return FVector::ZeroVector;
        const double Y=Site==32 ? 490 : 590;
        return Floor(Site)+FVector(Site==31 ? -600 : 0,Side==0 ? -Y : Y,0);
    }

    static FTransform Pose(const UWorld* World, int32 Site) { return ShadyportMaps::Site(World,Site,Floor(Site)); }

    static void Build(UWorld* World, int32 Site, TArray<FVector>& Points)
    {
        Points.Reset();
        if (!World || Site<31 || Site>34) return;
        const FTransform At=ShadyportMaps::Site(World,Site,Floor(Site));
        const FName Tag(*FString::Printf(TEXT("ShadyportTierThree_%d"),Site));
        if (!EnsureShell(World,Tag,At,Site)) return;

        // TierThree fixture order. Only index 1 faces west. Panel last.
        auto Point=[&](double X, double Y) { Points.Add(At.TransformPosition(FVector(X,Y,50))); };
        switch (Site)
        {
        case 31: // Pharmacy, nursing cart, records, office, public reception
            Point(-340,100);
            Point(710,70);
            Point(-340,440);
            Point(300,440);
            Point(-380,-410);
            break;
        case 32: // Four showcases, rear safe
            Point(-240,-380);
            Point(240,-270);
            Point(-240,-160);
            Point(-240,40);
            Point(-230,390);
            Point(-270,180);
            break;
        case 33: // Dispatch, crate, shipping container, pallet
            Point(-810,-370);
            Point(770,-340);
            Point(-550,270);
            Point(540,320);
            Point(-870,-190);
            break;
        case 34: // Cabin, wardrobe, bar, owner's safe
            Point(-260,-380);
            Point(250,-360);
            Point(-250,0);
            Point(-250,390);
            Point(-290,170);
            break;
        }
    }

private:
    static bool EnsureShell(UWorld* World, FName Tag, const FTransform& At, int32 Site)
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

        const double X=Site==31 ? 800 : Site==32 ? 300 : Site==33 ? 900 : 320;
        const FVector Front=Door(Site,0)-Floor(Site);
        const double Y=10-Front.Y;
        // Split each wall around the same 160 x 260 opening used by security.
        auto Entrance=[&](double Left, double Right, FVector At)
        {
            Block({(Left+At.X-80)/2,At.Y,150},{At.X-80-Left,20,300});
            Block({(Right+At.X+80)/2,At.Y,150},{Right-At.X-80,20,300});
            Block({At.X,At.Y,280},{160,20,40});
        };
        Block({0,0,310},{2*X,2*Y,20});
        Block({0,0,-10},Site==34 ? FVector(980,1980,20) : FVector(2*X,2*Y,20));
        for (double Side : {-1.,1.})
        {
            Block({(X-10)*Side,0,150},{20,2*Y-40,300});
            Entrance(-X,X,Door(Site,Side<0 ? 0 : 1)-Floor(Site));
            if (Site!=34) Block({Front.X,(Y+30)*Side,-15},{200,60,10});
        }

        if (Site==31)
        {
            // The west passage stays public all the way to the ambulance exit.
            const FVector Restricted=Door(Site,2)-Floor(Site);
            Entrance(-400,X-20,Restricted);
            Block({-410,(Y-30+Restricted.Y)/2,150},{20,Y-10-Restricted.Y,300});
            Block({-400,-410,55},{20,180,110}); // Reception counter
            Block({-220,270,150},{320,20,300}); // Pharmacy / records
            Block({230,440,150},{20,280,300}); // Office
            Block({390,70,40},{110,220,80});   // Operating table
        }
        else if (Site==33)
        {
            Block({-550,-70,150},{660,20,300}); // Dispatch office
            Block({540,180,45},{240,30,90});    // Loading bay barrier
        }
        else
        {
            // Keep the centre aisle open to the second exit.
            Block({-X/2-40,250,150},{X-120,20,300});
            if (Site==34)
            {
                // End rails catch a sprint through either cabin door. Leave the gangway open.
                for (double End : {-1.,1.})
                    Block({0,987*End,55},{980,6,110});
                Block({480,0,55},{20,1940,110});
                Block({-480,-792.5,55},{20,355,110});
                Block({-480,262.5,55},{20,1415,110});
                Block({-200,-200,150},{200,20,300});
                Block({0,0,-80},{860,1860,120}); // Hull below the walkaround deck
                Block({-610,-530,-10},{240,150,20}); // Gangway to the existing finger
            }
        }
        Blocks->RegisterComponent();
        Shell->Tags.Add(Tag);
        return true;
    }
};
