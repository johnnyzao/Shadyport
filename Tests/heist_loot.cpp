#include "HouseLoot.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <numeric>
#include <random>

using namespace BahiaHeists;
static_assert(PickKind == 100 && Furniture[2].RequiredItem == PickKind);
static_assert(ShadyportTrade::Fonte == 14 && ShadyportTrade::Pills == 21);

struct Box
{
    int Count[101]{};
    int Stacks = 0, Cells = 0;

    void Add(int Kind, int Units)
    {
        assert(Kind >= 0 && Kind <= 100 && Units > 0 && Count[Kind] == 0);
        switch (Kind)
        {
        case 14: case 21: case 64: case 65: case 100: assert(Units == 1); break;
        case 67: assert(Units <= 50000); break;
        case 80: assert(Units >= 6 && Units <= 12); break;
        default: assert(false);
        }
        Count[Kind] = Units;
        ++Stacks;
        Cells += Kind == 65 ? 2 : 1;
    }

    int Value() const
    {
        return Count[67] + ShadyportTrade::Goods{Count[64], Count[65]}.Value();
    }
};

template<class Random>
Box Roll(int Index, Random Rand)
{
    Box B;
    RollHouse(Index, Rand, [&](int Kind, int Units) { B.Add(Kind, Units); });
    assert(B.Cells <= Furniture[Index].Cells);
    const int Cash = B.Count[67];
    if (Index == 0)
    {
        assert(B.Stacks == 2 && B.Count[100] && Cash >= 75 && Cash <= 225);
    }
    if (Index == 1)
    {
        assert(B.Stacks >= 3 && Cash >= 50 && Cash <= 150);
        assert(B.Count[64] + B.Count[21] == 1);
        assert((B.Count[14] != 0) != (B.Count[80] != 0));
    }
    if (Index == 2)
    {
        assert(B.Stacks == 1 + B.Count[65] && Cash >= 250 && Cash <= 550);
    }
    return B;
}

int main()
{
    for (int Invalid : {-1, 3, 100})
        RollHouse(Invalid, [](int, int) { assert(false); return 0; }, [](int, int) { assert(false); });

    auto Low = [](int A, int) { return A; };
    auto High = [](int, int B) { return B; };
    assert(Roll(0, Low).Value() == 75 && Roll(0, High).Value() == 225);
    assert(Roll(1, Low).Value() == 500 && Roll(1, High).Value() == 150);
    assert(Roll(1, High).Count[80] == 12);
    assert(Roll(2, Low).Value() == 1200 && Roll(2, High).Value() == 550);

    constexpr int N = 10000;
    std::mt19937 Engine(1219);
    auto Rand = [&](int A, int B) {
        assert(A <= B);
        return std::uniform_int_distribution<int>(A, B)(Engine);
    };
    std::array<int, N> Values{};
    int Silk = 0, Watches = 0, Ammo = 0, Cells = 0;
    for (int& Value : Values)
    {
        const Box D = Roll(0, Rand), W = Roll(1, Rand), S = Roll(2, Rand);
        Value = D.Value() + W.Value() + S.Value();
        Silk += W.Count[64];
        Watches += S.Count[65];
        Ammo += W.Count[80] > 0;
        Cells += D.Cells + W.Cells + S.Cells;
    }
    std::sort(Values.begin(), Values.end());
    const double Mean = std::accumulate(Values.begin(), Values.end(), 0.0) / N;
    const double Bottom = std::accumulate(Values.begin(), Values.begin() + N/10, 0.0) / (N/10);
    const double Top = std::accumulate(Values.end() - N/10, Values.end(), 0.0) / (N/10);
    assert(Mean >= HouseSpec.MeanCredits * .98 && Mean <= HouseSpec.MeanCredits * 1.02);
    assert(Silk >= 7800 && Silk <= 8200 && Watches >= 1800 && Watches <= 2200);
    assert(Ammo >= 4800 && Ammo <= 5200);
    // Trial route, from entrance 08 via H1 to Exchange. Travel assumptions are not telemetry.
    constexpr double TravelMetres = (236.24 + 786.83) * 1.25;
    constexpr double MetresPerSecond = 5., InteractionOverhead = 20.;
    double Seconds = TravelMetres / MetresPerSecond + InteractionOverhead;
    for (const auto& Entry : Furniture) Seconds += Entry.OpenSeconds;
    std::printf("trial_seconds=%.2f gross_per_minute=%.2f\n", Seconds, 60.*Mean/Seconds);
    for (int Bag=ShadyportTrade::Bica; Bag<=ShadyportTrade::Calafate; ++Bag)
    {
        int Trips=0;
        for (int Run=0; Run<1000; ++Run)
        {
            int Credits=0;
            while (Credits<ShadyportTrade::Price[Bag])
            {
                Credits+=Values[Rand(0,N-1)];
                ++Trips;
            }
        }
        std::printf("bag=%d price=%d mean_minutes=%.2f\n",Bag,ShadyportTrade::Price[Bag],Trips*Seconds/60000.);
    }
    std::printf("PASS houses=%d seed=1219 target=%d mean=%.2f bottom10=%.2f top10=%.2f "
                "min=%d max=%d mean_cells=%.3f silk=%d watch=%d pistol_ammo=%d\n",
                N, HouseSpec.MeanCredits, Mean, Bottom, Top, Values.front(), Values.back(),
                double(Cells)/N, Silk, Watches, Ammo);
}
