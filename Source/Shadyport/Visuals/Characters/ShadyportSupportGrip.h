#pragma once

#include "CoreMinimal.h"

struct FReferenceSkeleton;

namespace ShadyportSupportGrip
{
    // Closes the left hand round the handguard of Design held at Weapon (component space) on any body.
    // Weight 0..1. False when the design has no handguard grip.
    bool Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FTransform& Weapon,int32 Design,double Weight);
}
