#pragma once
#include "CoreMinimal.h"

namespace FugaBahia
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
    inline constexpr FEntry Entries[]={
        {TEXT("Porto · Arriba"),-313,310,3.83,164,-294,388},
        {TEXT("Porto · Muralha sul"),-89,-217,0,5,-34,-155},
        {TEXT("Porto · Muralha norte"),43,-216,1,5,118,-166,0},
        {TEXT("Porto · Nascente"),192,231,3.83,164,175,330},
        {TEXT("Gaia · Encosta"),-310,757,3.83,-8,-285,668},
        {TEXT("Gaia · Alta"),228,814,3.83,-8,256,726},
        {TEXT("Marina · Oeste"),-450,1120,3.96,-8,-381,1039},
        {TEXT("Marina · Leste"),-15,1157,3.96,-172,-83,1095}
    };
    // Keep the published IDs stable. Gaia 06 and 07 retain loot only.
    inline constexpr int32 EntryIds[]={1,2,3,4,5,8,9,10};
    static_assert(UE_ARRAY_COUNT(EntryIds)==UE_ARRAY_COUNT(Entries));
    inline constexpr FEntry LootSites[]={
        Entries[0],Entries[1],Entries[2],Entries[3],Entries[4],
        {TEXT("Gaia · Armazéns"),-207,821,3.83,-8,-182,732},
        {TEXT("Gaia · Pátio"),-4,818,3.83,-8,34,730},
        Entries[5],Entries[6],Entries[7]
    };
    // Distances in centimetres. Tune only after multiplayer playtests.
    inline constexpr double Separation=8000., VisibleRange=18000., ConflictRadius=10000., QuietSeconds=12.;
    inline constexpr int32 Count=UE_ARRAY_COUNT(Entries);
    inline const FEntry& NearestLoot(FVector P)
    {
        const FEntry* Best=LootSites;
        for (const auto& Entry:LootSites)
            if (FVector::DistSquared(P,Entry.Loot())<FVector::DistSquared(P,Best->Loot())) Best=&Entry;
        return *Best;
    }
    inline const FEntry& Nearest(FVector P)
    {
        const FEntry* Best=Entries;
        for (const auto& Entry:Entries)
            if (FVector::DistSquared(P,Entry.Floor())<FVector::DistSquared(P,Best->Floor())) Best=&Entry;
        return *Best;
    }
}
