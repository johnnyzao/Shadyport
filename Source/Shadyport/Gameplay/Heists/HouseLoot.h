#pragma once

#include "HouseRules.h"
#include "../ShadyportTradeRules.h"

namespace BahiaHeists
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
        case 1: // Wardrobe. Three distinct stacks even after inventory merging.
            Put(Rand(1, 5) <= 4 ? Silk : ShadyportTrade::Pills, 1);
            Put(Cash, Rand(50, 150));
            if (Rand(0, 1)) Put(PistolAmmo, Rand(6, 12));
            else Put(ShadyportTrade::Fonte, 1);
            break;
        case 2: // Small safe
            Put(Cash, Rand(250, 550));
            if (Rand(1, 5) == 1) Put(Watch, 1);
            break;
        }
    }
}
