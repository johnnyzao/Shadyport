#pragma once

#include "HouseRules.h"
#include "../ShadyportTradeRules.h"

namespace BayHeists
{
    // Called once per container on server refill. Rand includes both endpoints.
    template<class Random, class Add>
    void RollHouse(int Index, Random Rand, Add Put)
    {
        // ShadyportFieldGrid kinds, kept local so the roll needs no Unreal headers.
        constexpr int Silk = 64, Watch = 65, Cash = 67, PistolAmmo = 80;

        switch (Index)
        {
        case 0: // Drawers. A fresh house can be cleared without bringing a pick.
            Put(PickKind, 1);
            Put(Cash, Rand(75, 225));
            break;
        case 1: // Wardrobe. At least two distinct stacks even after inventory merging.
            Put(Rand(1, 5) == 1 ? Silk : ShadyportTrade::Pills, 1);
            Put(Cash, Rand(30, 90));
            if (Rand(0, 1)) Put(PistolAmmo, Rand(6, 12));
            break;
        case 2: // Small safe. The best of the house.
            Put(Cash, Rand(200, 500));
            if (Rand(1, 5) <= 4) Put(Silk, 1);
            if (Rand(1, 5) == 1) Put(Watch, 1);
            break;
        }
    }
}
