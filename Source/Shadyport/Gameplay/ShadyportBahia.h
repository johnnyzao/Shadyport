#pragma once
#include "CoreMinimal.h"

namespace ShadyportBahia
{
    // World metres, yaw in degrees. The same table drives the review map.
    struct FEntry
    {
        const TCHAR* Name;
        double X,Y,Z,Yaw,LootX,LootY;
        double LootGround=Z;
        FVector Floor() const { return FVector(X,Y,Z)*100.; }
        FVector Loot() const { return FVector(LootX*100.,LootY*100.,LootGround*100.+22.); }
    };
    // Every city has eight entries and ten street crates. ShadyportMaps holds the places.
    inline constexpr int32 Count=8,LootCount=10;
    // Distances in centimetres. Tune only after multiplayer playtests.
    inline constexpr double Separation=8000., VisibleRange=18000., ConflictRadius=10000., QuietSeconds=12.;
}
