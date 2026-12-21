#pragma once
#include "CoreMinimal.h"
#include "ShadyportLocomotion.h"

class AShadyportCharacter;
class USkeletalMesh;
struct FReferenceSkeleton;

// Sampled in the order of the approved Gesture 11 gallery.
namespace Gesture11
{
    enum EClip : int32
    {
        Idle, Walk, Run, Sprint, Back, Left, Right, Crouch, LowWalk, LowLeft, LowRight,
        FrontSlide, LeftSlide, RightSlide, Jump, Fall, Glide, StartStop, TurnLeft, TurnRight,
        DiagonalLeft, DiagonalRight, Climb, RunBack=24, Land, FullJump, RunningJump, SlotCount
    };
    // ID 23 was retired. Keep existing gallery IDs and replay commands stable.
    inline constexpr int32 Count=SlotCount-1;
    inline constexpr bool IsClip(int32 Id) { return Id>=0 && Id<SlotCount && Id!=23; }
}

struct FShadyportMotionPlayer
{
    // Facing is the visible yaw. Strafing keeps the body on the view; otherwise it runs along its path.
    // A mirrored (left-handed) body plays the opposite side, because the whole pose is reflected later.
    struct FStance { double Facing=0.; bool Strafing=true, Mirrored=false, FreeHands=false; };
    void Update(const AShadyportCharacter& Actor, EShadyportLowMove Move, double Elapsed, float Dt, const FStance& Stance);
    // Torso, neck and arms of the sampled gait, blended over an equipped pose.
    void ApplyUpper(const FReferenceSkeleton& Ref, TArrayView<FTransform> Pose, double Weight) const;
    // Normalized stride, shared with the free arm. Negative outside the gaits.
    bool CrouchStudy() const;
    double Stride() const;
#if !UE_BUILD_SHIPPING
    void LayerCarry(const FReferenceSkeleton& Ref,TArrayView<FTransform> Pose,double Weight) const;
#endif
    bool Sample(const USkeletalMesh& Mesh,bool Equipped=false);
    bool Apply(const USkeletalMesh& Mesh, TArrayView<FTransform> Pose, bool FreeHands, double Floor);
    bool bStudy=false;
    double BackwardLow=0.;
    int32 Clip() const { return Current; }
    double ClipTime() const { return Time; }
    double SlidePoseWeight() const
    {
        if (!bSlideStudy) return 0.;
        if (Current>=Gesture11::FrontSlide && Current<=Gesture11::RightSlide) return 1.;
        return bSlideExit ? 1.-FMath::SmoothStep(0.,.16,Blend) : 0.;
    }
    double BlendAge() const { return Blend; }
    double Seconds() const { return Time; }
private:
    TWeakObjectPtr<const USkeletalMesh> Skeleton;
    TArray<int32> Indices;
    TArray<FTransform> Previous, Local;
    int32 Current=INDEX_NONE, Pelvis=INDEX_NONE, Spine=INDEX_NONE;
    // The gait being left keeps running under the cross-fade, so the feet never stop for a frame.
    int32 Leaving=INDEX_NONE;
    double LeavingTime=0.;
    int32 Wanted=INDEX_NONE;
    double Held=0.;
    double Time=0., Blend=0., LastYaw=0., LastSlide=-1., SlideHeading=0., Heading=0.;
    bool bFalling=false, bRunningJump=false, bReady=false, bRaw=false;
    // Salto A/B: the alternative air clips are on, and this fall passed jump speed.
    bool bAlt=false, bDropped=false;
    bool bSlideAlt=false;
    uint8 bSlideExit:1 = false;
    uint8 bSlideStudy:1 = false;
};
