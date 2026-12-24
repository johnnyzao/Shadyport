#pragma once

#include "CoreMinimal.h"

struct FReferenceSkeleton;

namespace ShadyportSupportGrip
{
    void LongGun(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FTransform& Weapon,
        int32 Design,double Weight,bool bRight,bool bRaven);
    // Fit the supporting palm around the firing hand without moving the barrel.
    void Pistol(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FTransform& Weapon,
        int32 Design,double Weight,bool bRight,bool bRaven);
    // Grips on moving parts of the GR-12, to use as Design. Weapon is then where that part took the model.
    // Shell is the R-880's cartridge between the fingertips; Weapon is then the shell itself, nose along X.
    // Mag is the AWX's magazine from below; Weapon is then the middle of the magazine. Handle is the end of its bolt, for a free right hand.
    inline constexpr int32 Drum=8, DrumHandle=9, Shell=10, Mag=11, Handle=12;
    // The same knob between shots, with the weapon on the right shoulder and on the left.
    inline constexpr int32 KnobRight=13, KnobLeft=14;
    inline constexpr bool HasHandguard(int32 Design) { return Design==0 || (Design>=2 && Design<Drum); }
    // Closes the left hand round the handguard of Design held at Weapon (component space) on any body.
    // bRight closes the right hand instead, for a weapon held on the left shoulder. Weight 0..1. False when the design has no handguard grip.
    // Back takes the grip that many centimetres towards the stock, with a sliding fore-end.
    // Away bows the way out of the hand by that many centimetres, clear of the near side.
    // Lift turns the arm that many degrees about its own length, so the forearm twists less.
    // Miss receives how far the weapon would have to come back for the arm to reach, in centimetres.
    bool Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FTransform& Weapon,int32 Design,double Weight,bool bRight=false,double Back=0.,double Away=0.,double Lift=0.,double* Miss=nullptr,bool bRaven=false);
    // Moves the hand that holds the weapon from where the shared pose has it to a stock without a pistol grip, and
    // closes its fingers there. Fist is where that hand would hold the model at Weapon (both in component space).
    void Stock(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FTransform& Weapon,const FTransform& Fist,
        double Weight,bool bRight);
    // Takes the right fist off the grip to a bolt knob at Knob (model space), rolled over by Roll degrees.
    // Weapon is where the model is; Fist is where the right hand would hold that model (both in component space).
    void Bolt(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FTransform& Weapon,const FTransform& Fist,
        const FVector& Knob,double Roll,double Weight);
    // Moves a hand by Offset (component space) as it is turned, with the elbow in its own plane.
    void Shift(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FVector& Offset,bool bRight);
}
