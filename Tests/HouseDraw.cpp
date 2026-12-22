// Rules of the loot draw: which furniture goes bare, and that the visit keeps every unit of its loot.
#include "../Source/Shadyport/Gameplay/Heists/HouseDraw.h"
#include "../Source/Shadyport/Gameplay/Heists/TierOneLoot.h"
#include "../Source/Shadyport/Gameplay/Heists/Events/EventRules.h"
#include "../Source/Shadyport/Gameplay/Heists/Missions/MissionRules.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <map>
#include <random>
#include <vector>

#ifdef NDEBUG
#error Assertions must be enabled
#endif

namespace
{
    using namespace BayHeists;
    namespace Trade=ShadyportTrade;
    struct Stack
    {
        int Id,Kind,Count,Cell=0;
        bool bPersonal=false;
        bool operator==(const Stack&) const = default;
    };
    struct Stock : std::vector<Stack>
    {
        using std::vector<Stack>::vector;
        int Num() const { return int(size()); }
        void Add(const Stack& S) { push_back(S); }
    };

    // FieldGrid traits for the non-catalogue kinds in these rolls.
    Item Describe(int Kind)
    {
        if (const auto* V=FindValuable(Kind)) return {Kind,V->Width,V->Height,1,V->Credits};
        switch (Kind)
        {
        case 67: return {Kind,1,1,50000,1};
        case 80: return {Kind,1,1,60,0};
        case PickKind: return {Kind,1,1,5,0};
        case Trade::Pills: return {Kind,1,1,Trade::Stack(Kind),0};
        case Trade::RepairKit: case Trade::MedicKit: return {Kind,2,1,Trade::Stack(Kind),0};
        case 64: case 102: case 103: case 104: case MedicalPass: case PolicePass: case BankPass:
            return {Kind,1,1,1,0};
        case 33: case 40: case 65: case CrowbarKind: case Missions::Evidence: case 135: case 136: case 137:
            return {Kind,2,1,1,0};
        case DrillKind: return {Kind,2,2,1,0};
        case Events::Crown: case Missions::Cargo: return {Kind,3,2,1,0};
        default: assert(false); return {};
        }
    }

    int Limit(int Kind) { return Describe(Kind).StackLimit; }

    std::mt19937 Engine(1222);
    int Rand(int Min,int Max) { return std::uniform_int_distribution<int>(Min,Max)(Engine); }

    void Roll(int Id,int Box,Stock& Out,int& Next)
    {
        const auto Put=[&](int Kind,int Count) { Out.push_back({Next++,Kind,Count}); };
        if (Id<TierOneCount) RollTierOne(Id,Box,Rand,Put);
        else if (Id<=30) RollTierTwo(Id,Box,Rand,Put);
        else if (Id<=34) RollTierThree(Id,Box,Rand,Put);
        else RollTierFour(Id,Box,Rand,Put);
    }
    std::map<int,int> Units(const Stock* Boxes,int Count)
    {
        std::map<int,int> Out;
        for (int I=0;I<Count;++I) for (const auto& S : Boxes[I]) Out[S.Kind]+=S.Count;
        return Out;
    }
}

int main()
{
    // Never behind a drill, a pass or a key, and never from a lock into the open.
    for (int Id=0;Id<SiteCount;++Id)
        for (int From=0;From<Containers(Id);++From)
            for (int To=0;To<Containers(Id);++To)
                if (TakesOver(Id,From,To))
                {
                    const auto Old=ContainerAt(Id,From), New=ContainerAt(Id,To);
                    assert(From!=To && New.Cells>0 && !IsControl(Id,To));
                    assert(!New.RequiredItem ? !Old.RequiredItem : New.RequiredItem==PickKind);
                }
    // What the first run and the jobs count on is never drawn.
    for (int Id=0;Id<SiteCount;++Id)
        for (int I=0;I<Containers(Id);++I)
            if (CommonPieces(Id) & 1u<<I)
            {
                assert(CommonModel(ModelAt(Id,I)) && ContainerAt(Id,I).Cells>0);
                assert(!(Id<6 && I==0) && Id!=32 && Id!=35 && Id!=36 && !(Id==33 && I==0) && !(Id==31 && I==0));
            }
    constexpr int Visits=20000;
    for (int Id=0;Id<SiteCount;++Id)
    {
        const int Count=Containers(Id);
        int Bare[20]={}, Full=0, Kept=0;
        for (int V=0;V<Visits;++V)
        {
            Stock Boxes[20];
            int Next=1;
            for (int I=0;I<Count;++I) Roll(Id,I,Boxes[I],Next);
            const auto Before=Units(Boxes,Count);
            const int Drawn=DrawBare(Id,Rand);
            if (Drawn<0) { ++Full; continue; }
            assert(CommonPieces(Id) & 1u<<Drawn);
            if (HandOver(Id,Drawn,Boxes,Describe,Limit)) { ++Bare[Drawn]; assert(Boxes[Drawn].empty()); }
            else { ++Kept; assert(!Boxes[Drawn].empty()); }
            assert(Units(Boxes,Count)==Before);
            for (int I=0;I<Count;++I)
            {
                assert(ArrangeRoll(ContainerAt(Id,I).Cells,Boxes[I],Describe));
                for (const auto& S : Boxes[I]) assert(S.Count<=Limit(S.Kind));
            }
        }
        if (!CommonPieces(Id)) { assert(Full==Visits); continue; }
        std::printf("%2d %-15s all full %4.1f%%, no room %4.1f%%",Id,Location(Id).Name,100.*Full/Visits,100.*Kept/Visits);
        for (int I=0;I<Count;++I)
            if (CommonPieces(Id) & 1u<<I)
            {
                std::printf(", piece %d bare %4.1f%%",I,100.*Bare[I]/Visits);
                assert(Bare[I]>Visits/10);
            }
        std::printf("\n");
    }
    std::puts("PASS loot draw");
}
