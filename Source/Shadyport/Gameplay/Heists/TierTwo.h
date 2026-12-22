#pragma once

#include "TierOne.h"
#include "../ShadyportTradeRules.h"

namespace BayHeists
{
    inline constexpr int DrillKind = 106, PolicePass = 107, BankPass = 108;

    // Rarity follows ShadyportFieldGrid::ERarity (Uncommon through Legendary).
    // Silk and watches keep their original kinds and ShadyportTrade::Goods prices.
    struct Valuable
    {
        int Kind;
        const char* Name;
        int Credits, Width, Height, Rarity;
    };

    // Mark translatable literals for Tests/languages.py while keeping plain char
    // names for both the standalone simulation and the server's UTF-8 conversion.
    constexpr const char* HEIST_TEXT(const char* English) { return English; }

    inline constexpr Valuable Valuables[] = {
        {110, HEIST_TEXT("Silver cutlery"),    240, 2, 1, 1},
        {111, HEIST_TEXT("Portable radio"),    400, 1, 1, 1},
        {112, HEIST_TEXT("Bottle of liquor"),  160, 1, 2, 1},
        {113, HEIST_TEXT("Tobacco"),           100, 1, 1, 1},
        {114, HEIST_TEXT("Perfume"),           300, 1, 1, 1},
        {115, HEIST_TEXT("Mobile phone"),      650, 1, 1, 2},
        {116, HEIST_TEXT("Digital camera"),    700, 2, 1, 2},
        {117, HEIST_TEXT("Ring"),              550, 1, 1, 2},
        {118, HEIST_TEXT("Game console"),      800, 2, 1, 2},
        {119, HEIST_TEXT("Medicine box"),      550, 2, 1, 2},
        {120, HEIST_TEXT("Necklace"),         1250, 1, 1, 3},
        {121, HEIST_TEXT("Laptop"),           2200, 2, 1, 3},
        {122, HEIST_TEXT("Antique coins"),    1250, 1, 1, 3},
        {123, HEIST_TEXT("Surgical supplies"), 1800, 2, 2, 3},
        {124, HEIST_TEXT("Documents"),        1000, 1, 1, 3},
        {125, HEIST_TEXT("Diamonds"),         3000, 1, 1, 4},
        {126, HEIST_TEXT("Painting"),         4200, 3, 2, 4},
        {127, HEIST_TEXT("Statuette"),        3200, 2, 2, 4},
        {128, HEIST_TEXT("Server"),           5000, 3, 2, 4},
        {129, HEIST_TEXT("Antibiotics crate"), 3600, 2, 2, 4},
        {130, HEIST_TEXT("Gold bar"),         6000, 2, 1, 5},
        {131, HEIST_TEXT("Antique violin"),   9000, 3, 2, 5}
    };

    constexpr const Valuable* FindValuable(int Kind)
    {
        return Kind >= 110 && Kind <= 131 ? &Valuables[Kind - 110] : nullptr;
    }

    constexpr Site TierTwoDefinition(int Id)
    {
        if (Id >= 25 && Id <= 27) return {Id, 2, 3500, 900, HEIST_TEXT("Townhouse")};
        if (Id == 28) return {Id, 2, 2500, 600, HEIST_TEXT("Fabric Shop")};
        if (Id == 29) return {Id, 2, 3800, 720, HEIST_TEXT("Electronics Store")};
        if (Id == 30) return {Id, 2, 4000, 900, HEIST_TEXT("Pawn Shop")};
        return {-1, 0, 0, 0, ""};
    }

    constexpr int TierTwoBoxCount(int Id)
    {
        return Id < 25 || Id > 30 ? 0 : Id <= 27 ? 4 : 3;
    }

    // Model indices in the shared interior kit. Panel and camera server are
    // controls with no inventory. The wall safe occupies the bookcase point.
    struct TierTwoFixture { int Model, Cells; double Seconds; int Tool; };
    inline constexpr TierTwoFixture TierTwoFixtures[][4] = {
        {{16,4,1.5,PickKind}, {6,6,5,PickKind}, {2,8,1.5,0}, {31,0,3,0}},
        {{9,2,3,0}, {10,6,2,0}, {14,6,1.5,PickKind}},
        {{11,2,1,CrowbarKind}, {15,4,1.5,0}, {34,0,3,0}},
        {{9,2,3,0}, {11,2,1,CrowbarKind}, {20,8,30,PolicePass}}
    };

    constexpr TierTwoFixture TierTwoFixtureAt(int Id, int Index)
    {
        if (Index < 0 || Index >= TierTwoBoxCount(Id)) return {-1, 0, 0, 0};
        return TierTwoFixtures[Id <= 27 ? 0 : Id - 27][Index];
    }

    constexpr Container TierTwoBox(int Id, int Index)
    {
        const auto Spec = TierTwoFixtureAt(Id, Index);
        if (Spec.Model < 0) return {-1, -1, 0, 0, 0};
        return {Index, Id, Spec.Cells, Spec.Seconds, Spec.Tool};
    }

    constexpr int TierTwoModel(int Id, int Index)
    {
        return TierTwoFixtureAt(Id, Index).Model;
    }

    // The best items sit where people lock things up: safes, lockers, displays and gun cabinets. Unlocked drawers
    // and cupboards give one about once in twenty.
    // One call per container at server refill. Rand includes both endpoints.
    // Put receives whole stacks, including supplies with no resale value.
    template<class Random, class Add>
    void RollTierTwo(int SiteId, int Box, Random Rand, Add Put)
    {
        if (!TierTwoBox(SiteId, Box).Cells) return;
        constexpr int Silk = 64, Watch = 65, Cash = 67, PistolAmmo = 80;
        constexpr int Radio = 111, Perfume = 114, Phone = 115, Camera = 116, Ring = 117;
        constexpr int Console = 118, Necklace = 120, Laptop = 121, Coins = 122;
        constexpr int Documents = 124, Diamonds = 125, GoldBar = 130;

        if (SiteId <= 27)
        {
            if (Box == 0)
            {
                Put(Cash, Rand(200, 400));
                if (Rand(1, 4) == 1) Put(Documents, 1);
                if (Rand(1, 4) == 1) Put(PickKind, Rand(1, 2));
            }
            else if (Box == 1)
            {
                Put(Cash, Rand(360, 720));
                Put(Rand(0, 1) ? Watch : Coins, 1);
                Put(Rand(0, 1) ? Ring : Necklace, 1);
                if (Rand(1, 4) == 1) Put(Documents, 1);
                if (Rand(1, 10) == 1) Put(BankPass, 1);
            }
            else
            {
                Put(Rand(1, 3) == 1 ? Perfume : ShadyportTrade::Pills, 1);
                if (Rand(1, 20) == 1) Put(Necklace, 1);
            }
        }
        else if (SiteId == 28)
        {
            if (Box == 0) Put(Cash, Rand(450, 750));
            else if (Box == 1)
            {
                Put(Silk, 1);
                if (Rand(0, 1)) Put(Perfume, 1);
            }
            else
            {
                Put(Silk, 1);
                Put(Cash, Rand(200, 500));
                if (Rand(0, 1)) Put(Documents, 1);
                else if (Rand(1, 5) == 1) Put(DrillKind, 1);
            }
        }
        else if (SiteId == 29)
        {
            if (Box == 0) Put(Laptop, 1);
            else
            {
                // The phone stays here: Inside Job asks for it.
                Put(Phone, 1);
                Put(Rand(0, 1) ? Camera : Console, 1);
                if (Rand(0, 1)) Put(Radio, 1);
            }
        }
        else if (Box == 0) Put(Cash, Rand(600, 1000));
        else if (Box == 1)
        {
            // Only lots fitting a two-cell display. All five rarities are possible.
            const int Lot = Rand(1, 100);
            if (Lot <= 40) Put(Watch, 1);
            else if (Lot <= 80) Put(Rand(110, 119), 1);
            else Put(Lot <= 95 ? Diamonds : GoldBar, 1);
        }
        else
        {
            constexpr int PX9S = 33, DesertHawk = 40;
            Put(Cash, Rand(1400, 2400));
            Put(PistolAmmo, Rand(6, 24));
            if (Rand(1, 5) == 1) Put(DrillKind, 1);
            if (Rand(1, 50) == 1) Put(Rand(0, 1) ? PX9S : DesertHawk, 1);
        }
    }
}
