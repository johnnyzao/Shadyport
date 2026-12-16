#pragma once
#include "CoreMinimal.h"
#include "ShadyportLocomotion.h"

class AShadyportCharacter;
class USkeletalMesh;

// Sampled in the order of the approved Gesto 11 gallery.
namespace Gesto11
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
    void Update(const AShadyportCharacter& Actor, EShadyportLowMove Move, double Elapsed, float Dt);
    bool Apply(const USkeletalMesh& Mesh, TArrayView<FTransform> Pose, bool FreeHands, double Floor);
    bool bStudy=false;
    double BackwardLow=0.;
    int32 Clip() const { return Current; }
    double Seconds() const { return Time; }
private:
    TWeakObjectPtr<const USkeletalMesh> Skeleton;
    TArray<int32> Indices;
    TArray<FTransform> Previous, Local;
    int32 Current=INDEX_NONE, Pelvis=INDEX_NONE, Spine=INDEX_NONE;
    double Time=0., Blend=0., LastYaw=0., LastSlide=-1., SlideHeading=0., Heading=0.;
    bool bFalling=false, bRunningJump=false, bReady=false;
};
