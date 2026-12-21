#pragma once

#include "CoreMinimal.h"

namespace ShadyportWeaponAudio
{
    inline constexpr const TCHAR* PulpImpacts[][2]={
        {TEXT("Pulp_body_0"),TEXT("Pulp_body_1")},
        {TEXT("Pulp_head_0"),TEXT("Pulp_head_1")}
    };

    inline constexpr const TCHAR* PulpReloads[]={
        TEXT("Pulp_reload0"),TEXT("Pulp_reload1"),TEXT("Pulp_reload2"),TEXT("Pulp_reload3"),
        TEXT("Pulp_reload4"),TEXT("Pulp_reload5"),TEXT("Pulp_reload6"),
        TEXT("Pulp_reload2_empty"),TEXT("Pulp_reload6_empty")
    };

    inline int32 ReloadSlot(int32 Design,bool bEmpty)
    {
        if (bEmpty && Design==2) return 7;
        return Design<6 ? Design : INDEX_NONE; // Later designs bring their own take (FDesign::Reload).
    }

    inline float ReloadAccent(int32 Design) { return Design==2 ? .66f : .71f; }
}
