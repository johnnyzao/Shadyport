#include "../Source/Shadyport/Gameplay/Heists/TierTwo.h"
#include "../Source/Shadyport/Gameplay/ShadyportRules.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <numeric>
#include <random>
#include <string_view>

#ifdef NDEBUG
#error This test requires assertions
#endif

namespace EconomyTwo
{
using namespace BayHeists;
namespace Trade = ShadyportTrade;
constexpr int N = 10000, Seed = 1221;
constexpr int PX9S = 33, DesertHawk = 40, Silk = 64, Watch = 65, Cash = 67, Ammo = 80;
static_assert(TierOneCount == 25 && DrillKind == 106 && PolicePass == 107 && BankPass == 108);
static_assert(std::size(Valuables) == 22 && !FindValuable(109) && !FindValuable(132));

std::mt19937 Engine(Seed);
int Rand(int Min, int Max)
{
    assert(Min <= Max);
    return std::uniform_int_distribution<int>(Min, Max)(Engine);
}

void Contracts()
{
    constexpr int Min[] = {60,450,900,2500,6000}, Max[] = {450,800,2200,5000,15000};
    constexpr int Space[] = {2,2,4,6,6};
    for (int K = 110; K <= 131; ++K)
    {
        const auto* V = FindValuable(K);
        const int Band = (K-110)/5;
        assert(V && V->Kind == K && V->Name && *V->Name && V->Rarity == Band+1);
        assert(V->Credits >= Min[Band] && V->Credits <= Max[Band]);
        assert(V->Width > 0 && V->Height > 0 && V->Width * V->Height <= Space[Band]);
        if (Band == 4) assert(V->Width * V->Height >= 2);
        for (int J = 110; J < K; ++J)
            assert(std::string_view(V->Name) != FindValuable(J)->Name);
    }

    // Independent indices from L5/boxes.json, in TierTwoLayout point order.
    constexpr int Models[][4] = {{16,6,2,31}, {9,10,14}, {11,15,34}, {9,11,20}};
    constexpr int Tools[][4] = {{100,100,0,0}, {0,0,100}, {101,0,0}, {0,101,107}};
    constexpr int Means[] = {3500,2500,3800,4000}, Refills[] = {900,600,720,900};
    auto Unexpected = [](int, int) { assert(false); return 0; };
    for (int Id : {-1, 0, 24, 31, 100})
    {
        assert(TierTwoDefinition(Id).Id == -1 && TierTwoBoxCount(Id) == 0);
        assert(TierTwoModel(Id, 0) == -1 && TierTwoBox(Id, 0).Id == -1);
        RollTierTwo(Id, 0, Unexpected, Unexpected);
    }
    for (int Id = 25; Id <= 30; ++Id)
    {
        const int Row = Id <= 27 ? 0 : Id-27;
        const Site S = TierTwoDefinition(Id);
        assert(S.Id == Id && S.Tier == 2 && S.MeanCredits == Means[Row] && S.RefillSeconds == Refills[Row]);
        assert(TierTwoBoxCount(Id) == (Row ? 3 : 4));
        for (int B : {-1, TierTwoBoxCount(Id), 99})
        {
            assert(TierTwoModel(Id, B) == -1 && TierTwoBox(Id, B).Id == -1);
            RollTierTwo(Id, B, Unexpected, Unexpected);
        }
        for (int B = 0; B < TierTwoBoxCount(Id); ++B)
        {
            const auto Spec = TierTwoBox(Id, B);
            assert(Spec.Id == B && Spec.SiteId == Id && Spec.OpenSeconds > 0);
            assert(TierTwoModel(Id, B) == Models[Row][B] && Spec.RequiredItem == Tools[Row][B]);
            const bool Control = B == 3 || (Id == 29 && B == 2);
            assert((Spec.Cells == 0) == Control);
            if (Control) RollTierTwo(Id, B, Unexpected, Unexpected);
        }
    }
}

struct Haul
{
    int Credits = 0, Cells = 0, GoodsCells = 0;
    std::array<int, 132> Stacks{};
};

Haul Draw(int Id)
{
    Haul H;
    for (int B = 0; B < TierTwoBoxCount(Id); ++B)
    {
        std::array<bool, 132> Seen{};
        int Cells = 0;
        RollTierTwo(Id, B, Rand, [&](int K, int Q)
        {
            assert(K > 0 && K < 132 && Q > 0 && !Seen[K]);
            Seen[K] = true;
            ++H.Stacks[K];
            int Size = 1, Price = 0, Limit = 1;
            if (const auto* V = FindValuable(K))
            {
                Size = V->Width * V->Height;
                Price = V->Credits;
            }
            else switch (K)
            {
            case Cash: Price = 1; Limit = 50000; break;
            case Silk: case Watch:
            {
                const Trade::Goods Goods{K == Silk, K == Watch};
                Size = Goods.Load();
                Price = Goods.Value();
                break;
            }
            case Trade::Pills: Limit = Trade::Stack(K); break;
            case PickKind: assert(Id <= 27 && B == 0); Limit = 5; break;
            case BankPass: assert(Id <= 27 && B == 1); break;
            case DrillKind: assert((Id == 28 || Id == 30) && B == 2); Size = 4; break;
            case Ammo: assert(Id == 30 && B == 2); Limit = 60; break;
            case PX9S: case DesertHawk: assert(Id == 30 && B == 2); Size = 2; break;
            default: assert(false);
            }
            assert(Q <= Limit);
            H.Credits += Price * Q;
            if (Price && K != Cash) H.GoodsCells += Size;
            Cells += Size;
        });
        const int Capacity = TierTwoBox(Id, B).Cells;
        assert(Cells <= Capacity && (Cells > 0) == (Capacity > 0));
        if (Id <= 27 && B == 1) assert(Seen[117] != Seen[120]);
        if (Id <= 27 && B == 2) assert(!Seen[117] && Seen[Trade::Pills] != Seen[114]);
        if (Id == 28 && B > 0) assert(Seen[Silk]);
        if (Id == 29 && B == 0) assert(Seen[121]);
        if (Id == 29 && B == 1) assert(Seen[115] && Seen[116] != Seen[118]);
        if (Id == 30 && B == 2) assert(Seen[Ammo] && !(Seen[PX9S] && Seen[DesertHawk]));
        H.Cells += Cells;
    }
    assert(H.Credits > 0 && H.Cells <= 30);
    return H;
}

// XY metres from TierTwoLayout, with the same travel assumptions as heist_economy.cpp.
struct Point { double X, Y; };
constexpr Point Sites[] = {{-141,-95},{133,131},{-249,1033},{-30,-42.5},{-183,1087},{-210,777}};
constexpr Point Dock{153,4.2}, Market{-89.5,-115};
constexpr Point Entries[] = {{-313,310},{-89,-217},{43,-216},{192,231},
                            {-310,757},{228,814},{-450,1120},{-15,1157}};
constexpr double Sale = ShadyportRules::CaseState::Hold / 1000.;
double Walk(Point A, Point B)
{
    return std::hypot(A.X-B.X, A.Y-B.Y) * 1.25 / 5.;
}

double Visit(int Id)
{
    double Seconds = 20;
    for (int B = 0; B < TierTwoBoxCount(Id); ++B) Seconds += TierTwoBox(Id, B).OpenSeconds;
    return Seconds;
}

void Survey(int Id)
{
    const Site S = TierTwoDefinition(Id);
    const Point P = Sites[Id-25];
    double Approach = Walk(Entries[0], P);
    for (Point Entry : Entries) Approach = std::min(Approach, Walk(Entry, P));
    const double Travel = Approach + Walk(P, Dock);
    const double Seconds = Travel + Visit(Id) + Sale;
    std::array<int, N> Values{};
    std::array<int, 132> Totals{};
    int Cells = 0;
    for (int& Value : Values)
    {
        const Haul H = Draw(Id);
        Value = H.Credits;
        Cells += H.Cells;
        for (int K = 0; K < 132; ++K) Totals[K] += H.Stacks[K];
    }
    const int Guns = Totals[PX9S] + Totals[DesertHawk];
    if (Id <= 27) assert(Totals[BankPass] > 850 && Totals[BankPass] < 1150 && Totals[PickKind]);
    if (Id == 28 || Id == 30) assert(Totals[DrillKind] > 0);
    if (Id == 30)
    {
        assert(Totals[PX9S] && Totals[DesertHawk] && Guns > 120 && Guns < 280);
        assert(Totals[Watch] && Totals[125] && Totals[130]);
        for (int K = 110; K <= 119; ++K) assert(Totals[K]);
    }
    else assert(!Guns);
    std::sort(Values.begin(), Values.end());
    const double Mean = std::accumulate(Values.begin(), Values.end(), 0.) / N;
    const double Low = std::accumulate(Values.begin(), Values.begin()+N/10, 0.) / (N/10);
    const double High = std::accumulate(Values.end()-N/10, Values.end(), 0.) / (N/10);
    assert(Low < Mean && Mean < High && std::abs(Mean-S.MeanCredits) <= .02*S.MeanCredits);
    // Repeating a single site is limited by refill even where the dock is close.
    const double Repeat = 60.*Mean / (S.RefillSeconds + Visit(Id));
    for (int I = 0; I < TierOneCount; ++I)
        assert(Repeat > 60.*Definition(I).MeanCredits / Definition(I).RefillSeconds);
    std::printf("%2d %-17s %7.2f %7.2f %7.2f %5.2f %6.1f %6.1f %7.2f %7.2f %4d %5d %4d\n",
        Id, S.Name, Mean, Low, High, double(Cells)/N, Travel, Seconds, 60.*Mean/Seconds, Repeat,
        Totals[BankPass], Totals[DrillKind], Guns);
}

// Equipped loop, beginning and ending at the dock. Carry only saleable items,
// one merged cash stack, a crowbar and a stack of three picks. Save for each bag
// independently, with 15% failed escapes and the same refill model as tier one.
void Purchases()
{
    constexpr int Route[] = {25,28,29};
    Point Position = Dock;
    double Seconds = Sale, Period = 0;
    for (int Id : Route)
    {
        const Point P = Sites[Id-25];
        Seconds += Walk(Position, P) + Visit(Id);
        Position = P;
        Period = std::max(Period, double(TierTwoDefinition(Id).RefillSeconds + Visit(Id)));
    }
    Seconds += Walk(Position, Dock);
    Period = std::max(Period, Seconds);
    const double Purchase = Walk(Dock, Market) + 5.;
    double Minutes[Trade::Duffel5+1]{}, FirstProfit = 0;
    for (int Run = 0; Run < N; ++Run)
    {
        int Balance = 0, Bag = Trade::Duffel1;
        for (int Attempt = 0; Bag <= Trade::Duffel5; ++Attempt)
        {
            assert(Attempt < 100);
            int Credits = 0, Cells = 4;
            for (int Id : Route)
            {
                const Haul H = Draw(Id);
                Credits += H.Credits;
                Cells += H.GoodsCells;
            }
            assert(Cells <= 30-6 && Credits <= 50000);
            if (Rand(1, 100) > 15) Balance += Credits;
            if (!Attempt) FirstProfit += Balance;
            while (Bag <= Trade::Duffel5 && Balance >= Trade::Price[Bag])
            {
                Trade::Kit Buyer;
                Buyer.Credits = Balance;
                assert(Trade::Order(Buyer, Bag, 0) == Trade::Ok);
                assert(Buyer.Pack == Bag && Buyer.Credits == Balance-Trade::Price[Bag]);
                Minutes[Bag++] += (Attempt*Period + Seconds + Purchase) / 60.;
            }
        }
    }
    const double Hourly = 3600.*FirstProfit / (N*Period);
    assert(Hourly >= 25000 && Hourly <= 35000);
    std::printf("route=25,28,29 trip_s=%.2f period_s=%.2f loss=15%% equipped_per_hour=%.2f\n",
                Seconds, Period, Hourly);
    for (int Bag = Trade::Duffel1; Bag <= Trade::Duffel5; ++Bag)
        std::printf("bag=%d price=%d mean_minutes=%.2f\n", Bag, Trade::Price[Bag], Minutes[Bag]/N);
}
}

int main()
{
    using namespace EconomyTwo;
    Contracts();
    std::puts("id name                 mean lower10 upper10 cells walk_s trip_s  cr/min  repeat bank drill guns");
    for (int Id = 25; Id <= 30; ++Id) Survey(Id);
    Purchases();
    std::printf("PASS sites=6 rolls_each=%d seed=%d\n", N, Seed);
}
