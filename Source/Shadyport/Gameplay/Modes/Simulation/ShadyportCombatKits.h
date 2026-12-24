#pragma once

#include "ShadyportFieldGrid.h"
#include "ShadyportTradeRules.h"

namespace ShadyportCombatKits
{
    struct FPair { int32 Primary, Sidearm; };
    // Keep existing indices stable when carrying a selection into a TestZone room.
    inline constexpr FPair Choices[]={{0,1},{4,1},{5,8},{7,8},{2,8},{6,8},{3,1}};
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
    // Team list of a room: the four teams, Solo and Continue.
    inline constexpr int32 TeamRows=6, ContinueRow=TeamRows-1;
    inline constexpr float TeamTop=(56-Pitch*TeamRows-12)*.5f;
    inline int32 Hit(FVector2D Point,bool Teams=false)
    {
        if (Point.X<Left || Point.X>=Left+Width) return INDEX_NONE;
        const float Start=Teams ? TeamTop : Top;
        for (int32 I=0;I<(Teams ? TeamRows : Count);++I)
            if (Point.Y>=Start+Pitch*I && Point.Y<Start+Pitch*I+Height) return I;
        return INDEX_NONE;
    }
}
