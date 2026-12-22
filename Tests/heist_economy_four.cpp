#include "../Source/Shadyport/Gameplay/Heists/TierFour.h"
#include "../Source/Shadyport/Gameplay/ShadyportRules.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <numeric>
#include <random>
#include <string_view>

#ifdef NDEBUG
#error This test requires assertions
#endif

namespace EconomyFour
{
using namespace BayHeists;
namespace Trade = ShadyportTrade;
constexpr int N = 10000, Seed = 1254;
constexpr int PX9S = 33, DesertHawk = 40, Watch = 65, Cash = 67, Ammo = 80, Gold = 130, Evidence = 133;
std::mt19937 Engine(Seed);
int Rand(int Min, int Max)
{
    assert(Min <= Max);
    return std::uniform_int_distribution<int>(Min, Max)(Engine);
}


void Contracts()
{
    auto Unexpected = [](int, int) { assert(false); return 0; };
    for (int Id : {-1, 0, 34, 35, 36, 37, 100})
    {
        const auto S = TierFourDefinition(Id);
        const int Count = TierFourBoxCount(Id);
        for (int B : {-1, Count, 50})
        {
            assert(TierFourModel(Id, B) == -1 && TierFourBox(Id, B).Id == -1 && !*TierFourName(Id, B));
            RollTierFour(Id, B, Unexpected, Unexpected);
        }
        if (Id != 35 && Id != 36)
        {
            assert(!Count && S.Id == -1 && !S.Tier && !*S.Name);
            continue;
        }
        const bool Bank = Id == 36;
        assert(S.Id == Id && S.Tier == 4 && Count == (Bank ? 20 : 4));
        assert(std::string_view(S.Name) == (Bank ? "Bay Bank" : "Police Station"));
        assert(S.RefillSeconds == (Bank ? 2700 : 2100));
        for (int B = 0; B < Count; ++B)
        {
            const auto Box = TierFourBox(Id, B);
            assert(Box.Id == B && Box.SiteId == Id && *TierFourName(Id, B));
            const auto Check = [&](int Model, int Cells, double Seconds, int Tool)
            {
                assert(TierFourModel(Id, B) == Model && Box.Cells == Cells);
                assert(Box.OpenSeconds == Seconds && Box.RequiredItem == Tool);
                if (!Cells) RollTierFour(Id, B, Unexpected, Unexpected);
            };
            if (!Bank)
            {
                if (B == 0) Check(19,6,1.5,0);
                if (B == 1) Check(14,6,1.5,PickKind);
                if (B == 2) Check(20,8,30,PolicePass);
                if (B == 3) Check(31,0,3,0);
            }
            else if (!B) Check(9,2,3,0);
            else if (B <= 12) Check(23,2,4,PickKind);
            else if (B == 14) Check(31,0,90,DrillKind);
            else if (B == 15) Check(25,12,2,0);
            else Check(31,0,B == 16 ? 3 : 0,0);
        }
    }
}

Item Describe(int K)
{
    if (const auto* V = FindValuable(K)) return {K,V->Width,V->Height,1,V->Credits};
    switch (K)
    {
    case Cash: return {K,1,1,50000,1};
    case Watch: return {K,2,1,1,Trade::Goods{0,1}.Value()};
    case Evidence: return {K,2,1,1,1000};
    case Ammo: return {K,1,1,60,0};
    case PX9S: case DesertHawk: return {K,2,1,1,0};
    default: assert(false); return {};
    }
}

// FirstFit in row order, without rotation. Also test each declared cell budget
// as a compact rectangle, so a valid area alone cannot hide fragmentation.
struct Grid
{
    int Columns = 6, Rows = 5, Used = 0;
    unsigned Mask = 0;

    bool Insert(Item I)
    {
        for (int Y = 0; Y+I.Height <= Rows; ++Y)
            for (int X = 0; X+I.Width <= Columns; ++X)
            {
                unsigned Bits = 0;
                for (int J = 0; J < I.Height; ++J)
                    Bits |= ((1u << I.Width)-1) << ((Y+J)*Columns+X);
                if (Bits & Mask) continue;
                Mask |= Bits;
                Used += I.Width*I.Height;
                return true;
            }
        return false;
    }
};

// Same walking and sale assumptions as level 3. Count all twelve locks and
// the full drill cycle in sequence, excluding police controls and extra jams.
struct Point { double X, Y; };
constexpr Point Sites[] = {{-74,777},{43,43},{118,0},{-284,1137},{-30,151},{22,0}};
constexpr Point Entries[] = {{-313,310},{-89,-217},{43,-216},{192,231},
                            {-310,757},{228,814},{-450,1120},{-15,1157}};
constexpr Point Dock{153,4.2}, Market{-89.5,-115};
constexpr double Sale = ShadyportRules::CaseState::Hold / 1000.;
double Walk(Point A, Point B)
{
    return std::hypot(A.X-B.X, A.Y-B.Y)*1.25/5.;
}

double Travel(int Id)
{
    const Point P = Sites[Id-31];
    double Approach = Walk(Entries[0], P);
    for (Point Entry : Entries) Approach = std::min(Approach, Walk(Entry, P));
    return Approach + Walk(P, Dock);
}

double Visit(int Id)
{
    double Seconds = 20;
    if (Id <= 34)
        for (int B = 0; B < TierThreeBoxCount(Id)-1; ++B) Seconds += TierThreeBox(Id, B).OpenSeconds;
    else
        for (int B = 0; B < TierFourBoxCount(Id); ++B)
        {
            const auto Box = TierFourBox(Id, B);
            if (Box.Cells || (Id == 36 && B == 14)) Seconds += Box.OpenSeconds;
        }
    return Seconds;
}

void Survey(int Id)
{
    const Site S = TierFourDefinition(Id);
    std::array<int, N> Values{};
    int Cells = 0, Guns = 0;
    std::array<int, 12> DrawerLots{};
    for (int& Value : Values)
    {
        for (int B = 0; B < TierFourBoxCount(Id); ++B)
        {
            const int Size = TierFourBox(Id, B).Cells;
            if (!Size) continue;
            const int Width = Size == 2 ? 2 : Size/2;
            Grid Stock{Width, Size/Width};
            int Stacks = 0;
            RollTierFour(Id, B, Rand, [&](int K, int Q)
            {
                const auto I = Describe(K);
                assert(Q > 0 && Q <= I.StackLimit && Stock.Insert(I));
                Value += I.Credits*Q;
                ++Stacks;
                if (K == PX9S || K == DesertHawk)
                {
                    assert(Id == 35 && B == 2);
                    ++Guns;
                }
                if (Id == 35 && B == 0) assert(K == (Stacks == 1 ? Evidence : 125));
                if (Id == 36 && B == 0) assert(K == Cash);
                if (Id == 36 && B >= 1 && B <= 12)
                {
                    const int Bit = K == 117 ? 1 : K == 115 ? 2 : K == Watch ? 4 : K == 122 ? 8 : 0;
                    assert(Bit);
                    DrawerLots[B-1] |= Bit;
                }
                if (K == Gold) assert(Id == 36 && B == 15);
                if (Id == 36 && B == 15) assert(K == Gold && Q == 1);
            });
            assert(Stacks > 0 && Stock.Used <= Size);
            if (Id == 35 && B == 0) assert(Stacks == Stock.Used-1 && Stacks <= 2);
            if (Id == 36) assert(Stacks == (B == 15 ? 3 : 1));
            Cells += Stock.Used;
        }
    }
    if (Id == 35) assert(Guns > N/100 && Guns < 3*N/100);
    else for (int Mask : DrawerLots) assert(Mask == 15);
    const double Trip = Travel(Id)+Visit(Id)+Sale;
    const double Period = S.RefillSeconds+Visit(Id);
    // Independent savings targets for an equipped crew of three. Assume an
    // equal split, one drill use, bought picks and 15% failed trips.
    double Minutes[Trade::Duffel5+1]{};
    const int Cost = 1000+(Id == 36 ? 1200 : 100);
    for (int Run = 0; Run < N; ++Run)
    {
        int Balance = 0, Bag = Trade::Duffel1;
        for (int Attempt = 0; Bag <= Trade::Duffel5; ++Attempt)
        {
            assert(Attempt < 100);
            const int Loot = Rand(1,100) > 15 ? Values[Rand(0,N-1)] : 0;
            Balance += (Loot-Cost)/3;
            while (Bag <= Trade::Duffel5 && Balance >= Trade::Price[Bag])
                Minutes[Bag++] += (Attempt*Period+Trip+Walk(Dock,Market)+5.)/60.;
        }
    }
    std::sort(Values.begin(), Values.end());
    const double Mean = std::accumulate(Values.begin(), Values.end(), 0.)/N;
    const double Low = std::accumulate(Values.begin(), Values.begin()+N/10, 0.)/(N/10);
    const double High = std::accumulate(Values.end()-N/10, Values.end(), 0.)/(N/10);
    assert(Low < Mean && Mean < High && std::abs(Mean-S.MeanCredits) <= .02*S.MeanCredits);
    const double Rate = 60.*Mean/Trip, Repeat = 60.*Mean/Period;
    for (int J = 31; J <= 34; ++J)
    {
        const Site Other = TierThreeDefinition(J);
        assert(Rate > 60.*Other.MeanCredits/(Travel(J)+Visit(J)+Sale));
        assert(Repeat > 60.*Other.MeanCredits/(Other.RefillSeconds+Visit(J)));
    }
    std::printf("%d %s mean=%.2f lower10=%.2f upper10=%.2f cells=%.2f walk_s=%.2f trip_s=%.2f cr/min=%.2f repeat=%.2f guns=%d\n",
                Id,S.Name,Mean,Low,High,double(Cells)/N,Travel(Id),Trip,Rate,Repeat,Guns);
    for (int Bag = Trade::Duffel1; Bag <= Trade::Duffel5; ++Bag)
        std::printf("bag=%d price=%d mean_minutes=%.2f\n",Bag,Trade::Price[Bag],Minutes[Bag]/N);
}
}

int main()
{
    using namespace EconomyFour;
    Contracts();
    Survey(35);
    Survey(36);
    std::printf("PASS sites=2 rolls_each=%d seed=%d\n",N,Seed);
}
