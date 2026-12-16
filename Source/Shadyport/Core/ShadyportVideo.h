#pragma once

#include "ShadyportSettings.h"

namespace ShadyportVideo
{
    void Initialize();
    float HudScale();
    const TCHAR* Label(EShadyportSetting Setting);
    FString Text(EShadyportSetting Setting);
    bool AtLimit(EShadyportSetting Setting,int32 Direction);
    bool Enabled(EShadyportSetting Setting);
    bool Step(EShadyportSetting Setting,int32 Direction);
}
