#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ShadyportRules.h"
#include "ShadyportFpsRules.h"
#include "ShadyportRecoil.h"
#include "ShadyportPings.h"
#include "ShadyportReloadView.h"
#include "ShadyportPerspective.h"
#include "ShadyportSettings.h"
#include "ShadyportKeys.h"
#include "ShadyportLocomotion.h"
#include "ShadyportHitFeedback.h"
#include "ShadyportFootAudio.h"
#include "ShadyportCarLook.h"
#include "ShadyportRoadAck.h"
#include "ShadyportLootGesture.h"
#include "ShadyportDrink.h"
#include "ShadyportUnlock.h"
#include "ShadyportSmash.h"
#include "ShadyportGesture10.h"
#include "ShadyportCharacter.generated.h"

class UAudioComponent;
class UCameraComponent;
class UInputMappingContext;
class USoundBase;
class UStaticMeshComponent;
class AShadyportCar;
class AShadyportCharacter;

// Who put a runner down and how. The server keeps it through the knockdown and the feed shows it on the elimination.
struct FShadyportKillCredit
{
    TWeakObjectPtr<AShadyportCharacter> Killer,Helper;
    bool bHead=false,bSmoke=false,bBlind=false;
    uint8 WeaponId=255;
};

UCLASS()
class AShadyportCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    AShadyportCharacter(const FObjectInitializer& ObjectInitializer);
    // The object on its way to the backpack (ShadyportLootGesture.cpp). Only drawn, never decides what is taken.
    FShadyportLootThrow Loot;
    // ADREX and ORVEX, drunk with the free hand (ShadyportDrink.cpp).
    FShadyportDrink Drink;
    bool Drinking() const { return Drink.Start>=0. && Drink.bOwns; }
    // Opening a locked piece of loot with the pick (ShadyportUnlock.cpp). Zero while nothing is being opened.
    UPROPERTY(Replicated) double UnlockStart=0;
    UPROPERTY(Replicated) double UnlockEnd=0;
    // The handle of the piece, which the body turns to. For glass, the point of the blow.
    UPROPERTY(Replicated) FVector_NetQuantize UnlockAt=FVector::ZeroVector;
    // Model of a glass piece, which is broken with the elbow instead (ShadyportSmash.cpp).
    UPROPERTY(Replicated) uint8 UnlockGlass=0;
    FShadyportUnlock Unlock;
    FShadyportSmash Smash;
    // The free arm is at the glass and the other keeps the weapon.
    bool Smashing() const { return Smash.bOwns; }
    // Server only.
    void BeginUnlock(const FVector& Handle,double Seconds,uint8 Glass=0);
    void EndUnlock();
    // A supply or a lock has both hands, and the weapon is away.
    bool HandsTaken() const { return ShowConsumeGesture() || Unlock.bHands; }
    double ShownShotAt() const { return IsLocallyControlled() ? LastShotAt : RemoteAt; }
    // The weapon is over the left shoulder, so the right arm is free.
    bool LeftHold() const { return bLeftHold; }
    // An item left a container at this point. Full marks a complete stack of cash.
    UFUNCTION(NetMulticast,Unreliable) void ShowLoot(uint8 Kind,bool bFull,FVector_NetQuantize10 From,bool bInside=true);
    // A shelf goes into the sack, place by place in this order. One message for the whole gesture.
    UFUNCTION(NetMulticast,Unreliable) void ShowSweep(class AShadyportFieldCache* Shelf,const TArray<uint8>& Places);
    // It ended before the last object.
    UFUNCTION(NetMulticast,Reliable) void StopSweep();
    int32 VisiblePack=0;
    virtual void Landed(const FHitResult& Hit) override;
    virtual void NotifyJumpApex() override;
    double GroundClearance=0.;
    TOptional<double> FallOriginZ;
    UFUNCTION(NetMulticast,Unreliable) void JumpLanding(FVector_NetQuantize10 At,float FallSpeed);
    // Cars are floor like any other, never a base: a moving car drives out from under whoever stands on it.
    using ACharacter::SetBase;
    virtual void SetBase(FMovementBaseInterfaceData* Base,const FName Bone=NAME_None,bool bNotify=true) override;
    virtual void PostNetReceiveLocationAndRotation() override;
    void ApplyImpactLoss(int32 Loss);
    float SprintSpeed() const;
    float ApplyPaceLimit(uint8 Mode);
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void OnMovementModeChanged(EMovementMode PreviousMode,uint8 PreviousCustomMode=0) override;
    FCollisionResponseContainer WalkingResponses;
    FVector LastClearPosition=FVector::ZeroVector;
    bool CanExitNoclip() const;
    bool HasCase() const;
    float MarkerSeconds = 0;
    bool bLastCleared = false, bHeadMarker = false;
    bool bShowGuide = true;
    bool bConfirmSound = true;
    bool bConfirmDelete = true;
    bool bAutoReload = true;
    float Pulse = 0;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(Replicated) bool bHolstered = false;
    UPROPERTY(Replicated) bool bCompact = false;
    UPROPERTY(Replicated) uint8 PrimaryDesign = 0;
    UPROPERTY(Replicated) uint8 SidearmDesign = 1; // The pistol in the second slot.
    UPROPERTY(Replicated) uint8 Pendant = 0;
    // Three two-bit choices per design. Selection is made in the training inventory.
    UPROPERTY(Replicated) uint64 AccessorySet = 0;
    uint8 ActiveKit() const;
    int32 DesignIndex() const { return bCompact ? SidearmDesign : PrimaryDesign; }
    // Picks a model through the server rules. Keys 1/2/3 are slots, so tests and menus choose models here.
    void SelectDesign(uint8 Choice,bool bToggle=false) { ServerDesign(Choice,bToggle); }
    void SuspendFieldPointer();
    UPROPERTY(Replicated) int32 Charge = 24;
    UPROPERTY(Replicated) int32 SpareCharge = 10;
    UPROPERTY(Replicated) double ReloadUntil = 0;
    // The R-880 was empty and another shell follows the one going in.
    UPROPERTY(Replicated) bool bReloadChain = false;
    bool ShellFollows() const { return Ammo()+1<Capacity() && Reserve()>1; }
    // A shot may interrupt a reload that loads shell by shell. Bots always finish it.
    bool CanBreakReload() const;
    // No shot or reload before this: the weapon is still coming out of the holster.
    UPROPERTY(Replicated) double EquipUntil = 0;
    // The server's copy of the draw gesture, which decides EquipUntil. The body on screen runs the same one.
    FShadyportGesture10 DrawClock;
    void TickDrawClock(float Dt);
    // Another weapon or a grenade may be chosen before the draw ends: the gesture turns back from where it is.
    double SwapReady = 0;
    bool SwapLocked() const { return Clock()<FMath::Min(EquipUntil,SwapReady); }
    int32 Capacity() const;
    int32 Ammo() const { return bCompact ? SpareCharge : Charge; }
    // Rounds left to reload with. Bots and modes without a backpack never run out.
    int32 Reserve() const;
    double Clock() const;
    float Aim = 0;
    // What opens a dynamic crosshair: the movement spread and the time since the last local shot.
    FVector ShotOrigin() const { return GetActorLocation()+FVector(0,0,LowEyeHeight()); }
    float CrosshairSpread() const;
    // Looking through the AWX's scope, and the mouse scale that goes with its zoom.
    bool ScopeView() const;
    void StepScopeZoom(int32 Direction);
    float LookScale() const;
    double ShotAge() const { return Clock()-LastShotAt; }
    // Length of the raised weapon that does not fit before the obstacle ahead, in cm.
    float DrawIn = 0;
    FShadyportCarLook CarLook;
    float Sensitivity = .12f;
    float BaseFov = 94;
    ShadyportSettings::FPerspectiveOptions PerspectiveOptions;
    int32 MasterVolume = 100;
    bool AdjustMatchSetting(EShadyportSetting Setting,int32 Direction);
    void SuspendMatchInput();
    void RebindKeys();
    uint32 KeyRevision = 0;
    void RefreshPractice();
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
    virtual FRotator GetBaseAimRotation() const override;
    UPROPERTY(Replicated) int32 BotNumber = 0;
    UPROPERTY(Replicated) bool bBotEast = false;
    UPROPERTY(Replicated) int32 HP = 100;
    UPROPERTY(Replicated) int32 TemporaryHP = 0;
    UPROPERTY(Replicated) double TemporaryUntil=0.;
    UPROPERTY(Replicated) double AdrenalineReady=0.;
    UPROPERTY(Replicated) double RegeneratorStart=-1.;
    int32 RegeneratorGranted=0;
    double RecoveryWait(int32 Id,double Now,float& Duration) const;
    int32 EffectiveHealth();
    void ApplyEffectiveDamage(int32 Remaining,int32 Protection);
    UPROPERTY(Replicated) int32 Armor = 0;
    mutable ShadyportRules::PlateDisplay LocalPlateDisplay;
    UPROPERTY(Replicated) uint8 PlateVest = 0;
    int32 PlateRemainder = 0; // Server only, reset on vest replacement.
    UPROPERTY(Replicated) int32 KOs = 0;
    UPROPERTY(Replicated) double ReturnAt = 0;
    UPROPERTY(Replicated) double ShieldUntil = 0;
    UPROPERTY(Replicated) double UseStart = 0;
    // Timed supply in use (ShadyportTrade id), mirrored from the controller so every client animates it.
    uint8 SupplyInHand() const;
    bool ShowConsumeGesture() const;
    UPROPERTY(Replicated) uint8 Consuming = 0;
    UPROPERTY(Replicated) double ConsumeStart = 0;
    UPROPERTY(Replicated) double ConsumeEnd = 0;
    UPROPERTY(Replicated) TObjectPtr<AShadyportCar> Ride;
    UPROPERTY(Replicated) uint8 RideSeat=0;
    FVector SeatedHead() const;
    static constexpr double SeatMeshHeight=172.;
    bool East() const;
    bool Out() const { return ReturnAt>0; }
    // Knockdown (ShadyportSquad.cpp). A knocked runner crawls, cannot fight, drive or interact,
    // and keeps DownHP for an opponent to finish. Visuals read Downed(), Rescuer/Patient and Consuming.
    UPROPERTY(Replicated) bool bKnocked = false;
    UPROPERTY(Replicated) int32 DownHP = 0;
    UPROPERTY(Replicated) double DownAt = 0;
    // On the patient: the squad mate reviving it and the revive window (server clock).
    UPROPERTY(Replicated) TObjectPtr<AShadyportCharacter> Rescuer;
    UPROPERTY(Replicated) double RescueStart = 0;
    UPROPERTY(Replicated) double RescueEnd = 0;
    // On the reviver: the knocked squad mate it is reviving.
    UPROPERTY(Replicated) TObjectPtr<AShadyportCharacter> Patient;
    bool Downed() const { return bKnocked && !Out(); }
    // Standing or knocked: still in the fight and can be hit.
    bool Present() const { return !Out() && !Ride; }
    bool OnFootNow() const { return !Out() && !Ride && !bKnocked && !Tumbling(); }
    // Knocked over by a car (ShadyportRunOver.cpp): out of action for 2 s, then back on foot.
    double TumbleAt = -10;
    FVector TumbleDirection = FVector::ZeroVector;
    bool Tumbling() const;
    void TumbleTick();
    int32 SquadId() const;
    bool SquadMate(const AShadyportCharacter& Other) const;
    bool CarriesSyringe() const;
    void DownTick(float Dt);
    bool RecoveringFromPainkillers() const { return PainkillerRecoveryStart >= 0.; }
    void StartPainkillerRecovery(double Now);
    int32 TickPainkillerRecovery(double Now);
    void SetHealthAfterDamage(int32 Health,int32 Protection);
    void StopRescue(bool bNotice);
    void Knock();
    void StandUp(int32 Health);
    float BleedCarry = 0;
    bool bWasDown = false;
    bool IsBot() const {return BotNumber!=0;}
    int32 Plates() const { return ShadyportRules::PlateCount(Armor,PlateVest); }
    void SetPlateVest(uint8 Vest,bool bResetArmor);
    bool ApplyArmorPlate();
    FShadyportHitFeedback Feedback;
    double HurtAt = -10;
    double ReactAt = -10;
    double UseLength = 0;
    int32 UseRevision = -1;
    bool bRagdoll = false;
    void StartLife(FVector Where, FRotator Facing);
    void HitRunner(AShadyportCharacter* Other,TConstArrayView<FVector> Points,uint16 HeadMask=0x8000,double ShotAge=0.,uint16 LegMask=0x8000);
    friend struct FShadyportDamageTest;
    friend struct FShadyportSeatTest;
    friend struct FShadyportDamageNet;
    friend struct FShadyportStreetRun;
    friend struct FShadyportLowShotTest;
    friend struct FShadyportAimPoseTest;
    friend struct FShadyportScopeTest;
    friend struct FShadyportPoseMotionTest;
    friend struct FShadyportConsumeTest;
    // Caldera. Slot zero leaves the previous loadout in the player's hands.
    UPROPERTY(Replicated) uint8 Utility = 0;
    TWeakObjectPtr<AShadyportCharacter> FlashSource;
    // Server only, while knocked: the last opponent to knock or finish this runner.
    FShadyportKillCredit DownCredit;
    FShadyportKillCredit KillCredit(const AShadyportCharacter& Victim,bool bHead,bool bSmoke,uint8 WeaponId) const;
    static void RecordKill(const AShadyportCharacter& Victim,const FShadyportKillCredit& Credit);
    UPROPERTY(Replicated) double BlindUntil = 0;
    UPROPERTY(Replicated) double GasUntil = 0;
    UPROPERTY(Replicated) double BurnUntil = 0;
    UPROPERTY(Replicated) double ThrowAt = -10;
    UFUNCTION(Server,Reliable) void ServerUtility(uint8 Slot);
    UFUNCTION(Server,Reliable) void ServerCast(uint8 Slot);
    void UtilityInput();
    void UtilityTick();
    void ResetUtilities();
    void UtilityDamage(int32 Amount, AShadyportCharacter* Source, FVector Origin,uint8 Kind=255);
    bool PreparingThrow() const { return PreparedUtility!=0 && PreparedUtility==Utility; }
    UPROPERTY(Replicated) double ThrowReleaseAt=-1.;
    static constexpr double ThrowWindup=.45;
    static constexpr double ThrowForward=.15;
    // From the release: weapon ready again, then the next grenade.
    static constexpr double ThrowRecovery=.60;
    static constexpr double ThrowCooldown=1.;
    // Local sound of the pin, for every character this client sees.
    bool bCockingHeard=false;
    TWeakObjectPtr<class UAudioComponent> PinSound;
    bool HoldingThrow() const { return HeldUtility && HeldUtility==Utility; }
    FVector GrenadeHandPosition() const;
    bool WindingUp() const { return Utility && ThrowReleaseAt>=0.; }
    float ThrowPull=0, ThrowSwing=0, ThrowRate=0;
    // Hands empty before the grenade was taken out.
    bool bThrowCarry=false;
    // Presentation only. Server time estimates can jump during the first seconds of a connection.
    double SeenThrowAt=-10., LocalSweepStart=-1., LocalReleaseTime=-10.;
    double ThrowPoseAge() const;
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
    // The local exit ring and door opening share the same hold duration.
    void PressCar();
    void ReleaseCar();
    void CarHoldTick();
    float CarHoldFraction() const;
    // Seat picker (ShadyportSeats.cpp). True when the key or the mouse movement belongs to it.
    bool SeatInput(const struct FKey& Key);
    bool MoveSeatPointer(float DX,float DY);
    UFUNCTION(Server,Reliable) void ServerChangeSeat(uint8 Seat);
    static constexpr double CarHoldSeconds = .55;
    // Interact key. When the car shares it: on foot, a nearby interaction comes before the car.
    // Inside, a tap works the trunk and a longer press starts the exit hold.
    void PressUse();
    void ReleaseUseKey();
    void CancelUseTap();
    static constexpr double UseTapSeconds = .2;
    void Pass();
    void ReleaseUse();
    void ServerUseCar(FRotator ExitView);
    UFUNCTION(Server,Reliable) void ServerUseVehicle(AShadyportCar* Target,FRotator ExitView);
    UFUNCTION(Server,Reliable) void ServerExitHold(bool Start);
    UFUNCTION(Server,Reliable) void ServerHatch(AShadyportCar* Target=nullptr);
    UFUNCTION(Server,Reliable) void ServerPass(int32 ExpectedRevision);
    UFUNCTION(Server,Reliable) void ServerRelease();
    UFUNCTION(Server,Unreliable) void ServerDrive(int8 Throttle,int8 Steer,bool bBrake,int8 PitchInput);
    UFUNCTION(NetMulticast,Unreliable) void React(FVector_NetQuantizeNormal Direction);
    UFUNCTION(NetMulticast,Unreliable) void RemotePulse(const TArray<FVector_NetQuantize>& EndPoints);
    double RemoteAt=-10;
    UFUNCTION(Client,Reliable) void ConfirmOpponent(bool bDown,bool bHead,int32 Damage,int32 ArmorDamage,bool bArmorBreak,bool bRaven=false);
    UFUNCTION(Client,Reliable) void ConfirmKnock();
    void RecordKnock(const FShadyportKillCredit& Credit);
    UFUNCTION(Client,Reliable) void ResetView(FVector Place);
    // Struck by a car: the server launches the body, the owning client predicts the same launch.
    void Strike(const FVector& Launch);
    UFUNCTION(Client,Reliable) void ClientStrike(FVector_NetQuantize10 Launch);
    // Knocked over by a car, never hurt (ShadyportImpact::RunOver). Every machine starts the 2 s fall.
    void KnockOver(const FVector& Direction);
    UFUNCTION(NetMulticast,Reliable) void Tumble(FVector_NetQuantizeNormal Direction);
private:
    UPROPERTY(Replicated) double PainkillerRecoveryStart=-1.;
    int32 PainkillerRecoveryGranted=0;
    void LoadMatchSettings();
    ShadyportPerspective::FShoulder Shoulder;
    void UpdateScopeZoom(float DeltaSeconds);
    int32 ScopeZoomLevel=0;
    float ScopeCurrentFov=ShadyportPerspective::ScopeFov;
    void UpdateShoulder(float DeltaSeconds);
    // Tight corners pull the lens into the head: the own body is hidden from the owner until it clears.
    void SetOwnBodyHidden(bool bHide);
    // Camera rig of the last aimed frame. Changing shoulder zoom or side keeps that world point under the reticle.
    float KeptAim=-1.f,KeptSide=1.f;
    FVector ShoulderCamera(const FVector& Eye,const FRotator& Look,float ShoulderAim,float Side) const;
    void KeepAimPoint();
    friend bool ShadyportPings::Aim(AShadyportCharacter& Player, const APlayerController& Controller);
    friend bool ShadyportPings::Mark(AShadyportCharacter& Player, const FVector& WorldPoint);
    friend TArray<ShadyportPings::FMarker> ShadyportPings::Active(const AShadyportCharacter& Player);
    UFUNCTION(Server, Reliable)
    void ServerShadyportPing(bool bFromMap, FVector_NetQuantize Request, FVector_NetQuantizeNormal Direction);
    UFUNCTION(Client, Reliable)
    void ClientShadyportPing(int32 AuthorId, const FString& Author, FVector_NetQuantize Point, double ExpiresAt);
    TArray<ShadyportPings::FMarker> ReceivedPings;
    FVector LastPingPoint = FVector::ZeroVector;
    double LastPingExpiresAt = 0.0;
    double NextPingAt = 0.0;
    double ThinkAt = 0;
    double BotFireAt = 0;
    UFUNCTION(Server,Unreliable) void ServerRoadInput(AShadyportCar* Vehicle,uint32 Command,int8 Pedal,int8 Steer,bool Hand,int8 Pitch);
    UFUNCTION(Client,Unreliable) void ClientRoadAck(AShadyportCar* Vehicle,const FShadyportRoadAck& Ack);
    double SendAt = 0;
    FVector Goal = FVector::ZeroVector;
    FVector AimBot = FVector::ZeroVector;
    TWeakObjectPtr<AShadyportCharacter> Rival;
    bool bSeated = false;
    FVector Reaction = FVector::ZeroVector;
    UPROPERTY() TObjectPtr<UCameraComponent> Eyes;
    UPROPERTY() TObjectPtr<UInputMappingContext> OnFoot;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> OuterProp;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> RemoteTag;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Flash;

    UPROPERTY() TArray<TObjectPtr<class UAnimSequence>> Motions;
    UPROPERTY() TArray<TObjectPtr<class UStaticMesh>> Models;

    UPROPERTY() TArray<TObjectPtr<USoundBase>> ModelSounds;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> SnapShots;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> SnapReloads;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> EmptyReloads;

    UPROPERTY() TArray<TObjectPtr<USoundBase>> PulpReloads;
    UPROPERTY() TObjectPtr<USoundBase> BoltCycle;
    UPROPERTY() TArray<TObjectPtr<USoundBase>> PulpImpacts;
    TWeakObjectPtr<UAudioComponent> ReloadAudio, PumpAudio;
    FTimerHandle ReloadAudioStart;
    double ReloadAudioUntil=0;
    double EquipSeen=0, EquipShown=0; // The draw on screen and the end of its body clip.
    double ReloadCycleUntil=0; // The cycle on screen, to notice each new shell.
    UPROPERTY() TObjectPtr<USoundBase> Click;
    FShadyportFootAudio FootAudio;
    void UpdateConsumeAudio();
    void StopConsumeAudio();
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(Transient) TArray<TObjectPtr<USoundBase>> ConsumeBank;
    TWeakObjectPtr<UAudioComponent> ConsumeVoice;
    double AudioUseStart=-1.;
    int32 AudioUseGroup=INDEX_NONE;
    int32 LastConsumeTake[8]={};
    UPROPERTY() TArray<TObjectPtr<USoundBase>> HurtCues;
    UPROPERTY() TObjectPtr<USoundBase> Ping;
    double NextAttempt = 0;
    // The AWX's own cadence, kept while another weapon is in the hand: the server's and the owner's.
    double BoltReady = 0, BoltAttempt = 0;
    int32 AttemptModel = INDEX_NONE;
    void SwapCadence(int32 From);
    ShadyportFps::FVerticalRecoil VerticalRecoil;
    double NextAutoReload = 0;
    double ServerReady = 0;
    bool bFiring = false;
    bool bPressPending = false;
    int32 PressModel = INDEX_NONE;
    int32 HolsteredModel = INDEX_NONE;
    bool bHeldForRedraw = false;
    int32 BurstLeft = 0, ServerBurstLeft = 0;
    double ServerBurstUntil = 0;
    bool bAiming = false;
    // The sight was released right after a shot and leaves once ShotAimLock has passed.
    bool bAimReleasePending = false;
    // The local camera keeps its predicted state. Other clients only need the pose.
    UPROPERTY(Replicated) bool bAimPose = false;
    // The owner's camera is over the left shoulder: other clients mirror the body into a left-handed hold.
    UPROPERTY(Replicated) bool bLeftHold = false;
    UFUNCTION(Server,Reliable) void ServerLeftHold(bool bLeft);
    FShadyportReloadView WorldReload;
    int32 LastPose = -1;
    int32 LastModel = -1, LastPendant = -1;
    // Street character worn by this runner (ShadyportStreetRunner.cpp).
    TArray<uint8> StreetWorn;
    bool bStreetSent=false;
    double StreetSince=0;
    void UpdateStreet(bool bLocal);
    // Whether this runner is Raven. It follows the replicated look, so the server knows without rendering.
    bool WearsRaven() const;
    float FootWeight=0, CrouchBlend=0;
    int32 LastBodyLook = INDEX_NONE;
    float Gait = 0;
    float Kick = 0;
    float KickSpeed = 0;
    // Supplies in the hand while Consuming (ShadyportConsumeRig.cpp).
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BodySupply;
    uint8 DressedSupply = 0;
    bool bSupplyShown = false;
    void UpdateConsume(bool bCarry);
    double LastEcho=-10;
    double AnimStart=-1;
    void UpdateLowPose(float Dt);
    bool SetLowHeight(float HalfHeight);
    float LowEyeHeight() const;
    void LoadRig();
    void UpdateRig(float Dt);
    void PlayReloadAudio(int32 Design,float Phase,float Seconds);
    void StopReloadAudio();
    void CancelReload();
    void PlayPumpAudio(int32 Design); // INDEX_NONE cuts it.
    void EmitPulse();
    uint16 TraceAttempt(FRotator View,float Third,float ShoulderAim,float Side,int32 Sequence,bool Visual,uint16 Seen=0);
    // Visible barrel tip of the model in the body's hands.
    FVector MuzzlePoint() const;
    void Reload();
    // Server and owner: the magazine or the next shell goes in, on foot or in a seat.
    void TickReload();
    // In a seat: reloads and supplies run on their clock and sound, with no gesture and nothing in the hands.
    void SeatTick(float Dt);
    int32 SeatModel=INDEX_NONE; // The weapon chosen in the seat, to hear each change.
    void Swap();
    UFUNCTION(Server, Reliable) void ServerReload();
    UFUNCTION(Server, Reliable) void ServerSwap();
    UFUNCTION(Server, Reliable) void ServerDesign(uint8 Choice,bool bToggle=false);
    UFUNCTION(Server, Reliable) void ServerPendant();
    UFUNCTION(Server, Reliable) void ServerAccessorySet(uint64 Selection);
    bool bKitSent=false, bKitLocked=false;
    int32 LastKit=INDEX_NONE;
    UFUNCTION(NetMulticast, Unreliable) void Impact(FVector_NetQuantize10 Point, FVector_NetQuantizeNormal Normal, uint8 Surface, bool bFixed, bool bCarPanel, bool bTyre, bool bLamp);
    UFUNCTION(NetMulticast, Unreliable) void RunnerImpact(AShadyportCharacter* Victim,FVector_NetQuantize10 Point,bool bHead,uint8 Take);
    UFUNCTION(Server, Reliable) void ServerPace(uint8 Mode,bool bWantsAimPose);
    void UpdatePace();
    bool bShiftHeld=false, bSlowHeld=false;
    bool bRecoveredRun:1=false;
    // A trigger press with the sprint key held: the run pace stays until the shots are over.
    bool bFireBreaksSprint:1=false;
    // Last pace sent by the owner: 1 is a sprint. Known on the owner and on the server.
    uint8 PaceMode=0;
    // A sprint with movement input: starting it releases the trigger and the body faces its path.
    bool Sprinting() const;
    void UpdateFacing();
    double LastShotAt=-10;
    float MovementSpread() const;
    ShadyportFps::FSpread ShotSpread() const;
    void Forward();
    void Backward();
    void Left();
    void Right();
    void Rise();
    void Run();
    void Walk();
    void Duck();
    void Stand();
    void StartFire();
    void ReleaseUtility(uint8 Slot);
    void StopPreparingThrow();
    UPROPERTY(Replicated) uint8 HeldUtility=0;
    UFUNCTION(Server,Reliable) void ServerHoldUtility(uint8 Slot);
    double HoldStarted=-1.;
    // Owner-only visual prediction, in local world time. Never sent to the server.
    double LocalPullStarted=-1., LocalCastDeadline=-1.;
    FVector LocalCastOrigin=FVector::ZeroVector, LocalCastVelocity=FVector::ZeroVector;
    UPROPERTY(Replicated) uint8 PreparedUtility=0;
    UFUNCTION(Server,Reliable) void ServerPrepareThrow(uint8 Slot);
    void ReleaseFire();
    bool UtilityHandReady() const;
    void PrepareThrow();
    void StopFire();
    void StartAim();
    void ReleaseAim();
    void EndAim();
    void ToggleGuide();
    friend struct FShadyportDownTest;
    friend struct FShadyportAlphaNet;
    void GiveUpInput(bool bHeld);
    void TryPickup();
    void LeaveCase();
    UFUNCTION(Server, Reliable) void ServerInteract(int32 ExpectedRevision, bool bDrop);
    UFUNCTION(Server, Reliable) void ServerViewAttempt(FRotator Look,uint8 ShoulderAim,int8 Side,uint16 Seen=0);
    void ServerAttempt_Implementation();
    // Third>0 shoots from the shoulder lens (players), 0 from the eyes (bots and server-side attempts).
    void ResolveAttempt(FRotator View,float Third,float ShoulderAim,float Side=1.f,uint16 Seen=0);
};
