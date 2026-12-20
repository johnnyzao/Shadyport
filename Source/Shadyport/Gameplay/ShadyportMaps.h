#pragma once

#include "CoreMinimal.h"
#include "ShadyportBahia.h"

class UWorld;

// The city plays on two maps, Porto/Gaia and Marina. Every heist, shop and quay is
// authored once in the coordinates of the old Bay. Each map only says where that piece stands.
// Outside the two cities every pose is the authored one.
namespace ShadyportMaps
{
    inline const TCHAR* TwinPath=TEXT("/Game/Shadyport/Maps/PortoGaia");
    inline const TCHAR* MarinaPath=TEXT("/Game/Shadyport/Maps/Marina");

    bool IsCity(const UWorld* World);
    bool IsTwin(const UWorld* World);
    bool IsMarina(const UWorld* World);
    const TCHAR* Name(const UWorld* World);
    const TCHAR* Explore(const UWorld* World);

    struct FEntries
    {
        TConstArrayView<ShadyportBahia::FEntry> Entries,LootSites;
        TConstArrayView<int32> Ids;
        int32 Nearest(const FVector& P) const;
        const ShadyportBahia::FEntry& NearestLoot(const FVector& P) const;
    };
    const FEntries& Entries(const UWorld* World);

    bool HasSite(const UWorld* World,int32 Site);
    // Finished floor of a site. Floor is where the site was authored.
    FTransform Site(const UWorld* World,int32 Site,const FVector& Floor);
    // Turns an authored offset into this map.
    FVector Turn(const UWorld* World,int32 Site,const FVector& Offset);

    // Shops and quays. Porto/Gaia has one of each on both banks, the Marina a single pair.
    int32 Counters(const UWorld* World);
    FTransform Shop(const UWorld* World,int32 Index);
    FTransform Quay(const UWorld* World,int32 Index);
    bool AtMarket(const UWorld* World,const FVector& Here);
    bool AtExchange(const UWorld* World,const FVector& Here);
    FVector Market(const UWorld* World,const FVector& Near);
    FVector Exchange(const UWorld* World,const FVector& Near);
    FVector Depot(const UWorld* World,const FVector& Near);
    FVector Dispatch(const UWorld* World);
    FVector Vault(const UWorld* World);

    // Parked van: ground position and yaw. Blackout: centre sites.
    FTransform Parking(const UWorld* World,int32 Stop);
    const TCHAR* ParkingName(const UWorld* World,int32 Stop);
    int32 BlackoutSite(const UWorld* World,int32 Zone);
    const TCHAR* BlackoutName(const UWorld* World,int32 Zone);

    // Missions whose site stands on the other map only.
    bool Offers(const UWorld* World,int32 Mission);

    struct FChart { double Span,West,North; const TCHAR* Texture; };
    const FChart& Chart(const UWorld* World);
}
