#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "FugaLocomotion.generated.h"

UENUM()
enum class EFugaLowMove : uint8
{
    None, SlideFront, SlideLeft, SlideRight
};

USTRUCT()
struct FFugaLowMove
{
    GENERATED_BODY()

    UPROPERTY() EFugaLowMove Kind=EFugaLowMove::None;
    UPROPERTY() double Start=0;
    UPROPERTY() uint16 Request=0;
};

namespace FugaLocomotion
{
    inline constexpr float CrouchHalfHeight=59.f;
    inline constexpr float CrouchSpeed=300.f;
    inline constexpr float SlideSeconds=.54f;

    inline bool IsSlide(EFugaLowMove Move)
    {
        return Move==EFugaLowMove::SlideFront || Move==EFugaLowMove::SlideLeft || Move==EFugaLowMove::SlideRight;
    }

}
