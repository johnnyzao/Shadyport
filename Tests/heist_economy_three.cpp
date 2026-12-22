#include "../Source/Shadyport/Gameplay/Heists/TierThree.h"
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

namespace EconomyThree
{
using namespace BayHeists;
namespace Trade = ShadyportTrade;
constexpr int N = 10000, Seed = 1222;
constexpr int Silk = 64, Watch = 65, Cash = 67, Ammo = 80, Server = 128;
static_assert(DispatchCodeKind == 109 && !FindValuable(DispatchCodeKind));
static_assert(FindValuable(Server)->Width == 3 && FindValuable(Server)->Height == 2);

std::mt19937 Engine(Seed);
int Rand(int Min, int Max)
{
    assert(Min <= Max);
    return std::uniform_int_distribution<int>(Min, Max)(Engine);
}

void Contracts()
{
    constexpr const char* Names[] = {"Hospital", "Jewelry Store", "Dock Warehouse", "Marina Yacht"};
    constexpr int Models[][6] = {{17,18,15,16,31}, {11,11,11,11,8,31}, {16,21,22,21,31}, {1,2,3,8,31}};
    constexpr int Tools[][6] = {{0,0,0,100,0}, {101,101,101,101,106,0}, {0,101,109,0,0}, {0,0,0,106,0}};
    constexpr int Sizes[][6] = {{8,4,4,4,0}, {2,2,2,2,12,0}, {4,12,30,12,0}, {2,8,4,12,0}};
    constexpr double Times[][6] = {{1.5,1.5,1.5,1.5,3}, {1,1,1,1,60,3}, {1.5,4,10,4,3}, {1.5,1.5,1.5,60,3}};
    auto Unexpected = [](int, int) { assert(false); return 0; };
    for (int Id : {-1, 0, 30, 31, 32, 33, 34, 35, 100})
    {
        const Site S = TierThreeDefinition(Id);
        const int Count = TierThreeBoxCount(Id);
        for (int B : {-1, Count, 8})
        {
            assert(TierThreeModel(Id, B) == -1 && TierThreeBox(Id, B).Id == -1 && !*TierThreeName(Id, B));
            RollTierThree(Id, B, Unexpected, Unexpected);
        }
        if (Id < 31 || Id > 34)
        {
            assert(!Count && S.Id == -1 && !S.Tier && !*S.Name);
            continue;
        }
        const int Row = Id-31;
        assert(S.Id == Id && S.Tier == 3 && std::string_view(S.Name) == Names[Row]);
        assert(Count == (Id == 32 ? 6 : 5) && S.RefillSeconds == (Id == 34 ? 1500 : 1200));
        for (int B = 0; B < Count; ++B)
        {
            const auto Box = TierThreeBox(Id, B);
            assert(Box.Id == B && Box.SiteId == Id && Box.Cells == Sizes[Row][B]);
            assert(Box.RequiredItem == Tools[Row][B] && Box.OpenSeconds == Times[Row][B]);
            assert(TierThreeModel(Id, B) == Models[Row][B] && *TierThreeName(Id, B));
            if (B == Count-1) RollTierThree(Id, B, Unexpected, Unexpected);
        }
    }
}

// FieldGrid::Traits and StackLimit for the non-catalogue kinds in these rolls.
Item Describe(int K)
{
    if (const auto* V = FindValuable(K)) return {K, V->Width, V->Height, 1, V->Credits};
    switch (K)
    {
    case Cash: return {K,1,1,50000,1};
    case Silk: return {K,1,1,1,Trade::Goods{1,0}.Value()};
    case Watch: return {K,2,1,1,Trade::Goods{0,1}.Value()};
    case Ammo: return {K,1,1,60,0};
    case Trade::Pills: case Trade::MedicKit: return {K,K == Trade::Pills ? 1 : 2,1,Trade::Stack(K),0};
    case MedicalPass: case PolicePass: case BankPass: return {K,1,1,1,0};
    case PickKind: return {K,1,1,5,0};
    case CrowbarKind: return {K,2,1,1,0};
    case DrillKind: return {K,2,2,1,0};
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

void Capacity()
{
    Grid Fragmented;
    for (int Cell = 0; Cell < 30; Cell += 2) Fragmented.Mask |= 1u << Cell;
    assert(!Fragmented.Insert(Describe(Server))); // 15 free squares, no 3x2 rectangle.
    Grid Full{4,2};
    assert(Full.Insert(Describe(129)) && Full.Insert(Describe(123)));
    assert(!Full.Insert(Describe(Cash)));
}

struct Haul
{
    int Credits = 0, Cells = 0;
    std::array<int, 133> Stacks{};
};

Haul Draw(int Id, Grid& Pack, Grid& Cargo)
{
    Haul H;
    for (int B = 0; B < TierThreeBoxCount(Id)-1; ++B)
    {
        const int Cells = TierThreeBox(Id, B).Cells;
        const int Width = Cells <= 4 ? 2 : Cells == 8 ? 4 : 6;
        Grid Stock, Compact{Width, Cells/Width};
        std::array<bool, 133> Seen{};
        int Value = 0;
        RollTierThree(Id, B, Rand, [&](int K, int Q)
        {
            assert(K > 0 && K <= 132 && K != DispatchCodeKind && !Seen[K]);
            Seen[K] = true;
            ++H.Stacks[K];
            const Item I = Describe(K);
            assert(Q > 0 && Q <= I.StackLimit);
            assert(Stock.Insert(I) && Compact.Insert(I));
            if (I.Credits)
            {
                // Reserve a separate cell even for each cash stack.
                if (K == Server)
                {
                    Grid ToCar = Pack;
                    assert(ToCar.Insert(I) && Cargo.Insert(I));
                }
                else assert(Pack.Insert(I));
                Value += Q*I.Credits;
            }
            if (K == Server) assert(Id == 33 && B == 2);
            if (K == DrillKind || K == CrowbarKind) assert(Id == 33 && B == 1);
            if (K == PolicePass || K == BankPass) assert(Id == 31 && B == 2);
            if (K == MedicalPass) assert(Id == 31 && B == 3);
        });
        assert(Value > 0 && Stock.Used <= Cells && Stock.Used == Compact.Used);
        if (Id == 31 && B == 0) assert(Seen[129] && (Seen[119] != Seen[123]));
        if (Id == 31 && B == 1) assert(Seen[119] && (Seen[Trade::Pills] != Seen[Trade::MedicKit]));
        if (Id == 32 && B < 4) assert(Seen[Watch]+Seen[117]+Seen[120] == 1);
        if (Id == 32 && B == 4) assert(Seen[125]);
        if (Id == 33 && B == 0) assert(Seen[Cash]);
        if (Id == 33 && B == 2) assert(Seen[Server] && Cargo.Used == 6);
        if (Id == 34 && B == 2) assert(Seen[112]);
        if (Id == 34 && B == 1) assert(Seen[114] && !Seen[121]);
        if (Id == 34 && B == 3) assert(Seen[125] && (Seen[126] != Seen[131]) && (Seen[121] != Seen[127]));
        H.Credits += Value;
        H.Cells += Stock.Used;
    }
    return H;
}

// XY metres from TierTwoLayout and TierThreeLayout. Same entry and walking
// estimates as heist_economy_two. A thief does not operate the police panel.
struct Point { double X, Y; };
constexpr Point Sites[] = {{-141,-95},{133,131},{-249,1033},{-30,-42.5},{-183,1087},{-210,777},
                           {-74,777},{43,43},{118,0},{-284,1137}};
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
    const Point P = Sites[Id-25];
    double Approach = Walk(Entries[0], P);
    for (Point Entry : Entries) Approach = std::min(Approach, Walk(Entry, P));
    return Approach + Walk(P, Dock);
}

double Visit(int Id)
{
    double Seconds = 20;
    if (Id <= 30)
        for (int B = 0; B < TierTwoBoxCount(Id); ++B) Seconds += TierTwoBox(Id, B).OpenSeconds;
    else
        for (int B = 0; B < TierThreeBoxCount(Id)-1; ++B) Seconds += TierThreeBox(Id, B).OpenSeconds;
    return Seconds;
}

void Survey(int Id)
{
    const Site S = TierThreeDefinition(Id);
    std::array<int, N> Values{};
    std::array<int, 133> Totals{};
    int Cells = 0, MaxPack = 0;
    for (int& Value : Values)
    {
        Grid Pack, Cargo;
        assert(Pack.Insert(Describe(Id == 31 || Id == 34 ? PickKind : CrowbarKind)));
        if (Id == 32 || Id == 34) assert(Pack.Insert(Describe(DrillKind)));
        const Haul H = Draw(Id, Pack, Cargo);
        Value = H.Credits;
        Cells += H.Cells;
        MaxPack = std::max(MaxPack, Pack.Used);
        for (int K = 0; K <= 132; ++K) Totals[K] += H.Stacks[K];
    }
    if (Id == 31)
    {
        assert(Totals[MedicalPass] && Totals[PolicePass] && Totals[BankPass] && Totals[123]);
        int MedicalValue = 0;
        for (int K : {119,123,129}) MedicalValue += Totals[K]*Describe(K).Credits;
        assert(2*MedicalValue > std::accumulate(Values.begin(), Values.end(), 0));
    }
    if (Id == 32) assert(Totals[117] && Totals[120] && Totals[Watch]);
    if (Id == 33) assert(Totals[Server] == N && Totals[DrillKind] && Totals[CrowbarKind] && Totals[Ammo]);
    if (Id == 34) assert(Totals[131] && Totals[126]);
    std::sort(Values.begin(), Values.end());
    const double Mean = std::accumulate(Values.begin(), Values.end(), 0.)/N;
    const double Low = std::accumulate(Values.begin(), Values.begin()+N/10, 0.)/(N/10);
    const double High = std::accumulate(Values.end()-N/10, Values.end(), 0.)/(N/10);
    assert(Low < Mean && Mean < High && std::abs(Mean-S.MeanCredits) <= .02*S.MeanCredits);
    const double Trip = Travel(Id)+Visit(Id)+Sale;
    const double Rate = 60.*Mean/Trip, Repeat = 60.*Mean/(S.RefillSeconds+Visit(Id));
    // The three townhouses count as one place: the nearest to an entry pays by the minute for its location.
    double Houses = 0;
    for (int J = 25; J <= 27; ++J) Houses += 20.*TierTwoDefinition(J).MeanCredits/(Travel(J)+Visit(J)+Sale);
    assert(Rate > Houses);
    for (int J = 25; J <= 30; ++J)
    {
        const Site Other = TierTwoDefinition(J);
        assert(J <= 27 || Rate > 60.*Other.MeanCredits/(Travel(J)+Visit(J)+Sale));
        assert(Repeat > 60.*Other.MeanCredits/(Other.RefillSeconds+Visit(J)));
    }
    std::printf("%2d %-15s %8.2f %8.2f %8.2f %5.2f %4d %6.1f %6.1f %7.2f %6.2f\n",
        Id, S.Name, Mean, Low, High, double(Cells)/N, MaxPack, Travel(Id), Trip, Rate, Repeat);
}

void Purchases()
{
    // Visit dispatch before the container. One drill use for the jewelry safe.
    // Reserve its replacement cost even if a spare happens to drop at the dock.
    constexpr int DrillUse = 3000/3;
    const Point Warehouse = Sites[33-25], Jewelry = Sites[32-25];
    const double Trip = Walk(Dock, Warehouse)+Visit(33)+Walk(Warehouse, Jewelry)+Visit(32)+Walk(Jewelry, Dock)+Sale;
    const double Period = std::max({Trip, double(TierThreeDefinition(33).RefillSeconds+Visit(33)),
                                    double(TierThreeDefinition(32).RefillSeconds+Visit(32))});
    const double Purchase = Walk(Dock, Market)+5.;
    double Minutes[Trade::Duffel5+1]{}, FirstProfit = 0;
    int MaxPack = 0;
    for (int Run = 0; Run < N; ++Run)
    {
        int Balance = 0, Bag = Trade::Duffel1;
        for (int Attempt = 0; Bag <= Trade::Duffel5; ++Attempt)
        {
            assert(Attempt < 100);
            Grid Pack, Cargo;
            assert(Pack.Insert(Describe(CrowbarKind)) && Pack.Insert(Describe(DrillKind)));
            const Haul Freight = Draw(33, Pack, Cargo);
            const Haul Jewels = Draw(32, Pack, Cargo);
            MaxPack = std::max(MaxPack, Pack.Used);
            if (Rand(1, 100) > 15) Balance += Freight.Credits+Jewels.Credits;
            Balance -= DrillUse;
            if (!Attempt) FirstProfit += Balance;
            // Independent savings targets, never spend the same money twice in one kit.
            while (Bag <= Trade::Duffel5 && Balance >= Trade::Price[Bag])
            {
                Trade::Kit Buyer;
                Buyer.Credits = Balance;
                assert(Trade::Order(Buyer, Bag, 0) == Trade::Ok);
                assert(Buyer.Pack == Bag && Buyer.Credits == Balance-Trade::Price[Bag]);
                Minutes[Bag++] += (Attempt*Period+Trip+Purchase)/60.;
            }
        }
    }
    const double Hourly = 3600.*FirstProfit/(N*Period);
    assert(Hourly >= 25000 && Hourly <= 35000);
    std::printf("route=33,32 trip_s=%.2f period_s=%.2f max_pack=%d cargo=6 loss=15%% drill=%d equipped_per_hour=%.2f\n",
                Trip, Period, MaxPack, DrillUse, Hourly);
    for (int Bag = Trade::Duffel1; Bag <= Trade::Duffel5; ++Bag)
        std::printf("bag=%d price=%d mean_minutes=%.2f\n", Bag, Trade::Price[Bag], Minutes[Bag]/N);
}
}

int main()
{
    using namespace EconomyThree;
    Contracts();
    Capacity();
    std::puts("id name                mean  lower10  upper10 cells pack walk_s trip_s  cr/min repeat");
    for (int Id = 31; Id <= 34; ++Id) Survey(Id);
    Purchases();
    std::printf("PASS sites=4 rolls_each=%d seed=%d\n", N, Seed);
}
