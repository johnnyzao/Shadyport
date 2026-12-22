#pragma once

#include "TierThree.h"

namespace BayHeists
{
    constexpr Site TierFourDefinition(int Id)
    {
        // Keep the 35-minute police refill above the yacht's repeat yield.
        if (Id == 35) return {Id, 4, 18400, 2100, HEIST_TEXT("Police Station")};
        if (Id == 36) return {Id, 4, 30000, 2700, HEIST_TEXT("Bay Bank")};
        return {-1, 0, 0, 0, ""};
    }

    constexpr int TierFourBoxCount(int Id)
    {
        return Id == 35 ? 4 : Id == 36 ? 20 : 0;
    }

    struct TierFourFixture { int Model, Cells; double Seconds; int Tool; const char* Name; };
    inline constexpr TierFourFixture TierFourPanel{31, 0, 3, 0, HEIST_TEXT("Alarm panel")};
    inline constexpr TierFourFixture StationFixtures[] = {
        {19, 6, 1.5, 0, HEIST_TEXT("Evidence box")},
        {14, 6, 1.5, PickKind, HEIST_TEXT("Metal locker")},
        {20, 8, 30, PolicePass, HEIST_TEXT("Gun cabinet")},
        TierFourPanel
    };

    // The gate and drill are interaction points. Security owns both moving leaves.
    inline constexpr TierFourFixture VaultFixtures[] = {
        {31, 0, 0, 0, HEIST_TEXT("Vault gate")},
        {31, 0, 90, DrillKind, HEIST_TEXT("Vault door")},
        {25, 12, 2, 0, HEIST_TEXT("Gold cart")},
        TierFourPanel,
        {31, 0, 0, 0, HEIST_TEXT("Left")},
        {31, 0, 0, 0, HEIST_TEXT("Up")},
        {31, 0, 0, 0, HEIST_TEXT("Right")}
    };

    constexpr TierFourFixture TierFourFixtureAt(int Id, int Index)
    {
        if (Index < 0 || Index >= TierFourBoxCount(Id)) return {-1, 0, 0, 0, ""};
        if (Id == 35) return StationFixtures[Index];
        if (Index == 0) return {9, 2, 3, 0, HEIST_TEXT("Cash register")};
        if (Index <= 12) return {23, 2, 4, PickKind, HEIST_TEXT("Safe deposit box")};
        return VaultFixtures[Index - 13];
    }

    constexpr Container TierFourBox(int Id, int Index)
    {
        const auto Spec = TierFourFixtureAt(Id, Index);
        if (Spec.Model < 0) return {-1, -1, 0, 0, 0};
        return {Index, Id, Spec.Cells, Spec.Seconds, Spec.Tool};
    }

    constexpr int TierFourModel(int Id, int Index)
    {
        return TierFourFixtureAt(Id, Index).Model;
    }

    constexpr const char* TierFourName(int Id, int Index)
    {
        return TierFourFixtureAt(Id, Index).Name;
    }

    template<class Random, class Add>
    void RollTierFour(int SiteId, int Box, Random Rand, Add Put)
    {
        if (!TierFourBox(SiteId, Box).Cells) return;
        constexpr int PX9S = 33, DesertHawk = 40, Watch = 65, Cash = 67, PistolAmmo = 80;
        constexpr int Phone = 115, Ring = 117, Necklace = 120, Coins = 122;
        constexpr int Diamonds = 125, Gold = 130, Evidence = 133;
        if (SiteId == 35)
        {
            if (Box == 0)
            {
                // Three cells remain for goods seized during this session.
                Put(Evidence, 1);
                if (Rand(1, 4) == 1) Put(Diamonds, 1);
            }
            else if (Box == 1)
            {
                Put(Rand(0, 1) ? Necklace : Watch, 1);
                Put(Cash, Rand(2600, 4000));
            }
            else
            {
                Put(Cash, Rand(6000, 8000));
                Put(Diamonds, 1);
                if (Rand(1, 4) <= 3) Put(Diamonds, 1);
                Put(PistolAmmo, Rand(12, 48));
                if (Rand(1, 50) == 1) Put(Rand(0, 1) ? PX9S : DesertHawk, 1);
            }
        }
        else if (Box == 0) Put(Cash, Rand(1200, 2400));
        else if (Box <= 12)
        {
            constexpr int Lots[] = {Ring, Phone, Watch, Coins};
            Put(Lots[Rand(0, 3)], 1);
        }
        else if (Box == 15)
        {
            // Each bar must have its own item ID for split pickups and death drops.
            for (int I = 0; I < 3; ++I) Put(Gold, 1);
        }
    }
}
