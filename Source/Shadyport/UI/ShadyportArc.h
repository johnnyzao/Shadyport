#pragma once

#include "CoreMinimal.h"

enum class EShadyportCue : uint8 { Steps, Car, Motorcycle, Gunfire, Frag, Flash, Smoke, Gas, Explosion,
    Glass, Door, Drawer, Crash, Tyre, Count };

struct FShadyportArc
{
    TWeakObjectPtr<const AActor> Source;
    EShadyportCue Kind;
    FVector Point;
    double Start, Last;
    float Range;

    static void Emit(const AActor& Source, EShadyportCue Kind, FVector Point, float Range);
};
