#pragma once

#include "CoreMinimal.h"

class AShadyportCharacter;
class APlayerController;

namespace ShadyportPings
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

    bool Aim(AShadyportCharacter& Player, const APlayerController& Controller);
    bool Mark(AShadyportCharacter& Player, const FVector& WorldPoint);
    bool AreAllies(const AShadyportCharacter& Observer, const AShadyportCharacter& Other);
    TArray<FMarker> Active(const AShadyportCharacter& Player);
}
