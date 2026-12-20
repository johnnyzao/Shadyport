#pragma once

#include "HouseLayout.h"

struct FTierFourLayout
{
    static FVector Floor(int32 Site)
    {
        if (Site==35) return {-3000,15100,20};
        if (Site==36) return {2200,0,20};
        return FVector::ZeroVector;
    }

    // Security installs the leaves at these thresholds, in world centimetres.
    static FVector Door(int32 Site, int32 Side)
    {
        if (Site==35 && (Side==0 || Side==1))
            return Floor(Site)+FVector(0,Side==0 ? -490 : 490,0);
        if (Site==36)
        {
            if (Side==0 || Side==1) return Floor(Site)+FVector(-480,Side==0 ? -790 : 790,0);
            if (Side==2 || Side==3) return Floor(Site)+FVector(100,Side==2 ? -100 : 340,0);
        }
        return FVector::ZeroVector;
    }

    static FTransform Pose(const UWorld* World, int32 Site) { return ShadyportMaps::Site(World,Site,Floor(Site)); }

    static void Build(UWorld* World, int32 Site, TArray<FVector>& Points)
    {
        Points.Reset();
        if (!World || Site<35 || Site>36) return;
        const FTransform At=ShadyportMaps::Site(World,Site,Floor(Site));
        const FName Tag(*FString::Printf(TEXT("ShadyportTierFour_%d"),Site));
        if (!EnsureShell(World,Tag,At,Site)) return;

        auto Point=[&](double X, double Y) { Points.Add(At.TransformPosition(FVector(X,Y,50))); };
        if (Site==35)
        {
            Point(-400,300); // Evidence
            Point(400,-260);
            Point(-390,-90);
            Point(-420,-300);
            return;
        }

        Point(300,-650);
        // Individual west-facing drawers. Each owns its lock, stock and animation.
        for (int32 I=0; I<12; ++I) Point(640,-720+50*I);
        Point(-255,-160); // Gate
        Point(-255,280);  // Drill
        Point(-190,610);
        Point(-650,-300);
        for (int32 I=0; I<3; ++I) Point(-255,-690+180*I);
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

        const double X=Site==35 ? 500 : 700;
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
        Block({0,0,-10},{2*X,2*Y,20});
        for (double Side : {-1.,1.})
        {
            Block({(X-10)*Side,0,150},{20,2*Y-40,300});
            Entrance(-X,X,Door(Site,Side<0 ? 0 : 1)-Floor(Site));
            Block({Front.X,(Y+30)*Side,-15},{200,60,10});
        }

        // Bank controls and the register sit on plinths, clear of the through aisle.
        auto Stand=[&](double A, double B) { Block({A,B,25},{20,28,50}); };
        if (Site==35)
        {
            Block({-320,100,150},{320,20,300}); // Evidence room
            Block({320,0,150},{320,20,300});    // Locker bay
        }
        else
        {
            // The public west passage connects both exits even with both gates shut.
            const FVector Gate=Door(Site,2)-Floor(Site);
            const FVector Vault=Door(Site,3)-Floor(Site);
            Entrance(-300,X-20,Gate);
            Entrance(-300,X-20,Vault);
            Block({-310,(Gate.Y-10+Y-20)/2,150},{20,Y-10-Gate.Y,300});
            Block({300,-650,25},{60,120,50});
            Stand(-650,-300);
            Stand(-255,Gate.Y-60);
            Stand(-255,Vault.Y-60);
            for (int32 I=0; I<3; ++I) Stand(-255,-690+180*I);
        }
        Blocks->RegisterComponent();
        Shell->Tags.Add(Tag);
        return true;
    }
};
