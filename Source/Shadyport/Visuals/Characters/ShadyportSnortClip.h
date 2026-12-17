#pragma once
#include "CoreMinimal.h"

class USkeletalMesh;

// "Costas da mão" of the approved Cheirar a correr study, recorded by Tools/Atelier/BakeCheirar.cjs
// into Content/Shadyport/Motion/Cheirar.bin. An upper-body layer (spine up, neck, head, arms, fingers)
// over the run or sprint the legs keep doing, as the reload clip over Gesto 11.
namespace ShadyportSnortClip
{
    // Length of the recorded clip in seconds, 0 when it is missing or invalid.
    double Seconds();
    // Lays the clip's upper body at Time over the component-space Pose. Weight scales the whole layer.
    bool Apply(const USkeletalMesh& Mesh,TArrayView<FTransform> Pose,double Time,double Weight);
    // The bag in hand_r's frame and whether the study shows it at Time.
    bool Bag(double Time,FTransform& InHand);
    // The pinch of powder on the back of the left hand, in hand_l's frame, and whether it is shown.
    bool Powder(double Time,FVector& InHand);
}
