#pragma once

#include "CoreMinimal.h"

class AShadyportCharacter;

// One ray for the displayed frame. Reach is measured separately from the pawn.
struct FShadyportInteractionRay
{
    explicit FShadyportInteractionRay(const AShadyportCharacter& Runner);
    FVector Origin, Direction;
    static constexpr double Margin=6.;
    static constexpr double Depth=2000.;
    double Score(const FVector& Centre,const FVector& Extent,const FQuat& Rotation=FQuat::Identity) const;
};
