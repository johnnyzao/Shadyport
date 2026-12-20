#pragma once

#include "CoreMinimal.h"

class AShadyportCharacter;
class USkeletalMesh;
class USkeletalMeshComponent;
struct FReferenceSkeleton;

namespace ShadyportCashCadence
{
    constexpr double Duration=2.52;
    constexpr double Take=.22+.56*(1.-.73);
    constexpr double Stowed=104.5/151.;

    // Normalised time shared by the body, stack and worn bag. Negative outside a withdrawal.
    struct FGripSurface
    {
        struct FInfluence { int32 Bone; FVector Local; double Weight; };
        struct FVertex { int32 First,Count; };
        TWeakObjectPtr<const USkeletalMesh> Source;
        TArray<FInfluence> Influences;
        TArray<FVertex> Vertices;
        FVector Correction(const USkeletalMeshComponent& Worn,const FReferenceSkeleton& Ref,
            TArrayView<FTransform> Pose,const FTransform& Box,double Height);
    };
    double Phase(const AShadyportCharacter& Runner);
    FTransform Bundle(double T);
    FTransform Duffel(double T);
    double Blend(double T);
    void Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,double T,double Floor);
}
