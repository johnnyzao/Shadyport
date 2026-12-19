#pragma once

#include "CoreMinimal.h"

namespace ShadyportWeaponAudio
{
    inline constexpr const TCHAR* PolpaImpacts[][2]={
        {TEXT("Polpa_body_0"),TEXT("Polpa_body_1")},
        {TEXT("Polpa_head_0"),TEXT("Polpa_head_1")}
    };

    inline constexpr const TCHAR* PolpaReloads[]={
        TEXT("Polpa_reload0"),TEXT("Polpa_reload1"),TEXT("Polpa_reload2"),TEXT("Polpa_reload3"),
        TEXT("Polpa_reload4"),TEXT("Polpa_reload5"),TEXT("Polpa_reload6"),
        TEXT("Polpa_reload2_empty"),TEXT("Polpa_reload6_empty")
    };

    inline int32 ReloadSlot(int32 Design,bool bEmpty)
    {
        if (bEmpty && Design==2) return 7;
        if (bEmpty && Design==6) return 8;
        return Design<7 ? Design : INDEX_NONE; // Later designs bring their own take (FDesign::Reload).
    }

    inline float ReloadAccent(int32 Design) { return Design==2 || Design==6 ? .66f : .71f; }
}
