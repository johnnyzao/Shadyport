#pragma once

#include "ShadyportFieldGrid.h"
#include "ShadyportTradeRules.h"

namespace ShadyportCombatKits
{
    struct FPair { int32 Primary, Sidearm; };
    // Keep existing indices stable when carrying a selection into a TestZone room.
    inline constexpr FPair Choices[]={{0,1},{4,1},{5,8},{7,1},{2,8},{6,1},{3,8}};
    inline constexpr int32 Count=UE_ARRAY_COUNT(Choices);
    inline constexpr uint8 Supplies[]={ShadyportTrade::MedicKit,ShadyportTrade::Pills,ShadyportTrade::Syringe,
        ShadyportTrade::Adrenaline,ShadyportTrade::Regenerator,ShadyportTrade::Plate};
    inline int32 SupplyCount(uint8 Kind)
    {
        return ShadyportFieldGrid::StackLimit(Kind)*(Kind==ShadyportTrade::Plate ? 4 : 1);
    }

    inline int32 Reserve(int32 Design)
    {
        using namespace ShadyportFieldGrid;
        const uint8 Kind=AmmoOf(Design);
        return StackLimit(Kind)*(IsPistol(WeaponBase+Design) ? 2 : 3);
    }

    // Both input and the field inventory renderer use the same centred HUD coordinates.
    inline constexpr float Left=-345, Pitch=65, Width=690, Height=60;
    inline constexpr float ListHeight=Pitch*Count, PanelHeight=ListHeight+194;
    inline constexpr float Top=56-PanelHeight*.5f;
    inline int32 Hit(FVector2D Point)
    {
        if (Point.X<Left || Point.X>=Left+Width) return INDEX_NONE;
        for (int32 I=0;I<Count;++I)
            if (Point.Y>=Top+Pitch*I && Point.Y<Top+Pitch*I+Height) return I;
        return INDEX_NONE;
    }
}
