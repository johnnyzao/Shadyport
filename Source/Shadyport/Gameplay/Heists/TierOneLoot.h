#pragma once

#include "HouseLoot.h"
#include "TierOne.h"

namespace BayHeists
{
    // One call per stocked box. Fill decides vacancy once for the whole house.
    // Rand includes both endpoints. Put receives a complete stack, never a payout.
    template<class Random, class Add>
    void RollTierOne(int SiteId, int Box, Random Rand, Add Put)
    {
        if (SiteId < 0 || SiteId >= TierOneCount || Box < 0 || Box >= BoxCount(SiteId)) return;
        constexpr int Silk = 64, Watch = 65, Cash = 67, PistolAmmo = 80;

        if (SiteId < 6)
        {
            if (SiteId == 0 || Box != 0)
            {
                RollHouse(Box, Rand, Put);
                return;
            }
            // H2-H6 average 1,310 when stocked, 1,201 including 1/12 vacant visits.
            Put(PickKind, Rand(1, 2));
            Put(Cash, Rand(190, 330));
            if (Rand(1, 10) <= 3) Put(FirstSafeKey + Rand(0, 2), 1);
            if (Rand(1, 10) == 1) Put(MedicalPass, 1);
            return;
        }

        if (SiteId < 11)
        {
            const bool Store = SiteId < 9;
            if (Box == 0)
            {
                Put(Cash, Rand(600, 700));
            }
            else if (Box == 1)
            {
                bool bAny = false;
                if (Rand(0, 1)) { Put(Silk, 1); bAny = true; }
                // Tools are accessible before the locked box, including at the pump.
                if (Rand(1, 3) == 1)
                {
                    if (Store) Put(PickKind, Rand(1, 3));
                    else Put(CrowbarKind, 1);
                    bAny = true;
                }
                // The canteen and the tin left the game. The box still never opens empty, and painkillers add no credit value.
                if (!bAny) Put(ShadyportTrade::Pills, 1);
            }
            else if (Store)
            {
                Put(Cash, Rand(285, 585));
                if (Rand(1, 5) == 1) Put(Watch, 1);
            }
            else
            {
                Put(Cash, Rand(300, 550));
                Put(ShadyportTrade::RepairKit, 1);
                if (Rand(0, 1)) Put(PistolAmmo, Rand(6, 18));
            }
            return;
        }

        if (SiteId < 15)
        {
            Put(Cash, Rand(750, 1050));
            return;
        }

        Put(Cash, Rand(300, 900));
        if (Rand(0, 1)) Put(PistolAmmo, Rand(6, 18));
        else Put(ShadyportTrade::Pills, Rand(1, 3));
        if (Rand(1, 4) == 1) Put(PickKind, Rand(1, 2));
        if (Rand(1, 5) == 1) Put(CrowbarKind, 1);
    }
}
