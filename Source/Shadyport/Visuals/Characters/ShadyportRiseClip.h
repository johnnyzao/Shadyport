#pragma once
#include "CoreMinimal.h"

class USkeletalMesh;

// "Levantar sozinho" of the approved Caído study (Cotovelos), recorded by Tools/Atelier/BakeErguer.cjs
// into Content/Shadyport/Motion/Erguer.bin. The run-over lies in its first frame and stands up with it.
namespace ShadyportRiseClip
{
    // Length of the recorded clip in seconds, 0 when it is missing or invalid.
    double Seconds();
    // Blends the clip's pose at Time (0 = lying flat) over the component-space Pose by Weight.
    bool Apply(const USkeletalMesh& Mesh,TArrayView<FTransform> Pose,double Time,double Weight);
}
