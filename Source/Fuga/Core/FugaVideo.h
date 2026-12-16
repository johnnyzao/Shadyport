#pragma once

#include "FugaSettings.h"

namespace FugaVideo
{
    void Initialize();
    float HudScale();
    const TCHAR* Label(EFugaSetting Setting);
    FString Text(EFugaSetting Setting);
    bool AtLimit(EFugaSetting Setting,int32 Direction);
    bool Enabled(EFugaSetting Setting);
    bool Step(EFugaSetting Setting,int32 Direction);
}
