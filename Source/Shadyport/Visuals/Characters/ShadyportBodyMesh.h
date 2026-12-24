#pragma once

#include "Components/SkeletalMeshComponent.h"
#include "ShadyportLocomotion.h"
#include "ShadyportGesture10.h"
#include "ShadyportMotionPlayer.h"
#include "ShadyportFreeArm.h"
#include "ShadyportSkinClearance.h"
#include "ShadyportReloadView.h"
#include "ShadyportBodyMesh.generated.h"

UCLASS()
class UShadyportBodyMesh final : public USkeletalMeshComponent
{
    GENERATED_BODY()

public:
    FShadyportGesture10 HandGesture;
    TWeakObjectPtr<UAnimSequence> ReloadJog;
    float JogTime=0.f, JogWeight=0.f;
    FShadyportMotionPlayer Motion;
    bool bMotionFree=false;
    // Degrees the chest stays bladed behind the sights: a stock needs the shoulder back, a pistol does not.
    float AimChest=30.f;
    // Weapon held low: the torso belongs to the gait, not to the sighting pose of the weapon clip.
    void SetCarry(bool bCarry,bool bThrowing,float Dt);
    // Visible yaw relative to the actor. The actor turns at a constant rate; the body eases into and out of it.
    void UpdateFacing(float ActorYaw,float Dt);
    double FacingOffset() const { return Facing; }
    // The turn the last finished pose was given in component space (Turned in FinalizeBoneTransform).
    double ShownTurn() const { return LastTurned; }
    double VisibleYaw() const { return LastActorYaw+Facing; }
    bool IsStrafing() const { return bStrafing; }
    void UpdateLocomotion(bool bCrouched,float Speed,float StrideYaw,const FVector& GroundVelocity,float Dt);
    void BeginStrideBlend();
    float ShoulderHeight() const;
    // Raises or lowers the torso so the held barrel follows the view pitch.
    // Grip is the model rotation relative to HandGrip_R.
    void SetAim(float Pitch,float Weight,const FQuat& Grip,float Dt,bool bInstant);
    // Room ahead of the body axis along the sight, the length the raised weapon asks for and its part beyond the hand, in cm.
    float SightRoom=0, SightReach=0, SightBarrel=0;
    // Carry (weapon up): eased 0..1 ramp of the up carry, used outside the draw and holster
    // gesture (reloads); the gesture's own clock blends the up hold in and out.
    void SetUpCarry(bool bWant,float Dt);
    // Holds the clip's first frame on the torso, from spine_01 up, over the current legs.
    // Recoil (0..~1.4) briefly lifts the chest after a shot.
    void SetShootPose(const class UAnimSequence* Clip,float Weight,float Recoil,float Dt);
    // The next frame eases from the pose on screen into whatever the new clip gives, over Seconds.
    void BeginPoseBlend(double Seconds=.2) { bPoseBlendQueued=true; PoseBlendTime=FMath::Max(.01,Seconds); }
    // Target 0 holds the weapon in the right hand, 1 mirrors the body into a left-handed hold.
    void SetHandMirror(float Target,float Dt,bool bInstant);
#if !UE_BUILD_SHIPPING
    float WorldPoseWeight() const { return ShootWeight; }
    double GestureFocus() const { return FreeArm.Focus; }
    FString DebugWeights() const
    {
        return FString::Printf(TEXT("aim=%.2f shoot=%.2f mirror=%.2f focus=%.2f still=%.2f run=%.2f stride=%.2f facing=%.1f push=%.1f,%.1f"),
            AimWeight,ShootWeight,MirrorWeight,FreeArm.Focus,CarryStill,RunWeight,CarryStride,Facing,SkinClearance.Pushed(0),SkinClearance.Pushed(1));
    }
#endif
    float HandMirror() const { return MirrorWeight; }
    // The R-880's shell by shell reload as shown (UpdateLoad). Hand and Shell are in the held model's space.
    struct FShellLoad
    {
        bool bOn=false, bEmpty=false, bStroke=false, bShell=false, bFalling=false;
        int32 Shells=0;
        double Until=0., Start=0., Ended=-1., Tick=0.;
        double Phase=0., Weight=0., StartWeight=0., EndWeight=0., Fore=0., Down=0., Rise=0., RiseFrom=0., Body=0., Lag=0., Back=0., Stroke=0.;
        // Weight is the hand on the shells and Fore how much of the rest of it is on the fore-end.
        FTransform Hand=FTransform::Identity, From=FTransform::Identity, Shell=FTransform::Identity, Drop=FTransform::Identity;
        FVector Speed=FVector::ZeroVector;
        // The free arm as the reload found it, joint by joint.
        TArray<FQuat> Arm;
        bool bArmRight=false;
    };
    const FShellLoad& Shells() const { return Load; }
    // The R-880's shells are on screen: loading, closing or one still falling.
    bool HandlingShells() const { return Load.bOn || Load.Ended>=0.; }
    // The same, or the pump is worked after a shot: the fore-end is a part of its own.
    bool LoadingShells() const { return HandlingShells() || ShotPump.At>=0. || ShotPump.Back>0.; }
    // How far back the R-880's fore-end is as shown, in centimetres.
    double PumpBack() const { return FMath::Max(Load.Back,ShotPump.Back); }
    // The sound of the pump, once: 1 to start it, -1 to cut it short.
    int32 TakePumpCue() { const int32 Cue=PumpCue; PumpCue=0; return Cue; }
    // The AWX's bolt is worked after a shot.
    bool WorkingBolt() const { return BoltShot.At>=0. || BoltShot.CutAt>=0.; }
    // Seconds since that shot, or where the gesture was when a reload cut it.
    double BoltSeconds() const;
    // The gesture at this frame's clock, so the part and the hand that moves it never drift a frame apart.
    ShadyportBolt::FShot BoltState() const;
    double BoltWeight() const { return BoltState().Hand; }
    // The AWX's reload as shown: the support hand with the magazine. Part is its middle in the held model's space.
    struct FMagLoad
    {
        bool bOn=false;
        double Phase=0., Weight=0., Until=0., Tick=0.;
        FTransform Part=FTransform::Identity, Last=FTransform::Identity;
    };
    const FMagLoad& Mag() const { return Magazine; }
    // True when the body has the magazine in hand and places it itself.
    bool SetMagParts(class UStaticMeshComponent* Piece,class UStaticMeshComponent* Style,const FTransform& Bind);
    void SetShellParts(class UStaticMeshComponent* Fore,class UStaticMeshComponent* Hull,class UStaticMeshComponent* Head);
    // The held model. While it is attached to the component root, the body places it in the
    // gripping hand after the final pose, blending between the right and the mirrored left grip.
    TWeakObjectPtr<USceneComponent> HeldModel;
    // The model's own transform relative to the HandGrip_R socket.
    FTransform HeldGrip=FTransform::Identity;
    bool bRavenHands=false;
    // The grenade in the hand: taken from the belt, held, wound up and thrown (ShadyportThrowPose.inl).
    struct FThrowPose
    {
        // Seconds. The swing lets go at Release and the arm is back at the weapon at End.
        static constexpr double DrawSeconds=.25, Release=.15, End=.75;
        // The hand is at the belt here: what it holds changes.
        static constexpr double Fetch=.44;
        // 0 the weapon's own hold, 1 the grenade beside the shoulder. Pull is how far the arm is wound up.
        double Draw=0., Pull=0.;
        // Seconds since the forward swing began, negative before it.
        double Time=-1.;
        // The utility in the hand as shown, one-based like AShadyportCharacter::Utility.
        uint8 Shown=0;
        // Bodies differ in the hand. bGun: a weapon was in it before the grenade.
        bool bHush=false, bGun=false, bSwap=false;
        bool Active() const { return Draw>0. || Time>=0.; }
        // Swing is the time in the throw or negative. True when the pose is cut short and needs a blend.
        bool Tick(uint8 Utility,double Swing,double InPull,bool bCut,double Dt);
        // The shown grenade relative to the HandGrip_R socket.
        FTransform Grip() const;
    };
    FThrowPose Throw;
    TWeakObjectPtr<AActor> RiderTickSource;
    float RiderSupport=0.f, RiderLiftLag=0.f, RiderCompression=0.f;
    bool bWasRefreshed=false;
    // Knockdown, crawl, revive and syringe (ShadyportDownPose.inl). Integrated on the game thread.
    // Velocity is in the body frame: +Y front, +X the runner's left.
    void UpdateDown(const class AShadyportCharacter& Runner,const FVector& Velocity,float Dt);
    // Eye height above the floor while knocked, standing up or kneeling to revive; negative otherwise.
    float DownEye(const class AShadyportCharacter& Runner,float Standing) const;
    float ReviveKneelWeight() const { return ReviveWeight*ReviveKneel; }
    float ReviveBlend() const { return ReviveWeight; }
    // Standing back up from the knock, or helping a revived squad mate up.
    bool IsRising(double Now) const;
    // Where the eyes sit over the floor while a Downed clip owns the body: the head's offset from the
    // capsule in the actor's frame (Z left at 0). Zero otherwise.
    FVector DownEyeAhead() const;
    // True while a Downed clip owns the body (read by the respawn network test).
    bool ShowsOwnBody() const;
    // Eliminated while knocked: the next life starts standing. Without this the respawn played the
    // knock's stand-up at the spawn, and the eyes (the camera) rode its head off the capsule while the
    // server still fired from the capsule's eyes: shots landed away from the reticle.
    void ForgetDown() { bDownSeen=bSnapRise=bSnapFall=false; RiseStart=-100; LastFinal.Reset(); }
    // The weapon is stowed for the knock or a revive; the rig redraws it when this clears.
    bool bStowed=false;
    virtual void TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* TickFunction) override;
    virtual void FinalizeBoneTransform() override;

private:
    void ApplyAim(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,float Weight) const;
    bool SampleShootPose(const FReferenceSkeleton& Ref);
    void KeepLowTorso(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,TArrayView<const FTransform> Rest,double Weight) const;
    void ApplyShootPose(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref);
    void CloseGrip(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,double Weight);
    void BuildMirror(const FReferenceSkeleton& Ref);
    void ApplyMirror(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref);
    void DrawIn(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref) const;
    void PlaceHeldModel(TArrayView<const FTransform> Pose,const FReferenceSkeleton& Ref);
    void BuildDown(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const class AShadyportCharacter& Runner,double Turned);
    void FinishDown(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const class AShadyportCharacter& Runner,double Turned);
    static constexpr double RiseSecondsVisual=.75;
    TArray<FTransform> LastFinal, DownSnap;
    double FallStart=-100, RiseStart=-100;
    bool bDownSeen=false, bSnapFall=false, bSnapRise=false;
    float CrawlMove=0, CrawlCycle=0;
    FVector CrawlTravel=FVector(0,1,0);
    float ReviveWeight=0, ReviveKneel=1, HelpWeight=0;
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
    double FistDone=-1.;
    FShellLoad Load;
    void UpdateLoad(const class AShadyportCharacter& Runner);
    TWeakObjectPtr<class UStaticMeshComponent> ForeEnd, ShellHull, ShellHead;
    void PlaceShell();
    // The R-880's pump after a shot. At is that shot, until its stroke is done or a reload takes it over.
    struct FShotPump { double At=-1., Seen=-1., Back=0., Tick=0.; bool bCued=false; };
    FShotPump ShotPump;
    bool bLoadCued=false;
    int32 PumpCue=0;
    void UpdateShotPump(const class AShadyportCharacter& Runner);
    // The AWX's bolt after a shot. At is that shot, until the hand is back on the grip. CutAt is when a reload cut it, at Seconds.
    struct FBoltShot { double At=-1., Seen=-1., CutAt=-1., Seconds=0.; bool bCued=false; };
    FBoltShot BoltShot;
    void UpdateBoltShot(const class AShadyportCharacter& Runner);
    FMagLoad Magazine;
    void UpdateMag(const class AShadyportCharacter& Runner);
    TWeakObjectPtr<class UStaticMeshComponent> MagPiece, MagStyle;
    FTransform MagBind=FTransform::Identity;
    // Back on the fore-end or working the pump, also after a shot: the weapon stays at the shoulder until the hand is done.
    bool ClosingPump() const;
    FTransform GripRight;
    FMatrix GripLeft=FMatrix::Identity;
    TWeakObjectPtr<const class UAnimSequence> ShootClip;
    TWeakObjectPtr<const class UAnimSequence> CachedShootClip;
    TArray<FQuat> ShootLocal;
    TBitArray<> ShootTracked;
    FQuat ShootRoot=FQuat::Identity;
    FShadyportFreeArm FreeArm;
    FShadyportSkinClearance SkinClearance;
    // Hip turn the one-handed carry follows, eased.
    double CarryStanceYaw=0.;
    // Share of the empty-handed idle in the one-handed carry, eased.
    double CarryStill=0.;
    double LastTurned=0.;
    // Cross-fade from the last pose shown when a clip changes in one frame (see BeginPoseBlend).
    TArray<FTransform> PoseBlendFrom, PoseBlendLast;
    double PoseBlendAge=1.e9, PoseBlendTime=.2;
    bool bPoseBlendQueued=false;
    float ShootWeight=0;
    float ShootRecoil=0;
    float AimPitch=0;
    float AimWeight=0;
    float UpLinear=0;
    FQuat AimGrip=FQuat::Identity;
    TArray<FTransform> PreviousStride;
    struct FBendMemory
    {
        FVector Point=FVector::ZeroVector;
        bool bValid=false;
    };
    FBendMemory Knees[2];
    // The carrying elbow turns at most 260 cm/s around the arm, so fading the carry in or out (crouching,
    // aiming) no longer swings it out 25 cm and back in two frames.
    FBendMemory CarryElbow;
    float PoseDelta=0;
    float BlendAge=0;
    float CrouchWeight=0;
    // The crouch as the arms and torso layers see it: eased over .3 s so the hold does not jump to the
    // crouched grip in one frame (CrouchWeight follows the legs at a 60 ms time constant).
    float CrouchUpper=0, CrouchUpperRaw=0;
    FVector StepDirection=FVector::ZeroVector;
    float Cycle=0;
    float RunPhase=0;
    float RunWeight=0;
    float CarryStride=0;
    float CarryWeight=0;
    // How much a crouched hold keeps the torso down: eased out while a utility is thrown or the GR-12 reloads.
    float LowHold=1;
    double Facing=0, FacingSpeed=0, LastActorYaw=0;
    float ShootTarget=0;
    bool bFacingReady=false, bStrafing=true;
    float LegYaw=0;
};
