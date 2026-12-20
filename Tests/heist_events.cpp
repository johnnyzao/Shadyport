#include "../Source/Shadyport/Gameplay/Heists/Events/EventRules.h"
#include "../Source/Shadyport/Gameplay/Heists/HeistCatalog.h"
#include <cassert>
#include <cstdio>
#include <iterator>
#include <random>

#ifdef NDEBUG
#error This test requires assertions
#endif

namespace E=BahiaHeists::Events;
namespace H=BahiaHeists;

static void Rotation()
{
    static_assert(E::Count==5 && E::Warning==60);
    static_assert(E::Duration(E::Blackout)==180 && E::Duration(E::HotGoods)==600);
    static_assert(E::NextWarning(100,-1)==760 && E::NextWarning(100,999)==940);
    std::mt19937 Engine(53);
    double Start=0;
    for (int I=0;I<10000;++I)
    {
        const int Index=I%E::Count;
        const int Gap=std::uniform_int_distribution<int>(720,900)(Engine);
        const double Warning=E::NextWarning(Start,Gap);
        assert(Warning>=Start+E::Duration(Index));
        assert(Warning+60==Start+Gap);
        Start=Warning+60;
        const double End=Start+E::Duration(Index);
        assert(!E::Running(Index,false,Start,Warning));
        assert(E::Running(Index,true,End,Start));
        assert(E::Running(Index,true,End,End-.01));
        assert(!E::Running(Index,true,End,End));
    }
    assert(!E::Running(-1,true,100,0) && !E::Running(5,true,100,0));
}

static void Van()
{
    constexpr auto Safe=H::ContainerAt(E::VanSite,0);
    static_assert(E::VanSite==37 && H::Containers(37)==1 && !H::IsControl(37,0));
    static_assert(Safe.RequiredItem==H::DrillKind && Safe.OpenSeconds==E::VanDrill && E::VanDrill==60);
    static_assert(H::ModelAt(37,0)==8 && E::VanCash==10000 && std::size(E::Parking)==5);
    for (int First=0;First<5;++First)
    {
        int Visits=0;
        assert(E::Select(First,5,[&](int){++Visits; return false;})==-1 && Visits==5);
        for (int Free=0;Free<5;++Free)
            assert(E::Select(First,5,[Free](int Place){return Place==Free;})==Free);
    }
    // The operator goes away after mounting. The server deadline remains valid.
    H::Lock Lock;
    const auto NoSpend=[](int){assert(false); return false;};
    assert(!Lock.Hold(Safe,12,100,true,NoSpend));
    assert(!Lock.Hold(Safe,13,100,true,NoSpend) && Lock.User==12);
    assert(!Lock.Hold(Safe,12,101,true,NoSpend) && Lock.Progress==1);
    const double Until=101+Safe.OpenSeconds-Lock.Progress;
    Lock.Release(101);
    assert(!E::DrillReady(false,Until,170) && !E::DrillReady(true,0,170));
    assert(!E::DrillReady(true,Until,159.99) && E::DrillReady(true,Until,160));
}

static void CityEffects()
{
    static_assert(std::size(E::ZoneSites)==3 && E::RadiusCm==20000);
    assert(E::Outage(E::Blackout,0) && E::Outage(E::Blackout,20000.*20000.));
    assert(!E::Outage(E::Blackout,20001.*20001.) && !E::Outage(E::None,0));
    int Members[E::Categories]={};
    for (int Kind=0;Kind<256;++Kind)
    {
        int Eligible=0;
        for (int Group=0;Group<E::Categories;++Group)
        {
            assert(!E::Extra(E::Blackout,Group,Kind,950));
            const int Bonus=E::Extra(E::HotGoods,Group,Kind,950);
            if (!Bonus) continue;
            assert(Bonus==475 && (Kind==65 || H::FindValuable(Kind)));
            ++Members[Group];
            ++Eligible;
        }
        assert(Eligible<=1);
    }
    assert(Members[E::Electronics]==6 && Members[E::Jewellery]==4 && Members[E::Medical]==3);
    assert(E::Extra(E::HotGoods,E::Electronics,121,2200)==1100);
    assert(E::Extra(E::HotGoods,E::Jewellery,65,950)==475);
    assert(E::Extra(E::HotGoods,E::Medical,129,3600)==1800);
    assert(!E::Extra(E::HotGoods,E::Medical,129,-1) && !E::Extra(E::HotGoods,-1,67,10000));
}

static void Lots()
{
    static_assert(E::Target(E::AuctionNight)==30 && E::Target(E::Shipment)==33);
    static_assert(H::ModelAt(E::Pawn,E::LotIndex)==20 && H::ModelAt(E::Warehouse,E::LotIndex)==22);
    static_assert(H::ContainerAt(33,2).RequiredItem==H::DispatchCodeKind);
    static_assert(H::FindValuable(E::Gold)->Rarity==5 && H::FindValuable(E::Cargo)->Credits>0);
    int Attempts=0;
    assert(E::StockLot(E::AuctionNight,[&](int Kind){++Attempts; return Kind==E::Crown;}));
    assert(Attempts==1);
    Attempts=0;
    assert(E::StockLot(E::AuctionNight,[&](int Kind){++Attempts; return Kind==E::Gold;}));
    assert(Attempts==2);
    assert(!E::StockLot(E::AuctionNight,[](int){return false;}));
    assert(E::StockLot(E::Shipment,[](int Kind){return Kind==127;}));
    assert(!E::StockLot(E::ArmouredVan,[](int){assert(false); return true;}));
    // Never delete a replacement of the same kind or a player deposit on expiry.
    assert(E::Outstanding(14,14,1) && !E::Outstanding(14,15,1) && !E::Outstanding(14,14,0));
    for (int N=0;N<E::Crates;++N)
    {
        int Matches=0;
        for (int Site=0;Site<H::SiteCount;++Site)
        {
            assert(!E::Clue(E::None,N,Site,0) && !E::Clue(E::Shipment,N,Site,1));
            if (!E::Clue(E::Shipment,N,Site,0)) continue;
            assert(Site==15+N && H::ContainerAt(Site,0).RequiredItem==0);
            ++Matches;
        }
        assert(Matches==1 && !E::Clue(E::Shipment,N,33,0));
    }
    assert(!E::Clue(E::Shipment,-1,14,0) && !E::Clue(E::Shipment,10,25,0));
}

int main()
{
    Rotation();
    Van();
    CityEffects();
    Lots();
    std::puts("PASS L53: 10000 intervals, 5 stops, drill, blackout, 256 kinds, auction, shipment, 10 clues");
}
