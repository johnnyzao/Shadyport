#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "ShadyportLocomotion.generated.h"

UENUM()
enum class EShadyportLowMove : uint8
{
    None, SlideFront, SlideLeft, SlideRight
};

USTRUCT()
struct FShadyportLowMove
{
    GENERATED_BODY()

    UPROPERTY() EShadyportLowMove Kind=EShadyportLowMove::None;
    UPROPERTY() double Start=0;
    UPROPERTY() uint16 Request=0;
};

namespace ShadyportLocomotion
{
    inline constexpr float CrouchHalfHeight=59.f;
    inline constexpr float CrouchSpeed=300.f;
    inline constexpr float SlideSeconds=.54f;

    inline bool IsSlide(EShadyportLowMove Move)
    {
        return Move==EShadyportLowMove::SlideFront || Move==EShadyportLowMove::SlideLeft || Move==EShadyportLowMove::SlideRight;
    }

}
