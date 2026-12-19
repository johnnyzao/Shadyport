#pragma once
#include "CoreMinimal.h"

class USkeletalMesh;
class AShadyportCharacter;

namespace ShadyportMedkit
{
    bool Apply(const USkeletalMesh& Mesh,TArrayView<FTransform> Pose,double Phase,double Speed);
    bool Props(AShadyportCharacter& Owner,bool Active,double Phase);
}
