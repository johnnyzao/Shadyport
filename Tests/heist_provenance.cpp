// Standalone C++20. Use the actual reservation lifetime and lot accounting
// with a minimal in-memory fixture in place of the Unreal actors.
#include <cassert>
#include <cstdio>
#include <map>
#include <memory>
#include <random>
#include <vector>

using int32=int;
using uint8=unsigned char;
template<class T> using TSharedPtr=std::shared_ptr<T>;
template<class T> auto MakeShared() { return std::make_shared<T>(); }
template<class T> struct TWeakObjectPtr
{
    T* Ptr=nullptr;
    void operator=(T* Value) { Ptr=Value; }
    T* Get() const { return Ptr; }
};

struct FShadyportFieldItem { int Id, Kind, Count; bool bPersonal=false; };
struct FHeistMissionReservation;
struct AShadyportFieldCache;
struct AShadyportHouse
{
    int SiteId=0;
    unsigned long long LootCycle=1;
    struct
    {
        std::weak_ptr<FHeistMissionReservation> Ref;
        auto Pin() { return Ref.lock(); }
        void operator=(const TSharedPtr<FHeistMissionReservation>& Value) { Ref=Value; }
    } MissionProp;
    struct : std::map<int,int>
    {
        int FindRef(int Id) const { return contains(Id) ? at(Id) : 0; }
        void Remove(int Id) { erase(Id); }
    } OriginalUnits;
    struct { struct { bool Open=false; } Locks[20]; } Cycle;
    AShadyportFieldCache* Cache=nullptr;
    int Next=1;
    bool Full=false;
    bool AddEventLoot(int Index,uint8 Kind,int Count);
};
using Pack=std::vector<FShadyportFieldItem>;
struct AShadyportFieldCache
{
    AShadyportHouse* Owner;
    int HeistSite, FurnitureIndex;
    int State=0, Updates=0;
    struct : Pack
    {
        const auto& Last() const { return back(); }
        bool IsEmpty() const { return empty(); }
        template<class Predicate> int RemoveAll(Predicate P) { return int(std::erase_if(*this,P)); }
    } Stock;
    AShadyportFieldCache(AShadyportHouse& Site,int Index)
        : Owner(&Site),HeistSite(Site.SiteId),FurnitureIndex(Index) { Site.Cache=this; }
    auto* GetOwner() const { return Owner; }
    void SetFurnitureState(int Value) { State=Value; }
    bool bBare=false;
    void SetBare(bool Bare) { bBare=Bare; }
    void ForceNetUpdate() { ++Updates; }
};
bool AShadyportHouse::AddEventLoot(int Index,uint8 Kind,int Count)
{
    if (Full || Cache->FurnitureIndex!=Index) return false;
    OriginalUnits[Next]=Count;
    Cache->Stock.push_back({Next++,Kind,Count});
    Cache->SetBare(false);
    return true;
}

#define SHADYPORT_PROVENANCE_TEST
#include "../Source/Shadyport/Gameplay/Heists/Missions/HeistMissions.cpp"

static void Reservations(int SiteId,int Index,int Kind)
{
    using Prop=FHeistMissionReservation;
    AShadyportHouse Site;
    Site.SiteId=SiteId;
    AShadyportFieldCache Box(Site,Index);
    Site.Cycle.Locks[Index].Open=true;
    auto A=Prop::Acquire(Site,Box,Kind,0);
    assert(A && A->Source.Item==1);
    auto B=Prop::Acquire(Site,Box,Kind,1);
    assert(A==B && Box.Stock.size()==1);
    assert(!Prop::Acquire(Site,Box,Kind,0) && !Prop::Acquire(Site,Box,Kind,99));
    assert(!A->Outstanding(SiteId,Index+1,Kind,1,1,1));
    assert(!A->Outstanding(SiteId,Index,Kind+1,1,1,1));
    assert(!A->Outstanding(SiteId,Index,Kind,2,1,1));
    assert(!A->Outstanding(SiteId+1,Index,Kind,1,1,1));
    auto Mate=A;
    A.reset();
    B.reset();
    assert(Box.Stock.size()==1 && !Box.Updates && Site.OriginalUnits.at(1)==1);
    Mate.reset();
    assert(Box.Stock.empty() && Box.State==2 && Box.Updates==1 && Site.OriginalUnits.empty());

    // Never reclaim a taken item, even if the player returned that exact ID.
    A=Prop::Acquire(Site,Box,Kind,0);
    Site.OriginalUnits.at(2)=0;
    A.reset();
    assert(Box.Stock.size()==1 && Box.Stock.Last().Id==2);
    // A natural or externally inserted original was borrowed, not spawned.
    assert(Site.AddEventLoot(Index,uint8(Kind),1));
    A=Prop::Acquire(Site,Box,Kind,3);
    assert(A && !A->Added);
    A.reset();
    assert(Box.Stock.size()==2 && Site.OriginalUnits.at(3)==1);

    Box.Stock.clear();
    Site.OriginalUnits.clear();
    A=Prop::Acquire(Site,Box,Kind,0);
    assert(A && A->Source.Item==4);
    ++Site.LootCycle;
    B=Prop::Acquire(Site,Box,Kind,0);
    assert(A!=B && B->Source.Item==5);
    A.reset();
    assert(Box.Stock.size()==2 && Site.OriginalUnits.at(4)==1);
    B.reset();
    assert(Box.Stock.size()==1 && Box.Stock.Last().Id==4 && !Site.OriginalUnits.contains(5));

    // Roll back a partly prepared set without touching another crew's ID.
    AShadyportHouse Other;
    AShadyportFieldCache Full(Other,Index);
    Other.Full=true;
    {
        auto First=Prop::Acquire(Site,Box,Kind,0);
        assert(First && !Prop::Acquire(Other,Full,Kind,0));
    }
    assert(Box.Stock.size()==1 && Box.Stock.Last().Id==4);
    A=Prop::Acquire(Site,Box,Kind,0);
    Box.Owner=&Other;
    A.reset();
    assert(Box.Stock.size()==2);
}

static void MixedCrews()
{
    Jobs::Provenance A, B;
    assert(A.Add({0,67,81,1},10,4,8));
    assert(B.Add({1,67,82,1},10,3,8));
    // Both runs track their own fractions in one stack. Move five units
    // through a third party. Only one unit is left to move for the second run.
    assert(B.Move(10,11,A.Move(10,11,5))==0);
    assert(!A.Units(10) && A.Units(11)==4 && B.Units(10)==2 && B.Units(11)==1);
    const Pack Seller{{10,67,3}};
    assert(!A.Held(Seller) && B.Held(Seller));
    assert(B.Move(10,0,A.Move(10,0,3))==1 && !B.Held(Seller));
    assert(A.Units(11)+B.Units(11)==5);
}

static void FirstNight()
{
    Jobs::Provenance Loot;
    Jobs::StockEntry Silk{{0,64,42,7},1};
    assert(!Silk.Debit(0,64,42,8,0,1) && !Silk.Debit(0,64,41,7,0,1));
    assert(!Silk.Debit(1,64,42,7,0,1) && !Silk.Debit(0,67,42,7,0,1));
    assert(Silk.Debit(0,64,42,7,0,1) && !Silk.Debit(0,64,42,7,0,1));
    assert(Loot.Add(Silk.Source,42,1,1));
    Pack Seller{{10,64,1},{42,64,1}};
    assert(Loot.Held(Seller));
    Seller.pop_back();
    assert(!Loot.Held(Seller));
    assert(!Loot.Held(Pack{{42,64,1,true}}) && !Loot.Held(Pack{{42,65,1}}));
    assert(Loot.Held(Pack{{42,64,1}})); // exact item now carried by a teammate

    Jobs::StockEntry Cash{{0,67,90,8},15};
    assert(Cash.Debit(0,67,90,8,8,2)); // another crew already took five
    assert(Loot.Add(Cash.Source,11,2,50000));
    assert(Cash.Debit(0,67,90,8,5,3) && Loot.Add(Cash.Source,12,3,50000));
    assert(Cash.Debit(0,67,90,8,0,5) && Loot.Add(Cash.Source,90,5,5));
    assert(!Loot.Add(Cash.Source,90,1,5));
    assert(Loot.Move(90,11,2)==0 && Loot.Units(90)==3 && Loot.Units(11)==4);
    assert(Loot.Move(11,99,4)==0 && !Loot.Held(Pack{{11,67,49996}}));
    assert(Loot.Held(Pack{{99,67,4}}) && !Loot.Held(Pack{{99,67,3}}));
    assert(Loot.Move(99,0,3)==0 && Loot.Held(Pack{{99,67,1}}));
    assert(Loot.Move(99,0,1)==0 && !Loot.Held(Pack{{99,67,50000}}));
}

static void ShoppingList()
{
    Jobs::Provenance Loot;
    assert(Loot.Add({0,67,1,3},10,5,105) && Loot.Add({6,67,2,1},10,3,108));
    assert(Loot.Add({0,100,3,3},20,1,5) && Loot.Add({2,64,4,1},30,1,1));
    const Pack A{{10,67,108},{31,64,1}}, B{{20,100,5},{30,64,1}};
    Jobs::List Owned;
    Loot.Held(A,&Owned);
    assert(Owned.Progress()==1 && Owned.Sites[0]==(Jobs::Bit(0)|Jobs::Bit(6)));
    Loot.Held(B,&Owned);
    assert(Owned.Progress()==3);
    assert(Loot.Move(10,40,5)==0 && Loot.Move(10,40,2)==0);
    Owned={};
    Loot.Held(Pack{{10,67,101}},&Owned);
    assert(Owned.Sites[0]==Jobs::Bit(6));
    Loot.Held(B,&Owned);
    assert(Owned.Progress()==3);
    assert(Loot.Move(10,40,1)==0);
    Owned={};
    Loot.Held(Pack{{10,67,100}},&Owned);
    Loot.Held(B,&Owned);
    assert(Owned.Progress()==2 && !Owned.Sites[0]);
    Loot.Held(Pack{{40,67,8}},&Owned);
    assert(Owned.Progress()==3);
    assert(Loot.Move(20,0,1)==0);
    Owned={};
    Loot.Held(Pack{{40,67,8},{20,100,4},{30,64,1}},&Owned);
    assert(Owned.Progress()==2 && !Owned.Sites[1]);
}

static void Conservation()
{
    std::mt19937 Rng(76);
    Jobs::Provenance Loot;
    std::vector<int> Oracle[9];
    for (int I=1;I<=8;++I)
    {
        assert(Loot.Add({I,67,I,3},I,80,80));
        Oracle[I].assign(80,I);
    }
    for (int Step=0;Step<10000;++Step)
    {
        const int From=1+Rng()%8, To=1+Rng()%8, N=1+Rng()%20;
        int Rest=N;
        while (From!=To && Rest && !Oracle[From].empty())
        {
            Oracle[To].push_back(Oracle[From].front());
            Oracle[From].erase(Oracle[From].begin());
            --Rest;
        }
        assert(Loot.Move(From,To,N)==Rest);
        int Seen[9]={};
        for (const auto& Part : Loot.Lots)
        {
            assert(Part.Units>0 && Part.Source.Cycle==3);
            for (int I=0;I<Part.Units;++I)
                assert(Oracle[Part.Stack].at(Seen[Part.Stack]++)==Part.Source.Item);
        }
        for (int I=1;I<=8;++I) assert(Seen[I]==int(Oracle[I].size()));
    }
}

// A bare piece holds loot only while the job needs it, and stays open once somebody opened it.
void BareAgain(int SiteId,int Index,int Kind)
{
    using Prop=FHeistMissionReservation;
    for (const bool Opened : {false,true})
    {
        AShadyportHouse Site{.SiteId=SiteId};
        AShadyportFieldCache Box(Site,Index);
        Box.SetBare(true);
        auto A=Prop::Acquire(Site,Box,Kind,0);
        assert(A && !Box.bBare && Box.Stock.size()==1);
        auto B=Prop::Acquire(Site,Box,Kind,1);
        assert(B==A);
        A.reset();
        assert(!Box.bBare);
        Site.Cycle.Locks[Index].Open=Opened;
        B.reset();
        assert(Box.Stock.empty() && Box.bBare==!Opened);
    }
}

int main()
{
    for (int I=0;I<3;++I) BareAgain(I,1,Jobs::FirstPainting+I);
    BareAgain(33,3,Jobs::Cargo);
    for (int I=0;I<3;++I) Reservations(I,1,Jobs::FirstPainting+I);
    Reservations(33,3,Jobs::Cargo);
    FirstNight();
    ShoppingList();
    MixedCrews();
    Conservation();
    std::puts("PASS: reservations (3 paintings + cargo), First Night, Shopping List, mixed crews, 10000 FIFO transfers");
}
