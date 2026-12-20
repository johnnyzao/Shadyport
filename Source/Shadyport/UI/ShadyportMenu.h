#pragma once

#include "CoreMinimal.h"
#include "ShadyportTambor.h"

namespace ShadyportMenu
{
    enum ERow : int32 { Map, Guild, Outfit, Lab, Alpha, Premium, Settings, Quit, Count };

    constexpr float Left = 76;
    constexpr const TCHAR* Names[Count] = {
        TEXT("MAP"), TEXT("GUILD"), TEXT("WARDROBE"), TEXT("TEST ZONE"), TEXT("ALPHA-TESTER"), TEXT("STORE"), TEXT("SETTINGS"), TEXT("QUIT")
    };
    // The rows follow the edge of the cylinder, one for each chamber.
    constexpr float RowStep = 56, RowWidth = 380;
    inline float RowMiddle(int32 Row) { return ShadyportTambor::HubY + (Row - (Count - 1) * .5f) * RowStep; }
    inline float RowLeft(int32 Row) { return ShadyportTambor::RowLeft(RowMiddle(Row)); }

    // Alpha-Tester page: open a room, address, join it and back.
    enum EAlphaRow : int32 { Create, Endpoint, Join, Back, AlphaCount };
    constexpr float AlphaWidth = 474;
    constexpr float AlphaTop[AlphaCount] = {205, 275, 321, 391};
    constexpr float AlphaHeight[AlphaCount] = {50, 40, 50, 40};

    inline int32 Hit(FVector2D Position)
    {
        for (int32 Index = 0; Index < Count; ++Index)
        {
            const float Start = RowLeft(Index) - 12;
            if (Position.X >= Start && Position.X < Start + RowWidth &&
                FMath::Abs(Position.Y - RowMiddle(Index)) < RowStep * .5f)
                return Index;
        }
        return INDEX_NONE;
    }
}
