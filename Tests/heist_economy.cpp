#include "../Source/Shadyport/Gameplay/Heists/TierOneLoot.h"
#include "../Source/Shadyport/Gameplay/ShadyportRules.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <numeric>
#include <random>

#ifdef NDEBUG
#error This test requires assertions
#endif

namespace Economy
{
using namespace BahiaHeists;
namespace Trade = ShadyportTrade;
constexpr int N = 10000, Seed = 1220, LossPercent = 15;
constexpr int Silk = 64, Watch = 65, Cash = 67, Ammo = 80;
static_assert(TierOneCount == 25 && PickKind == 100 && CrowbarKind == 101 &&
              FirstSafeKey == 102 && MedicalPass == 105);

std::mt19937 Engine(Seed);
int Rand(int Min, int Max)
{
    assert(Min <= Max);
    return std::uniform_int_distribution<int>(Min, Max)(Engine);
}

// FieldGrid footprints (the old trade Kit capacity is separate from the field grid).
struct Stock
{
    std::array<int, MedicalPass + 1> Units{};
    int Cells = 0;

    void Add(int Kind, int Count)
    {
        assert(Kind > 0 && Kind <= MedicalPass && Count > 0 && !Units[Kind]);
        switch (Kind)
        {
        case Trade::Fonte: case Trade::Conserva: case Trade::Pills: case Trade::RepairKit:
            assert(Count <= Trade::Stack(Kind)); break;
        case Cash: assert(Count <= 50000); break;
        case Ammo: assert(Count <= 60); break;
        case PickKind: assert(Count <= 5); break;
        case Silk: case Watch: case CrowbarKind: case MedicalPass:
        case FirstSafeKey: case FirstSafeKey+1: case FirstSafeKey+2:
            assert(Count == 1); break;
        default: assert(false); // Includes weapons, backpacks and the bank case.
        }
        Units[Kind] = Count;
        Cells += Kind == Watch || Kind == CrowbarKind || Kind == Trade::RepairKit ? 2 : 1;
    }

    int Value() const
    {
        return Units[Cash] + Trade::Goods{Units[Silk], Units[Watch]}.Value();
    }
};

Stock Draw(int Id, int Box)
{
    Stock Result;
    RollTierOne(Id, Box, Rand, [&](int K, int Q) { Result.Add(K, Q); });
    assert(Result.Cells > 0 && Result.Cells <= BoxSpec(Id, Box).Cells);
    const auto& U = Result.Units;
    if (Id < 6 && Box == 0) assert(U[PickKind] && U[Cash]);
    if (Id >= 6 && Id < 11 && Box == 0) assert(U[Cash] && Result.Cells == 1);
    if (Id >= 11 && Id < 15) assert(U[Cash] && Result.Cells == 1);
    if (U[CrowbarKind]) assert(Id >= 15 || ((Id == 9 || Id == 10) && Box == 1));
    if (U[MedicalPass]) assert(Id > 0 && Id < 6 && Box == 0);
    for (int Store = 6; Store < 9; ++Store)
    {
        const int Key = FirstSafeKey + Store - 6;
        assert(BoxSpec(Store, 2).RequiredItem == Key);
        if (U[Key]) assert(Id > 0 && Id < 6 && Box == 0);
    }
    return Result;
}

void Contracts()
{
    auto Unexpected = [](int, int) { assert(false); return 0; };
    for (int Id : {-1, TierOneCount, 100}) RollTierOne(Id, 0, Unexpected, Unexpected);
    for (int Id = 0; Id < TierOneCount; ++Id)
    {
        RollTierOne(Id, -1, Unexpected, Unexpected);
        RollTierOne(Id, BoxCount(Id), Unexpected, Unexpected);
    }
    for (int Box = 0; Box < 3; ++Box)
    {
        const auto Before = Engine;
        Stock Expected;
        RollHouse(Box, Rand, [&](int K, int Q) { Expected.Add(K, Q); });
        const auto After = Engine;
        Engine = Before;
        assert(Draw(0, Box).Units == Expected.Units && Engine == After);
    }
    Trade::Kit Empty;
    assert(Trade::Order(Empty, Trade::Bica, 0) == Trade::Poor && !Empty.Pack && !Empty.Credits);
}

// Horizontal metres from TierOneLayout, ShadyportBahia and ShadyportCity.
// These travel fixtures are estimates, not measured walking paths.
struct Point { double X, Y; };
constexpr Point Dock{153, 4.2}, Market{-89.5, -115};
constexpr Point Entries[] = {{-313,310},{-89,-217},{43,-216},{192,231},
                            {-310,757},{228,814},{-450,1120},{-15,1157}};
constexpr Point Sites[] = {
    {-5,775},{-60,90},{-60,-90},{-144,784},{-360,1016},{-179,1050},
    {-126,0},{65,773},{-273,1051},{-133,95},{86,777},
    {-88,57},{149,-24},{-146,764},{-361,1050},
    {-294,387.9},{-34,-155},{118,-166},{175,330},{-285,668},
    {-182,732},{34,730},{256,726},{-381,1039},{-83,1095}
};
static_assert(std::size(Sites) == TierOneCount);
constexpr double Overhead = 20., Sale = ShadyportRules::CaseState::Hold / 1000.;
double Walk(Point A, Point B)
{
    return std::hypot(A.X - B.X, A.Y - B.Y) * 1.25 / 5.;
}

void Survey(int Id)
{
    double Approach = Walk(Entries[0], Sites[Id]);
    for (Point Entry : Entries) Approach = std::min(Approach, Walk(Entry, Sites[Id]));
    const double Travel = Approach + Walk(Sites[Id], Dock);
    int Open = 0;
    for (int B = 0; B < BoxCount(Id); ++B) Open += BoxSpec(Id, B).OpenSeconds;
    std::array<int, N> Values{};
    std::array<int, MedicalPass + 1> Seen{};
    int Cells = 0, Vacant = 0;
    for (int& Value : Values)
    {
        // Exercise all boxes 10,000 times, then account for whole-site vacancy as in Fill.
        const bool Empty = Id > 0 && Id < 6 && Rand(1, 12) == 1;
        Vacant += Empty;
        for (int B = 0; B < BoxCount(Id); ++B)
        {
            const Stock Loot = Draw(Id, B);
            if (Empty) continue;
            Value += Loot.Value();
            Cells += Loot.Cells;
            for (int K = PickKind; K <= MedicalPass; ++K) Seen[K] += Loot.Units[K] > 0;
        }
        assert((Value == 0) == Empty);
    }
    if (Id > 0 && Id < 6)
    {
        assert(Vacant > 700 && Vacant < 1000);
        for (int K = FirstSafeKey; K <= MedicalPass; ++K) assert(Seen[K] > 0);
    }
    if (Id < 9 || Id >= 15) assert(Seen[PickKind]);
    if (Id == 9 || Id == 10 || Id >= 15) assert(Seen[CrowbarKind]);
    std::sort(Values.begin(), Values.end());
    const double Mean = std::accumulate(Values.begin(), Values.end(), 0.) / N;
    const double Low = std::accumulate(Values.begin(), Values.begin()+N/10, 0.) / (N/10);
    const double High = std::accumulate(Values.end()-N/10, Values.end(), 0.) / (N/10);
    const double Seconds = Travel + Overhead + (Open + Sale) * (1. - double(Vacant)/N);
    assert(std::abs(Mean - Definition(Id).MeanCredits) <= .02 * Definition(Id).MeanCredits);
    std::printf("%2d %-13s %7.2f %7.2f %7.2f %5.2f %6.1f %6.1f %7.2f %4d\n",
        Id, Definition(Id).Name, Mean, Low, High, double(Cells)/N, Travel, Seconds, 60.*Mean/Seconds, Vacant);
}

// A repeatable loop from the dock. Only take valuables and use the pick from H1.
// No free store keys. Equipped runs start with a reusable crowbar.
struct Trip
{
    Point Position = Dock;
    double Seconds = 0, Period = 0;
    int Credits = 0, Cells = 0;
    bool Pick = false;

    void Visit(int Id, bool Crowbar)
    {
        Seconds += Walk(Position, Sites[Id]) + Overhead;
        Position = Sites[Id];
        int Open = 0;
        for (int B = 0; B < BoxCount(Id); ++B)
        {
            const auto Spec = BoxSpec(Id, B);
            if (Spec.RequiredItem == PickKind && Pick) Pick = false;
            else if (Spec.RequiredItem && !(Spec.RequiredItem == CrowbarKind && Crowbar)) continue;
            const Stock Loot = Draw(Id, B);
            if (Id == 0 && B == 0) Pick = Loot.Units[PickKind] > 0;
            Credits += Loot.Value();
            Cells += Trade::Goods{Loot.Units[Silk], Loot.Units[Watch]}.Load();
            Open += Spec.OpenSeconds;
        }
        assert(Open > 0 && !Pick);
        Seconds += Open;
        // Allow the last theft to cool down before the next approach.
        Period = std::max(Period, Definition(Id).RefillSeconds + Overhead + Open);
    }

    void Finish()
    {
        Seconds += Walk(Position, Dock) + Sale;
        Period = std::max(Period, Seconds);
        assert(0 < Credits && Credits <= 50000);
        assert(Cells + 1 + 2 + 1 <= 30 - 6); // merged cash, crowbar, pick, six starter stacks
    }
};

// Same three clicks as heist_tier_one.py, including the worst roll and longest entry.
void FirstPurchase(double Purchase)
{
    double Seconds = 0;
    for (Point Entry : Entries) Seconds = std::max(Seconds, Walk(Entry, Sites[0]));
    Point Position = Sites[0];
    int Minimum = 0;
    for (int Id : {0, 7, 10})
    {
        const auto Spec = BoxSpec(Id, 0);
        assert(!Spec.RequiredItem);
        Seconds += Walk(Position, Sites[Id]) + Overhead + Spec.OpenSeconds;
        Position = Sites[Id];
        RollTierOne(Id, 0, [](int A, int) { return A; },
                    [&](int K, int Q) { if (K == Cash) Minimum += Q; });
    }
    Seconds += Walk(Position, Dock) + Sale + Purchase;
    assert(Seconds < 900 && Minimum >= Trade::Price[Trade::Bica]);
    std::printf("three_clicks_min_sale=%d max_minutes=%.2f\n", Minimum, Seconds/60.);
    for (int Run = 0; Run < N; ++Run)
    {
        Trade::Kit Wallet;
        int Carried = 0;
        for (int Id : {0, 7, 10}) Carried += Draw(Id, 0).Units[Cash];
        assert(Carried >= Minimum && Carried <= 50000 && !Wallet.Credits);
        Wallet.Credits += Carried;
        assert(Trade::Order(Wallet, Trade::Bica, 0) == Trade::Ok);
        assert(Wallet.Credits == Carried - Trade::Price[Trade::Bica] && Wallet.Pack == Trade::Bica);
    }
}

Trip StarterTrip()
{
    Trip Result;
    for (int Id : {0, 7, 10}) Result.Visit(Id, false);
    Result.Finish();
    return Result;
}

void TestTrips()
{
    const double Purchase = Walk(Dock, Market) + 5.; // seconds at the counter
    FirstPurchase(Purchase);
    double Minutes[Trade::Calafate+1]{}, Trips[Trade::Calafate+1]{};
    double BasicTime = 0, EquippedTime = 0;
    int Basic = 0, Equipped = 0;
    for (int Run = 0; Run < N; ++Run)
    {
        const Trip First = StarterTrip();
        Trip Longer;
        for (int Id : {18, 21, 0, 7, 10, 22, 12}) Longer.Visit(Id, true);
        Longer.Finish();
        BasicTime += First.Period;
        EquippedTime += Longer.Period;
        if (Rand(1, 100) > LossPercent) Basic += First.Credits;
        if (Rand(1, 100) > LossPercent) Equipped += Longer.Credits;

        // Save from zero for each bag independently. A failed escape costs the trip.
        int Balance = 0, Bag = Trade::Bica;
        double Elapsed = 0;
        for (int Attempt = 1; Bag <= Trade::Calafate; ++Attempt)
        {
            assert(Attempt <= 100);
            const Trip RunToDock = StarterTrip();
            if (Rand(1, 100) > LossPercent) Balance += RunToDock.Credits;
            while (Bag <= Trade::Calafate && Balance >= Trade::Price[Bag])
            {
                Trade::Kit Buyer;
                Buyer.Credits = Balance;
                assert(Trade::Order(Buyer, Bag, 0) == Trade::Ok);
                assert(Buyer.Credits == Balance - Trade::Price[Bag] && Buyer.Pack == Bag);
                Trips[Bag] += Attempt;
                Minutes[Bag] += (Elapsed + RunToDock.Seconds + Purchase) / 60.;
                ++Bag;
            }
            Elapsed += RunToDock.Period;
        }
    }
    const double NewRate = 3600.*Basic/BasicTime, EquippedRate = 3600.*Equipped/EquippedTime;
    std::printf("mean_loop_seconds starter=%.2f equipped=%.2f\n", BasicTime/N, EquippedTime/N);
    std::printf("loss=%d%% starter_net_per_hour=%.2f equipped_net_per_hour=%.2f\n", LossPercent, NewRate, EquippedRate);
    assert(NewRate >= 12000 && NewRate <= 18000 && EquippedRate >= 25000 && EquippedRate <= 35000);
    for (int Bag = Trade::Bica; Bag <= Trade::Calafate; ++Bag)
        std::printf("bag=%d price=%d mean_trips=%.2f mean_minutes=%.2f\n",
                    Bag, Trade::Price[Bag], Trips[Bag]/N, Minutes[Bag]/N);
}
}

int main()
{
    using namespace Economy;
    Contracts();
    std::puts("id name             mean lower10 upper10 cells walk_s trip_s  cr/min empty");
    for (int Id = 0; Id < TierOneCount; ++Id) Survey(Id);
    TestTrips();
    std::printf("PASS sites=%d rolls_each=%d seed=%d\n", TierOneCount, N, Seed);
}
