#pragma once

#include <cstdint>

// Plain C++ so the rules are exercised by the native rules suite as well as Unreal.
namespace ShadyportTrade
{
    // A retired id keeps the number of an article that left the game, so the ones after it never change meaning.
    // 20 December 2026: the radio (Comms), compass (Pathfinder), canteen (Spring) and sardines (Tin) left the game.
    enum Item : int
    {
        Empty, Duffel1, Duffel2, Duffel3, Duffel4, Duffel5,
        RetiredVest, Harbor, Shift, Lookout, Riverside, RetiredRadio, RetiredCompass,
        RepairKit, RetiredCanteen, Retired, RetiredTin, MedicKit, Cocaine, Plate, Syringe, Pills, Count
    };
    // Profiles save these numbers, so a rename must never move one.
    static_assert(Duffel1==1 && Duffel5==5 && Harbor==7 && Shift==8 && Lookout==9 && Riverside==10 && RepairKit==13 && Pills==21 && Count==22);
    // First id kept in the four-bit stock. Saved stock is laid out from here and never moves.
    constexpr int FirstStock=RetiredRadio;
    constexpr int Price[Count]={0,1200,5000,9000,15000,40000,0,7500,10000,15000,40000,
                                0,0,750,0,0,0,350,180,180,25000,150};
    constexpr int Cells[]={2,4,5,6,8,5};
    constexpr int Size[]={1,1,3,1,0,1,3,1,1,1,1};
    static_assert(sizeof(Size)/sizeof(Size[0])==Count-FirstStock);
    // Cocaine: the approved Back of the hand gesture lasts 3.2 s while running; the sprint boost lasts 10 s.
    constexpr double CocaineSeconds=3.2;
    constexpr double CocaineBoost=10.;
    constexpr double CocaineWait=30.;
    constexpr int Limit=2000000000;
    // Most units of one supply a player can carry, a full cocaine stack. Four bits hold up to 15.
    constexpr int MaxLoad=10;
    // Units of one supply that share the same space, in the grid and in the cargo. One means it never stacks.
    constexpr int Stack(int Id)
    {
        return Id==Cocaine ? 10 : Id==Pills ? 6 : Id==Plate ? 5 : Id==MedicKit || Id==RepairKit ? 3 : 1;
    }
    // Four bits per supply. Plate is the first slot above the old 32-bit stock.
    constexpr int StockBits=4*(Count-FirstStock);
    static_assert(StockBits<64);
    constexpr bool Wear(int Id) { return Id>=Duffel1 && Id<=Riverside && Id!=RetiredVest; }
    constexpr bool Gone(int Id)
    {
        return Id==RetiredVest || Id==RetiredRadio || Id==RetiredCompass || Id==RetiredCanteen || Id==Retired || Id==RetiredTin;
    }
    constexpr bool Valid(int Id) { return Id>=Duffel1 && Id<Count && !Gone(Id); }
    constexpr bool Walk(int Id) { return Id==Lookout || Id==Riverside; }
    constexpr bool MobileUse(int Id) { return Valid(Id) && !Wear(Id) && Id!=RepairKit; }
    constexpr bool CanContinueUse(int Id,bool Grounded,double Speed)
    {
        if (Id==RepairKit) return Grounded && Speed<.1;
        return MobileUse(Id) || (Wear(Id) && Grounded && Speed<=(Walk(Id) ? 565. : 5.));
    }
    constexpr int Amount(uint64_t Stock,int Id)
    {
        return Id>=FirstStock && Id<Count ? int((Stock>>((Id-FirstStock)*4))&15u) : 0;
    }
    constexpr uint64_t Unit(int Id) { return uint64_t(1)<<((Id-FirstStock)*4); }
    // A unit is an actual article. Only these two trade goods can leave a player.
    struct Goods
    {
        int Cloth=0, Watches=0;
        constexpr int Load() const { return Cloth+2*Watches; }
        constexpr int Value() const { return 450*Cloth+950*Watches; }
        constexpr bool Any() const { return Cloth || Watches; }
    };
    struct Kit
    {
        int Credits=0,Owned=0,Pack=0,Vest=0;
        uint64_t Carry=0,Reserve=0;
        constexpr bool Has(int Id) const { return Wear(Id) && (Owned & (1<<Id)); }
        constexpr int Capacity() const { return Cells[Pack]; }
        constexpr int Used() const
        {
            int Total=0;
            for (int I=FirstStock;I<Count;++I) Total+=Size[I-FirstStock]*((Amount(Carry,I)+Stack(I)-1)/Stack(I));
            return Total-((Pack==Duffel5 && Amount(Carry,RepairKit)) ? 2 : 0);
        }
        constexpr bool Check() const
        {
            if (((Carry|Reserve)>>StockBits)!=0 || Credits<0 || Credits>Limit || (Owned & ~(2046 & ~(1<<RetiredVest)))!=0 ||
                (Pack && (Pack<1 || Pack>Duffel5 || !Has(Pack))) ||
                (Vest && (Vest<Harbor || Vest>Riverside || !Has(Vest)))) return false;
            for (int I=FirstStock;I<Count;++I)
                if (Amount(Carry,I)+Amount(Reserve,I)>(Valid(I) ? MaxLoad : 0)) return false;
            return Used()<=Capacity();
        }
    };
    // Keep saved IDs stable. Move only excess cargo to reserve when the old bonus slot disappears.
    inline void UpgradeVest(Kit& K)
    {
        if (!(K.Owned & (1<<RetiredVest))) return;
        K.Owned=(K.Owned & ~(1<<RetiredVest)) | (1<<Harbor);
        if (K.Vest!=RetiredVest) return;
        K.Vest=Harbor;
        if (K.Pack<0 || K.Pack>Duffel5 || K.Used()!=K.Capacity()+1) return;
        for (int Id=Count-1;Id>=FirstStock && K.Used()>K.Capacity();--Id)
        {
            if (Amount(K.Carry,Id)+Amount(K.Reserve,Id)>MaxLoad) return;
            while (Amount(K.Carry,Id) && K.Used()>K.Capacity())
            {
                K.Carry-=Unit(Id);
                K.Reserve+=Unit(Id);
            }
        }
    }
    // Saved accounts may still hold articles that left the game. Refund them at their last price.
    inline void DropRetired(Kit& K)
    {
        constexpr struct { int Id, Refund; } Left[]={{RetiredRadio,2700},{RetiredCompass,12000},{RetiredCanteen,50},{RetiredTin,125}};
        for (const auto& Old : Left)
        {
            const long long Units=Amount(K.Carry,Old.Id)+Amount(K.Reserve,Old.Id);
            K.Carry&=~(uint64_t(15)<<((Old.Id-FirstStock)*4));
            K.Reserve&=~(uint64_t(15)<<((Old.Id-FirstStock)*4));
            const long long Credits=K.Credits+Units*Old.Refund;
            K.Credits=int(Credits>Limit ? Limit : Credits);
        }
    }
    enum Result { Ok, Invalid, Poor, Full, Already, Missing };
    // One transaction, including capacity after a swap. No silent discard or duplicate debit.
    constexpr Result Order(Kit& Current,int Id,int GoodsLoad,bool Store=false)
    {
        if (!Valid(Id) || !Current.Check() || GoodsLoad<0) return Invalid;
        Kit Next=Current;
        bool Buy=false;
        if (Wear(Id))
        {
            int& Slot=Id<=Duffel5 ? Next.Pack : Next.Vest;
            if (Store && Slot!=Id) return Missing;
            Buy=!Next.Has(Id);
            Next.Owned|=1<<Id;
            Slot=Store ? 0 : Id;
        }
        else if (Store)
        {
            if (!Amount(Next.Carry,Id)) return Missing;
            Next.Carry-=Unit(Id);
            Next.Reserve+=Unit(Id);
        }
        else
        {
            Buy=!Amount(Next.Reserve,Id);
            if (!Buy) Next.Reserve-=Unit(Id);
            if (Amount(Next.Carry,Id)>=MaxLoad) return Full;
            Next.Carry+=Unit(Id);
        }
        if (Buy && Next.Credits<Price[Id]) return Poor;
        if (Next.Used()+GoodsLoad>Next.Capacity()) return Full;
        if (Buy) Next.Credits-=Price[Id];
        Current=Next;
        return Ok;
    }
}
