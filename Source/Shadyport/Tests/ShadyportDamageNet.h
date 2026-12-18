#pragma once
#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
class AShadyportCharacter;
struct FShadyportDamageNet
{
    static bool Enabled();
    static void Tick(AShadyportCharacter& Runner);
    static void TickTyres(AShadyportCharacter& Runner);
    static void TickRespawn(AShadyportCharacter& Runner);
    static void ProbeRims(UWorld* World);
    static void ObserveTile(bool Blue,int Tile,double HitAt);
};
#endif
