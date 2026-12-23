#pragma once

#include "CoreMinimal.h"

namespace ShadyportMenu
{
    // In the order of the bar. TestZone is temporarily a destination of the world map (22 December 2026) and is not here.
    enum ERow : int32 { Map, Phone, File, Shelf, Outfit, Guild, Premium, Settings, Quit, Count };

    constexpr const TCHAR* Names[Count] = {
        TEXT("PLAY"), TEXT("PHONE"), TEXT("POLICE FILE"), TEXT("SHELF"), TEXT("WARDROBE"), TEXT("GUILD"), TEXT("STORE"), TEXT("SETTINGS"), TEXT("QUIT")
    };

    // Left edge of the pages that open from the menu, and edges of what else lies on the picture.
    constexpr float Left = 76, Edge = 64, Right = 1216;
    // One centred line at the top, approved on 22 December 2026. The room stays clear below it.
    // Nominal sizes: the condensed face is drawn 12 % larger.
    constexpr float BarMiddle = 26.5f, BarReach = 21, BarGap = 25, FirstPx = 25, RowPx = 16.1f;
    // The finished name of the opening rests in the lower left corner.
    constexpr float NameLeft = 38.4f, NameMiddle = 675.5f, NameWide = 230;
}
