#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerState.h"
#include "ShadyportRules.h"
#include "ShadyportFpsRules.h"
#include "ShadyportPings.h"
#include "ShadyportReloadView.h"
#include "ShadyportPerspective.h"
#include "ShadyportSettings.h"
#include "ShadyportKeys.h"
#include "ShadyportLocomotion.h"
#include "ShadyportHitFeedback.h"
#include "ShadyportFootAudio.h"
#include "ShadyportCarLook.h"
#include "ShadyportGame.generated.h"

class UAudioComponent;
class UCameraComponent;
class UInputMappingContext;
class USoundBase;
class UStaticMeshComponent;
class AShadyportCharacter;
class AShadyportCar;
struct FShadyportKill
{
    FString Killer,Victim,Assist;
    // Guild tag (sigla) of each name, as on the nametag, or empty without a guild.
    FString KillerTag,VictimTag,AssistTag;
    // Packed guild emblem of each name (ShadyportGuildEmblem::PackLook), or -1 without a guild.
    int32 KillerLook=-1,VictimLook=-1,AssistLook=-1;
    int32 KillerJob=0,VictimJob=0,AssistJob=0;
    bool Head=false,Smoke=false,Blind=false,FlashAssist=false;
    uint8 WeaponId=255;
    double At=0;
};

struct FShadyportLightTrail
{
    FVector Start, End;
    float Life=0;
};

UCLASS()
class AShadyportPlayerState : public APlayerState
{
    GENERATED_BODY()
public:
    UPROPERTY(Replicated) uint8 Profile = 0;
    UPROPERTY(Replicated) uint8 MarketPack = 0;
    // Saved street look of this player, one byte per field of ShadyportStreet::EField.
    UPROPERTY(Replicated) TArray<uint8> Street;
    UFUNCTION(Server,Reliable) void ServerStreet(const TArray<uint8>& Look);
    UPROPERTY(Replicated) bool bWanted = false;
    UPROPERTY(Replicated) bool bEast = false;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(Replicated) int32 Knockouts = 0;
    UPROPERTY(Replicated) bool bReturning = false;
    // Squad of up to three on the same side, inside this room (ShadyportSquad.cpp). Zero is solo.
    // Guilds will later fill this id when the squad joins the room together.
    UPROPERTY(Replicated) int32 Squad = 0;
    // Pending invitation: the player id that invited this player, or zero.
    UPROPERTY(Replicated) int32 SquadInviteFrom = 0;
    double SquadInviteUntil = 0;
    // Guild shown on the nametag (UI/ShadyportNametags.cpp): exactly three letters A to Z and the
    // packed emblem of ShadyportGuildEmblem, or an empty tag and -1 without a guild.
    UPROPERTY(Replicated) FString GuildTag;
    UPROPERTY(Replicated) int32 GuildLook = -1;
    UFUNCTION(Server,Reliable) void ServerGuild(const FString& Tag,int32 Look);
    // Server only: tag and emblem came signed in the guild squad ticket. ServerGuild must not replace them.
    bool bGuildSigned = false;
};

UCLASS()
class AShadyportGameState : public AGameStateBase
{
    GENERATED_BODY()
public:
    TSharedPtr<struct FShadyportBlock> Block;
    UPROPERTY(Replicated) bool bCity = false;
    // Alpha-Tester room in Pátio da Foz. Set once by the server.
    UPROPERTY(Replicated) bool bAlpha = false;
    UPROPERTY(Replicated) bool bSealBroken = false;
    UPROPERTY(Replicated) int32 Carrier = -1;
    UPROPERTY(Replicated) int32 Revision = 0;
    UPROPERTY(Replicated) FVector Bag = FVector(1000,0,265);
    UPROPERTY(Replicated) FVector Pier = FVector(16700,0,100);
    UPROPERTY(Replicated) double StartSeconds = -1;
    UPROPERTY(Replicated) int32 HoldStart = -1;
    UPROPERTY(Replicated) TObjectPtr<AShadyportCharacter> Courier;
    UPROPERTY(Replicated) TObjectPtr<AShadyportCar> Cargo;
    UPROPERTY(Replicated) bool bLocked = true;
    UPROPERTY(Replicated) bool bFlying = false;
    UPROPERTY(Replicated) float BagYaw = 0;
    UPROPERTY(Replicated) int32 BotCount = 0;
    UPROPERTY(Replicated) FVector Beacon = FVector(1000,0,265);
    UPROPERTY(Replicated) double BeaconTime = 0;
    int32 Elapsed() const;
    void ShowTrail(FVector Start,FVector End,int32 Design);
    UFUNCTION(NetMulticast,Unreliable)
    void CaseSound(uint8 Cue,FVector_NetQuantize At);
    TArray<FShadyportKill> Kills;
    UFUNCTION(NetMulticast,Reliable)
    void AnnounceKill(const FString& KillerName,const FString& KillerTag,int32 KillerLook,uint8 KillerRole,
                      const FString& VictimName,const FString& VictimTag,int32 VictimLook,uint8 VictimRole,
                      const FString& AssistName,const FString& AssistTag,int32 AssistLook,uint8 AssistRole,
                      bool bHead,bool bSmoke,bool bBlind,uint8 WeaponId);
    double LastBounceAudio=-1.0;
    virtual void Tick(float Dt) override;
    AShadyportGameState();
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
    FShadyportLightTrail TrailState[12];
    int32 NextTrail=0;
    FTimerHandle VisualTimer;
    FTimerHandle HarbourTimer;
    bool bLastLocked=true;
};

UCLASS()
class AShadyportPlate : public AActor
{
    GENERATED_BODY()
public:
    AShadyportPlate();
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
    ShadyportRules::Plate Counter;
};

UCLASS()
class AShadyportGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AShadyportGameMode();
    virtual void InitGameState() override;
    // Every rename (login, setname) keeps the 3 to 10 character rule of the nametags.
    virtual void ChangeName(AController* Controller,const FString& NewName,bool bNameChange) override;
    void CityAction(AShadyportCharacter* Player, int32 Choice);
    void CityTick(float Dt);
    bool TradeAction(AShadyportCharacter* Player,bool Drop);
    int32 AllocateFieldItem() { return NextFieldItem++; }
    void SpawnFieldCaches();
    void NoteBahiaConflict(FVector From,FVector To);
    bool IsBahiaClear(FVector At,const APawn* Ignore) const;
    TMap<int32,double> BahiaQuietUntil;
    int32 NextFieldItem=1;
    void TradeStep();
    double RefillAt[2]{};
    void ResetBank();
    void ClearJob(AShadyportCharacter* Player);
    double BankTimeout=0;
    virtual FString InitNewPlayer(APlayerController* PC,const FUniqueNetIdRepl& UniqueId,const FString& Options,const FString& Portal) override;
    void LeavePlay(AController* Exiting);
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void Logout(AController* Exiting) override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
    void Interact(AShadyportCharacter* Player, int32 ExpectedRevision, bool bDrop);
    void ResetRunner(AShadyportCharacter* Player);
    void Eliminate(AShadyportCharacter* Victim);
    // Health reached zero from damage: knocked when a squad mate stands or the runner carries a syringe.
    void Fall(AShadyportCharacter* Victim);
    // Knocked squad mates die when nobody in the squad stands any more.
    void CheckSquadWipe(int32 Squad);
    bool SquadInteract(AShadyportCharacter* Player);
    void LeaveSquad(class AShadyportPlayerState* PS);
    int32 NextSquad=1;
    // Guild squads (ShadyportGuildTicket) by service id, mapped to room squad ids.
    TMap<FString,int32> GuildSquads;
    void JoinGuildSquad(class AShadyportPlayerState& PS,const FString& GuildSquad,const FString& Tag,const FString& Emblem);
    void Throw(AShadyportCharacter* Player,int32 ExpectedRevision);
#if !UE_BUILD_SHIPPING
    bool bVaranda=false;
    int32 Trial=0;
    int32 MetalHits=0;
    void PrepareTrial(int32 Mode);
    void StartTrial(bool Early=false);
#endif
    void AdvanceBag(float Dt);
    void Store(AShadyportCar* Car);
    void ReleaseCargo(AShadyportCar* Car);
    void AssignCargo(AShadyportCharacter* Player);
private:
    ShadyportRules::CaseState Rules;
    TWeakObjectPtr<AShadyportCharacter> Holder;
    FVector CaseStart = FVector(1000,0,265);
    FVector Flight = FVector::ZeroVector;
    double FlightEnd = 0;
    int32 FlightRevision=-1;
    FVector SafeBag = FVector(1000,0,265);
    bool AssignGarageVehicle(class AShadyportPlayerController& PC,int32 Variant,bool bEast);
    void DropCase(bool bRecover);
    void Publish();
};

UCLASS()
class AShadyportCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    AShadyportCharacter(const FObjectInitializer& ObjectInitializer);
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
    FShadyportCarLook CarLook;
    float Sensitivity = .12f;
    float BaseFov = 94;
    ShadyportSettings::FPerspectiveOptions PerspectiveOptions;
    bool ShowsFirstPerson() const { return bShowingFirstPerson; }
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
    UPROPERTY(Replicated) int32 Armor = 0;
    mutable ShadyportRules::PlateDisplay LocalPlateDisplay;
    UPROPERTY(Replicated) uint8 PlateVest = 0;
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
    void HitRunner(AShadyportCharacter* Other,TConstArrayView<FVector> Points,uint8 HeadMask=0x80);
    friend struct FShadyportDamageTest;
    friend struct FShadyportDamageNet;
    friend struct FShadyportStreetRun;
    friend struct FShadyportLowShotTest;
    friend struct FShadyportAimPoseTest;
    friend struct FShadyportPoseMotionTest;
    friend struct FShadyportConsumeTest;
    // Caldeira. Slot zero leaves the previous loadout in the player's hands.
    UPROPERTY(Replicated) uint8 Utility = 0;
    TWeakObjectPtr<AShadyportCharacter> FlashSource;
    void RecordKill(AShadyportCharacter& Victim,bool bHead,bool bSmoke,uint8 WeaponId);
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
    void UtilityDamage(int32 Amount, AShadyportCharacter* Source, FVector Origin,uint8 Kind=255);
    bool PreparingThrow() const { return PreparedUtility!=0 && PreparedUtility==Utility; }
    float ThrowPull=0, ThrowSwing=0;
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
    // Entering is instant; leaving a car needs the key held for CarHoldSeconds (local only).
    void PressCar();
    void ReleaseCar();
    void CarHoldTick();
    float CarHoldFraction() const;
    static constexpr double CarHoldSeconds = .55;
    void Pass();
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
    // Struck by a car: the server launches the body, the owning client predicts the same launch.
    void Strike(const FVector& Launch);
    UFUNCTION(Client,Reliable) void ClientStrike(FVector_NetQuantize10 Launch);
    // Knocked over by a car, never hurt (ShadyportImpact::RunOver). Every machine starts the 2 s fall.
    void KnockOver(const FVector& Direction);
    UFUNCTION(NetMulticast,Reliable) void Tumble(FVector_NetQuantizeNormal Direction);
private:
    void LoadMatchSettings();
    ShadyportPerspective::FState Perspective;
    ShadyportPerspective::FShoulder Shoulder;
    void UpdateShoulder(float DeltaSeconds);
    bool bShowingFirstPerson=false;
    void SetPerspectiveVisibility(bool bFirstPerson);
    // Camera rig of the last aimed frame. Changing perspective or shoulder zoom keeps that world point under the reticle.
    float KeptThird=-1.f,KeptAim=0.f,KeptSide=1.f;
    FVector ShoulderCamera(const FVector& Eye,const FRotator& Look,float Third,float ShoulderAim,float Side) const;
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
    double HealAt = 0;
    double SendAt = 0;
    FVector Goal = FVector::ZeroVector;
    FVector AimBot = FVector::ZeroVector;
    TWeakObjectPtr<AShadyportCharacter> Rival;
    bool bSeated = false;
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
    FShadyportFootAudio FootAudio;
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
    // The sight was released right after a shot and leaves once ShotAimLock has passed.
    bool bAimReleasePending = false;
    // The local camera keeps its predicted state. Other clients only need the pose.
    UPROPERTY(Replicated) bool bAimPose = false;
    // The owner's camera is over the left shoulder: other clients mirror the body into a left-handed hold.
    UPROPERTY(Replicated) bool bLeftHold = false;
    UFUNCTION(Server,Reliable) void ServerLeftHold(bool bLeft);
    FShadyportReloadView ViewReload, WorldReload;
    int32 LastPose = -1;
    int32 LastModel = -1, LastPendant = -1;
    // Street character worn by this runner (ShadyportStreetRunner.cpp).
    TArray<uint8> StreetWorn;
    bool bStreetSent=false;
    double StreetSince=0;
    void UpdateStreet(bool bLocal);
    float FootWeight=0, CrouchBlend=0, SlideSpeed=0;
    int32 LastBodyLook = INDEX_NONE;
    bool bPlainArms = false;
    float Gait = 0;
    float Sway = 0;
    float Kick = 0;
    float KickSpeed = 0;
    float Lean=0, Inertia=0, Dip=0, PrevVertical=0;
    // Supplies in the hand while Consuming (ShadyportConsumeRig.cpp).
    UPROPERTY() TObjectPtr<UStaticMeshComponent> ViewSupply;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> BodySupply;
    uint8 DressedSupply = 0;
    bool bSupplyShown = false;
    void UpdateConsume(bool bCarry);
    void PoseConsumeView();
    double LastEcho=-10;
    double AnimStart=-1;
    float SlideBlend = 0;
    FShadyportLowMove LowMove;
    UPROPERTY(ReplicatedUsing=OnRep_LowMove) FShadyportLowMove NetworkLowMove;
    UFUNCTION() void OnRep_LowMove();
    UFUNCTION(Server, Reliable) void ServerLowMove(uint16 Request);
    uint16 LowMoveRequest=0;
    double NextLowMove=0;
    bool bDuckHeld = false;
    bool CanUseLowMove() const;
    bool TrySlide();
    void SetLowMove(EShadyportLowMove Move, double Now);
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
    void ToggleSound();
    void TryPickup();
    void LeaveCase();
    UFUNCTION(Server, Reliable) void ServerInteract(int32 ExpectedRevision, bool bDrop);
    UFUNCTION(Server, Reliable) void ServerViewAttempt(FRotator Look,uint8 ThirdWeight,uint8 ShoulderAim,int8 Side);
    void ServerAttempt_Implementation();
    void ResolveAttempt(FRotator View,float Third,float ShoulderAim,float Side=1.f);
    UFUNCTION(Client, Reliable) void ClientFeedback(bool bCleared);
};

UCLASS()
class AShadyportHUD : public AHUD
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
