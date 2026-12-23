#pragma once

#include "CoreMinimal.h"

class AShadyportCharacter;
class USkeletalMesh;
class UStaticMeshComponent;

// The pick and the tension wrench on a locked piece of loot. The server says when and where (UnlockStart, UnlockEnd,
// UnlockAt); every machine keeps its own copy of the gesture.
struct FShadyportUnlock
{
    // The stow starts at Start, after the short step back that a body against the piece needs first. The wait began at Begin.
    double Start=-1,End=0,Begin=0;
    // The replicated start this copy answers, so an interrupted gesture never starts twice.
    double Seen=0;
    // When it was let go, and the second of the clip the hands stay on while they leave.
    double Cut=-1,Held=0;
    bool bShot=false;
    // The weapon is on its way out of the hand, or the hands belong to the lock.
    bool bStow=false,bHands=false;
    // A weapon was in the hand when it began.
    bool bGun=false;
    float Weight=0.f,Low=0.f;
    // Centimetres the body steps back and the hips lean on top of it, and how much of each is in.
    float Step=0.f,Lean=0.f,StepIn=0.f,LeanIn=0.f;
    double Heard=-1,PinAt=-1;
    uint8 LastTake[3]={};
    TWeakObjectPtr<UStaticMeshComponent> Tools[3];
};

namespace ShadyportUnlock
{
    // Recorded by Tools/Atelier/BakeUnlock.mjs in Motion/Unlock.bin, from the approved study «Duas mãos».
    // The weapon leaves in Stow, the hands work, and the draw starts Return seconds before the piece opens.
    constexpr double Stow=.28,Return=.2;
    // Shorter waits have no room for the hands to arrive and leave.
    constexpr double Shortest=.95;

    void Update(AShadyportCharacter& Runner,float Dt);
    // The pose differs from the game's: the hands on the lock, or the weapon going round the side.
    bool Active(const AShadyportCharacter& Runner);
    // Over the finished pose of the game. Turned is the facing that was added to it, in degrees.
    void Apply(TArray<FTransform>& Pose,const USkeletalMesh& Mesh,AShadyportCharacter& Runner,double Turned);
}
