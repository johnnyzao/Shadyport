#include "ShadyportMaps.h"

#include "ShadyportCity.h"
#include "Heists/HeistContracts.h"
#include "Heists/Events/EventRules.h"
#include "Heists/Missions/MissionRules.h"
#include "Heists/TierFourLayout.h"
#include "Engine/World.h"

namespace
{
    #include "ShadyportTwinData.h"

    // A city built from a plan. TestZone has none: its pieces stand where they were authored.
    struct FCity
    {
        ShadyportMaps::FEntries Entries;
        TConstArrayView<FCitySite> Sites,Shops,Quays,Parking;
        const FCitySite* Find(int32 Site) const
        {
            for (const auto& Entry:Sites) if (Entry.Id==Site) return &Entry;
            return nullptr;
        }
    };

    template<SIZE_T E,SIZE_T I,SIZE_T L,SIZE_T S,SIZE_T B,SIZE_T Q,SIZE_T P>
    FCity Make(const ShadyportBay::FEntry (&Entries)[E],const int32 (&Ids)[I],const ShadyportBay::FEntry (&Loot)[L],
        const FCitySite (&Sites)[S],const FCitySite (&Shops)[B],const FCitySite (&Quays)[Q],const FCitySite (&Parking)[P])
    {
        static_assert(E==ShadyportBay::Count && I==ShadyportBay::Count && B==Q);
        static_assert(L==ShadyportBay::LootCount && P==UE_ARRAY_COUNT(BayHeists::Events::Parking));
        return {{Entries,Loot,Ids},Sites,Shops,Quays,Parking};
    }

    const FCity* City(const UWorld* World)
    {
        static const FCity Twin=Make(TwinEntries,TwinIds,TwinLoot,TwinSites,TwinShops,TwinQuays,TwinParking);
        static const FCity Marina=Make(MarinaEntries,MarinaIds,MarinaLoot,MarinaSites,MarinaShops,MarinaQuays,MarinaParking);
        return ShadyportMaps::IsTwin(World) ? &Twin : ShadyportMaps::IsMarina(World) ? &Marina : nullptr;
    }

    FTransform Pose(const FCitySite& At)
    {
        return FTransform(FRotator(0,At.Yaw,0),FVector(At.X,At.Y,At.Z)*100.);
    }

    FTransform Moved(const FCitySite& At,const FVector& Origin)
    {
        return FTransform(-Origin)*Pose(At);
    }

    template<class Place>
    FVector Closest(const UWorld* World,const FVector& Near,const FVector& Point,Place At)
    {
        FVector Best=At(World,0).TransformPosition(Point);
        for (int32 I=1;I<ShadyportMaps::Counters(World);++I)
        {
            const FVector Other=At(World,I).TransformPosition(Point);
            if (FVector::DistSquared(Near,Other)<FVector::DistSquared(Near,Best)) Best=Other;
        }
        return Best;
    }
}

bool ShadyportMaps::IsTwin(const UWorld* World)
{
    return World && World->GetMapName().EndsWith(TEXT("PortoGaia"));
}

bool ShadyportMaps::IsMarina(const UWorld* World)
{
    return World && World->GetMapName().EndsWith(TEXT("Marina"));
}

bool ShadyportMaps::IsCity(const UWorld* World)
{
    return IsTwin(World) || IsMarina(World);
}

const TCHAR* ShadyportMaps::Name(const UWorld* World)
{
    return IsTwin(World) ? TEXT("Porto/Gaia") : IsMarina(World) ? TEXT("Marina") : TEXT("TestZone");
}

const TCHAR* ShadyportMaps::Explore(const UWorld* World)
{
    return IsMarina(World) ? TEXT("Explore the Marina") : TEXT("Explore Porto/Gaia");
}

int32 ShadyportMaps::FEntries::Nearest(const FVector& P) const
{
    int32 Best=0;
    for (int32 I=1;I<Entries.Num();++I)
        if (FVector::DistSquared(P,Entries[I].Floor())<FVector::DistSquared(P,Entries[Best].Floor())) Best=I;
    return Best;
}

const ShadyportBay::FEntry& ShadyportMaps::FEntries::NearestLoot(const FVector& P) const
{
    const ShadyportBay::FEntry* Best=&LootSites[0];
    for (const auto& Entry:LootSites)
        if (FVector::DistSquared(P,Entry.Loot())<FVector::DistSquared(P,Best->Loot())) Best=&Entry;
    return *Best;
}

const ShadyportMaps::FEntries& ShadyportMaps::Entries(const UWorld* World)
{
    static const FEntries Twin{TwinEntries,TwinLoot,TwinIds};
    const auto* Plan=City(World);
    return Plan ? Plan->Entries : Twin;
}

bool ShadyportMaps::HasSite(const UWorld* World,int32 Site)
{
    const auto* Plan=City(World);
    return !Plan || (Site>=BayHeists::Events::FirstCrate &&
        Site<BayHeists::Events::FirstCrate+BayHeists::Events::Crates) || Plan->Find(Site);
}

FTransform ShadyportMaps::Site(const UWorld* World,int32 Site,const FVector& Floor)
{
    const auto* Plan=City(World);
    const auto* At=Plan ? Plan->Find(Site) : nullptr;
    return At ? Pose(*At) : FTransform(Floor);
}

FVector ShadyportMaps::Turn(const UWorld* World,int32 Site,const FVector& Offset)
{
    const auto* Plan=City(World);
    const auto* At=Plan ? Plan->Find(Site) : nullptr;
    return At ? FRotator(0,At->Yaw,0).RotateVector(Offset) : Offset;
}

int32 ShadyportMaps::Counters(const UWorld* World)
{
    const auto* Plan=City(World);
    return Plan ? Plan->Shops.Num() : 1;
}

FTransform ShadyportMaps::Shop(const UWorld* World,int32 Index)
{
    const auto* Plan=City(World);
    return Plan ? Moved(Plan->Shops[Index],FVector(ShadyportCity::Market.X,ShadyportCity::Market.Y,0)) : FTransform::Identity;
}

FTransform ShadyportMaps::Quay(const UWorld* World,int32 Index)
{
    const auto* Plan=City(World);
    return Plan ? Moved(Plan->Quays[Index],FVector(15250,0,0)) : FTransform::Identity;
}

bool ShadyportMaps::AtMarket(const UWorld* World,const FVector& Here)
{
    for (int32 I=0;I<Counters(World);++I)
        if (ShadyportCity::AtCounter(Shop(World,I).InverseTransformPosition(Here),ShadyportCity::Market)) return true;
    return false;
}

bool ShadyportMaps::AtExchange(const UWorld* World,const FVector& Here)
{
    return FVector::DistSquared(Here,Exchange(World,Here))<FMath::Square(135.);
}

FVector ShadyportMaps::Market(const UWorld* World,const FVector& Near)
{
    return Closest(World,Near,ShadyportCity::Market,Shop);
}

FVector ShadyportMaps::Exchange(const UWorld* World,const FVector& Near)
{
    return Closest(World,Near,ShadyportCity::Exchange,Quay);
}

FVector ShadyportMaps::Depot(const UWorld* World,const FVector& Near)
{
    return Closest(World,Near,ShadyportCity::Depot,Quay);
}

FVector ShadyportMaps::Dispatch(const UWorld* World)
{
    // Outside the bank, on the pavement between the two front columns.
    return IsCity(World) ? Site(World,36,FVector::ZeroVector).TransformPosition(FVector(0,-1000,91)) : ShadyportCity::Dispatch;
}

FVector ShadyportMaps::Vault(const UWorld* World)
{
    return IsCity(World) ? Site(World,36,FVector::ZeroVector).TransformPosition(FVector(0,0,100)) : ShadyportCity::Vault;
}

FTransform ShadyportMaps::Parking(const UWorld* World,int32 Stop)
{
    if (const auto* Plan=City(World)) return Pose(Plan->Parking[Stop]);
    const auto& P=BayHeists::Events::Parking[Stop];
    return FTransform(FVector(P.X,P.Y,P.Z));
}

const TCHAR* ShadyportMaps::ParkingName(const UWorld* World,int32 Stop)
{
    static const TCHAR* Stops[]={TEXT("Gas Station 1"),TEXT("Dock Warehouse"),TEXT("Pawn Shop"),
        TEXT("Hospital"),TEXT("Electronics Store")};
    static_assert(UE_ARRAY_COUNT(Stops)==UE_ARRAY_COUNT(BayHeists::Events::Parking));
    if (IsMarina(World) && Stop==0) return TEXT("Gas Station 2");
    return IsTwin(World) && Stop==4 ? TEXT("Jewelry Store") : Stops[Stop];
}

int32 ShadyportMaps::BlackoutSite(const UWorld* World,int32 Zone)
{
    const int32 Site=BayHeists::Events::ZoneSites[Zone];
    return Site==34 && IsTwin(World) ? 36 : Site;
}

const TCHAR* ShadyportMaps::BlackoutName(const UWorld* World,int32 Zone)
{
    static const TCHAR* Zones[]={TEXT("Jewelry Store"),TEXT("Hospital"),TEXT("Marina Yacht")};
    static_assert(UE_ARRAY_COUNT(Zones)==UE_ARRAY_COUNT(BayHeists::Events::ZoneSites));
    return IsTwin(World) && Zone==2 ? TEXT("Bay Bank") : Zones[Zone];
}

bool ShadyportMaps::Offers(const UWorld* World,int32 Mission)
{
    return Mission!=BayHeists::Missions::CaptainsSafe || HasSite(World,34);
}

const ShadyportMaps::FChart& ShadyportMaps::Chart(const UWorld* World)
{
    static const FChart Twin{128000,-15000,34600,TEXT("/Game/Shadyport/Art/Clay/HUD/PortoGaiaChart.PortoGaiaChart"),TEXT("/Game/Shadyport/Art/Clay/HUD/PortoGaiaMini.PortoGaiaMini")};
    static const FChart Marina{113000,69100,21900,TEXT("/Game/Shadyport/Art/Clay/HUD/MarinaChart.MarinaChart"),TEXT("/Game/Shadyport/Art/Clay/HUD/MarinaMini.MarinaMini")};
    return IsMarina(World) ? Marina : Twin;
}
