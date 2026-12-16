#pragma once

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
class AShadyportPlayerController;

namespace ShadyportFieldProbe
{
    void Run(AShadyportPlayerController& Controller,const FString& Command);
}
#endif
