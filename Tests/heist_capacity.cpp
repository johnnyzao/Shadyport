#include "../Source/Shadyport/Gameplay/Heists/HeistCapacity.h"
#include "../Source/Shadyport/Gameplay/Heists/HeistCatalog.h"
#include "../Source/Shadyport/Gameplay/Heists/TierOneLoot.h"
#include "../Source/Shadyport/Gameplay/Heists/Events/EventRules.h"
#include "../Source/Shadyport/Gameplay/Heists/Missions/MissionRules.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

#ifdef NDEBUG
#error Assertions must be enabled
#endif

namespace
{
    using namespace BahiaHeists;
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
        case Trade::Pills: case Trade::Fonte: case Trade::Conserva: return {Kind,1,1,Trade::Stack(Kind),0};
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
    int FindStack(const Stock& Items,const Stack& Moving,int Cell)
    {
        const auto Shape=Describe(Moving.Kind);
        for (int I=0;I<Items.Num();++I)
        {
            const auto& Open=Items[I];
            if (Open.Id!=Moving.Id && Open.Kind==Moving.Kind && Open.bPersonal==Moving.bPersonal &&
                Open.Count<Limit(Open.Kind) && Open.Cell/6==Cell/6 && std::abs(Open.Cell%6-Cell%6)<Shape.Width) return I;
        }
        return -1;
    }
    DepositPlan Plan(int Cells,const Stock& Items,Stack Moving,int Cell=-1,bool Internal=false)
    {
        return PlanDeposit(Cells,Items,Moving,Cell,Internal,Describe,Limit,FindStack);
    }

    // Independent check in 6x5 coordinates, without the production mask.
    int Returns=0;
    void RoundTrip(int Cells,const Stock& Items)
    {
        bool Taken[30]{};
        int Used=0;
        Stock Restored;
        for (int I=0;I<Items.Num();++I)
        {
            const Stack S=Items[I];
            assert(S.Id>0 && S.Count>0 && S.Count<=Limit(S.Kind));
            for (int J=0;J<I;++J) assert(Items[J].Id!=S.Id);
            const auto Shape=Describe(S.Kind);
            const int Width=Cells==30 ? 6 : Cells==2 ? (Shape.Height==2 ? 1 : 2) : Cells/2;
            assert(S.Cell>=0 && S.Cell%6+Shape.Width<=Width && S.Cell/6+Shape.Height<=Cells/Width);
            for (int Y=0;Y<Shape.Height;++Y)
                for (int X=0;X<Shape.Width;++X)
                {
                    const int At=S.Cell+Y*6+X;
                    assert(!Taken[At]);
                    Taken[At]=true;
                    ++Used;
                }
            Stock Left=Items;
            Left.erase(Left.begin()+I);
            const auto Back=Plan(Cells,Left,S,S.Cell);
            assert(Back.Allowed && Back.Cell==S.Cell);
            assert(Plan(Cells,Left,S).Allowed);
            assert(!Plan(Cells,Items,S).Allowed); // replay of the same external ID
            Stack Returning=Items[Items.Num()-1-I];
            const auto Drop=Plan(Cells,Restored,Returning,Returning.Cell);
            assert(Drop.Allowed && Drop.Cell==Returning.Cell);
            Returning.Cell=Drop.Cell;
            Restored.push_back(Returning);
            ++Returns;
        }
        assert(std::equal(Items.begin(),Items.end(),Restored.rbegin(),Restored.rend()));
        assert(Used<=Cells);
    }

    bool Append(int Cells,Stock& Items,int Kind)
    {
        StockGrid Grid{Cells};
        assert(Grid.Read(Items,Describe));
        const auto Shape=Describe(Kind);
        const int At=Grid.FirstFit(Shape.Width,Shape.Height);
        if (At<0) return false;
        Items.push_back({100+Items.Num(),Kind,1,At});
        RoundTrip(Cells,Items);
        return true;
    }

    void Regression()
    {
        Stock Pharmacy{{1,129,1},{2,123,1}};
        assert(ArrangeRoll(8,Pharmacy,Describe) && Pharmacy[1].Cell==2);
        assert(Pharmacy[1].Cell+6+2>8); // old deposit rejected the original position
        RoundTrip(8,Pharmacy);
        assert(!Plan(8,Pharmacy,{3,64,1}).Allowed);
        Stock Glass{{1,112,1}};
        assert(ArrangeRoll(2,Glass,Describe) && Glass[0].Cell==0);
        RoundTrip(2,Glass);
        assert(!Plan(2,Glass,{2,64,1},1).Allowed);
        assert(!Plan(2,{},Stack{2,64,1},6).Allowed);
        StockGrid Display{2};
        assert(Display.Slots()==3 && Display.Slots(2)==65);
        assert(Display.Read(Glass,Describe) && Display.Slots()==65);
        assert(Plan(2,{},Stack{2,65,1},0).Allowed);
        assert(!Plan(2,{},Stack{2,65,1},1).Allowed);
        Stock Fabric{{1,64,1},{2,67,500},{3,106,1}};
        assert(ArrangeRoll(6,Fabric,Describe));
        RoundTrip(6,Fabric);
        Stock Full{{1,67,1500},{2,80,10},{3,106,1},{4,33,1}};
        assert(ArrangeRoll(8,Full,Describe));
        RoundTrip(8,Full);
        const auto Snapshot=Full;
        assert(!Append(8,Full,130) && Full==Snapshot);
        assert(!ArrangeRoll(4,Full,Describe) && Full==Snapshot);
        Stock Auction{{1,67,1500},{2,80,10}};
        assert(ArrangeRoll(8,Auction,Describe));
        assert(Events::StockLot(Events::AuctionNight,[&](int Kind){return Append(8,Auction,Kind);}));
        assert(Auction.back().Kind==Events::Crown);
        Stock Evidence{{1,133,1},{2,125,1}};
        assert(ArrangeRoll(6,Evidence,Describe) && Append(6,Evidence,65));
        assert(!Append(6,Evidence,129));
        Stock Picks{{1,100,3,0},{2,100,4,1}};
        const auto Joined=Plan(2,Picks,{3,100,3,0,true});
        assert(Joined.Allowed && Joined.Cell==-1);
        assert(!Plan(2,Picks,{3,100,4}).Allowed && !Plan(2,Picks,{3,100,3},0).Allowed);
        assert(Plan(2,Picks,{3,100,2},0).Allowed);
        assert(Plan(4,Picks,{3,100,4}).Cell==6);
        assert(Plan(2,Picks,Picks[0],0,true).Allowed && !Plan(2,Picks,Picks[0],1,true).Allowed);
        assert(!Plan(2,Picks,{3,100,6}).Allowed && !Plan(0,{},Stack{1,67,1}).Allowed);
        assert(!Plan(4,{{1,64,1,0},{2,64,1,0}},{3,64,1}).Allowed);
        for (int Cell : {-2,4,5,8,29,30,999999}) assert(!Plan(4,{},Stack{1,64,1},Cell).Allowed);
        assert(!StockGrid{30}.Fits(5,2,1) && !StockGrid{30}.Fits(24,1,2));
        for (int Cells : {2,4,6,8,12,30})
        {
            StockGrid Grid{Cells};
            int Visible=0;
            for (int Cell=0;Cell<30;++Cell) Visible+=Grid.Contains(Cell);
            assert(Visible==Cells);
            for (int I=0;I<Cells;++I) assert(Grid.Place(Grid.FirstFit(1,1),1,1));
            assert(Grid.FirstFit(1,1)==-1);
        }
    }
}

int main()
{
    Regression();
    std::mt19937 Engine(78);
    auto Rand=[&](int A,int B){return std::uniform_int_distribution<int>(A,B)(Engine);};
    int Rolls=0,Stacks=0;
    for (int SiteId=0;SiteId<SiteCount;++SiteId)
        for (int Box=0;Box<Containers(SiteId);++Box)
        {
            const int Cells=ContainerAt(SiteId,Box).Cells;
            for (int Iteration=0;Iteration<10000;++Iteration)
            {
                Stock Items;
                auto Put=[&](int Kind,int Count){Items.push_back({++Stacks,Kind,Count});};
                if (SiteId<TierOneCount) RollTierOne(SiteId,Box,Rand,Put);
                else if (SiteId<=30) RollTierTwo(SiteId,Box,Rand,Put);
                else if (SiteId<=34) RollTierThree(SiteId,Box,Rand,Put);
                else RollTierFour(SiteId,Box,Rand,Put);
                const Stock Before=Items;
                assert(Items.empty()==(Cells==0));
                assert(ArrangeRoll(Cells,Items,Describe) && Items.size()==Before.size());
                for (int I=0;I<Items.Num();++I)
                    assert(Items[I].Id==Before[I].Id && Items[I].Kind==Before[I].Kind && Items[I].Count==Before[I].Count);
                RoundTrip(Cells,Items);
                ++Rolls;
                if (SiteId<6 && Box==1) assert(Append(Cells,Items,Missions::FirstPainting+Iteration%3));
                if (SiteId==33 && Box==3) assert(Append(Cells,Items,Missions::Cargo));
                if (SiteId==33 && Box==2) assert(Append(Cells,Items,Events::Cargo));
                if (SiteId==30 && Box==2)
                {
                    const int Size=Items.Num();
                    const bool Added=Events::StockLot(Events::AuctionNight,[&](int K){return Append(Cells,Items,K);});
                    assert(Added==(Size<4));
                    if (Added) assert(Items.back().Kind==(Size==2 ? Events::Crown : Events::Gold));
                }
            }
        }
    std::printf("PASS seed=78 sites=%d rolls=%d stacks=%d returns=%d\n",SiteCount,Rolls,Stacks,Returns);
}
