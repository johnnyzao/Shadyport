#pragma once

#include "CoreMinimal.h"

struct FReferenceSkeleton;

namespace ShadyportSupportGrip
{
    // Closes the left hand round the handguard of Design held at Weapon (component space) on any body.
    // bRight closes the right hand instead, for a weapon held on the left shoulder. Weight 0..1. False when the design has no handguard grip.
    bool Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FTransform& Weapon,int32 Design,double Weight,bool bRight=false);
    // Takes the right fist off the grip to a bolt knob at Knob (model space), rolled over by Roll degrees.
    // Weapon is where the model is; Fist is where the right hand would hold that model (both in component space).
    void Bolt(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FTransform& Weapon,const FTransform& Fist,
        const FVector& Knob,double Roll,double Weight);
}
