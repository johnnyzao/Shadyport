#pragma once

namespace BahiaHeists::Events
{
    // Stable admin indices, also used by the replicated bulletin.
    enum Type { None=-1, ArmouredVan, Blackout, HotGoods, AuctionNight, Shipment, Count };
    enum Category { Electronics, Jewellery, Medical, Categories };
    inline constexpr int Warning=60, MinimumGap=720, MaximumGap=900;
    inline constexpr int VanSite=37, VanCash=10000, VanDrill=60, RadiusCm=20000;
    inline constexpr int Pawn=30, Warehouse=33, LotIndex=2;
    inline constexpr int Crown=132, Gold=130, Cargo=127;
    inline constexpr int FirstCrate=15, Crates=10;
    inline constexpr int ZoneSites[]={32,31,34};
    struct Stop { int X,Y,Z; };
    // Centre of the parked Wharf at road level, in centimetres.
    inline constexpr Stop Parking[]={
        {-14900,9500,0}, {11800,-1100,0}, {-21000,76700,383},
        {-7400,76600,383}, {-18300,107700,396}
    };

    constexpr bool Valid(int Index) { return Index>=0 && Index<Count; }
    constexpr int Duration(int Index)
    {
        return !Valid(Index) ? 0 : Index==Blackout ? 180 : 600;
    }
    constexpr double NextWarning(double LastStart,int Gap)
    {
        return LastStart+(Gap<MinimumGap ? MinimumGap : Gap>MaximumGap ? MaximumGap : Gap)-Warning;
    }
    constexpr bool Running(int Index,bool Started,double End,double Now)
    {
        return Started && Valid(Index) && Now<End;
    }
    constexpr int Target(int Index)
    {
        return Index==AuctionNight ? Pawn : Index==Shipment ? Warehouse : Index==ArmouredVan ? VanSite : -1;
    }
    // Visit each candidate at most once. A blocked parking space or missing
    // street crate never causes an unbounded retry on the server.
    template<class Available>
    int Select(int First,int Total,Available Test)
    {
        for (int I=0;I<Total;++I)
        {
            const int Candidate=(First+I)%Total;
            if (Test(Candidate)) return Candidate;
        }
        return -1;
    }

    template<class Add>
    bool StockLot(int Index,Add Put)
    {
        if (Index==Shipment) return Put(Cargo);
        // A 3x2 crown needs a second row at least three cells wide.
        return Index==AuctionNight && (Put(Crown) || Put(Gold));
    }

    constexpr bool Outstanding(int LotId,int ItemId,int OriginalUnits)
    {
        return LotId>0 && LotId==ItemId && OriginalUnits>0;
    }
    constexpr int Group(int Kind)
    {
        switch (Kind)
        {
        case 111: case 115: case 116: case 118: case 121: case 128: return Electronics;
        case 65: case 117: case 120: case 125: return Jewellery;
        case 119: case 123: case 129: return Medical;
        default: return -1;
        }
    }
    constexpr int Extra(int Index,int Variant,int Kind,int Credits)
    {
        return Index==HotGoods && Variant>=0 && Variant==Group(Kind) && Credits>0 ? Credits/2 : 0;
    }
    constexpr bool Outage(int Index,double DistanceSquared)
    {
        return Index==Blackout && DistanceSquared>=0 && DistanceSquared<=double(RadiusCm)*RadiusCm;
    }
    constexpr bool Clue(int Index,int Variant,int Site,int FixtureIndex)
    {
        return Index==Shipment && Variant>=0 && Variant<Crates && Site==FirstCrate+Variant && FixtureIndex==0;
    }
    constexpr bool DrillReady(bool Mounted,double Until,double Now)
    {
        return Mounted && Until>0 && Now>=Until;
    }
}
