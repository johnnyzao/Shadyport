#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerState.h"
#include "FugaRules.h"
#include "FugaFpsRules.h"
#include "FugaTeams.h"
#include "FugaPings.h"
#include "FugaReloadView.h"
#include "FugaPerspective.h"
#include "FugaSettings.h"
#include "FugaKeys.h"
#include "FugaLocomotion.h"
#include "FugaHitFeedback.h"
#include "FugaFootAudio.h"
#include "FugaCarLook.h"
#include "FugaGame.generated.h"

class UAudioComponent;
class UCameraComponent;
class UInputMappingContext;
class USoundBase;
class UStaticMeshComponent;
class AFugaCharacter;
class AFugaCar;
struct FFugaLightTrail
{
    FVector Start, End;
    float Life=0;
};

UCLASS()
class AFugaPlayerState : public APlayerState
{
    GENERATED_BODY()
public:
    UPROPERTY(Replicated) uint8 Profile = 0;
    UPROPERTY(Replicated) uint8 MarketPack = 0;
    UPROPERTY(Replicated) bool bWanted = false;
    UPROPERTY(Replicated) bool bEast = false;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(Replicated) int32 Seat = INDEX_NONE;
    UPROPERTY(Replicated) int32 Knockouts = 0;
    UPROPERTY(Replicated) bool bReturning = false;
};

struct FFugaRoster
{
    const AFugaPlayerState* Players[FugaTeams::Capacity]{};
    int32 Humans=0;
    unsigned Occupied=0;
};

UCLASS()
class AFugaGameState : public AGameStateBase
{
    GENERATED_BODY()
public:
    TSharedPtr<struct FFugaBlock> Block;
    UPROPERTY(Replicated) bool bCity = false;
    UPROPERTY(Replicated) bool bSealBroken = false;
    UPROPERTY(Replicated) int32 Carrier = -1;
    UPROPERTY(Replicated) int32 Revision = 0;
    UPROPERTY(Replicated) FVector Bag = FVector(1000,0,265);
    UPROPERTY(Replicated) FVector Pier = FVector(16700,0,100);
    UPROPERTY(Replicated) double StartSeconds = -1;
    UPROPERTY(Replicated) int32 HoldStart = -1;
    UPROPERTY(Replicated) uint8 Outcome = 0;
    UPROPERTY(Replicated) TObjectPtr<AFugaCharacter> Courier;
    UPROPERTY(Replicated) TObjectPtr<AFugaCar> Cargo;
    UPROPERTY(Replicated) bool bLocked = true;
    UPROPERTY(Replicated) bool bFlying = false;
    UPROPERTY(Replicated) float BagYaw = 0;
    UPROPERTY(Replicated) int32 BotCount = 0;
    UPROPERTY(Replicated) FVector Beacon = FVector(1000,0,265);
    UPROPERTY(Replicated) double BeaconTime = 0;
    int32 Elapsed() const;
    FFugaRoster Roster() const;
    void ShowTrail(FVector Start,FVector End,int32 Design);
    UFUNCTION(NetMulticast,Unreliable)
    void CaseSound(uint8 Cue,FVector_NetQuantize At);
    double LastBounceAudio=-1.0;
    virtual void Tick(float Dt) override;
    AFugaGameState();
    virtual void BeginPlay() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> CaseVisual;
    void PrepareEffects();
    UPROPERTY() TArray<TObjectPtr<USoundBase>> RoundSounds;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> CaseSounds;
    UPROPERTY() TObjectPtr<class UAudioComponent> HarbourAudio;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Trails;
    UPROPERTY() TArray<TObjectPtr<class UMaterialInterface>> TrailPaint;
    FFugaLightTrail TrailState[12];
    int32 NextTrail=0;
    FTimerHandle VisualTimer;
    FTimerHandle HarbourTimer;
    bool bLastLocked=true;
    bool bLastHorn=false;
};

UCLASS()
class AFugaPlate : public AActor
{
    GENERATED_BODY()
public:
    AFugaPlate();
    virtual void Tick(float Dt) override;
    float TiltDegrees() const { return Angle; }
    int32 Segments() const { return Remaining; }
    virtual void BeginPlay() override;
    bool RegisterHit(bool& bCleared);
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Board;
    UPROPERTY() TObjectPtr<USceneComponent> Hinge;
    UPROPERTY() TObjectPtr<class UStaticMesh> Disc;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Lamps;
    UPROPERTY() TObjectPtr<class UMaterialInterface> LitLamp;
    UPROPERTY() TObjectPtr<class UMaterialInterface> DarkLamp;
    UPROPERTY(ReplicatedUsing=OnRep_Cleared) uint8 Remaining = 3;
    float Angle=0, AngularSpeed=0;
    UFUNCTION() void OnRep_Cleared();
    FTimerHandle ResetTimer;
    FugaRules::Plate Counter;
};

UCLASS()
class AFugaGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AFugaGameMode();
    virtual void InitGameState() override;
    void CityAction(AFugaCharacter* Player, int32 Choice);
    void CityTick(float Dt);
    bool TradeAction(AFugaCharacter* Player,bool Drop);
    int32 AllocateFieldItem() { return NextFieldItem++; }
    void SpawnFieldCaches();
    void NoteBahiaConflict(FVector From,FVector To);
    bool IsBahiaClear(FVector At,const APawn* Ignore) const;
    TMap<int32,double> BahiaQuietUntil;
    int32 NextFieldItem=1;
    void TradeStep();
    double RefillAt[2]{};
    void ResetBank();
    void ClearJob(AFugaCharacter* Player);
    double BankTimeout=0;
    virtual void PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage) override;
    virtual FString InitNewPlayer(APlayerController* PC,const FUniqueNetIdRepl& UniqueId,const FString& Options,const FString& Portal) override;
    void LeavePlay(AController* Exiting);
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void Logout(AController* Exiting) override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
    void Interact(AFugaCharacter* Player, int32 ExpectedRevision, bool bDrop);
    void ResetRunner(AFugaCharacter* Player);
    void Eliminate(AFugaCharacter* Victim);
    void Throw(AFugaCharacter* Player,int32 ExpectedRevision);
#if !UE_BUILD_SHIPPING
    bool bVaranda=false;
    int32 Trial=0;
    int32 MetalHits=0;
    void PrepareTrial(int32 Mode);
    void StartTrial(bool Early=false);
#endif
    void FillTeams();
    void ToggleBots();
    bool CanToggleSimulation() const { return bSimulationAllowed; }
    void AdvanceBag(float Dt);
    void Store(AFugaCar* Car);
    void ReleaseCargo(AFugaCar* Car);
    void AssignCargo(AFugaCharacter* Player);
private:
    bool bSimulationAllowed=false;
    bool bBots=false;
    FugaRules::Round Rules;
    TWeakObjectPtr<AFugaCharacter> Holder;
    FVector CaseStart = FVector(1000,0,265);
    double RestartAt = -1;
    double BalanceAt = 0;
    FVector Flight = FVector::ZeroVector;
    double FlightEnd = 0;
    int32 FlightRevision=-1;
    FVector SafeBag = FVector(1000,0,265);
    bool AssignGarageVehicle(class AFugaPlayerController& PC,int32 Variant,bool bEast);
    void DropCase(bool bRecover);
    void Publish();
};

UCLASS()
class AFugaCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    AFugaCharacter(const FObjectInitializer& ObjectInitializer);
    int32 VisiblePack=0;
    virtual void Landed(const FHitResult& Hit) override;
    void ApplyImpactLoss(int32 Loss);
    float SprintSpeed() const;
    float ApplyPaceLimit(uint8 Mode);
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void Tick(float DeltaSeconds) override;
    bool HasCase() const;
    float MarkerSeconds = 0;
    bool bLastCleared = false;
    bool bShowGuide = true;
    bool bConfirmSound = true;
    bool bAutoReload = true;
    float Pulse = 0;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(Replicated) bool bHolstered = false;
    UPROPERTY(Replicated) bool bCompact = false;
    UPROPERTY(Replicated) uint8 PrimaryDesign = 0;
    UPROPERTY(Replicated) uint8 Pendant = 0;
    // Three two-bit choices per design. Selection is made in the training inventory.
    UPROPERTY(Replicated) uint64 AccessorySet = 0;
    uint8 ActiveKit() const;
    int32 DesignIndex() const { return bCompact ? 1 : PrimaryDesign; }
    // Picks a model through the server rules. Keys 1/2/3 are slots, so tests and menus choose models here.
    void SelectDesign(uint8 Choice,bool bToggle=false) { ServerDesign(Choice,bToggle); }
    void SuspendFieldPointer();
    UPROPERTY(Replicated) int32 Charge = 24;
    UPROPERTY(Replicated) int32 SpareCharge = 10;
    UPROPERTY(Replicated) double ReloadUntil = 0;
    UPROPERTY(Replicated) double EquipUntil = 0;
    int32 Capacity() const;
    FVector EquipmentAnchor() const;
    int32 Ammo() const { return bCompact ? SpareCharge : Charge; }
    double Clock() const;
    bool Sliding() const;
    int32 Cleared = 0;
    int32 Chain = 0;
    double LastClear = -10;
    float Aim = 0;
    // What opens a dynamic crosshair: the movement spread and the time since the last local shot.
    float CrosshairSpread() const { return MovementSpread(); }
    double ShotAge() const { return Clock()-LastShotAt; }
    UPROPERTY(Replicated) bool bTucked = false;
    float TuckBlend = 0;
    FFugaCarLook CarLook;
    float Sensitivity = .12f;
    float BaseFov = 94;
    FugaSettings::FPerspectiveOptions PerspectiveOptions;
    bool ShowsFirstPerson() const { return bShowingFirstPerson; }
    int32 MasterVolume = 100;
    bool AdjustMatchSetting(EFugaSetting Setting,int32 Direction);
    void SuspendMatchInput();
    void RebindKeys();
    uint32 KeyRevision = 0;
    void RefreshPractice();
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
    virtual FRotator GetBaseAimRotation() const override;
    UPROPERTY(Replicated) int32 BotNumber = 0;
    UPROPERTY(Replicated) bool bBotEast = false;
    UPROPERTY(Replicated) int32 HP = 100;
    UPROPERTY(Replicated) int32 Armor = 0;
    mutable FugaRules::PlateDisplay LocalPlateDisplay;
    UPROPERTY(Replicated) uint8 PlateVest = 0;
    UPROPERTY(Replicated) int32 KOs = 0;
    UPROPERTY(Replicated) double ReturnAt = 0;
    UPROPERTY(Replicated) double ShieldUntil = 0;
    UPROPERTY(Replicated) double UseStart = 0;
    // Timed supply in use (FugaTrade id), mirrored from the controller so every client animates it.
    bool ShowConsumeGesture() const;
    UPROPERTY(Replicated) uint8 Consuming = 0;
    UPROPERTY(Replicated) double ConsumeStart = 0;
    UPROPERTY(Replicated) double ConsumeEnd = 0;
    UPROPERTY(Replicated) TObjectPtr<AFugaCar> Ride;
    UPROPERTY(Replicated) uint8 RideSeat=0;
    FVector SeatedHead() const;
    static constexpr double SeatMeshHeight=172.;
    bool East() const;
    bool Out() const { return ReturnAt>0; }
    bool OnFootNow() const { return !Out() && !Ride; }
    bool IsBot() const {return BotNumber!=0;}
    int32 Plates() const { return FugaRules::PlateCount(Armor,PlateVest); }
    void SetPlateVest(uint8 Vest,bool bResetArmor);
    bool ApplyArmorPlate();
    FFugaHitFeedback Feedback;
    double HurtAt = -10;
    double ReactAt = -10;
    double UseLength = 0;
    int32 UseRevision = -1;
    bool bRagdoll = false;
    void StartLife(FVector Where, FRotator Facing);
    void HitRunner(AFugaCharacter* Other,TConstArrayView<FVector> Points,uint8 HeadMask=0x80);
    friend struct FFugaDamageTest;
    friend struct FFugaDamageNet;
    friend struct FFugaAimPoseTest;
    friend struct FFugaConsumeTest;
    // Caldeira. Slot zero leaves the previous loadout in the player's hands.
    UPROPERTY(Replicated) uint8 Utility = 0;
    UPROPERTY(Replicated) double BlindUntil = 0;
    UPROPERTY(Replicated) double GasUntil = 0;
    UPROPERTY(Replicated) double BurnUntil = 0;
    UPROPERTY(Replicated) double ThrowAt = -10;
    UPROPERTY(Replicated) TArray<double> UtilityReady;
    UFUNCTION(Server,Reliable) void ServerUtility(uint8 Slot);
    UFUNCTION(Server,Reliable) void ServerCast(uint8 Slot);
    void UtilityInput();
    void UtilityTick();
    void ResetUtilities();
    void UtilityDamage(int32 Amount, AFugaCharacter* Source, FVector Origin);
    uint8 LastUtility = 1;
    double UtilitySwitch = -10;
    double LastBurnTick = -10;
    double LastGasTick = -10;
    double LuredUntil = -10;
    FVector LurePoint = FVector::ZeroVector;
    void Think(float Dt);
    void Dismount(bool bForce,FRotator ExitView=FRotator::ZeroRotator);
    void UpdateState(float Dt);
    void UseCar();
    void Pass();
    void PracticeMode();
    void ReleaseUse();
    UFUNCTION(Server,Reliable) void ServerUseCar(FRotator ExitView);
    UFUNCTION(Server,Reliable) void ServerHatch();
    UFUNCTION(Server,Reliable) void ServerPass(int32 ExpectedRevision);
    UFUNCTION(Server,Reliable) void ServerRelease();
    UFUNCTION(Server,Unreliable) void ServerDrive(int8 Throttle,int8 Steer,bool bBrake);
    UFUNCTION(NetMulticast,Unreliable) void React(FVector_NetQuantizeNormal Direction);
    UFUNCTION(NetMulticast,Unreliable) void RemotePulse(const TArray<FVector_NetQuantize>& EndPoints);
    double RemoteAt=-10;
    UFUNCTION(Client,Reliable) void ConfirmOpponent(bool bDown,bool bHead,int32 Damage,bool bArmorHit,bool bArmorBreak);
    UFUNCTION(Client,Reliable) void ResetView(FVector Place);
    void Hatch(){ServerHatch();}
private:
    void LoadMatchSettings();
    FugaPerspective::FState Perspective;
    FugaPerspective::FShoulder Shoulder;
    void UpdateShoulder(float DeltaSeconds);
    bool bShowingFirstPerson=false;
    void SetPerspectiveVisibility(bool bFirstPerson);
    // Camera rig of the last aimed frame. Changing perspective or shoulder zoom keeps that world point under the reticle.
    float KeptThird=-1.f,KeptAim=0.f,KeptSide=1.f;
    FVector ShoulderCamera(const FVector& Eye,const FRotator& Look,float Third,float ShoulderAim,float Side) const;
    void KeepAimPoint();
    friend bool FugaPings::Aim(AFugaCharacter& Player, const APlayerController& Controller);
    friend bool FugaPings::Mark(AFugaCharacter& Player, const FVector& WorldPoint);
    friend TArray<FugaPings::FMarker> FugaPings::Active(const AFugaCharacter& Player);
    UFUNCTION(Server, Reliable)
    void ServerFugaPing(bool bFromMap, FVector_NetQuantize Request, FVector_NetQuantizeNormal Direction);
    UFUNCTION(Client, Reliable)
    void ClientFugaPing(int32 AuthorId, const FString& Author, FVector_NetQuantize Point, double ExpiresAt);
    TArray<FugaPings::FMarker> ReceivedPings;
    FVector LastPingPoint = FVector::ZeroVector;
    double LastPingExpiresAt = 0.0;
    double NextPingAt = 0.0;
    double ThinkAt = 0;
    double BotFireAt = 0;
    double HealAt = 0;
    double SendAt = 0;
    FVector Goal = FVector::ZeroVector;
    FVector LastBotPlace = FVector::ZeroVector;
    FVector AimBot = FVector::ZeroVector;
    TWeakObjectPtr<AFugaCharacter> Rival;
    bool bSeated = false;
    double NextManualReset = 0;
    FVector Reaction = FVector::ZeroVector;
    UPROPERTY() TObjectPtr<UCameraComponent> Eyes;
    UPROPERTY() TObjectPtr<UInputMappingContext> OnFoot;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Arms;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Prop;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> OuterProp;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> LocalTag;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RemoteTag;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Flash;

    UPROPERTY() TArray<TObjectPtr<class UAnimSequence>> Motions;
    UPROPERTY() TArray<TObjectPtr<class UStaticMesh>> Models;

    UPROPERTY() TArray<TObjectPtr<USoundBase>> ModelSounds;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> EstaloShots;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> EstaloReloads;

    UPROPERTY() TArray<TObjectPtr<USoundBase>> PolpaReloads;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> PolpaImpacts;
    TWeakObjectPtr<UAudioComponent> ReloadAudio;
    FTimerHandle ReloadAudioStart;
    double ReloadAudioUntil=0;
    UPROPERTY() TObjectPtr<USoundBase> Click;
    FFugaFootAudio FootAudio;
    void UpdateConsumeAudio();
    void StopConsumeAudio();
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(Transient) TArray<TObjectPtr<USoundBase>> ConsumeBank;
    TWeakObjectPtr<UAudioComponent> ConsumeVoice;
    double AudioUseStart=-1.;
    int32 AudioUseGroup=INDEX_NONE;
    int32 LastConsumeTake[8]={};
    UPROPERTY() TObjectPtr<USoundBase> HurtCue;
    UPROPERTY() TObjectPtr<USoundBase> Ping;
    UPROPERTY() TObjectPtr<USoundBase> Chime;
    double NextAttempt = 0;
    double NextAutoReload = 0;
    double ServerReady = 0;
    bool bFiring = false;
    bool bPressPending = false;
    int32 PressModel = INDEX_NONE;
    int32 BurstLeft = 0, ServerBurstLeft = 0;
    double ServerBurstUntil = 0;
    bool bAiming = false;
    // The local camera keeps its predicted state. Other clients only need the pose.
    UPROPERTY(Replicated) bool bAimPose = false;
    // The owner's camera is over the left shoulder: other clients mirror the body into a left-handed hold.
    UPROPERTY(Replicated) bool bLeftHold = false;
    UFUNCTION(Server,Reliable) void ServerLeftHold(bool bLeft);
    FFugaReloadView ViewReload, WorldReload;
    int32 LastPose = -1;
    int32 LastModel = -1, LastPendant = -1;
    TArray<int32> SoloOutfit;
    TArray<int32> SoloFace;
    float FootWeight=0, CrouchBlend=0, SlideSpeed=0;
    int32 LastBodyLook = INDEX_NONE;
    int32 LastViewLook = INDEX_NONE;
    float Gait = 0;
    float Sway = 0;
    float Kick = 0;
    float KickSpeed = 0;
    float Lean=0, Inertia=0, Dip=0, PrevVertical=0;
    // Supplies in the hand while Consuming (FugaConsumeRig.cpp).
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ViewSupply;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BodySupply;
    uint8 DressedSupply = 0;
    bool bSupplyShown = false;
    void UpdateConsume(bool bCarry);
    void PoseConsumeView();
    double LastEcho=-10;
    double AnimStart=-1;
    float SlideBlend = 0;
    FFugaLowMove LowMove;
    UPROPERTY(ReplicatedUsing=OnRep_LowMove) FFugaLowMove NetworkLowMove;
    UFUNCTION() void OnRep_LowMove();
    UFUNCTION(Server, Reliable) void ServerLowMove(uint16 Request);
    uint16 LowMoveRequest=0;
    double NextLowMove=0;
    bool bDuckHeld = false;
    bool CanUseLowMove() const;
    bool TrySlide();
    void SetLowMove(EFugaLowMove Move, double Now);
    void PublishLowMove();
    void UpdateLowMove();
    void UpdateLowPose(float Dt);
    void ResetLowMove();
    bool SetLowHeight(float HalfHeight);
    float LowEyeHeight() const;
    void LoadRig();
    void UpdateRig(float Dt);
    void PlayReloadAudio(int32 Design,float Phase,float Seconds);
    void StopReloadAudio();
    void EmitPulse();
    // Visible barrel tip: the camera model when bView, otherwise the model in the body's hands.
    FVector MuzzlePoint(bool bView) const;
    void Reload();
    void Swap();
    UFUNCTION(Server, Reliable) void ServerReload();
    UFUNCTION(Server, Reliable) void ServerSwap();
    UFUNCTION(Server, Reliable) void ServerDesign(uint8 Choice,bool bToggle=false);
    UFUNCTION(Server, Reliable) void ServerPendant();
    UFUNCTION(Server, Reliable) void ServerAccessorySet(uint64 Selection);
    bool bKitSent=false, bKitLocked=false;
    int32 LastKit=INDEX_NONE;
    UFUNCTION(NetMulticast, Unreliable) void Impact(FVector_NetQuantize10 Point, FVector_NetQuantizeNormal Normal, uint8 Surface, bool bFixed, bool bCarPanel, bool bTyre, bool bLamp);
    UFUNCTION(NetMulticast, Unreliable) void RunnerImpact(FVector_NetQuantize10 Point,bool bHead,uint8 Take);
    UFUNCTION(Server, Reliable) void ServerPace(uint8 Mode,bool bWantsAimPose);
    void UpdatePace();
    bool bShiftHeld=false, bSlowHeld=false;
    // Last pace sent by the owner: 1 is a sprint. Known on the owner and on the server.
    uint8 PaceMode=0;
    // A sprint with movement input: the trigger is released and the body faces its path.
    bool Sprinting() const;
    void UpdateFacing();
    double LastShotAt=-10;
    float MovementSpread() const;
    void Forward();
    void Backward();
    void Left();
    void Right();
    void Run();
    void Walk();
    void Duck();
    void StartSlide();
    void DuckOrSlide();
    void Stand();
    void StartFire();
    void UpdateClearance(FRotator Look);
    void StopFire();
    void StartAim();
    void ReleaseAim();
    void EndAim();
    void ToggleGuide();
    void ToggleSound();
    void TryPickup();
    void LeaveCase();
    void ResetPractice();
    UFUNCTION(Server, Reliable) void ServerInteract(int32 ExpectedRevision, bool bDrop);
    UFUNCTION(Server, Reliable) void ServerReset();
    UFUNCTION(Server, Reliable) void ServerViewAttempt(FRotator Look,uint8 ThirdWeight,uint8 ShoulderAim,int8 Side);
    void ServerAttempt_Implementation();
    void ResolveAttempt(FRotator View,float Third,float ShoulderAim,float Side=1.f);
    UFUNCTION(Client, Reliable) void ClientFeedback(bool bCleared);
};

UCLASS()
class AFugaHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
private:
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Relief;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Chart;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> MareSheet;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> BrumaPoints;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> BrumaIcons;
};
