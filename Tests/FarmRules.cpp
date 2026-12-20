#include "../Source/Shadyport/Gameplay/Farm/ShadyportFarmRules.h"
#include "../Source/Shadyport/Gameplay/ShadyportTradeRules.h"

// Included by rules.cpp. Return the failing source line, just like RunTests.
namespace FarmChecks
{
    using namespace ShadyportFarm;
    constexpr Time Start=1800000000;
    constexpr Time Hour=3600;
    constexpr Time Week=7*24*Hour;
    constexpr int Shop=ShadyportTrade::Price[ShadyportTrade::Cocaine];
    static_assert(Rules.BagPrice==110 && Rules.BagPrice<Shop && Rules.BagPrice<Shop*70/100);
    static_assert(Rules.DecodeCost==500 && Rules.PlanPrice==500 && Rules.ManualSeconds==3);
    static_assert(Rules.InitialCuttings==1 && Rules.QueueCapacity==3 && Rules.LockerCapacity==12);
    static_assert(ShapeOf(Cutting).Width==1 && ShapeOf(Cutting).Height==2 && ShapeOf(Cutting).Rarity==1);
    static_assert(ShapeOf(Blueprint).Width==2 && ShapeOf(Blueprint).Height==1 && ShapeOf(Card).Rarity==3);
    static_assert(ShapeOf(Attachment).Rarity==2 && ShapeOf(End-1).Rarity==3 && !ShapeOf(End).Width);
    static_assert(Rules.ItemStack==1 && ShadyportTrade::Stack(ShadyportTrade::Cocaine)==10);

    bool Same(const Stock& A,const Stock& B)
    {
        if (A.Cuttings!=B.Cuttings || A.Bags!=B.Bags) return false;
        for (int I=0;I<PartCount;++I)
            if (A.Plans[I]!=B.Plans[I] || A.Cards[I]!=B.Cards[I] || A.Parts[I]!=B.Parts[I]) return false;
        return true;
    }

    bool Same(const State& A,const State& B)
    {
        if (A.Now!=B.Now || A.BagDue!=B.BagDue || A.PartDue!=B.PartDue || A.Leaves!=B.Leaves ||
            A.Bags!=B.Bags || A.Queued!=B.Queued || A.Learned!=B.Learned) return false;
        for (int I=0;I<12;++I)
            if (A.Pots[I].Harvests!=B.Pots[I].Harvests || A.Pots[I].Ready!=B.Pots[I].Ready ||
                A.Pots[I].Dry!=B.Pots[I].Dry) return false;
        for (int I=0;I<PartCount;++I) if (A.Locker[I]!=B.Locker[I]) return false;
        for (int I=0;I<3;++I) if (A.Queue[I]!=B.Queue[I]) return false;
        for (int I=0;I<6;++I) if (A.Upgrades[I]!=B.Upgrades[I]) return false;
        return Same(A.Depot,B.Depot) && Same(A.Cargo,B.Cargo);
    }

    bool Rejected(State& S,Command Cmd,int& Credits)
    {
        const State Before=S;
        const int Money=Credits;
        return !Apply(S,Cmd,Credits) && Money==Credits && Same(S,Before);
    }

    #define FARM_CHECK(expr) do { if (!(expr)) return __LINE__; } while (false)

    int Run()
    {
        int Money=0;
        State S{};
        S.Depot.Cuttings=Rules.InitialCuttings; // Store seeds a new profile exactly once.
        Advance(S,Start);
        FARM_CHECK(PotCount(S)==4 && Rejected(S,{Action::Plant,4},Money));
        FARM_CHECK(Apply(S,{Action::Plant,0},Money) && !S.Depot.Cuttings);
        FARM_CHECK(Rejected(S,{Action::Plant,1},Money) && Rejected(S,{Action::Clear,0},Money));
        Advance(S,Start+Hour-1);
        FARM_CHECK(Rejected(S,{Action::Harvest},Money) && Rejected(S,{Action::Process},Money));
        Advance(S,Start+Hour);
        FARM_CHECK(Apply(S,{Action::Harvest},Money) && S.Leaves==10 && S.BagDue==S.Now+300);
        FARM_CHECK(Rejected(S,{Action::Harvest},Money));
        Advance(S,S.Now+Rules.ManualSeconds);
        FARM_CHECK(Apply(S,{Action::Process},Money) && S.Bags==1 && S.Leaves==5 && S.BagDue==S.Now+300);
        FARM_CHECK(Advance(S,S.Now+299).Bags==0 && Advance(S,S.Now+1).Bags==1);
        FARM_CHECK(S.Bags==2 && !S.Leaves && !S.BagDue && !S.Depot.Cuttings);
        FARM_CHECK(Apply(S,{Action::CollectBag,0,2},Money) && !S.Bags && S.Depot.Bags==2);
        FARM_CHECK(Apply(S,{Action::Pack,0,2},Money) && !S.Depot.Bags && S.Cargo.Bags==2);
        FARM_CHECK(Rejected(S,{Action::Unpack,0,3},Money));
        FARM_CHECK(Apply(S,{Action::Unpack,0,2},Money) && S.Depot.Bags==2 && !S.Cargo.Bags);

        // Ten hours in one call vs. an open game, including concurrent paid work.
        S={};
        S.Depot.Cuttings=4;
        S.Depot.Cards[8]=2;
        S.Depot.Cards[0]=1;
        Advance(S,Start);
        for (int I=0;I<4;++I) FARM_CHECK(Apply(S,{Action::Plant,I},Money));
        Money=2400;
        FARM_CHECK(Rejected(S,{Action::Craft,8},Money) && Rejected(S,{Action::Learn,1},Money));
        FARM_CHECK(Apply(S,{Action::Learn,8},Money) && S.Depot.Cards[8]==1);
        FARM_CHECK(Rejected(S,{Action::Learn,8},Money) && Apply(S,{Action::Learn,0},Money));
        FARM_CHECK(Apply(S,{Action::Craft,8},Money) && S.PartDue==Start+5400);
        FARM_CHECK(Apply(S,{Action::Craft,0},Money) && Apply(S,{Action::Craft,8},Money));
        FARM_CHECK(Money==600 && S.Queued==3 && Rejected(S,{Action::Craft,0},Money));
        State Steps=S;
        Report Totals{};
        for (int Minute=1;Minute<=600;++Minute)
        {
            const Report Delta=Advance(Steps,Start+Minute*60);
            Totals.Leaves+=Delta.Leaves;
            Totals.Bags+=Delta.Bags;
            Totals.Parts+=Delta.Parts;
            if (Minute==74) FARM_CHECK(!Steps.Leaves && !Steps.BagDue);
            if (Minute==75) FARM_CHECK(Steps.Leaves==24 && Steps.BagDue==Steps.Now+300);
            if (Minute==89) FARM_CHECK(Steps.Queued==3 && !LockerCount(Steps));
            if (Minute==90) FARM_CHECK(Steps.Queued==2 && Steps.Locker[8]==1 && Steps.Queue[0]==0);
        }
        Report R=Advance(S,Start+10*Hour);
        FARM_CHECK(Same(S,Steps) && R.Leaves==Totals.Leaves && R.Bags==Totals.Bags && R.Parts==Totals.Parts);
        FARM_CHECK(R.Leaves==192 && R.Bags==33 && S.Leaves==27 && R.Parts==3);
        FARM_CHECK(!S.PartDue && !S.Queued && S.Locker[8]==2 && S.Locker[0]==1 && S.Learned==257u);
        R=Advance(S,Start+Week);
        FARM_CHECK(R.ShelfFull && R.LeavesFull && !R.LockerFull && !S.BagDue);
        FARM_CHECK(S.Bags==40 && S.Leaves==118 && S.Leaves+S.Bags*5==53*6);
        R=Advance(S,S.Now+Week);
        FARM_CHECK(!R.Leaves && !R.Bags && !R.Parts && Rejected(S,{Action::Harvest,0},Money));
        FARM_CHECK(Apply(S,{Action::CollectBag},Money) && S.BagDue==S.Now+300);
        R=Advance(S,S.Now+300);
        FARM_CHECK(R.Leaves==6 && R.Bags==1 && S.Leaves==119 && S.Bags==40 && R.ShelfFull);

        // One plant fits in storage for its entire life. A dried plant needs clearing.
        S={};
        S.Depot.Cuttings=2;
        FARM_CHECK(Apply(S,{Action::Plant},Money));
        Advance(S,30*Hour-1);
        FARM_CHECK(S.Pots[0].Harvests==23 && !S.Pots[0].Dry);
        Advance(S,30*Hour);
        FARM_CHECK(S.Pots[0].Harvests==24 && S.Pots[0].Dry && !S.Pots[0].Ready);
        Advance(S,Week);
        FARM_CHECK(S.Bags==28 && S.Leaves==4 && Rejected(S,{Action::Plant},Money));
        FARM_CHECK(Apply(S,{Action::Clear},Money) && Apply(S,{Action::Plant},Money));
        FARM_CHECK(!S.Pots[0].Harvests && S.Pots[0].Ready==Week+Hour && !S.Depot.Cuttings);

        // Rollback preserves remaining work, including a plant inside its manual window.
        S={};
        S.Now=Start;
        S.Depot.Cuttings=2;
        S.Learned=1;
        FARM_CHECK(Apply(S,{Action::Plant},Money) && Apply(S,{Action::Craft},Money));
        Advance(S,Start+Hour+600);
        FARM_CHECK(Apply(S,{Action::Plant,1},Money));
        S.Leaves=5;
        Advance(S,S.Now+40);
        R=Advance(S,Start-Hour);
        FARM_CHECK(!R.Leaves && !R.Bags && !R.Parts && S.Now==Start-Hour);
        FARM_CHECK(S.BagDue==S.Now+260 && S.PartDue==S.Now+1160 && S.Pots[1].Ready==S.Now+3560);
        FARM_CHECK(S.Pots[0].Ready==S.Now-640);
        R=Advance(S,S.Now+260);
        FARM_CHECK(R.Bags==1 && R.Leaves==6 && S.Leaves==6);
        FARM_CHECK(Advance(S,S.Now+900).Parts==1 && Money==0);

        // At capacity production waits without consuming a paid queue entry.
        S={};
        S.Learned=1;
        S.Locker[2]=11;
        Money=599;
        FARM_CHECK(Rejected(S,{Action::Craft},Money));
        Money=1200;
        FARM_CHECK(Apply(S,{Action::Craft},Money) && Apply(S,{Action::Craft},Money));
        R=Advance(S,Week);
        FARM_CHECK(R.Parts==1 && R.LockerFull && S.Queued==1 && !S.PartDue && !Money);
        FARM_CHECK(Apply(S,{Action::CollectPart,2,2},Money) && S.PartDue==Week+5400 && S.Depot.Parts[2]==2);
        FARM_CHECK(Advance(S,Week+5400).Parts==1 && !S.Queued && S.Locker[0]==2);
        S.Depot.Plans[8]=1;
        FARM_CHECK(Apply(S,{Action::Pack,Blueprint+8},Money) && S.Cargo.Plans[8]==1);
        FARM_CHECK(Apply(S,{Action::Pack,Attachment+2,2},Money) && S.Cargo.Parts[2]==2);
        FARM_CHECK(Apply(S,{Action::Unpack,Attachment+2,2},Money) && S.Depot.Parts[2]==2);

        // Both instant upgrades preserve progress and every price is charged once per level.
        S={};
        S.Depot.Cuttings=12;
        Money=4999;
        FARM_CHECK(Rejected(S,{Action::Upgrade,0},Money));
        Money=52500;
        FARM_CHECK(Apply(S,{Action::Plant},Money));
        Advance(S,1800);
        FARM_CHECK(Apply(S,{Action::Upgrade,1},Money) && S.Pots[0].Ready==1800+1440);
        FARM_CHECK(Apply(S,{Action::Upgrade,0},Money) && PotCount(S)==8);
        FARM_CHECK(Apply(S,{Action::Upgrade,0},Money) && PotCount(S)==12);
        FARM_CHECK(Apply(S,{Action::Upgrade,2},Money) && AutoYield(S)==7);
        FARM_CHECK(Apply(S,{Action::Upgrade,3},Money) && AutoYield(S)==9);
        Advance(S,S.Pots[0].Ready+900);
        FARM_CHECK(S.Leaves==9 && S.BagDue==S.Now+300);
        Advance(S,S.Now+120);
        FARM_CHECK(Apply(S,{Action::Upgrade,4},Money) && S.BagDue==S.Now+90);
        FARM_CHECK(Apply(S,{Action::Upgrade,5},Money) && ShelfCapacity(S)==80 && !Money);
        Money=100000;
        for (int I=0;I<6;++I) FARM_CHECK(Rejected(S,{Action::Upgrade,I},Money));
        for (int I=1;I<12;++I) FARM_CHECK(Apply(S,{Action::Plant,I},Money));
        Steps=S;
        R=Advance(S,Week);
        while (Steps.Now+137<Week) Advance(Steps,Steps.Now+137);
        Advance(Steps,Week);
        FARM_CHECK(Same(S,Steps) && R.ShelfFull && R.LeavesFull && S.Bags==80 && S.Leaves==113);

        // All 96 upgrade combinations, staggered plants and irregular update intervals.
        // Every harvested leaf is either in storage or accounted for by a finished job.
        for (int Tables=0;Tables<=2;++Tables)
        for (int Mask=0;Mask<32;++Mask)
        {
            S={};
            S.Now=Start;
            S.Upgrades[0]=Tables;
            for (int I=1;I<6;++I) S.Upgrades[I]=(Mask>>(I-1))&1;
            S.Depot.Cuttings=PotCount(S);
            for (int I=0;I<PotCount(S);++I)
            {
                Advance(S,S.Now+17);
                FARM_CHECK(Apply(S,{Action::Plant,I},Money));
            }
            Steps=S;
            const Time Stop=Start+Week;
            R=Advance(S,Stop);
            while (Steps.Now+1999<Stop) Advance(Steps,Steps.Now+1999);
            Advance(Steps,Stop);
            FARM_CHECK(Same(S,Steps) && R.ShelfFull && R.LeavesFull);
            int Harvests=0;
            for (const Pot& P : S.Pots) Harvests+=P.Harvests;
            FARM_CHECK(R.Leaves==Harvests*AutoYield(S) && R.Leaves==S.Leaves+S.Bags*Rules.LeavesPerBag);
            FARM_CHECK(S.Bags==ShelfCapacity(S) && S.Leaves<=Rules.LeafCapacity && S.Leaves>=0);
        }

        // No partial debit, overflow, invalid shifts or access outside the frozen arrays.
        S={};
        S.Depot.Bags=INT_MAX;
        S.Bags=1;
        S.Depot.Cuttings=1;
        S.Depot.Cards[0]=1;
        FARM_CHECK(Rejected(S,{Action::CollectBag},Money));
        FARM_CHECK(Apply(S,{Action::Pack,0,1},Money) && Rejected(S,{Action::CollectBag},Money));
        FARM_CHECK(Apply(S,{Action::Unpack,0,1},Money) && S.Depot.Bags==INT_MAX);
        FARM_CHECK(Rejected(S,{Action::Pack,Cutting},Money) && Rejected(S,{Action::Pack,Card},Money));
        FARM_CHECK(Rejected(S,{Action::Pack,End},Money) && Rejected(S,{Action::Pack,0,-1},Money));
        FARM_CHECK(Rejected(S,{Action::Upgrade,6},Money) && Rejected(S,{Action::Plant,0,2},Money));
        FARM_CHECK(Rejected(S,{Action::Craft,INT_MIN},Money) && Rejected(S,{Action::Learn,INT_MAX},Money));
        FARM_CHECK(Rejected(S,{Action::CollectPart,-1},Money) && Rejected(S,{Action::CollectBag,0,0},Money));
        S.Queued=4;
        Steps=S;
        Advance(S,Week);
        FARM_CHECK(Same(S,Steps) && Rejected(S,{Action::Plant},Money));
        S={};
        S.Pots[4].Ready=Hour;
        FARM_CHECK(!Detail::ValidProduction(S));
        S={};
        S.BagDue=300;
        FARM_CHECK(!Detail::ValidProduction(S));
        S={};
        S.PartDue=5400;
        FARM_CHECK(!Detail::ValidProduction(S));
        return 0;
    }
    #undef FARM_CHECK
}
