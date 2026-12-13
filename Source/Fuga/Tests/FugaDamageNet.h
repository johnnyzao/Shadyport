#pragma once
#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
class AFugaCharacter;
struct FFugaDamageNet
{
    static bool Enabled();
    static void Tick(AFugaCharacter& Runner);
    static void ObserveTile(bool Mare,int Tile,double HitAt);
};
#endif
