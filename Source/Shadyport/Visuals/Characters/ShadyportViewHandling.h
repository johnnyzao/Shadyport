#pragma once

#include "ShadyportEstaleiro.h"

namespace ShadyportViewHandling
{
    struct FProfile
    {
        float ReadyDrop, ReadyRoll, RunDrop, RunPitch, SlideRoll, ReloadDip, RecoilPitch;
    };

    // Viewmodel offsets in Unreal units and degrees. The sight and hand socket
    // keep their approved transforms as the view approaches full aim.
    inline constexpr FProfile Profiles[]={
        { .0f, .0f, 4.0f,  8.f, 11.f, 2.0f, 4.0f }, // Vaga
        { .7f, 1.8f, 2.5f, 11.f,  7.f, 1.4f, 3.2f }, // Brasa
        { .5f,-1.3f, 5.2f,  6.f, 14.f, 3.1f, 5.4f }, // Salina
        { .3f,-1.8f, 5.7f,  5.f, 15.f, 2.8f, 5.1f }, // Falésia
        { .1f, 1.1f, 4.2f,  8.f, 12.f, 2.3f, 4.4f }, // Duna
        { .8f, 2.4f, 2.9f, 10.f,  9.f, 1.5f, 3.0f }, // Norte
        { .9f,-2.1f, 6.1f,  5.f, 16.f, 3.4f, 5.2f }, // Basalto
    };
    static_assert(UE_ARRAY_COUNT(Profiles)==Estaleiro::Count);
}
