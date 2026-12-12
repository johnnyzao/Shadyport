#pragma once

#include "CoreMinimal.h"

class AFugaCharacter;
class APlayerController;

namespace FugaPings
{
    inline constexpr double Lifetime = 20.0;

    struct FMarker
    {
        FVector Point = FVector::ZeroVector;
        FString Author;
        int32 AuthorId = INDEX_NONE;
        double ExpiresAt = 0.0;
        bool bOwn = false;
    };

    bool Aim(AFugaCharacter& Player, const APlayerController& Controller);
    bool Mark(AFugaCharacter& Player, const FVector& WorldPoint);
    bool AreAllies(const AFugaCharacter& Observer, const AFugaCharacter& Other);
    TArray<FMarker> Active(const AFugaCharacter& Player);
}
