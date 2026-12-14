#pragma once

#include "Components/SkeletalMeshComponent.h"
#include "FugaLocomotion.h"
#include "FugaGesto10.h"
#include "FugaBodyMesh.generated.h"

UCLASS()
class UFugaBodyMesh final : public USkeletalMeshComponent
{
    GENERATED_BODY()

public:
    FFugaGesto10 Gesto;
    void UpdateLocomotion(EFugaLowMove Move,bool bCrouched,double Elapsed,float Speed,float StrideYaw,const FVector& GroundVelocity,float Dt);
    void BeginStrideBlend();
    float ShoulderHeight(float PhysicalEyeHeight) const;
    // Raises or lowers the torso so the held barrel follows the view pitch.
    // Grip is the model rotation relative to HandGrip_R.
    void SetAim(float Pitch,float Weight,const FQuat& Grip,float Dt,bool bInstant);
    // Holds the clip's first frame on the torso, from spine_01 up, over the current legs.
    // Recoil (0..~1.4) briefly lifts the chest after a shot.
    void SetShootPose(const class UAnimSequence* Clip,float Weight,float Recoil,float Dt);
    virtual void FinalizeBoneTransform() override;

private:
    void ApplyAim(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref) const;
    void ApplyShootPose(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref);
    TWeakObjectPtr<const class UAnimSequence> ShootClip;
    TWeakObjectPtr<const class UAnimSequence> CachedShootClip;
    TArray<FQuat> ShootLocal;
    TBitArray<> ShootTracked;
    FQuat ShootRoot=FQuat::Identity;
    float ShootWeight=0;
    float ShootRecoil=0;
    float AimPitch=0;
    float AimWeight=0;
    FQuat AimGrip=FQuat::Identity;
    TArray<FTransform> PreviousStride;
    struct FBendMemory
    {
        FVector Point=FVector::ZeroVector;
        bool bValid=false;
    };
    FBendMemory Knees[2];
    float PoseDelta=0;
    bool bFrontSlide=false;
    float BlendAge=0;
    float CrouchWeight=0;
    float SlideWeight=0;
    FVector StepDirection=FVector::ZeroVector;
    float Cycle=0;
    float FrontCycle=0;
    float FrontStepWeight=0;
    float RunPhase=0;
    float RunWeight=0;
    float ActionAge=0;
    float SlideSide=0;
    float LegYaw=0;
};
