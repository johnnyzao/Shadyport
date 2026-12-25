#include "ShadyportCharacter.h"
#include "ShadyportBlockShop.h"
#include "ShadyportBlock.h"
#include "ShadyportArc.h"
#include "ShadyportMaps.h"
#include "Heists/Security/HeistSecurity.h"
#include "Heists/ShadyportCaseWatch.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportImpactRules.h"
#include "ShadyportDownRules.h"
#include "ShadyportSfx.h"
#include "ShadyportTradeRules.h"
#include "ShadyportShipyard.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

static bool FootSurfaceIsSand(const FShadyportBlockShop* Shop,const FVector& Position)
{
    const FVector At=Position-FShadyportBlock::Origin;
    // The TestZone and quay are painted over a single shared collider.
    return Shop && (Shop->bLab ? FMath::Abs(At.X)<11900 && FMath::Abs(At.Y)<6700 :
        FMath::Abs(At.X)<3020 && FMath::Abs(At.Y-1370)<510);
}

void AShadyportCharacter::Landed(const FHitResult& Hit)
{
    const bool bOnFoot=HasAuthority() && OnFootNow();
    const double Vertical=GetVelocity().Z;
    const int32 Loss=bOnFoot ? ShadyportImpact::Landing(Vertical) : 0;
    constexpr double MinRemoteDropCm=15.;
    const double Drop=FallOriginZ.IsSet() ? *FallOriginZ-Hit.ImpactPoint.Z : 0.;
    FallOriginZ.Reset();
    if (bOnFoot && Drop>=MinRemoteDropCm)
        JumpLanding(GetActorLocation(),-Vertical);
#if !UE_BUILD_SHIPPING
    if (bOnFoot && !IsBot() && FParse::Param(FCommandLine::Get(),TEXT("ShadyportLandingProbe")))
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LANDING jumps=%d speed=%.1f z=%.1f drop=%.6f"),JumpCurrentCount,-Vertical,GetActorLocation().Z,Drop);
#endif
    Super::Landed(Hit);
    ApplyImpactLoss(Loss);
}

void AShadyportCharacter::JumpLanding_Implementation(FVector_NetQuantize10 At,float FallSpeed)
{
    if (GetNetMode()==NM_DedicatedServer || (IsLocallyControlled() && !IsBot())) return;
    const auto* Local=GetWorld()->GetFirstPlayerController();
    const APawn* Listener=Local ? Local->GetPawn() : nullptr;
    if (!Listener || Listener==this) return;
    constexpr float Range=FShadyportFootAudio::SprintRange;
    const float Distance=FVector::Dist(At,Listener->GetActorLocation());
    if (Distance>=Range) return;
    FShadyportArc::Emit(*this,EShadyportCue::Steps,At,Range);
    FootAudio.RemoteLanding(*this,FallSpeed,FootSurfaceIsSand(FShadyportBlockShop::For(*this),At),Distance,Range);
}

void AShadyportCharacter::ApplyImpactLoss(int32 Loss)
{
    if (!HasAuthority() || Loss <= 0 || !OnFootNow() || HP <= 0) return;
    auto* Mode = GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    if (!Mode) return;
    ApplyEffectiveDamage(FMath::Max(0, EffectiveHealth() - Loss),Armor);
    UseStart = 0;
    React(FVector::UpVector);
    if (!HP) Mode->Fall(this);
    ForceNetUpdate();
}

int32 AShadyportCharacter::EffectiveHealth()
{
    if (TemporaryHP && Clock()>=TemporaryUntil) TemporaryHP=0;
    return HP+TemporaryHP;
}

void AShadyportCharacter::ApplyEffectiveDamage(int32 Remaining,int32 Protection)
{
    if (!HasAuthority()) return;
    // Damage resolution has already spent armour. Spend temporary health before permanent health.
    TemporaryHP=FMath::Clamp(Remaining-HP,0,TemporaryHP);
    SetHealthAfterDamage(FMath::Min(HP,Remaining),Protection);
}

void AShadyportCharacter::SetHealthAfterDamage(int32 Health,int32 Protection)
{
    if (!HasAuthority()) return;
    if (Health<HP || Protection<Armor) PainkillerRecoveryStart=RegeneratorStart=-1.;
    HP=Health;
    Armor=Protection;
}

void AShadyportCharacter::SetPlateVest(uint8 Vest,bool bResetArmor)
{
    if (bResetArmor || PlateVest!=Vest) PlateRemainder=0;
    PlateVest=Vest;
    if (bResetArmor || !ShadyportRules::VestPlates(PlateVest)) Armor=0;
    Armor=FMath::Clamp(Armor,0,ShadyportRules::PlateCapacity(PlateVest));
    ForceNetUpdate();
}

bool AShadyportCharacter::ApplyArmorPlate()
{
    if (!HasAuthority() || !ShadyportRules::VestPlates(PlateVest) || Armor>=ShadyportRules::PlateCapacity(PlateVest)) return false;
    Armor=ShadyportRules::ApplyPlate(Armor,PlateVest,PlateRemainder);
    ForceNetUpdate();
    return true;
}
#if !UE_BUILD_SHIPPING
#include "ShadyportDamageNet.h"
#endif
#include "ShadyportAccessories.h"
#include "ShadyportCaldera.h"
#include "ShadyportCity.h"
#include "ShadyportCar.h"
#include "ShadyportWeaponAccess.h"
#include "ShadyportContact.h"
#include "ShadyportShoulderCover.h"
#include "EngineUtils.h"
#include "ShadyportShot.h"
#include "ShadyportRewind.h"
#include "ShadyportConnection.h"
#include "ShadyportKeys.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportSettings.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Net/UnrealNetwork.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerInput.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportWalkthrough.h"
#include "ShadyportReloadStrideTest.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#endif

AShadyportCharacter::AShadyportCharacter(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer.SetDefaultSubobjectClass<UShadyportBodyMesh>(ACharacter::MeshComponentName))
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(40,92);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
    bUseControllerRotationYaw = true;
    BaseEyeHeight = 68;
    GetCharacterMovement()->MaxWalkSpeed = ShadyportFps::Pace(0);
    GetCharacterMovement()->MaxWalkSpeedCrouched = ShadyportLocomotion::CrouchSpeed;
    GetCharacterMovement()->SetCrouchedHalfHeight(ShadyportLocomotion::CrouchHalfHeight);
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
    GetCharacterMovement()->GetNavAgentPropertiesRef().bCanSwim = false;
    GetCharacterMovement()->JumpZVelocity = 455;
    // Turn rate while sprinting towards the path and when easing back to the view.
    GetCharacterMovement()->RotationRate = FRotator(0,900,0);

    Eyes = CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
    Eyes->SetupAttachment(GetCapsuleComponent());
    Eyes->bUsePawnControlRotation = true;
    Eyes->SetRelativeLocation(FVector(0,0,68));
    Eyes->SetFieldOfView(94);
    // Flat painted surfaces on the bay do not need a full screen reflections pass.
    Eyes->PostProcessSettings.bOverride_ScreenSpaceReflectionIntensity=true;
    Eyes->PostProcessSettings.ScreenSpaceReflectionIntensity=0;
    Eyes->PostProcessSettings.bOverride_AmbientOcclusionQuality=true;
    Eyes->PostProcessSettings.AmbientOcclusionQuality=35;

    GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-92),FRotator(0,-90,0));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    OuterProp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShipyardRemote"));
    OuterProp->SetupAttachment(GetMesh());
    OuterProp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    RemoteTag = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RemoteTag"));
    RemoteTag->SetupAttachment(OuterProp);
    RemoteTag->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("PulseFlash"));
    Flash->SetupAttachment(Eyes);
    Flash->SetRelativeLocation(FVector(67,9,-7));
    Flash->SetLightColor(FLinearColor(1,.52f,.14f));
    Flash->SetCastShadows(false);
    Flash->SetAttenuationRadius(210);
    Flash->SetIntensity(0);
}

void AShadyportCharacter::BeginPlay()
{
    Super::BeginPlay();
    // The actor tick picks the clip and its time (UpdateLowPose). Without an order the body sometimes
    // evaluated before it and sometimes after, so a frame of the stride was skipped and the next one held.
    if (GetMesh()) GetMesh()->PrimaryComponentTick.AddPrerequisite(this,PrimaryActorTick);
#if !UE_BUILD_SHIPPING
    // Deferred TestZone bots enter the map before their first StartLife.
    if (IsBot() && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("ShadyportPlateTest")))
    {
        SetPlateVest(ShadyportTrade::Harbor,true);
        Armor=ShadyportRules::PlateCapacity(PlateVest);
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PLATE_TEST spawn bot=%d armor=%d"),int32(BotNumber),Armor);
    }
#endif
    if (HasAuthority()) GetMesh()->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    LoadRig();
}

void AShadyportCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    auto* PC = Cast<APlayerController>(GetController());
    if (!PC || !PC->GetLocalPlayer()) return;
    Feedback.Prepare();
    auto* Local = PC->GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
    auto* Enhanced = CastChecked<UEnhancedInputComponent>(Input);
    if (!Local) return;
    LoadMatchSettings();
#if !UE_BUILD_SHIPPING
    if ((FParse::Param(FCommandLine::Get(),TEXT("ShadyportHitDistanceProbe")) ||
         FParse::Param(FCommandLine::Get(),TEXT("ShadyportRimProbe")) ||
         FParse::Param(FCommandLine::Get(),TEXT("ShadyportSliceTest"))) &&
        GetNetMode()==NM_Standalone)
        ShadyportSfx::ApplyStoredMaster(GetWorld());
    // The development build binds our guide/trial keys to renderer debug modes.
    if (PC->PlayerInput)
        PC->PlayerInput->DebugExecBindings.RemoveAll([](const FKeyBind& B){
            return B.Command.StartsWith(TEXT("viewmode ")) &&
                (B.Key==EKeys::F1 || B.Key==EKeys::F2 || B.Key==EKeys::F3 || B.Key==EKeys::F4 || B.Key==EKeys::F5);
        });
#endif
    if (OnFoot) Local->RemoveMappingContext(OnFoot);
    Enhanced->ClearActionBindings();
    OnFoot = NewObject<UInputMappingContext>(this);
    using Fn = void (AShadyportCharacter::*)();
    auto Bind = [&](EShadyportAction Binding, Fn Press, Fn Release=nullptr, bool bContinuous=false, Fn Cancel=nullptr)
    {
        FKey Primary=ShadyportKeys::Get(Binding),Secondary=ShadyportKeys::Get(Binding,true);
        // PressUse handles a key shared with the car.
        if (Binding==EShadyportAction::Car)
            for (FKey* Key : {&Primary,&Secondary})
                if (ShadyportKeys::Is(EShadyportAction::Use,*Key)) *Key=FKey();
        if (!Primary.IsValid() && !Secondary.IsValid()) return;
        auto* Action = NewObject<UInputAction>(OnFoot);
        // UE suppresses held Boolean keys when a pawn installs its mappings.
        // Movement axes must survive possession, while clicks must still wait for release.
        const bool bTravel=Binding==EShadyportAction::Forward || Binding==EShadyportAction::Backward ||
            Binding==EShadyportAction::Left || Binding==EShadyportAction::Right || Binding==EShadyportAction::Run;
        Action->ValueType=bTravel ? EInputActionValueType::Axis1D : EInputActionValueType::Boolean;
        // A shared action keeps a hold active until both keys are up.
        if (Primary.IsValid()) OnFoot->MapKey(Action,Primary);
        if (Secondary.IsValid() && Secondary!=Primary) OnFoot->MapKey(Action,Secondary);
        Enhanced->BindAction(Action,bContinuous ? ETriggerEvent::Triggered : ETriggerEvent::Started,this,Press);
        // Held, the jump key also climbs in noclip.
        if (Binding==EShadyportAction::Jump) Enhanced->BindAction(Action,ETriggerEvent::Triggered,this,&AShadyportCharacter::Rise);
        if (Release)
        {
            Enhanced->BindAction(Action,ETriggerEvent::Completed,this,Release);
            Enhanced->BindAction(Action,ETriggerEvent::Canceled,this,Cancel ? Cancel : Release);
        }
    };
    using A=EShadyportAction;
    Bind(A::Forward,&AShadyportCharacter::Forward,nullptr,true);
    Bind(A::Backward,&AShadyportCharacter::Backward,nullptr,true);
    Bind(A::Left,&AShadyportCharacter::Left,nullptr,true);
    Bind(A::Right,&AShadyportCharacter::Right,nullptr,true);
    Bind(A::Jump,&AShadyportCharacter::Jump,&AShadyportCharacter::StopJumping);
    Bind(A::Run,&AShadyportCharacter::Run,&AShadyportCharacter::Walk);
    Bind(A::Crouch,&AShadyportCharacter::Duck,&AShadyportCharacter::Stand);
    Bind(A::Fire,&AShadyportCharacter::StartFire,&AShadyportCharacter::ReleaseFire,false,&AShadyportCharacter::StopFire);
    Bind(A::Aim,&AShadyportCharacter::StartAim,&AShadyportCharacter::ReleaseAim,false,&AShadyportCharacter::EndAim);
    Bind(A::Use,&AShadyportCharacter::PressUse,&AShadyportCharacter::ReleaseUseKey);
    Bind(A::Car,&AShadyportCharacter::PressCar,&AShadyportCharacter::ReleaseCar);
    Bind(A::Pass,&AShadyportCharacter::Pass);
    Bind(A::Drop,&AShadyportCharacter::LeaveCase);
    Bind(A::Reload,&AShadyportCharacter::Reload);
    Bind(A::Swap,&AShadyportCharacter::Swap);
    Bind(A::Guide,&AShadyportCharacter::ToggleGuide);
    KeyRevision=ShadyportKeys::Revision();
    Local->AddMappingContext(OnFoot,0);
}

void AShadyportCharacter::RebindKeys()
{
    if (InputComponent && IsLocallyControlled() && !IsBot()) SetupPlayerInputComponent(InputComponent);
    KeyRevision=ShadyportKeys::Revision();
}

// Movement follows the view heading, not the body: while sprinting the body turns
// towards its path and must not feed that turn back into the next input.
static FVector ViewHeading(const AShadyportCharacter& Runner,bool bRight)
{
    const FRotator Yaw(0,Runner.GetControlRotation().Yaw,0);
    return bRight ? FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y) : Yaw.Vector();
}
void AShadyportCharacter::Forward(){ AddMovementInput(GetCharacterMovement()->IsFlying() ? GetControlRotation().Vector() : ViewHeading(*this,false)); }
void AShadyportCharacter::Backward(){ AddMovementInput(GetCharacterMovement()->IsFlying() ? GetControlRotation().Vector() : ViewHeading(*this,false),-1); }
void AShadyportCharacter::Right(){ AddMovementInput(ViewHeading(*this,true)); }
void AShadyportCharacter::Left(){ AddMovementInput(ViewHeading(*this,true),-1); }
void AShadyportCharacter::Rise(){ if (GetCharacterMovement()->IsFlying()) AddMovementInput(FVector::UpVector); }
void AShadyportCharacter::Duck()
{
    if (const auto* PC=Cast<AShadyportPlayerController>(Controller); PC && PC->FieldOpen()) return;
    if (!OnFootNow()) return;
    Crouch();
}
void AShadyportCharacter::Stand(){ UnCrouch(); }
void AShadyportCharacter::Run(){ bShiftHeld=true; bFireBreaksSprint=false; UpdatePace(); }
void AShadyportCharacter::Walk(){ bShiftHeld=false; UpdatePace(); }
float AShadyportCharacter::SprintSpeed() const
{
    const auto* User=Cast<AShadyportPlayerController>(Controller);
    const auto* State=GetWorld()->GetGameState();
    if (User && User->HasHeistGold()) return ShadyportFps::Pace(0);
    return ShadyportFps::Pace(1)*(User && State && User->CocaineUntil>State->GetServerWorldTimeSeconds() ? 1.15f : 1.f);
}
float AShadyportCharacter::ApplyPaceLimit(uint8 Mode)
{
    const float Scale=ReloadUntil>Clock() ? .7f : 1.f;
    auto* Move=GetCharacterMovement();
    Move->MaxWalkSpeedCrouched=bKnocked ? ShadyportDown::CrawlSpeed : ShadyportLocomotion::CrouchSpeed*Scale;
    Move->MaxWalkSpeed=(Mode==1 ? SprintSpeed() : ShadyportFps::Pace(Mode))*Scale;
    return Move->MaxWalkSpeed;
}
void AShadyportCharacter::UpdatePace()
{
    const uint8 Mode=bSlowHeld || (bShiftHeld && bAiming) ? 3 : bAiming ? 2 : bShiftHeld && !bFireBreaksSprint ? 1 : 0;
    PaceMode=Mode;
    auto* Move=GetCharacterMovement();
    const float PreviousSpeed=Move->MaxWalkSpeed;
    const float TargetSpeed=ApplyPaceLimit(Mode);
    // Slow walk can keep exactly the same pace when entering or leaving aim.
    const bool bPoseChanged=bAimPose!=bAiming;
    if (PreviousSpeed==TargetSpeed && !bPoseChanged) return;
    bAimPose=bAiming;

    if (!HasAuthority()) ServerPace(Mode,bAiming);
    else if (bPoseChanged) ForceNetUpdate();
}
void AShadyportCharacter::ServerLeftHold_Implementation(bool bLeft)
{
    if (bLeftHold==bLeft) return;
    bLeftHold=bLeft;
    ForceNetUpdate();
}
void AShadyportCharacter::ServerPace_Implementation(uint8 Mode,bool bWantsAimPose)
{
    const bool bNewPose=bWantsAimPose && OnFootNow() && !HasCase() && !Utility && !bHolstered;
    if (bAimPose!=bNewPose)
    {
        bAimPose=bNewPose;
        ForceNetUpdate();
    }
    PaceMode=Mode;
    ApplyPaceLimit(Mode);
}
bool AShadyportCharacter::Sprinting() const
{
    return PaceMode==1 && OnFootNow() && !bIsCrouched && !IsBot() &&
        GetCharacterMovement()->GetCurrentAcceleration().SizeSquared2D()>1.;
}
void AShadyportCharacter::UpdateFacing()
{
    // Movement turns the body towards the path across walk, run and sprint.
    // Firing or aiming eases the body back to the view heading before control yaw takes over.
    if (IsBot() || (!HasAuthority() && !IsLocallyControlled())) return;
    auto* Move=GetCharacterMovement();
    const double Now=Clock();
    if (Controller && OnFootNow() && (PreparingThrow() || HoldingThrow() || WindingUp() || (Now>=ThrowAt && Now-ThrowAt<.36)))
    {
        Move->bOrientRotationToMovement=false;
        Move->bUseControllerDesiredRotation=false;
        bUseControllerRotationYaw=true;
        const double Yaw=GetBaseAimRotation().Yaw;
        if (FMath::Abs(FRotator::NormalizeAxis(GetActorRotation().Yaw-Yaw))>.01)
            SetActorRotation(FRotator(0.,Yaw,0.));
        return;
    }
    const bool bFiringNow=IsLocallyControlled() ? (Ammo()>0 && (bFiring || bPressPending || BurstLeft>0)) : (ServerBurstLeft>0);
    const bool bAimingNow=IsLocallyControlled() ? bAiming : bAimPose;
    const bool bLockFacing=!Sprinting() && (bFiringNow || bAimingNow || Now-LastShotAt<ShadyportFps::ShotHoldSeconds(DesignIndex(),bIsCrouched));
    if (!bLockFacing)
    {
        bUseControllerRotationYaw=false;
        Move->bUseControllerDesiredRotation=false;
        // Standing at a lock, the body turns to the piece it is opening. Walking away keeps the usual turn.
        const bool bLock=UnlockStart>0. && Now<UnlockEnd && Move->GetCurrentAcceleration().IsNearlyZero() && OnFootNow();
        Move->bOrientRotationToMovement=!bLock;
        if (bLock)
        {
            const FVector Way=UnlockAt-GetActorLocation();
            const double Left=Way.SizeSquared2D()>25. ? FRotator::NormalizeAxis(Way.Rotation().Yaw+(UnlockGlass ? ShadyportSmash::Lead(Way,LeftHold()) : 0.)-GetActorRotation().Yaw) : 0.;
            const double Step=FMath::Max(FMath::Abs(Left)*(1.-FMath::Exp(-12.*GetWorld()->GetDeltaSeconds())),60.*GetWorld()->GetDeltaSeconds());
            if (FMath::Abs(Left)>.05) SetActorRotation(FRotator(0.,GetActorRotation().Yaw+FMath::Clamp(Left,-Step,Step),0.));
        }
        return;
    }
    Move->bOrientRotationToMovement=false;
    if (bUseControllerRotationYaw) return;
    Move->bUseControllerDesiredRotation=true;
    if (!Controller || FMath::Abs(FRotator::NormalizeAxis(GetActorRotation().Yaw-GetControlRotation().Yaw))<2.f)
    {
        Move->bUseControllerDesiredRotation=false;
        bUseControllerRotationYaw=true;
    }
}
float AShadyportCharacter::MovementSpread() const
{
    const auto* Move=GetCharacterMovement();
    return ShadyportFps::Movement(GetVelocity().Size2D(),ShadyportFps::Pace(0),bIsCrouched || Move->MaxWalkSpeed<=300.f);
}
ShadyportFps::FSpread AShadyportCharacter::ShotSpread() const
{
    if (IsBot()) return {};
    return ShadyportFps::Spread(GetVelocity().Size2D(),MovementSpread(),IsLocallyControlled() ? bAiming : bAimPose,
        bIsCrouched,GetCharacterMovement()->IsFalling());
}
float AShadyportCharacter::CrosshairSpread() const
{
    const auto Open=ShotSpread();
    return float(ShadyportFps::DriftOf(DesignIndex(),Open.Drift))+Open.Random;
}
void AShadyportCharacter::ShowLoot_Implementation(uint8 Kind,bool bFull,FVector_NetQuantize10 From,bool bInside)
{
    ShadyportLootGesture::Play(*this,Kind,bFull ? ShadyportFieldGrid::CashStack : 1,FTransform(GetActorRotation(),FVector(From)),bInside);
}
void AShadyportCharacter::ShowSweep_Implementation(AShadyportFieldCache* Shelf,const TArray<uint8>& Places)
{
    if (Shelf) ShadyportLootGesture::PlayShelf(*this,*Shelf,Places);
}
void AShadyportCharacter::StopSweep_Implementation()
{
    ShadyportLootGesture::StopShelf(*this);
}
void AShadyportCharacter::StartFire()
{
    if (const auto* PC=Cast<AShadyportPlayerController>(Controller); PC && PC->FieldOpen()) return;
    if (!Utility && OnFootNow() && !HasCase() &&
        (bHolstered || (HolsteredModel==DesignIndex() && Clock()<EquipUntil)))
    {
        HolsteredModel=DesignIndex();
        bHeldForRedraw=true;
        return;
    }
    // A shot always goes first.
    ShadyportLootGesture::Cancel(*this);
    if (auto* Taker=Cast<AShadyportPlayerController>(Controller))
    {
        Taker->bCashTaking=false;
        Taker->CashAmount=0;
    }
    if (FShadyportBlockShop::EmptyHands(*this)) return;
    if (Utility)
    {
        if (UtilityHandReady() && !WindingUp() && !HoldingThrow())
        {
            if (!HasAuthority())
            {
                HeldUtility=Utility;
                LocalPullStarted=GetWorld()->GetTimeSeconds();
                LocalCastDeadline=-1.;
            }
            ServerHoldUtility(Utility);
            UpdateFacing();
        }
        return;
    }
    if (!OnFootNow() || HasCase()) return;
    if (bFiring || (ReloadUntil && !CanBreakReload()) || Clock()<EquipUntil) return;
    // A new press wins over a held sprint, on the ground or in a jump. The pace drops this tick.
    bFireBreaksSprint=bShiftHeld;
    bFiring=true;
    PressModel=DesignIndex();
    bPressPending=Clock()>=NextAttempt && !BurstLeft;
}
void AShadyportCharacter::ReleaseFire()
{
    bHeldForRedraw=false;
    if (Utility)
    {
        bFiring=false;
        if (HoldingThrow() && !WindingUp())
        {
            const auto* PC=Cast<AShadyportPlayerController>(Controller);
            if (!UtilityHandReady() || (PC && PC->FieldOpen())) { StopFire(); return; }
            if (!HasAuthority())
            {
                if (LocalCastDeadline>=0.) return;
                const double Now=GetWorld()->GetTimeSeconds();
                LocalCastDeadline=FMath::Max(Now+ThrowForward,LocalPullStarted+ThrowWindup);
            }
#if !UE_BUILD_SHIPPING
            if (FParse::Param(FCommandLine::Get(),TEXT("CalderaTest")))
                UE_LOG(LogTemp,Display,TEXT("GrenadeInput release"));
#endif
            ServerCast(Utility);
        }
        return;
    }
    StopFire();
}
bool AShadyportCharacter::UtilityHandReady() const
{
    return Utility && OnFootNow() && !HasCase() && Clock()>=EquipUntil && Clock()>=ThrowAt+ThrowCooldown;
}
void AShadyportCharacter::PrepareThrow()
{
    if (!UtilityHandReady()) return;
    PreparedUtility=Utility;
    UpdateFacing();
    if (!HasAuthority()) ServerPrepareThrow(Utility);
}
void AShadyportCharacter::StopFire()
{
    bHeldForRedraw=false;
    if (!WindingUp()) LocalCastDeadline=-1.;
    if (HeldUtility && IsLocallyControlled() && !HasAuthority()) ServerHoldUtility(0);
    HeldUtility=0;
    StopPreparingThrow();
    bFiring=false;
}
void AShadyportCharacter::StopPreparingThrow()
{
    if (PreparedUtility && IsLocallyControlled() && !HasAuthority()) ServerPrepareThrow(0);
    PreparedUtility=0;
}
void AShadyportCharacter::StartAim()
{
    if (const auto* PC=Cast<AShadyportPlayerController>(Controller); PC && PC->FieldOpen()) return;
    if (FShadyportBlockShop::EmptyHands(*this)) return;
    if (Utility)
    {
        // Right button zooms over the shoulder: held by default, or toggled with Alternar.
        if (PerspectiveOptions.bAimToggle && PreparingThrow()) StopPreparingThrow();
        else PrepareThrow();
        return;
    }
    if (PerspectiveOptions.bAimToggle && bAiming)
    {
        // Toggle: a second press leaves the sight, held after a shot like a released button.
        if (Clock()-LastShotAt<ShadyportFps::ShotAimLock) bAimReleasePending=!bAimReleasePending;
        else EndAim();
        return;
    }
    bAimReleasePending=false;
    bAiming=OnFootNow() && !HasCase();
    UpdatePace();
}
void AShadyportCharacter::ReleaseAim()
{
    if (PerspectiveOptions.bAimToggle) return;
    if (Utility) { if (PreparingThrow()) StopPreparingThrow(); return; }
    if (bAiming && Clock()-LastShotAt<ShadyportFps::ShotAimLock) bAimReleasePending=true;
    else EndAim();
}
void AShadyportCharacter::EndAim()
{
    bAimReleasePending=false;
    if (bAiming) { bAiming=false; UpdatePace(); }
}
void AShadyportCharacter::ToggleGuide(){ bShowGuide=!bShowGuide; }
void AShadyportCharacter::SuspendMatchInput()
{
    StopFire();
    bPressPending=false;
    BurstLeft=0;
    EndAim();
    StopJumping();
    Stand();
    ConsumeMovementInputVector();
    bSlowHeld=false;
    Walk();
    CancelUseTap();
    ReleaseUse();
    if (Ride && Ride->Driver==this) ServerDrive(0,0,false,0);
}
void AShadyportCharacter::SuspendFieldPointer()
{
    StopFire();
    bPressPending=false;
    BurstLeft=0;
    EndAim();
}
// Bag revisions are non-negative. Bind a downed interaction to this knock
// so a delayed pickup cannot start a surrender (or vice versa).
static int32 KnockRevision(double DownAt,bool bSyringe=false)
{
    // Odd revisions control surrender, even ones control injection.
    return -1-2*FMath::RoundToInt(DownAt*1000.)-int32(bSyringe);
}

void AShadyportCharacter::GiveUpInput(bool bHeld)
{
    if (Downed()) ServerInteract(KnockRevision(DownAt),!bHeld);
}

void AShadyportCharacter::ReleaseUse()
{
    if (Downed()) return ServerInteract(KnockRevision(DownAt,true),true);
    ServerRelease();
}

void AShadyportCharacter::TryPickup()
{
    if (Downed()) return ServerInteract(KnockRevision(DownAt,true),false);
    if (Ride) return ServerHatch();
    if (const auto* GS=GetWorld()->GetGameState<AShadyportGameState>())
    {
        const auto* PC=Cast<AShadyportPlayerController>(Controller);
        if ((!PC || !PC->FieldReady()) && !HasCase())
            if (auto* Car=AShadyportPlayerController::FieldNearbyBoot(*this); Car && GS->Cargo!=Car)
                return ServerHatch(Car);
        ServerInteract(GS->Revision,false);
    }
}
void AShadyportCharacter::LeaveCase()
{
    if (const auto* GS=GetWorld()->GetGameState<AShadyportGameState>())
        ServerInteract(GS->Revision,true);
}
void AShadyportCharacter::ServerInteract_Implementation(int32 ExpectedRevision,bool bDrop)
{
    if (Downed() || ExpectedRevision<0)
    {
        if (!Downed()) return;
        if (ExpectedRevision==KnockRevision(DownAt,true))
        {
            if (auto* PC=Cast<AShadyportPlayerController>(Controller))
            {
                if (bDrop) PC->EndSyringeHold(*this);
                else PC->BeginSyringeHold(*this);
            }
            return;
        }
        if (ExpectedRevision!=KnockRevision(DownAt)) return;
        if (bDrop) UseStart=0;
        else if (!UseStart && !Rescuer && Consuming!=ShadyportTrade::Syringe) UseStart=Clock();
        ForceNetUpdate();
        return;
    }
    if (auto* GM=GetWorld()->GetAuthGameMode<AShadyportGameMode>())
        GM->Interact(this,ExpectedRevision,bDrop);
}
bool AShadyportCharacter::HasCase() const
{
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    return GS && GS->Courier==this;
}

bool AShadyportCharacter::CanExitNoclip() const
{
    const auto* Capsule=GetCapsuleComponent();
    return !GetWorld()->OverlapBlockingTestByChannel(GetActorLocation(),FQuat::Identity,
        Capsule->GetCollisionObjectType(),Capsule->GetCollisionShape(),
        FCollisionQueryParams(SCENE_QUERY_STAT(NoclipExit),false,this),FCollisionResponseParams(WalkingResponses));
}

void AShadyportCharacter::NotifyJumpApex()
{
    if (HasAuthority() && FallOriginZ.IsSet())
        FallOriginZ=FMath::Max(*FallOriginZ,GetCharacterMovement()->GetActorFeetLocation().Z);
    Super::NotifyJumpApex();
}

void AShadyportCharacter::OnMovementModeChanged(EMovementMode PreviousMode,uint8 PreviousCustomMode)
{
    Super::OnMovementModeChanged(PreviousMode,PreviousCustomMode);
    if (HasAuthority())
    {
        auto* Move=GetCharacterMovement();
        FallOriginZ.Reset();
        if (Move->IsFalling())
        {
            const bool FromGround=PreviousMode==MOVE_Walking || PreviousMode==MOVE_NavWalking;
            FallOriginZ=Move->GetActorFeetLocation().Z-(FromGround ? GroundClearance : 0.);
            if (Move->Velocity.Z>0.) Move->bNotifyApex=true;
        }
    }
    auto* Capsule=GetCapsuleComponent();
    if (GetCharacterMovement()->IsFlying() && PreviousMode!=MOVE_Flying)
    {
        LastClearPosition=GetActorLocation();
        WalkingResponses=Capsule->GetCollisionResponseToChannels();
        Capsule->SetCollisionResponseToAllChannels(ECR_Ignore);
    }
    else if (PreviousMode==MOVE_Flying && !GetCharacterMovement()->IsFlying())
    {
        Capsule->SetCollisionResponseToChannels(WalkingResponses);
        // Resets and knocks also end the flight, without going through the admin toggle.
        GetCharacterMovement()->MaxAcceleration=GetDefault<AShadyportCharacter>(GetClass())->GetCharacterMovement()->MaxAcceleration;
    }
}

void AShadyportCharacter::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    // Unreal clears CurrentFloor before entering falling mode. Exclude its walking gap from ledge height.
    const auto* FloorMove=GetCharacterMovement();
    if (HasAuthority() && FloorMove->IsMovingOnGround() && FloorMove->CurrentFloor.IsWalkableFloor())
        GroundClearance=FloorMove->GetActorFeetLocation().Z-FloorMove->CurrentFloor.HitResult.ImpactPoint.Z;
    if (GetCharacterMovement()->IsFlying() && (HasAuthority() || IsLocallyControlled()) && CanExitNoclip())
        LastClearPosition=GetActorLocation();
    if (IsLocallyControlled() && GetNetMode()==NM_Standalone)
        if (auto* LocalPC=Cast<AShadyportPlayerController>(Controller)) LocalPC->CashTick(*this);
    if (IsLocallyControlled())
        if (auto* LocalPC=Cast<AShadyportPlayerController>(Controller)) LocalPC->PileTick(*this);
    UpdateScopeZoom(DeltaSeconds);
    if (HasAuthority() && GetNetMode()!=NM_Standalone) ShadyportRewind::Record(this);
#if !UE_BUILD_SHIPPING
    if (FShadyportDamageNet::Enabled()) FShadyportDamageNet::Tick(*this);
#endif
    if (KeyRevision!=ShadyportKeys::Revision() && IsLocallyControlled() && !IsBot()) RebindKeys();
    if (HasAuthority() && GetActorLocation().Z < -180 && !Out())
        if (auto* GM=GetWorld()->GetAuthGameMode<AShadyportGameMode>()) GM->ResetRunner(this);
    UpdateState(DeltaSeconds);
    if (Downed() && IsLocallyControlled() && !IsBot())
    {
        if (auto* Local=Cast<AShadyportPlayerController>(Controller))
        {
            const bool bMenu=Local->SettingsOpen() || Local->bRoomOpen || Local->Trading() || Local->MapOpen() ||
                Local->FieldOpen() || Local->bShowMouseCursor;
            if (Local->WasInputKeyJustReleased(EKeys::SpaceBar) || (bMenu && UseStart))
                GiveUpInput(false);
            else if (!bMenu && bWasDown && Local->WasInputKeyJustPressed(EKeys::SpaceBar) &&
                Local->IsInputKeyDown(EKeys::SpaceBar))
                GiveUpInput(true);
        }
    }
    DownTick(DeltaSeconds);
    UpdateConsumeAudio();
    if (!bKitSent && IsLocallyControlled() && !IsBot() && GetController())
    {
        bKitSent=true;
        ServerAccessorySet(ShadyportAccessories::Load());
    }
    UtilityTick();
    CarHoldTick();
    auto* PC=Cast<AShadyportPlayerController>(Controller);
    if (PC && IsLocallyControlled() && PC->Trading() && (!OnFootNow() ||
        (PC->bShop && !ShadyportMaps::AtMarket(GetWorld(),GetActorLocation()))))
        PC->TradeMenu(false,false);
#if !UE_BUILD_SHIPPING
    if (IsLocallyControlled() && !IsBot() && FParse::Param(FCommandLine::Get(),TEXT("ShadyportWalkthrough")))
        ShadyportWalkthrough::Tick(*this);
    if (IsLocallyControlled() && !IsBot() && FParse::Param(FCommandLine::Get(),TEXT("ShadyportReloadStrideTest")))
        ShadyportReloadStrideTest::Tick(*this);
#endif
    TumbleTick();
    const bool bPrepareWeapon=ShadyportWeaponAccess::CanPrepare(*this);
    if (bPrepareWeapon) TickDrawClock(DeltaSeconds);
    else DrawClock={};
    const double Now=Clock();
    if (!OnFootNow())
    {
        HolsteredModel=INDEX_NONE;
        bHeldForRedraw=false;
        VerticalRecoil={};
        DrawIn=0;
        FootAudio={};
        Shoulder.Restore(PerspectiveOptions.PreferredSide());
        KeptAim=-1;
        bPressPending=false;
        BurstLeft=ServerBurstLeft=0;
        if (Downed())
        {
            // Knocked: the mouse orbits the camera freely around the body. The body turns only
            // towards the crawl (the four Downed crawl clips cover what is left), never with the view.
            if (!IsBot() && (HasAuthority() || IsLocallyControlled()))
            {
                auto* Move=GetCharacterMovement();
                bUseControllerRotationYaw=false;
                Move->bUseControllerDesiredRotation=false;
                Move->bOrientRotationToMovement=true;
            }
            if (PC && IsLocallyControlled() && !IsBot() && !PC->SettingsOpen() && !PC->bRoomOpen && !PC->Trading() &&
                !PC->MapOpen() && !PC->FieldOpen())
            {
                float X=0,Y=0;
                PC->GetInputMouseDelta(X,Y);
                PC->SetControlRotation(FRotator(
                    FMath::ClampAngle(PC->GetControlRotation().Pitch + Y*Sensitivity,-84.f,84.f),
                    PC->GetControlRotation().Yaw + X*Sensitivity,0));
            }
        }
        // Knocked: the rig still runs the fall, the crawl, the low eyes and the syringe.
        if (Downed() || Tumbling()) UpdateRig(DeltaSeconds);
        else if (Ride && !Out()) SeatTick(DeltaSeconds);
        return;
    }
    TickReload();
    SeatModel=INDEX_NONE;
    if (HasAuthority() && !IsLocallyControlled() && !IsBot()) ApplyPaceLimit(PaceMode);
    UpdateFacing();
    if (!IsLocallyControlled() || IsBot())
    {
        // The remote range check gates both playback and HUD cues before either is dispatched.
        if (GetNetMode()!=NM_DedicatedServer && Present())
        {
            const double Pace=GetVelocity().Size2D();
            const auto* Movement=GetCharacterMovement();
            const float Reach=FShadyportFootAudio::Reach(bIsCrouched,Pace);
            const auto* Local=GetWorld()->GetFirstPlayerController();
            const APawn* Listener=Local ? Local->GetPawn() : nullptr;
            const FVector Here=GetActorLocation();
            if (Pace>=45. && Listener && FVector::DistSquared(Here,Listener->GetActorLocation())<FMath::Square(Reach))
            {
                bool Grounded=Movement->IsMovingOnGround();
                if (!Grounded && GetLocalRole()==ROLE_SimulatedProxy)
                {
                    // A remote pawn can move on replicated samples with local simulation disabled.
                    TEnumAsByte<EMovementMode> Mode,GroundMode;
                    uint8 Custom;
                    Movement->UnpackNetworkMovementMode(GetReplicatedMovementMode(),Mode,Custom,GroundMode);
                    Grounded=Mode==MOVE_Walking || Mode==MOVE_NavWalking;
                    if (Mode==MOVE_None && FMath::Abs(GetVelocity().Z)<45.)
                    {
                        const FVector Below=Here-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+10.);
                        Grounded=GetWorld()->LineTraceTestByChannel(Here,Below,ECC_WorldStatic,
                            FCollisionQueryParams(SCENE_QUERY_STAT(ArcFooting),false,this));
                    }
                }
                if (Grounded)
                {
                    if (!bIsCrouched)
                        FShadyportArc::Emit(*this,EShadyportCue::Steps,Here,Reach);
                    FootAudio.UpdateRemote(*this,DeltaSeconds,Pace,bIsCrouched,GetMesh(),
                        FVector::Dist(Here,Listener->GetActorLocation()),Reach);
                }
            }
        }
        UpdateRig(DeltaSeconds);
        return;
    }
    const auto* Shop=FShadyportBlockShop::For(*this);
    const FVector FootVelocity=GetVelocity();
    const bool bSand=FootSurfaceIsSand(Shop,GetActorLocation());
    FootAudio.Update(this,DeltaSeconds,FootVelocity.Size2D(),FootVelocity.Z,
        GetCharacterMovement()->IsMovingOnGround(),bIsCrouched,bSand,GetMesh());
    // Restore the purchased selection after a utility or a respawn.
    if (Shop && !Shop->bLab && !Utility && !HasCase() && Shop->Selected!=INDEX_NONE &&
        Shop->Selected!=DesignIndex())
        ServerDesign(uint8(Shop->Selected));
    const bool bCanLook=PC && !PC->SettingsOpen() && !PC->bRoomOpen && !PC->Trading() && !PC->MapOpen() && !PC->FieldOpen() && !(Shop && Shop->Open());
    if (!bCanLook || Utility || bHolstered || HasCase()) VerticalRecoil={};
    if (bCanLook)
    {
        float X=0,Y=0;
        UtilityInput();
        if (!Shop && !PC->FieldReady())
        {
            // Slots: 1 rifle (last primary chosen), 2 pistol. 3–7 pick a rifle model directly.
            if (!Utility)
            {
                if (ShadyportKeys::Pressed(PC,EShadyportAction::Slot1)) ServerDesign(PrimaryDesign,true);
                else if (ShadyportKeys::Pressed(PC,EShadyportAction::Slot2)) ServerDesign(SidearmDesign,true);
                for(int32 I=2;I<Shipyard::Count;++I)
                    if (ShadyportKeys::Pressed(PC,ShadyportKeys::Slot(I))) ServerDesign(uint8(I),true);
            }
        }
        if (ShadyportKeys::Pressed(PC,EShadyportAction::Pendant)) ServerPendant();
        PC->GetInputMouseDelta(X,Y);
        const float Turn=Sensitivity*LookScale();
        const bool Continuous=ShadyportFps::Patterns[DesignIndex()].Trigger==ShadyportFps::ETrigger::Repeat &&
            bFiring && !bPressPending && Ammo()>0 && !ReloadUntil && Now>=EquipUntil;
        const double Drop=VerticalRecoil.Update(Now,DesignIndex(),Y*Turn,Continuous);
        PC->SetControlRotation(FRotator(
            FMath::ClampAngle(PC->GetControlRotation().Pitch + Y*Turn-Drop,-84.,84.),
            PC->GetControlRotation().Yaw + X*Turn,0));
    }
    const auto* Identity=GetPlayerState<AShadyportPlayerState>();
    // Keep a held trigger only across a redraw of the same weapon. A release
    // cancels it without queuing a tap or starting a burst.
    if (!bCanLook || Utility || HasCase() || PC->HasHeistGold() || ReloadUntil ||
        (Identity && Identity->Profile==ShadyportCity::Civil))
    {
        HolsteredModel=INDEX_NONE;
        bHeldForRedraw=false;
    }
    else if (bHolstered)
    {
        HolsteredModel=DesignIndex();
        bHeldForRedraw|=bFiring && PressModel==HolsteredModel;
    }
    else if (HolsteredModel!=INDEX_NONE && (HolsteredModel!=DesignIndex() || Now>=EquipUntil))
    {
        const bool Resume=bHeldForRedraw && HolsteredModel==DesignIndex() && !bFiring;
        HolsteredModel=INDEX_NONE;
        bHeldForRedraw=false;
        if (Resume) StartFire();
    }
    if (Utility || HasCase() || (Identity && Identity->Profile==ShadyportCity::Civil))
    {
        if (Utility) bFiring=false;
        else StopFire();
        EndAim();
    }
    if (bHolstered && !Utility) EndAim();
    // Firing keeps the released sight up; it leaves once the shots stop for ShotAimLock.
    if (bAimReleasePending && Now-LastShotAt>=ShadyportFps::ShotAimLock) EndAim();
    if (bCanLook)
    {
        for (bool Alt : {false,true})
        {
            const FKey Key=ShadyportKeys::Get(EShadyportAction::Shoulder,Alt);
            if (!Key.IsValid() || (PC->AdminMode() && ShadyportKeys::Is(EShadyportAction::Flight,Key))) continue;
            if (PC->WasInputKeyJustPressed(Key))
            {
                PerspectiveOptions.bShoulderFlipped=!PerspectiveOptions.bShoulderFlipped;
                break;
            }
        }
    }
    UpdateShoulder(DeltaSeconds);
    if (const bool bLeft=Shoulder.Side()<0.f; bLeft!=bLeftHold)
    {
        bLeftHold=bLeft;
        if (!HasAuthority()) ServerLeftHold(bLeft);
        else ForceNetUpdate();
    }
    KeepAimPoint();
    // A held sprint may predate possession or a mapping rebuild. Track both bindings
    // through release even when Enhanced Input never sent Started for this pawn.
    const bool bRunDown=bCanLook && ShadyportKeys::Down(PC,EShadyportAction::Run);
    if (bRunDown && !bShiftHeld) bRecoveredRun=bShiftHeld=true;
    if (!bRunDown && bRecoveredRun) bRecoveredRun=bShiftHeld=false;
    bSlowHeld=PC && !PC->SettingsOpen() && ShadyportKeys::Down(PC,EShadyportAction::Slow);
    const bool bTriggerBlocked=(PC && PC->HasHeistGold()) || bHolstered || PressModel!=DesignIndex() || Utility || HasCase() || (ReloadUntil && !CanBreakReload()) || Now<EquipUntil ||
        ShadyportTrade::Wear(Consuming) || (Identity && Identity->Profile==ShadyportCity::Civil) || (PC && PC->SettingsOpen());
    // A sprint key still held takes over again once the shots and their held pose are over.
    if (bTriggerBlocked || (!bFiring && !bPressPending && !BurstLeft && Now-LastShotAt>=ShadyportFps::ShotHold))
        bFireBreaksSprint=false;
    UpdatePace();
    MarkerSeconds=FMath::Max(0.f,MarkerSeconds-DeltaSeconds);
    Pulse=FMath::Max(0.f,Pulse-DeltaSeconds*8.f);
    const auto& Pattern=ShadyportFps::Patterns[DesignIndex()];
    if (AttemptModel!=DesignIndex())
    {
        // As in SwapCadence, for the owner's own clock.
        if (AttemptModel==ShadyportBolt::Design) { BoltAttempt=NextAttempt; NextAttempt=0; }
        else if (DesignIndex()==ShadyportBolt::Design) NextAttempt=FMath::Max(NextAttempt,BoltAttempt);
        AttemptModel=DesignIndex();
    }
    // Walking keeps the trigger. Starting a sprint releases it; a new press breaks the sprint.
    if (bTriggerBlocked || Sprinting())
    {
        bFiring=false;
        bPressPending=false;
        BurstLeft=0;
    }
    const bool Repeating=Pattern.Trigger==ShadyportFps::ETrigger::Repeat && bFiring;
    if ((bPressPending || BurstLeft || Repeating) && Now>=NextAttempt)
    {
        const bool Continuing=Repeating && !bPressPending && Ammo()>0;
        const bool FreshPress=bPressPending;
        if (bPressPending && Pattern.Trigger==ShadyportFps::ETrigger::Burst) BurstLeft=FMath::Min(3,Ammo());
        bPressPending=false;
        if (Ammo()>0)
        {
            // The server confirms it. Until then the owner already drops the shell gesture.
            if (CanBreakReload()) ReloadUntil=0;
            if (BurstLeft) --BurstLeft;
            const auto Look=GetBaseAimRotation();
            const uint8 Zoom=FMath::RoundToInt(255*Aim);
            const int8 ShoulderSide=FMath::RoundToInt(127*Shoulder.Side());
            EmitPulse();
            uint16 Seen=0;
            if (FApp::CanEverRender())
            {
                if (ShadyportRewind::Testing()) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TRAIL_TEST event=click frame=%llu"),GFrameCounter);
                Seen=TraceAttempt(Look,1.f,Zoom/255.f,ShoulderSide/127.f,FMath::Max(0,Capacity()-Ammo()),true);
            }
            const int32 LoadedBefore=Ammo();
            ServerViewAttempt(Look,Zoom,ShoulderSide,Seen);
            // Both traces use the pre-kick view. Predict locally on remote clients.
            if (bCanLook && (!HasAuthority() || Ammo()<LoadedBefore))
            {
                FRotator View=PC->GetControlRotation().GetNormalized();
                const double Rise=VerticalRecoil.Fire(Now,DesignIndex(),bAiming,bIsCrouched,View.Pitch,Pattern.Interval);
                if (Rise>0.)
                {
                    View.Pitch+=Rise;
                    PC->SetControlRotation(View);
                }
            }
        }
        else
        {
            BurstLeft=0;
            // Local feedback only: one click per press, so a held trigger does not rattle.
            if (const TCHAR* Dry=Shipyard::Designs[DesignIndex()].Dry; FreshPress && Dry && ShadyportSfx::CanPlay(GetWorld()))
                if (auto* Cue=LoadObject<USoundWave>(nullptr,Dry,nullptr,LOAD_NoWarn))
                {
                    ShadyportSfx::Route(Cue);
                    UGameplayStatics::PlaySound2D(this,Cue,.9f);
                }
            if (bAutoReload && (FreshPress || Reserve()>0))
            {
                Reload();
                NextAutoReload=Now+.25;
            }
        }
        NextAttempt=Continuing ? ShadyportFps::NextRepeat(Now,NextAttempt,Pattern.Interval) :
            Now+(BurstLeft ? ShadyportFps::BurstInterval : Pattern.Interval);
    }
    if (bAutoReload && Ammo()==0 && Reserve()>0 && !ReloadUntil && Now>=EquipUntil && Now>=NextAutoReload &&
        bCanLook && !bHolstered && !Utility && !HasCase() && !FShadyportBlockShop::EmptyHands(*this) &&
        !(Identity && Identity->Profile==ShadyportCity::Civil) && (!Consuming || Ride) &&
        Now-LastShotAt>=FMath::Min(Pattern.Interval,.22))
    {
        Reload();
        NextAutoReload=Now+.25;
    }
    UpdateRig(DeltaSeconds);
    KeepAimPoint();
}

void AShadyportCharacter::ServerAttempt_Implementation()
{
    ResolveAttempt(IsBot() ? AimBot.Rotation() : GetBaseAimRotation(),0,0);
}

void AShadyportCharacter::ServerViewAttempt_Implementation(FRotator Look,uint8 ShoulderAim,int8 Side,uint16 Seen)
{
    if (Look.ContainsNaN()) return;
    Look.Normalize();
    if (FMath::Abs(Look.Pitch)>84.1) return;
    Look.Roll=0;
    // Players always shoot from the shoulder lens (first person retired 18 Dec 2026).
    ResolveAttempt(Look,1.f,ShoulderAim/255.f,FMath::Clamp(Side/127.f,-1.f,1.f),Seen);
}

void AShadyportCharacter::ResolveAttempt(FRotator View,float Third,float ShoulderAim,float Side,uint16 Seen)
{
    if (const auto* Carrier=Cast<AShadyportPlayerController>(Controller); Carrier && Carrier->HasHeistGold()) return;
    if (Utility || FShadyportBlockShop::EmptyHands(*this)) return;
    const double Now=GetWorld()->GetTimeSeconds();
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    if (!OnFootNow() || Patient || !GS || GS->Elapsed()<0 || HasCase() || Now<ServerReady ||
        (!IsBot() && !GetController()) || Ammo()<=0 || (ReloadUntil && !CanBreakReload()) || Now<EquipUntil) return;
    // Firing between shells keeps the ones already in the tube.
    if (ReloadUntil)
    {
        ReloadUntil=0;
        bReloadChain=false;
        ForceNetUpdate();
    }
    ShieldUntil=0;
    if (auto* Shooter=Cast<AShadyportPlayerController>(Controller)) Shooter->CancelUseOnShot(*this);
    const auto& Pattern=ShadyportFps::Patterns[DesignIndex()];
    if (Pattern.Trigger==ShadyportFps::ETrigger::Burst)
    {
        if (!ServerBurstLeft || Now>ServerBurstUntil)
        {
            ServerBurstLeft=FMath::Min(3,Ammo());
            ServerBurstUntil=Now+.42;
        }
        --ServerBurstLeft;
    }
    else ServerBurstLeft=0;
    // Leave room for packet jitter while keeping the server in charge of cadence.
    ServerReady=Now+ShadyportFps::ServerIntervalFactor*(ServerBurstLeft ? ShadyportFps::BurstInterval : Pattern.Interval);
    if (DesignIndex()==ShadyportBolt::Design) BoltReady=ServerReady;
    if (!IsLocallyControlled()) LastShotAt=Clock();
    const int32 Sequence=Capacity()-Ammo();
    --(bCompact ? SpareCharge : Charge);
    TraceAttempt(View,Third,ShoulderAim,Side,Sequence,false,Seen);
    if (auto* Dossier=UShadyportCaseWatch::Of(*this)) Dossier->Night.Shot();
}

double ShadyportRewind::Seconds(const AShadyportCharacter& Shooter)
{
    if (!Shooter.HasAuthority() || Shooter.IsBot() || Shooter.IsLocallyControlled() ||
        Shooter.GetNetMode()==NM_Standalone) return 0.;
    const auto* Player=Shooter.GetPlayerState();
    return Player ? FromPing(Player->GetPingInMilliseconds()) : 0.;
}

uint16 AShadyportCharacter::TraceAttempt(FRotator View,float Third,float ShoulderAim,float Side,int32 Sequence,bool Visual,uint16 Seen)
{
    const auto& Pattern=ShadyportFps::Patterns[DesignIndex()];
    const double Age=Visual ? 0. : ShadyportRewind::ValidatedAge(ShadyportRewind::Seconds(*this),GetWorld()->GetTimeSeconds(),Seen);
    auto* TrailState=Visual ? GetWorld()->GetGameState<AShadyportGameState>() : nullptr;
    const FVector Barrel=TrailState ? MuzzlePoint() : FVector::ZeroVector;
    int32 Panes=0;
    bool LiveMiss=false;
    const FVector Start=ShotOrigin();
    const double Reach=ShadyportFps::IsShotgun(DesignIndex()) ? 2000. : (IsBot() ? 4500. : 20000.);
    FVector Camera=Start;
    if (Third>0)
    {
        const float Height=GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+LowEyeHeight();
        const float Offset=CastChecked<UShadyportBodyMesh>(GetMesh())->ShoulderHeight()-Height;
        FRotator Rotation;
        Camera=ShadyportPerspective::Place(*GetWorld(),this,Start,View,ShoulderAim,Rotation,Offset,Side,
            ShadyportPerspective::Scoped(DesignIndex(),ShoulderAim));
    }
    FCollisionQueryParams Params(SCENE_QUERY_STAT(Practice),false,this);
    static_assert(UE_ARRAY_COUNT(ShadyportRules::Designs)==Shipyard::Count);
    static_assert(UE_ARRAY_COUNT(ShadyportFps::Patterns)==Shipyard::Count);
    static_assert(UE_ARRAY_COUNT(ShadyportFps::Climb)==Shipyard::Count,
        "Add a vertical recoil profile for each new Estaleiro firearm.");
    static_assert([]() constexpr
    {
        for (int32 I=0; I<UE_ARRAY_COUNT(ShadyportFps::Climb); ++I)
        {
            if (!(ShadyportFps::Climb[I]>0.)) return false;
        }
        return true;
    }(), "New firearms require positive vertical recoil.");
    static_assert(UE_ARRAY_COUNT(ShadyportFps::Magazines)==Shipyard::Count);
    struct FContacts
    {
        AShadyportCharacter* Runner;
        TArray<FVector,TInlineAllocator<ShadyportFps::Pellets>> Points;
        uint16 HeadMask=0,LegMask=0;
    };
    TArray<FContacts,TInlineAllocator<7>> Contacts;
    TArray<AActor*,TInlineAllocator<7>> Counted;
    TArray<const UPrimitiveComponent*,TInlineAllocator<7>> Struck;
    TArray<FVector_NetQuantize> Ends;
    Ends.Reserve(Pattern.Samples);
    const auto Open=ShotSpread();
    const auto Path=ShadyportShoulderCover::Route(*GetWorld(),*this,Start,Camera,View,Reach,Params,Age);
    const FRotator Line=Path.Aim(View);
    // The aimed shotgun ring needs the aim pose the server knows, not only the zoom of the shot.
    const float Aimed=(IsLocallyControlled() ? bAiming : bAimPose) ? ShoulderAim : 0.f;
    const uint32 Seed=ShadyportFps::SpreadSeed(View,Sequence);
    for (int32 N=0;N<Pattern.Samples;++N)
    {
        const FVector Direction=ShadyportFps::SampleDirection(Line,DesignIndex(),N,Sequence,Open,Aimed,Seed);
        const FVector End=Path.Origin+Direction*(Reach+Path.Skip);
        FHitResult Hit;
        uint8 Kind=ShadyportContact::Stone;
        uint64 Address=0;
        for (;;)
        {
            Hit=FHitResult();
            Address=0;
            ShadyportShot::Resolve(GetWorld(),Path.Origin,End,Params,Hit,Kind,Address,Age,Path.Skip);
            if (Visual || !Hit.bBlockingHit || Kind!=ShadyportContact::Glass) break;
            auto* Car=Cast<AShadyportCar>(Hit.GetActor());
            if (!Car || !Car->BreakPane(Address)) break;
            ++Panes;
            Impact(FVector_NetQuantize10(Hit.ImpactPoint),Hit.ImpactNormal,Kind,false,true,false,false);
        }
        const FVector Contact=Hit.bBlockingHit ? FVector(Hit.ImpactPoint) : End;
        if (Visual)
        {
            if (TrailState)
            {
                TrailState->ShowTrail(ShadyportShoulderCover::TrailStart(Barrel,Contact,Path.Origin),
                    Contact,DesignIndex());
            }
            if (N==0)
            {
                const auto* Passenger=Cast<AShadyportCharacter>(Hit.GetActor());
                const auto* Vehicle=Passenger ? Passenger->Ride.Get() : Cast<AShadyportCar>(Hit.GetActor());
                if (Vehicle) Seen=Vehicle->RenderedStamp();
            }
            continue;
        }
        Ends.Emplace(Contact);
        // Smoke opens from the shooter on, not from the camera behind them.
        Caldera::Cut(GetWorld(),FMath::ClosestPointOnSegment(Start,Path.Origin,Contact),Contact);
        if (!Hit.bBlockingHit) continue;
        AActor* Surface=Hit.GetActor();
        if (auto* SiteSecurity=Cast<AHeistSecurity>(Surface)) SiteSecurity->Shot(*this,Hit);
        if (auto* Enemy=Cast<AShadyportCharacter>(Surface))
        {
            if (ShadyportRewind::Testing())
            {
                FHitResult Current;
                uint8 Material=0;
                uint64 Part=0;
                ShadyportShot::Resolve(GetWorld(),Path.Origin,End,Params,Current,Material,Part,0.,Path.Skip);
                LiveMiss=Current.GetActor()!=Enemy;
            }
            auto* Group=Contacts.FindByPredicate([Enemy](const FContacts& Item){ return Item.Runner==Enemy; });
            if (!Group) Group=&Contacts.Add_GetRef(FContacts{Enemy,{}});
            if (ShadyportShot::IsHead(Hit)) Group->HeadMask|=uint16(1u<<Group->Points.Num());
            if (ShadyportShot::IsLegs(Hit)) Group->LegMask|=uint16(1u<<Group->Points.Num());
            Group->Points.Add(Contact);
            continue;
        }
        const bool Repeat=Surface && Counted.Contains(Surface);
        auto* Vehicle=Cast<AShadyportCar>(Surface);
        // Asked before the hit, since the shot that bursts a tyre still lands on rubber.
        const bool Rubber=Vehicle && Vehicle->IsAudioTyre(Hit.GetComponent());
        if (Vehicle)
        {
            Vehicle->RegisterPulse(Address,!Repeat);
            // One shot wears each tyre once, however many pellets land. Wheels never cost chassis health.
            const auto* Part=Hit.GetComponent();
            if (Rubber && !Struck.Contains(Part))
            {
                Struck.Add(Part);
                Vehicle->HitTyre(Part);
            }
        }
        if (Repeat) continue;
        if (Surface) Counted.Add(Surface);
        Impact(FVector_NetQuantize10(Hit.ImpactPoint),Hit.ImpactNormal,Kind,ShadyportContact::Keeps(Surface),
            Vehicle && Vehicle->IsAudioPanel(Hit.GetComponent()), Rubber,
            Vehicle && Vehicle->IsAudioLamp(Address));
    }
    if (Visual) return Seen;
    if (ShadyportRewind::Testing())
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_REWIND_TEST seconds=%.6f ping=%.2f contacts=%d seated=%d glass=%d liveMiss=%d"),
            Age,GetPlayerState() ? GetPlayerState()->GetPingInMilliseconds() : 0.f,Contacts.Num(),
            int32(!Contacts.IsEmpty() && Contacts[0].Runner->Ride!=nullptr),Panes,int32(LiveMiss));
    for (const auto& Group:Contacts)
    {
        const int32 Before=Group.Runner->HP;
        HitRunner(Group.Runner,Group.Points,Group.HeadMask,Age,Group.LegMask);
        if (ShadyportRewind::Testing()) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_REWIND_TEST loss=%d"),Before-Group.Runner->HP);
    }
    if (auto* CityMode=GetWorld()->GetAuthGameMode<AShadyportGameMode>())
        for (const auto& End:Ends) CityMode->NoteBayConflict(GetActorLocation(),End);
    RemotePulse(Ends);
    return 0;
}

