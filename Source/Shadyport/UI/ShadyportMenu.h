#pragma once

#include "CoreMinimal.h"

namespace ShadyportMenu
{
    // TestZone is temporarily a destination of the world map (22 December 2026) and has no row here.
    enum ERow : int32 { Map, Guild, Outfit, Premium, Settings, Quit, Count };

    // Left edge of the pages that open from the menu.
    constexpr float Left = 76;
    constexpr const TCHAR* Names[Count] = {
        TEXT("PLAY"), TEXT("GUILD"), TEXT("WARDROBE"), TEXT("STORE"), TEXT("SETTINGS"), TEXT("QUIT")
    };
    constexpr const TCHAR* Hints[Count] = {
        TEXT("Choose where to go"), TEXT("Your guild and your squad"), TEXT("Change your look"),
        TEXT("Finishes and outfits"), TEXT("Controls, sound and image"), TEXT("Close the game")
    };
    // Approved layout: a large first row and the others below it, all from the same edge.
    constexpr float Edge = 64, Right = 1216, RowBottom = 635, RowStep = 41.3f, FirstHeight = 75, FirstGap = 15, RowWidth = 380;
    inline float RowHeight(int32 Row) { return Row == 0 ? FirstHeight : RowStep; }
    inline float RowMiddle(int32 Row)
    {
        const float Second = RowBottom - RowStep * (Count - 1);
        return Row == 0 ? Second - FirstGap - FirstHeight * .5f : Second + RowStep * (Row - .5f);
    }

    // Seconds after the finished name of the opening at which the picture is black and the basement takes over.
    constexpr float SceneAt = .5f;

    // Balance of the store currency, top right. It opens the store.
    constexpr float WalletX = 1056, WalletY = 112, WalletW = 172, WalletH = 34;

    inline int32 Hit(FVector2D Position)
    {
        for (int32 Index = 0; Index < Count; ++Index)
            if (Position.X >= Edge - 12 && Position.X < Edge + RowWidth &&
                FMath::Abs(Position.Y - RowMiddle(Index)) < RowHeight(Index) * .5f)
                return Index;
        return INDEX_NONE;
    }
}
