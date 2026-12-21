#pragma once
#include "CoreMinimal.h"

class USkeletalMesh;
class AShadyportCharacter;

namespace ShadyportMedkit
{
    enum class EAction : uint8 { Kit, Plate, Pills };
    // Recorded upper body over the locomotion. False leaves the pose to the original gesture.
    bool Apply(const USkeletalMesh& Mesh,TArrayView<FTransform> Pose,EAction Action,double Phase,double Speed);
    bool PlateClip();
    // Ombro, the default medkit. It puts the weapon away and draws it again, like Palma.
    bool KitShoulder();
    // World transform of the plate's centre. Seated: it has left the hand and follows the chest.
    bool PlacePlate(const AShadyportCharacter& Owner,double Phase,FTransform& Centre,bool& Seated);
    bool Props(AShadyportCharacter& Owner,bool Active,double Phase);
    // Lançado, the Painkillers: bottle and hinged cap in the hand, and the tablet tossed to the mouth.
    bool PillProps(AShadyportCharacter& Owner,bool Active,double Phase);
}
