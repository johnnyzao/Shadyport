#pragma once

#include <cstdint>

// Plain C++ so the rules are exercised by the native rules suite as well as Unreal.
namespace ShadyportTrade
{
    // Retired keeps the number of a supply that left the game, so the ones after it never change meaning.
    enum Item : int
    {
        Empty, Bica, Vazante, Giro, Mareta, Calafate,
        RetiredVest, Barra, Turno, Vigia, Ribeira, Escuta, Norteiro,
        RepairKit, Fonte, Retired, Conserva, MedicKit, Cocaine, Plate, Syringe, Pills, Count
    };
    constexpr int Price[Count]={0,1200,5000,9000,15000,40000,0,7500,10000,15000,40000,
                                2700,12000,750,50,0,125,350,180,180,25000,150};
    constexpr int Cells[]={2,4,5,6,8,5};
    constexpr int Size[]={1,1,3,1,0,1,3,1,1,1,1};
    static_assert(sizeof(Size)/sizeof(Size[0])==Count-Escuta);
    // Cocaine: the approved "Costas da mão" gesture lasts 3.2 s while running; the sprint boost lasts 10 s.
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
    constexpr int StockBits=4*(Count-Escuta);
    static_assert(StockBits<64);
    constexpr bool Wear(int Id) { return Id>=Bica && Id<=Ribeira && Id!=RetiredVest; }
    constexpr bool Valid(int Id) { return Id>=Bica && Id<Count && Id!=Retired && Id!=RetiredVest; }
    constexpr bool Walk(int Id) { return Id==Vigia || Id==Ribeira; }
    constexpr bool MobileUse(int Id) { return Valid(Id) && !Wear(Id) && Id!=RepairKit; }
    constexpr bool CanContinueUse(int Id,bool Grounded,double Speed)
    {
        if (Id==RepairKit) return Grounded && Speed<.1;
        return MobileUse(Id) || (Wear(Id) && Grounded && Speed<=(Walk(Id) ? 565. : 5.));
    }
    constexpr int Amount(uint64_t Stock,int Id)
    {
        return Id>=Escuta && Id<Count ? int((Stock>>((Id-Escuta)*4))&15u) : 0;
    }
    constexpr uint64_t Unit(int Id) { return uint64_t(1)<<((Id-Escuta)*4); }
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
            for (int I=Escuta;I<Count;++I) Total+=Size[I-Escuta]*((Amount(Carry,I)+Stack(I)-1)/Stack(I));
            return Total-((Pack==Calafate && Amount(Carry,RepairKit)) ? 2 : 0);
        }
        constexpr bool Check() const
        {
            if (((Carry|Reserve)>>StockBits)!=0 || Credits<0 || Credits>Limit || (Owned & ~(2046 & ~(1<<RetiredVest)))!=0 ||
                (Pack && (Pack<1 || Pack>Calafate || !Has(Pack))) ||
                (Vest && (Vest<Barra || Vest>Ribeira || !Has(Vest)))) return false;
            for (int I=Escuta;I<Count;++I)
                if (Amount(Carry,I)+Amount(Reserve,I)>(!Valid(I) ? 0 : I<=Norteiro ? 1 : MaxLoad)) return false;
            return Used()<=Capacity();
        }
    };
    // Keep saved IDs stable. Move only excess cargo to reserve when the old bonus slot disappears.
    inline void UpgradeVest(Kit& K)
    {
        if (!(K.Owned & (1<<RetiredVest))) return;
        K.Owned=(K.Owned & ~(1<<RetiredVest)) | (1<<Barra);
        if (K.Vest!=RetiredVest) return;
        K.Vest=Barra;
        if (K.Pack<0 || K.Pack>Calafate || K.Used()!=K.Capacity()+1) return;
        for (int Id=Count-1;Id>=Escuta && K.Used()>K.Capacity();--Id)
        {
            if (Amount(K.Carry,Id)+Amount(K.Reserve,Id)>MaxLoad) return;
            while (Amount(K.Carry,Id) && K.Used()>K.Capacity())
            {
                K.Carry-=Unit(Id);
                K.Reserve+=Unit(Id);
            }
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
            int& Slot=Id<=Calafate ? Next.Pack : Next.Vest;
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
            if (Buy && Id<=Norteiro && Amount(Next.Carry,Id)) return Already;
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
