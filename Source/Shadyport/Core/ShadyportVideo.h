#pragma once

#include "ShadyportSettings.h"

namespace ShadyportVideo
{
    void Initialize();
    float HudScale();
    // Performance line (UI/ShadyportPerformance.h): 0 off, 1 only the FPS, 2 every reading.
    int32 Statistics();
    const TCHAR* Label(EShadyportSetting Setting);
    FString Text(EShadyportSetting Setting);
    bool AtLimit(EShadyportSetting Setting,int32 Direction);
    bool Enabled(EShadyportSetting Setting);
    // Position of the value on its list and the last position. INDEX_NONE when the quality levels are mixed.
    void Range(EShadyportSetting Setting,int32& Index,int32& Last);
    bool Step(EShadyportSetting Setting,int32 Direction);
}
