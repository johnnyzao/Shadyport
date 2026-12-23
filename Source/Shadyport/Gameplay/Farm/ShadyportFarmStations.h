#pragma once

#include "CoreMinimal.h"
#include "ShadyportInteraction.h"
#include "ShadyportFarmApi.h"

namespace ShadyportFarm
{
    enum class EStation : uint8 { None, Hatch, Stairs, Planter, Processing, Guns, Shelf, Locker, Panel };
    enum class EPlant : uint8 { Empty, Cutting, Young, Ready, Harvested, Dry };
    EPlant PlantStage(const State& Farm,int Index);

    struct FFocus
    {
        EStation Station=EStation::None;
        int Index=0;
        FVector Target=FVector::ZeroVector;
    };

    // Coordinates in cm. All furniture and interaction anchors share the same layout.
    struct FStations
    {
        int Look=1;
        static FVector Hatch();
        static FVector Floor() { return FVector(0,0,-1100); }
        static FVector Landing() { return FVector(-685,0,60); }
        FVector Table(int Row) const;
        FVector Plant(int Index) const;
        FVector Bench(int Index) const;
        FVector Guns() const;
        FVector Shelf() const;
        FVector Locker() const;
        FVector Panel() const;
        FFocus Find(const State& Farm,FVector Position,FVector Direction,bool Inside,const FShadyportInteractionRay* Ray=nullptr,const FFocus* Held=nullptr) const;
    };
}
