#pragma once

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
class AShadyportPlayerController;
class AShadyportCharacter;

namespace ShadyportFieldProbe
{
    bool PrepareCombatKit(AShadyportPlayerController& Controller,AShadyportCharacter& Runner,int32 Choice);
    void Run(AShadyportPlayerController& Controller,const FString& Command);
}
#endif
