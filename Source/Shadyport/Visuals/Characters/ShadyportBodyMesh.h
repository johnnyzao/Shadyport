#pragma once

#include "Components/SkeletalMeshComponent.h"
#include "ShadyportLocomotion.h"
#include "ShadyportGesto10.h"
#include "ShadyportMotionPlayer.h"
#include "ShadyportFreeArm.h"
#include "ShadyportBodyMesh.generated.h"

UCLASS()
class UShadyportBodyMesh final : public USkeletalMeshComponent
{
    GENERATED_BODY()

public:
    FShadyportGesto10 Gesto;
    TWeakObjectPtr<UAnimSequence> ReloadJog;
    float JogTime=0.f, JogWeight=0.f;
    FShadyportMotionPlayer Motion;
    bool bMotionFree=false;
    // Degrees the chest stays bladed behind the sights: a stock needs the shoulder back, a pistol does not.
    float AimChest=30.f;
    // Weapon held low: the torso belongs to the gait, not to the sighting pose of the weapon clip.
    void SetCarry(bool bCarry,float Dt);
    // Visible yaw relative to the actor. The actor turns at a constant rate; the body eases into and out of it.
    void UpdateFacing(float ActorYaw,float Dt);
    double FacingOffset() const { return Facing; }
    double VisibleYaw() const { return LastActorYaw+Facing; }
    bool IsStrafing() const { return bStrafing; }
    void UpdateLocomotion(EShadyportLowMove Move,bool bCrouched,double Elapsed,float Speed,float StrideYaw,const FVector& GroundVelocity,float Dt);
    void BeginStrideBlend();
    float ShoulderHeight() const;
    // Raises or lowers the torso so the held barrel follows the view pitch.
    // Grip is the model rotation relative to HandGrip_R.
    void SetAim(float Pitch,float Weight,const FQuat& Grip,float Dt,bool bInstant);
    // Holds the clip's first frame on the torso, from spine_01 up, over the current legs.
    // Recoil (0..~1.4) briefly lifts the chest after a shot.
    void SetShootPose(const class UAnimSequence* Clip,float Weight,float Recoil,float Dt);
    // Target 0 holds the weapon in the right hand, 1 mirrors the body into a left-handed hold.
    void SetHandMirror(float Target,float Dt,bool bInstant);
#if !UE_BUILD_SHIPPING
    float WorldPoseWeight() const { return ShootWeight; }
    double GestureFocus() const { return FreeArm.Focus; }
#endif
    float HandMirror() const { return MirrorWeight; }
    // The held model. While it is attached to the component root, the body places it in the
    // gripping hand after the final pose, blending between the right and the mirrored left grip.
    TWeakObjectPtr<USceneComponent> HeldModel;
    // The model's own transform relative to the HandGrip_R socket.
    FTransform HeldGrip=FTransform::Identity;
    bool bWasTuckedProxy=false;
    virtual void TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* TickFunction) override;
    virtual void FinalizeBoneTransform() override;

private:
    void ApplyAim(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,float Weight) const;
    void ApplyShootPose(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref);
    void BuildMirror(const FReferenceSkeleton& Ref);
    void ApplyMirror(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref);
    void PlaceHeldModel(TArrayView<const FTransform> Pose,const FReferenceSkeleton& Ref);
    float MirrorLinear=0;
    float MirrorWeight=0;
    TWeakObjectPtr<const class USkeletalMesh> MirrorMesh;
    // Per bone: the opposite-side bone and the fixed local correction that maps the
    // mirrored reference pose of that bone onto its own reference pose.
    TArray<int32> MirrorPartner;
    TArray<FMatrix> MirrorFix;
    TBitArray<> MirrorUpper;
    int32 MirrorHips=INDEX_NONE, MirrorSpine=INDEX_NONE;
    int32 GripBone=INDEX_NONE, GripPartner=INDEX_NONE;
    FTransform GripRight;
    FMatrix GripLeft=FMatrix::Identity;
    TWeakObjectPtr<const class UAnimSequence> ShootClip;
    TWeakObjectPtr<const class UAnimSequence> CachedShootClip;
    TArray<FQuat> ShootLocal;
    TBitArray<> ShootTracked;
    FQuat ShootRoot=FQuat::Identity;
    FShadyportFreeArm FreeArm;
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
    float CarryStride=0;
    float CarryWeight=0;
    double Facing=0, FacingSpeed=0, LastActorYaw=0;
    float ShootTarget=0;
    bool bFacingReady=false, bStrafing=true;
    float ActionAge=0;
    float SlideSide=0;
    float LegYaw=0;
};
