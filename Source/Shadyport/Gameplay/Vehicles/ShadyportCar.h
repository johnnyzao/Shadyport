#pragma once
#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/Actor.h"
#include "ShadyportDriving.h"
#include "ShadyportRoadDynamics.h"
#include "ShadyportMotorGears.h"
#include "ShadyportFieldGrid.h"
#include "ShadyportRoadAck.h"
#include "ShadyportCar.generated.h"
class AShadyportCharacter;
class UBoxComponent;
class UStaticMesh;

struct FShadyportCarShape
{
    FVector Centre, Extent;
};

struct FShadyportWheelSpring
{
    double Displacement=0, Velocity=0, PreviousRate=0;
};

// Last contacts in the authority's chassis frame. The replicated folds below
// persist after older samples leave this short diagnostic history.
struct FShadyportCarContact
{
    FVector LocalPoint,LocalImpulse;
    float Closing,Spin;
    uint8 Panel,Loss;
    bool Pair;
};

UCLASS()
class AShadyportCar : public AActor
{
    GENERATED_BODY()
public:
    AShadyportCar();
    virtual void PreReplication(IRepChangedPropertyTracker& Tracker) override;
    UPROPERTY(Replicated) uint16 ChassisStamp=0;
    // A movement packet can move the root before the post-physics cabin tick.
    // The attached meshes retain their relative offset until that tick.
    uint16 RenderedStamp() const { return uint16(ChassisStamp-DisplayLagMs); }
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(Replicated) bool bEast = false;
    UPROPERTY(Replicated) bool bOpen = false;
    UPROPERTY(Replicated) TObjectPtr<AShadyportCharacter> Driver;
    UPROPERTY(Replicated) float Speed = 0;
    UPROPERTY(Replicated) float SuspensionTravel=0;
    // Signed displacement in cm, in the same order as WheelHub.
    UPROPERTY(Replicated) TArray<float> WheelTravel;
    UPROPERTY(Replicated) FVector2D SuspensionTilt=FVector2D::ZeroVector;
    float WheelStroke(int32 Index) const { return WheelTravel.IsValidIndex(Index) ? WheelTravel[Index] : 0.f; }
    bool IsAirborne() const { return bAirborne; }
    bool IsOverturned() const { return FMath::Abs(GetActorRotation().Roll)>90.; }
    UPROPERTY(Replicated) float Slip = 0;
    UPROPERTY(Replicated) float Rack = 0;
    UPROPERTY(Replicated) uint8 Integrity=100;
    UPROPERTY(Replicated) uint32 Crumple=0;
    UPROPERTY(Replicated) uint64 SideFolds=0;
    TArray<FShadyportCarContact,TInlineAllocator<16>> Contacts;
    UPROPERTY(Replicated) bool bBurnt=false;
    virtual float TakeDamage(float DamageAmount,const FDamageEvent& Event,AController* EventInstigator,AActor* DamageCauser) override;
    double ExitSpeedCmSec() const
    {
        const FVector Travel = FRotator(0, GetActorRotation().Yaw + Slip, 0).Vector();
        return (Travel * Speed + ContactVelocity).Size2D();
    }
    bool Running() const { return Integrity>ShadyportDriving::DisabledAt; }
    // Stock stays on the server. An authorized open view receives a private copy.
    TArray<FShadyportFieldItem> FieldStock;
    // Replicated surface anchors are independent of structural deformation.
    UPROPERTY(ReplicatedUsing=OnRep_Pits) TArray<uint64> Pits;
    bool PanelContact(const FVector& Start,const FVector& End,FHitResult& Hit,uint64& Anchor,uint8& Kind);
    bool IsAudioLamp(uint64 Anchor) const;
    bool IsAudioTyre(const UPrimitiveComponent* Part) const;
    bool IsAudioPanel(const UPrimitiveComponent* Part) const;
    // Packed shots per wheel. The condition of each tyre follows from the count and the armour.
    UPROPERTY(Replicated) uint32 TyreHits=0;
    UPROPERTY(Replicated) bool bArmouredTyres=false;
    int32 TyreIndex(const UPrimitiveComponent* Part) const;
    ShadyportTyres::State TyreState(int32 Wheel) const;
    ShadyportDriving::Flats TyreFlats() const;
    bool HitTyre(const UPrimitiveComponent* Part);
    void SetArmouredTyres(bool bArmoured);
    // How far the hub of this wheel sits below its sound height, once settled.
    float TyreDrop(int32 Wheel);
    UPROPERTY(Replicated) uint8 BrokenPanes=0;
    bool BreakPane(uint64 Anchor);
    void RegisterPulse(uint64 Anchor,bool CountDamage=true);
    int32 CriticalCount() const { return MotorHits+ReserveHits; }
    bool ReadPit(uint64 Anchor,FVector& Point,FVector& Normal,bool& Glass) const;
    // Replicate steering input even at rest, when the physics rack is centred.
    UPROPERTY(Replicated) float Turn = 0;
    // The animation task can finish on either side of the PostPhysics tick.
    // Keep the angle sent to the wheel available until the frame ends.
    float Handwheel=0;
    float RiderBank() const { return LeanRoll; }
    const UStaticMeshComponent* RiderBar() const;
    float RiderPitch() const { return LeanPitch; }
    float SteeringPose() const { return SteeringFrame==GFrameCounter ? RenderedHandwheel : Handwheel; }
    USceneComponent* CabinFrame() const;
    UPROPERTY(Replicated) float Gas = 0;
    bool Brake = false;
    uint32 QueueRoadInput(int8 Pedal,int8 Steer,bool Hand,int8 Pitch);
    bool AcceptRoadInput(uint32 Command,FShadyportRoadAck& Ack);
    void ReceiveRoadAck(const FShadyportRoadAck& Ack);
    float DriverSpeed() const { return Predicting ? Forecast.Speed : Speed; }
#if !UE_BUILD_SHIPPING
    bool HasPrediction() const { return Predicting; }
    FVector DriverPosition() const { return Smooth; }
    float LastCorrection() const { return CorrectionCm; }
    uint32 LastRoadAck() const { return Checkpoint.Command; }
    int32 ReplayCount() const { return PendingRoad.Num(); }
#endif
    int8 BikePitchInput=0;
    UPROPERTY(Replicated) float WheeliePhase=0.f;
    float WheelieDisplay=0.f;
    float WheelieDrive=0.f, WheelieRate=0.f, WheeliePeak=0.f;
    float WheelieAlpha() const;
    double InputTime = 0;
    double DriveReadyAt = 0;
    void TakeWheel(AShadyportCharacter* NewDriver);
    FVector Boot() const { return GetActorLocation()-GetActorForwardVector()*BootDistance+FVector(0,0,IsMotorcycle() ? 82 : 45); }
    // +1 with the engine in the nose, -1 on mid-engined cars, which carry luggage in the nose.
    double EngineEnd() const { return BootDistance<0. ? -1. : 1.; }
    FVector Home() const { return GarageHome.IsSet() ? GarageHome.GetValue() : FVector(-13500,(bEast ? 11500 : -11500)+590,73); }
    void SetGarageHome(const FVector& Location) { GarageHome=Location; }
    bool RetireDelivery(AShadyportCar* Replacement=nullptr);
    void ReleaseGarageOwner();
    void PlayerLeaving(AController* Exiting);
    bool RestoreGarageOwner(APlayerController& Buyer,const FString& Account);
    bool AwaitingGarageOwner() const { return bRemoveWhenVacant && !OwnerAccount.IsEmpty(); }
    bool HasRemainingRiders() const;
    bool AllowsOccupant(const AShadyportCharacter& Runner) const;
    bool AllowsStorage(const AShadyportCharacter& Runner) const;
    static FVector FleetExtent(int32 Variant);
    void UpdateHood(float Dt, bool Toggle=false, float Cycle=-1.f);
    UPROPERTY(Replicated) bool bRepairHood=false;
    double RepairHeightOffset() const;
    int32 FleetIndex() const { return FleetVariant; }
    // Colours of the bodywork. The first is the paint the car is built with.
    struct FCoat { const TCHAR* Name; const TCHAR* Asset; FColor Swatch; };
    static TConstArrayView<FCoat> Coats();
    // Paints one piece of a car. Pieces without the shared car surface stay as they are.
    static void PaintPiece(UStaticMeshComponent* Piece,int32 Index);
    // The parts of a model for display, on the floor of Parent, with the same meshes the cars share and no collision.
    static bool Display(int32 Variant,USceneComponent& Parent,TArray<TObjectPtr<UStaticMeshComponent>>& Pieces);
    void SetCoat(int32 Index);
    int32 CoatIndex() const { return Coat; }
    FVector CollisionExtent() const { return FleetExtent(FleetVariant); }
    static bool IsParkingBlocked(UWorld& World,int32 Variant,const FVector& Location,const FCollisionQueryParams& Query);
    void Park();
    void ReleaseDriver(bool bVoluntary);
    // Captured immediately before this frame's driving steps, including after a teleport.
    FVector PreviousLocation=FVector::ZeroVector;
    double PreviousYaw=0;
    float PreviousAngle=0;
    float LastBootAngle=-1.f;
    UPROPERTY(Replicated) float OpenAngle=0;
    void ResetMotion();
    bool RepairInPlace();
    void ClearContact();
#if !UE_BUILD_SHIPPING
    float TrialSpeed=0;
#endif
    float CameraHeading() const { return SmoothYaw; }
    void PlaceCamera(const struct FShadyportCarLook& Look,FMinimalViewInfo& View) const;
    int32 Seats() const;
    void UseSideDoor(int32 Seat, const FVector& Position, bool bExit);
    void ExitHold(uint8 Seat,bool Start);
    // Seat 0 is the wheel, 1 the front passenger and 2 the back (ShadyportSeats.cpp).
    int32 SeatCount() const;
    AShadyportCharacter* Occupant(int32 Seat) const;
    bool SelectFleetCar(int32 Variant);
    const TCHAR* FleetName() const;
    static const TCHAR* FleetName(int32 Variant);
    static constexpr int32 FirstGarageCar=7, LastGarageCar=18, LamboVariant=7;
    static constexpr int32 AurochVariant=10, TartanVariant=11, SternVariant=12, NightlineVariant=13, KoukiVariant=14, SopraVariant=15, RennardVariant=16, ProxityVariant=17, IronhornVariant=18;
    // What a new car is until someone picks another model.
    static constexpr int32 DefaultCar=TartanVariant;
    UPROPERTY(Replicated) bool bRearAccessLeft=false;
    bool IsMotorcycle() const { return FleetVariant==8 || FleetVariant==9; }
    // Cars drawn in parts, with a mesh for each door, the bonnet and the hatch. New ones take the next ID.
    static constexpr bool HasDoorParts(int32 Variant) { return Variant>=AurochVariant && Variant<=LastGarageCar; }
    // Two leaves that rise on their front hinge, driven by UseSideDoor and ExitHold. No back seat.
    static constexpr bool HasScissorDoors(int32 Variant) { return Variant==LamboVariant; }
    // The cargo of the van opens with two sliding side doors and two rear leaves, all driven by OpenAngle. No Boot part.
    static constexpr bool HasCargoDoors(int32 Variant) { return Variant==ProxityVariant; }
    // The boot is a tailgate with its hinge at the bottom: it drops level with the bed. OpenAngle drives it as any other lid.
    static constexpr bool HasTailgate(int32 Variant) { return Variant==IronhornVariant; }
    // Side doors for people with a mesh of their own, in the order front left, front right, rear left, rear right. The coupes and the van only have the front pair.
    static constexpr int32 DoorLeaves(int32 Variant) { return !HasDoorParts(Variant) ? 0 : Variant==NightlineVariant || Variant==KoukiVariant || Variant==SopraVariant || Variant==RennardVariant || HasCargoDoors(Variant) ? 2 : 4; }
    // Parts in the file of a car with door parts: body, wheels and bonnet, then the doors and the boot or the cargo doors.
    static constexpr int32 PartCount(int32 Variant) { return HasCargoDoors(Variant) ? 12 : 7+DoorLeaves(Variant); }
    // The sliding pair, left and right, inside those parts.
    static constexpr int32 FirstSlidingPart=8;
    static constexpr bool IsFourWheeled(int32 Variant) { return Variant==LamboVariant || HasDoorParts(Variant); }
    // Stable travel and network IDs. Never reuse retired slots.
    inline static constexpr int32 GarageCars[]={7,8,9,10,11,12,13,14,15,16,17,18};
    static constexpr int32 GarageCount=UE_ARRAY_COUNT(GarageCars);
    static constexpr bool IsGarageCar(int32 Variant)
    {
        return Variant>=FirstGarageCar && Variant<=LastGarageCar;
    }
    static int32 GarageSelection(int32 Variant)
    {
        return IsGarageCar(Variant) ? Variant : DefaultCar;
    }
    ShadyportDriving::Tune DriveTune() const;
    static AShadyportCar* UnderCrosshair(const AShadyportCharacter& Runner,bool& bBoot);
    bool CanAccessBoot(const AShadyportCharacter& Runner) const;
    static AShadyportCar* Near(AActor* Player,bool Rear=false);
private:
    friend struct FShadyportDoorTest;
    friend struct FShadyportDoorPartsTest;
    UFUNCTION(NetMulticast, Reliable)
    void AnimateSideDoor(uint8 Door, bool bExit, bool bPreparing, bool bCancel);
    void TickSideDoors(float Dt);
    void SoundSideDoor(bool bRight, bool bOpening);
    void ResetSideDoors();
    struct FDoorMotion
    {
        float Age = 0.f;
        float Initial = 0.f;
        float Angle = 0.f;
        bool bExit = false;
        bool Preparing = false;
        bool Cancelling = false;
        double Started = 0.;
        bool bActive = false;
    };
    bool DoorOccupied[3]={};
    int32 DoorRiders=0;
    float DoorTime[3]={};
    FDoorMotion SideMotion[2];
    bool bSideDoorMoving = false;
    friend class AShadyportGameMode;
    static TConstArrayView<FShadyportCarShape> CollisionShapes(int32 Variant);
    ShadyportDriving::Body CollisionBody() const;
    FVector SweepDrive(const FVector& From,const FVector& To,FRotator& Facing,const FVector& DriveDirection,
                       float Step);
    int32 CollisionRemainder=0;
    void ResetDamage();
    void DamageBody(const FVector& Outward,int32 Amount,bool Ignition,float Along);
    void ApplyIntegrity(uint8 Next,bool Ignition);
    bool RegisterModuleHit(ShadyportDriving::Module Zone);
    UFUNCTION() void OnRep_Pits();
    void RefreshPits(bool Rebuild);
    void PreparePanels();
    class UStaticMeshComponent* ContactPart(int32 Part) const;
    TSharedPtr<struct FShadyportPanelGeometry> Panels;
    TSharedPtr<struct FShadyportPitting> Pitting;
    uint8 MotorHits=0,ReserveHits=0;
    uint16 Stamp=0;
    bool PitsDirty=false;
    int32 DisplayedPits=0;
    void RecordCollision(const FVector& Outward,const FVector& Arm,const FVector& Impulse,
                         float Closing,bool Pair,bool Pane=false,float OtherMass=0.f);
    void UpdateBodyDamage(float Dt);
    void ReceivePush(FVector Velocity,const FVector& Arm,const FVector& Impulse);
    float RotatePush(float Step);
    // Velocity lent by other cars' pushes. It never counts towards running someone over.
    FVector Lent=FVector::ZeroVector;
    void DecayLent(const FVector& Velocity,float Step);
    // People on foot this car has just struck, and the time left before it can hurt them again.
    TMap<TWeakObjectPtr<AShadyportCharacter>,float> Struck;
    TWeakObjectPtr<AShadyportCharacter> LastDriver;
    double LastDriverAt=-10;
    AShadyportCharacter* Culprit() const;
    // Shape: the box that met the person. Motion: what the car still travels this step after the contact.
    void RunOver(AShadyportCharacter& Runner,const FHitResult& Hit,const FVector& Velocity,
                 const FVector& Motion,int32 Shape,const FRotator& Facing);
    friend struct FShadyportRunOverTest;
    friend struct FShadyportRunOverDrive;
    FVector ResolvePair(AShadyportCar& Other,const FHitResult& Hit,const FShadyportCarShape& Shape,
                        const FRotator& Facing,FVector Velocity,FVector Normal);
    UFUNCTION(NetMulticast,Unreliable) void GlassBurst(uint64 Anchor);
    UFUNCTION(NetMulticast,Unreliable) void WreckBurst();
    uint8 VisiblePanes=0;
    uint32 VisibleDents=0;
    uint64 VisibleSideFolds=0;
    uint8 VisibleIntegrity=100;
    float YawKick=0;
    // The next driven step hands a pit push to the tyres.
    bool bTyresTakePush=false;
    void TakePush();
    void CheckPit(AShadyportCar& Ahead,const FVector& Arm,const FVector& AheadArm,float Closing,float Kick);
    TMap<TWeakObjectPtr<AShadyportCar>,float> PairCooldowns;
    float BurstAge=10;
    float SmokeAge=0;
    double RecoverAt=0;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Plume;
    UPROPERTY() TObjectPtr<class USoundWave> WreckSound;
    UFUNCTION(NetMulticast,Unreliable)
    void WallImpact(FVector_NetQuantize Point,FVector_NetQuantizeNormal Normal,uint8 Surface,uint8 Strength);
    UPROPERTY() TObjectPtr<class USoundWave> CrashSound;
    UPROPERTY() TObjectPtr<class USoundWave> LandingSound;
    UPROPERTY() TObjectPtr<class UBoxComponent> Hull;
    UPROPERTY() TArray<TObjectPtr<UBoxComponent>> FleetCollision;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Body;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> SteeringWheel;
#if !UE_BUILD_SHIPPING
public:
    friend struct FShadyportDamageTest;
    bool TestPaneAnchor(uint8 Bit,uint64& Anchor);
    // The visible body already reflects the current damage or repair.
    bool BodyMatchesDamage() const;
    bool HasDentMesh() const;
    bool FleetBodyDented() const;
    const UStaticMesh* PanelMesh() const;
    // Vertices of the drawn parts (wheels aside) more than 1 cm off the deformed body.
    float PartDrift(FString& Worst);
    const class UAudioComponent* RimVoice(bool bRight) const { return RimAudio[bRight]; }
    bool HasSmoke() const;
    bool HasBurst() const { return BurstAge<2.f; }
private:
#endif
    UPROPERTY() TObjectPtr<class UAudioComponent> Motor;
    UPROPERTY() TObjectPtr<class UAudioComponent> RoadAudio;
    UPROPERTY() TObjectPtr<class UAudioComponent> SlipAudio;
    UPROPERTY() TObjectPtr<class UAudioComponent> IgnitionAudio;
    UPROPERTY() TObjectPtr<class UAudioComponent> DriveAudio;
    UPROPERTY() TObjectPtr<class UAudioComponent> BassAudio;
    UPROPERTY() TObjectPtr<class UAudioComponent> ExhaustAudio;
    UPROPERTY() TObjectPtr<class UAudioComponent> IntakeAudio;
    UPROPERTY() TObjectPtr<class UAudioComponent> ShiftAudio;
    int32 AudioVariant=INDEX_NONE;
    bool bAudioPowered=false;
    float StartRemaining=0.f;
    FShadyportMotorGears MotorGears;
    float AudioLoad=0.f;
    float MotorDistanceGain=-1.f;
    float AudioSlide=0.f;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Bonnet;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> MotorParts;
    FVector HoodAnchors[5]{};
    FVector SlideAnchors[2]{}; // Closed position of the sliding doors.
    float HoodPhase=0;
    bool HoodOpen=false;
    void MoveFleetParts(float Dt);
    // Cosmetic, from motion every machine already has.
    void UpdateLamps();
    FVector4f Lamps{0,0,0,0};
    TWeakObjectPtr<class UStaticMeshComponent> LampBody;
    // Resting hub in body space, before any flat.
    FVector WheelHub(int32 Wheel) const;
    void UpdateTyres(float Dt);
    void PoseTyres();
    void UpdateRims(float Dt);
    void PlayBurst(int32 Wheel);
    class UStaticMesh* WornWheel(int32 Wheel) const;
    float WheelRim(int32 Wheel);
    // Hits and bullet marks ignore a tyre that is gone.
    ShadyportTyres::State PanelTyre(int32 Part) const;
    UPROPERTY() TArray<TObjectPtr<class UStaticMesh>> SoundWheels;
    // Bare metal on the road, one voice on each side of the car.
    UPROPERTY() TObjectPtr<class UAudioComponent> RimAudio[2];
    // Loaded with the first shot on a tyre, before it can give way.
    UPROPERTY() TArray<TObjectPtr<class USoundWave>> Bursts;
    UPROPERTY() TObjectPtr<class USoundAttenuation> BurstSpace;
    TArray<float> TyreTrail;
    TArray<FVector> FleetHubs;
    TArray<float> TyreSink,TyreLift;
    float TyreHeave=0,TyrePitch=0,TyreRoll=0;
    uint32 ShownTyreHits=0;
    bool bTyresShown=false,bShownArmour=false;
    void PrepareFleetPanels(const TArray<TSharedPtr<struct FShadyportPanelSource>>& Sources);
    void UpdateFleetDamage();
    void PublishFleetPart(int32 Part,bool Moved,TArray<FVector3f>&& Points,TFunctionRef<bool(TArray<FVector3f>&,const TArray<FVector3f>&)> Fold);
    bool FleetFoldsReady() const;
    void DentFleetPart(int32 Part,TFunction<bool(TArray<FVector3f>&,const TArray<FVector3f>&)> Fold);
    UPROPERTY() TObjectPtr<class UStaticMesh> FleetOriginal;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> FleetParts;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> FleetWheels;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> FleetDoors;
    UPROPERTY(ReplicatedUsing=OnRep_FleetVariant) int32 FleetVariant=DefaultCar;
    UFUNCTION() void OnRep_FleetVariant();
    UPROPERTY(ReplicatedUsing=OnRep_Coat) uint8 Coat=0;
    UFUNCTION() void OnRep_Coat() { ApplyCoat(); }
    void ApplyCoat();
    bool ApplyFleetVariant(int32 Variant);
    bool FleetReady=false;
    bool bRemoveWhenVacant=false;
    FString OwnerAccount;
    TArray<TWeakObjectPtr<AController>> RemainingRiders;
    TOptional<FVector> GarageHome;
    ShadyportDriving::Motion DriveMotion;
    ShadyportRoad::State RoadState;
    void UpdateRoadPrediction(float Dt);
    void AdvanceForecast(const FShadyportRoadCommand& Input,double Until);
    TArray<FShadyportRoadCommand> PendingRoad;
    FShadyportRoadForecast Forecast;
    FShadyportRoadAck Checkpoint;
    uint32 RoadSerial=0,AcceptedRoad=0;
    double LastRoadReply=-1;
    FVector Correction=FVector::ZeroVector;
    float YawCorrection=0,CorrectionCm=0;
    bool Predicting=false,Reconcile=false;
    UPROPERTY(Replicated) bool bFullSupport=true;
    UPROPERTY(Replicated) bool bBurnout=false;
    UPROPERTY(Replicated) bool bRearLocked=false;
    TArray<double> WheelAngles;
    double WheelLastYaw=0;
    // Cosmetic suspension travel, derived on each machine from the replicated motion.
    void UpdateLean(float Dt);
    float LeanPitch=0,LeanRoll=0,LeanLastSpeed=0;
    double LeanLastYaw=0;
    double BootDistance=183.; // Behind the centre. Negative puts the boot in the nose.
    bool bCoasting=false;
    bool bSlidingExit=false;
    FVector ContactVelocity=FVector::ZeroVector;
    FVector ImpactDirection=FVector::ZeroVector;
    float ImpactAge=1.f;
    float ImpactStrength=0.f;
    float ImpactCooldown=0.f;

    FVector Smooth=FVector::ZeroVector;
    uint16 PreviousChassisStamp=0,DisplayLagMs=0;
    float SmoothYaw=0;
    bool bAirborne=false;
    double VerticalSpeed=0;
    float PitchRate=0; // radians/s of a car on its springs or in flight
    float HullHold=0; // seconds held up by something under the shell
    double RollRate=0; // radians/s
    double BikePitchRate=0.,BikeRollRate=0.;
    bool bBikeLanding=false;
    double FreeDriveSpeed=0.;
    void AdvanceBikeFlight(double Step,FRotator& Face);
    void AdvanceBody(float Step,const FVector& From,FVector& To,FRotator& Face,const FHitResult& Ground,
        const FVector& Motion,TArrayView<FVector2D> Roads);
    void SettleBody(FVector& To,const FRotator& Swept,FRotator& Face,double Height,float Step);
    bool bSpringsMoving=false, bSplitSupport=false;
    FVector TumbleMomentum=FVector::ZeroVector; // world angular momentum / mass
    FVector TumbleVelocity=FVector::ZeroVector;
    FVector TumbleInertia=FVector::OneVector;
    FVector TumbleCentre=FVector::ZeroVector;
    double TumbleRest=0.;
    double RecoveryHold=0.;
    bool bRecovering=false, bWaitForRelease=false;
    void SetRollInertia(double Height);
#if !UE_BUILD_SHIPPING
public:
    FVector RollMomentumForTest() const { return TumbleMomentum; }
    bool HasFreeBodyForTest() const { return bTumbling; }
    void StartBankedFlightForTest() { bAirborne=true; VerticalSpeed=240.; LastRoadPosition=GetActorLocation(); }
    void DropInvertedForTest(double Slide=0.);
    bool RecoveryForTest() const { return bRecovering; }
    double WheelAngleForTest(int32 Index) const { return WheelAngles.IsValidIndex(Index) ? WheelAngles[Index] : 0.; }
    uint8 RollContactsForTest=0;
private:
#endif
    bool bTumbling=false, bOnRoof=false;
    void CheckRollover(TConstArrayView<FVector2D> Roads);
    void AdvanceRollover(float Step);
    TArray<FShadyportWheelSpring,TInlineAllocator<6>> Springs;
    void ResetSuspension();
    void AdvanceSuspension(float Step,const FRotator& Pose,double PivotZ,
        TConstArrayView<FVector2D> Roads,double LandingRate);
    FVector LastRoadPosition=FVector::ZeroVector;
    float RenderedHandwheel=0;
    uint64 SteeringFrame=MAX_uint64;
};
