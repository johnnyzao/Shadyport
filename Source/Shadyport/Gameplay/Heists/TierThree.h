#pragma once

#include "TierTwo.h"

namespace BayHeists
{
    // The server records knowledge of the current code, never a physical item.
    inline constexpr int DispatchCodeKind = 109;

    constexpr Site TierThreeDefinition(int Id)
    {
        // The two northern sites include the longer journey back to the dock.
        if (Id == 31) return {Id, 3,  9100, 1200, HEIST_TEXT("Hospital")};
        if (Id == 32) return {Id, 3,  8000, 1200, HEIST_TEXT("Jewelry Store")};
        if (Id == 33) return {Id, 3,  7000, 1200, HEIST_TEXT("Dock Warehouse")};
        if (Id == 34) return {Id, 3, 13200, 1500, HEIST_TEXT("Marina Yacht")};
        return {-1, 0, 0, 0, ""};
    }

    constexpr int TierThreeBoxCount(int Id)
    {
        return Id < 31 || Id > 34 ? 0 : Id == 32 ? 6 : 5;
    }

    struct TierThreeFixture { int Model, Cells; double Seconds; int Tool; const char* Name; };
    inline constexpr TierThreeFixture TierThreePanel{31, 0, 3, 0, HEIST_TEXT("Alarm panel")};
    inline constexpr TierThreeFixture TierThreeDisplay{11, 2, 1, CrowbarKind, HEIST_TEXT("Glass display")};
    inline constexpr TierThreeFixture TierThreeSafe{8, 12, 60, DrillKind, HEIST_TEXT("Large safe")};
    inline constexpr TierThreeFixture TierThreeFixtures[][6] = {
        {
            // The restricted door has already consumed the medical pass.
            {17, 8, 1.5, 0, HEIST_TEXT("Pharmacy cabinet")},
            {18, 4, 1.5, 0, HEIST_TEXT("Nursing cart")},
            {15, 4, 1.5, 0, HEIST_TEXT("Filing cabinet")},
            {16, 4, 1.5, PickKind, HEIST_TEXT("Office desk")},
            TierThreePanel
        },
        {
            TierThreeDisplay, TierThreeDisplay, TierThreeDisplay, TierThreeDisplay,
            TierThreeSafe, TierThreePanel
        },
        {
            {16, 4, 1.5, 0, HEIST_TEXT("Dispatch desk")},
            {21, 12, 4, CrowbarKind, HEIST_TEXT("Wooden crate")},
            {22, 30, 10, DispatchCodeKind, HEIST_TEXT("Shipping container")},
            {21, 12, 4, 0, HEIST_TEXT("Cargo pallet")},
            TierThreePanel
        },
        {
            {1, 2, 1.5, 0, HEIST_TEXT("Nightstand")},
            {2, 8, 1.5, 0, HEIST_TEXT("Double wardrobe")},
            {3, 4, 1.5, 0, HEIST_TEXT("Bar cabinet")},
            TierThreeSafe, TierThreePanel
        }
    };

    constexpr TierThreeFixture TierThreeFixtureAt(int Id, int Index)
    {
        if (Index < 0 || Index >= TierThreeBoxCount(Id)) return {-1, 0, 0, 0, ""};
        return TierThreeFixtures[Id - 31][Index];
    }

    constexpr Container TierThreeBox(int Id, int Index)
    {
        const auto Spec = TierThreeFixtureAt(Id, Index);
        if (Spec.Model < 0) return {-1, -1, 0, 0, 0};
        return {Index, Id, Spec.Cells, Spec.Seconds, Spec.Tool};
    }

    constexpr int TierThreeModel(int Id, int Index)
    {
        return TierThreeFixtureAt(Id, Index).Model;
    }

    constexpr const char* TierThreeName(int Id, int Index)
    {
        return TierThreeFixtureAt(Id, Index).Name;
    }

    // Server refill. Rand includes both endpoints. Put emits one whole stack.
    template<class Random, class Add>
    void RollTierThree(int SiteId, int Box, Random Rand, Add Put)
    {
        if (!TierThreeBox(SiteId, Box).Cells) return;
        constexpr int Silk = 64, Watch = 65, Cash = 67, PistolAmmo = 80;
        constexpr int Cutlery = 110, Radio = 111, Liquor = 112, Tobacco = 113, Perfume = 114;
        constexpr int Phone = 115, Camera = 116, Ring = 117, Console = 118, Medicine = 119;
        constexpr int Necklace = 120, Laptop = 121, Coins = 122, Surgery = 123, Documents = 124;
        constexpr int Diamonds = 125, Painting = 126, Statuette = 127, Server = 128;
        constexpr int Antibiotics = 129, Violin = 131;

        if (SiteId == 31)
        {
            if (Box == 0)
            {
                Put(Antibiotics, 1);
                Put(Rand(1, 10) <= 9 ? Surgery : Medicine, 1);
            }
            else if (Box == 1)
            {
                Put(Medicine, 1);
                const int Supply = Rand(0, 1) ? ShadyportTrade::Pills : ShadyportTrade::MedicKit;
                Put(Supply, Rand(1, 2));
            }
            else if (Box == 2)
            {
                Put(Cash, Rand(150, 250));
                if (Rand(1, 20) == 1) Put(Documents, 1);
                if (Rand(1, 5) == 1) Put(PolicePass, 1);
                if (Rand(1, 10) == 1) Put(BankPass, 1);
            }
            else
            {
                Put(Laptop, 1);
                Put(Cash, Rand(600, 1050));
                if (Rand(1, 4) == 1) Put(MedicalPass, 1);
            }
        }
        else if (SiteId == 32)
        {
            if (Box < 4)
            {
                const int Lot = Rand(1, 4);
                Put(Lot == 1 ? Ring : Lot == 2 ? Necklace : Watch, 1);
            }
            else
            {
                Put(Diamonds, 1);
                Put(Rand(0, 1) ? Watch : Coins, 1);
                Put(Cash, Rand(100, 300));
            }
        }
        else if (SiteId == 33)
        {
            if (Box == 0) Put(Cash, Rand(180, 580));
            else if (Box == 1)
            {
                Put(Rand(0, 1) ? Console : Radio, 1);
                if (Rand(1, 4) == 1) Put(DrillKind, 1);
                if (Rand(1, 5) == 1) Put(CrowbarKind, 1);
            }
            else if (Box == 2)
            {
                Put(Server, 1);
                Put(Rand(0, 1) ? Camera : Phone, 1);
            }
            else
            {
                Put(Rand(0, 1) ? Silk : Cutlery, 1);
                if (Rand(0, 1)) Put(PistolAmmo, Rand(6, 24));
            }
        }
        else if (Box == 0) Put(Cash, Rand(150, 450));
        else if (Box == 1)
        {
            Put(Perfume, 1);
            if (Rand(1, 20) == 1) Put(Statuette, 1);
        }
        else if (Box == 2)
        {
            Put(Liquor, 1);
            if (Rand(0, 1)) Put(Tobacco, 1);
        }
        else
        {
            Put(Rand(0, 1) ? Violin : Painting, 1);
            Put(Rand(0, 1) ? Laptop : Statuette, 1);
            Put(Diamonds, 1);
        }
    }
}
