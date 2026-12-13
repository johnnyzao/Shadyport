#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "FugaLocomotion.generated.h"

UENUM()
enum class EFugaLowMove : uint8
{
    None, SlideFront, SlideLeft, SlideRight, Dive, Prone
};

UENUM()
enum class EFugaLowCommand : uint8
{
    Slide, Dive, Recover
};

USTRUCT()
struct FFugaLowMove
{
    GENERATED_BODY()

    UPROPERTY() EFugaLowMove Kind=EFugaLowMove::None;
    UPROPERTY() double Start=0;
    UPROPERTY() FVector_NetQuantizeNormal Direction=FVector::ZeroVector;
    UPROPERTY() uint16 Request=0;
};

namespace FugaLocomotion
{
    inline constexpr float CrouchHalfHeight=59.f;
    inline constexpr float ProneHalfHeight=40.f;
    inline constexpr float CrouchSpeed=300.f;
    inline constexpr float CrawlSpeed=125.f;
    inline constexpr float SlideSeconds=.54f;
    inline constexpr float DiveSeconds=.60f;

    inline bool IsSlide(EFugaLowMove Move)
    {
        return Move==EFugaLowMove::SlideFront || Move==EFugaLowMove::SlideLeft || Move==EFugaLowMove::SlideRight;
    }

    inline bool IsFlat(EFugaLowMove Move)
    {
        return Move==EFugaLowMove::Dive || Move==EFugaLowMove::Prone;
    }
}
