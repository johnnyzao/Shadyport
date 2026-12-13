#pragma once

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
class AFugaPlayerController;

namespace FugaFieldProbe
{
    void Run(AFugaPlayerController& Controller,const FString& Command);
}
#endif
