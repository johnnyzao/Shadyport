#include "ShadyportRewind.h"
#include "ShadyportArc.h"
#include "ShadyportShoulderCover.h"
#include "ShadyportSCView.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportWeaponAccess.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportConnection.h"
#include "ShadyportBlockShop.h"
#include "ShadyportTradeRules.h"
#include "ShadyportAccessories.h"
#include "ShadyportCasings.h"
#include "ShadyportBulletMarks.h"
#include "ShadyportFieldGrid.h"
#include "ShadyportCaldera.h"
#include "ShadyportCity.h"
#include "ShadyportShipyard.h"
#include "ShadyportPlateMotion.h"
#include "ShadyportConsume.h"
#include "ShadyportMedkit.h"
#include "ShadyportLootGesture.h"
#include "ShadyportWearPack.h"
#include "ShadyportCarryStudy.h"
#include "ShadyportRunnerAppearance.h"
#include "ShadyportStreet.h"
#if !UE_BUILD_SHIPPING
void ShadyportStreetRunTick(class AShadyportCharacter& Runner);
#endif
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "ShadyportContact.h"
#include "ShadyportSfx.h"
#include "ShadyportPanelAudio.h"
#include "ShadyportWeaponAudio.h"
#include "TimerManager.h"
#if !UE_BUILD_SHIPPING
namespace ShadyportGestureTest { void Network(AShadyportCharacter&,const FShadyportGesture10&,bool,bool,bool); void Tick(AShadyportCharacter&,const FShadyportGesture10&,UStaticMeshComponent&,UStaticMesh*); }
namespace ShadyportConsumeTest { void Tick(AShadyportCharacter&); }
namespace ShadyportPoseSkin { void Dump(AShadyportCharacter&,USkeletalMeshComponent&,const FString&,const TCHAR*,int32,double); }
namespace ShadyportPoseMotionTest { void Tick(AShadyportCharacter&); void LowFire(AShadyportCharacter&); }
namespace ShadyportDownPoseTest { void Tick(AShadyportCharacter&); }
namespace ShadyportAimPoseTest
{
    void Tick(AShadyportCharacter&);
}
#endif

namespace
{
    constexpr int32 SnapTakeCount=2;
    void LoadSnapTakes(TArray<TObjectPtr<USoundBase>>& Cues,const FString& Key)
    {
        for (int32 Take=0;Take<SnapTakeCount;++Take)
            Cues.Add(ShadyportSfx::Load(*FString::Printf(TEXT("Lambda0_%s_%d"),*Key,Take)));
    }

    USoundBase* SnapTake(const TArray<TObjectPtr<USoundBase>>& Cues,int32 Index)
    {
        const int32 First=Index*SnapTakeCount;
        if (!Cues.IsValidIndex(First+SnapTakeCount-1)) return nullptr;
        const int32 Take=FMath::RandRange(0,SnapTakeCount-1);
        USoundBase* Cue=Cues[First+Take];
        return Cue ? Cue : Cues[First+(1-Take)].Get();
    }
}

void AShadyportCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(AShadyportCharacter,bAimPose,COND_SkipOwner);
    DOREPLIFETIME_CONDITION(AShadyportCharacter,bLeftHold,COND_SkipOwner);
    DOREPLIFETIME(AShadyportCharacter,bHolstered);
    DOREPLIFETIME(AShadyportCharacter,bCompact);
    DOREPLIFETIME(AShadyportCharacter,PrimaryDesign);
    DOREPLIFETIME(AShadyportCharacter,SidearmDesign);
    DOREPLIFETIME(AShadyportCharacter,Pendant);
    DOREPLIFETIME(AShadyportCharacter,AccessorySet);
    DOREPLIFETIME(AShadyportCharacter,Utility);
    DOREPLIFETIME(AShadyportCharacter,ThrowAt);
    DOREPLIFETIME(AShadyportCharacter,ThrowReleaseAt);
    DOREPLIFETIME(AShadyportCharacter,HeldUtility);
    DOREPLIFETIME_CONDITION(AShadyportCharacter,PreparedUtility,COND_SkipOwner);
    DOREPLIFETIME(AShadyportCharacter,BlindUntil);
    DOREPLIFETIME(AShadyportCharacter,GasUntil);
    DOREPLIFETIME(AShadyportCharacter,BurnUntil);
    DOREPLIFETIME_CONDITION(AShadyportCharacter,Charge,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(AShadyportCharacter,SpareCharge,COND_OwnerOnly);
    DOREPLIFETIME(AShadyportCharacter,ReloadUntil);
    DOREPLIFETIME(AShadyportCharacter,bReloadChain);
    DOREPLIFETIME(AShadyportCharacter,EquipUntil);
    DOREPLIFETIME(AShadyportCharacter,BotNumber);
    DOREPLIFETIME(AShadyportCharacter,bBotEast);
    DOREPLIFETIME(AShadyportCharacter,HP);
    DOREPLIFETIME(AShadyportCharacter,TemporaryHP);
    DOREPLIFETIME_CONDITION(AShadyportCharacter,TemporaryUntil,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(AShadyportCharacter,AdrenalineReady,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(AShadyportCharacter,RegeneratorStart,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(AShadyportCharacter,PainkillerRecoveryStart,COND_OwnerOnly);
    DOREPLIFETIME(AShadyportCharacter,Armor);
    DOREPLIFETIME(AShadyportCharacter,PlateVest);
    DOREPLIFETIME(AShadyportCharacter,KOs);
    DOREPLIFETIME(AShadyportCharacter,ReturnAt);
    DOREPLIFETIME(AShadyportCharacter,bKnocked);
    DOREPLIFETIME(AShadyportCharacter,DownHP);
    DOREPLIFETIME(AShadyportCharacter,DownAt);
    DOREPLIFETIME(AShadyportCharacter,Rescuer);
    DOREPLIFETIME(AShadyportCharacter,RescueStart);
    DOREPLIFETIME(AShadyportCharacter,RescueEnd);
    DOREPLIFETIME(AShadyportCharacter,Patient);
    DOREPLIFETIME(AShadyportCharacter,ShieldUntil);
    DOREPLIFETIME(AShadyportCharacter,UseStart);
    DOREPLIFETIME(AShadyportCharacter,Consuming);
    DOREPLIFETIME(AShadyportCharacter,ConsumeStart);
    DOREPLIFETIME(AShadyportCharacter,ConsumeEnd);
    DOREPLIFETIME(AShadyportCharacter,UnlockStart);
    DOREPLIFETIME(AShadyportCharacter,UnlockEnd);
    DOREPLIFETIME(AShadyportCharacter,UnlockAt);
    DOREPLIFETIME(AShadyportCharacter,UnlockGlass);
    DOREPLIFETIME(AShadyportCharacter,Ride);
    DOREPLIFETIME(AShadyportCharacter,RideSeat);
}

double AShadyportCharacter::Clock() const
{
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    return GS ? GS->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

void AShadyportCharacter::BeginUnlock(const FVector& Handle,double Seconds,uint8 Glass)
{
    if (!HasAuthority() || Seconds<(Glass ? ShadyportSmash::Shortest : ShadyportUnlock::Shortest)) return;
    // The lock takes both hands.
    if (auto* User=Cast<AShadyportPlayerController>(Controller)) User->DropUse(*this);
    if (Utility) ServerUtility_Implementation(0);
    UnlockAt=Handle;
    UnlockGlass=Glass;
    UnlockStart=Clock();
    UnlockEnd=UnlockStart+Seconds;
    ForceNetUpdate();
}
void AShadyportCharacter::EndUnlock()
{
    if (!HasAuthority() || UnlockStart<=0.) return;
    UnlockStart=UnlockEnd=0;
    ForceNetUpdate();
}

void AShadyportCharacter::RefreshPractice()
{
    bAimPose=false;
    bHolstered=false;
    ReloadUntil=EquipUntil=SwapReady=ServerReady=BoltReady=0;
    DrawClock={};
    Charge=ShadyportFps::Magazine(PrimaryDesign);
    SpareCharge=ShadyportFps::Magazine(SidearmDesign);
}
void AShadyportCharacter::Swap(){ ServerSwap(); }
void AShadyportCharacter::Reload(){ ServerReload(); }
void AShadyportCharacter::TickDrawClock(float Dt)
{
    if (!HasAuthority()) return;
    const double Now=Clock();
    // These poses own the hands and give the weapon back without the draw gesture.
    if (Utility || HasCase() || Patient || ReloadUntil || HandsTaken() ||
        Now-ThrowAt<UShadyportBodyMesh::FThrowPose::End-UShadyportBodyMesh::FThrowPose::Release)
    {
        DrawClock={};
        // A weapon chosen meanwhile starts from the one in the hand.
        if (Dt>0.f) return;
    }
    const auto* Identity=GetPlayerState<AShadyportPlayerState>();
    const int32 Target=FShadyportBlockShop::EmptyHands(*this) ||
        (Identity && Identity->Profile==ShadyportCity::Civil) ? INDEX_NONE : DesignIndex();
    DrawClock.Tick(Target,Dt);
    // Covers the draws that start without a weapon key, such as the first weapon taken with empty hands.
    const double Left=DrawClock.Remaining(Target);
    if (Dt>0.f && Left>0. && EquipUntil<Now+Left-.05)
    {
        EquipUntil=Now+Left;
        ForceNetUpdate();
    }
}
void AShadyportCharacter::ServerSwap_Implementation()
{
    if (Utility) { ServerUtility_Implementation(0); return; }
    if (const auto* Shop=FShadyportBlockShop::For(*this); Shop && !Shop->bLab) return;
    if (!OnFootNow() || HasCase() || SwapLocked()) return;
    if (const auto* PC=Cast<AShadyportPlayerController>(GetController()); PC && PC->FieldReady() &&
        !PC->FieldOwnsDesign(bCompact ? PrimaryDesign : SidearmDesign)) return;
    TickDrawClock(0.f);
    CancelReload();
    if (auto* User=Cast<AShadyportPlayerController>(Controller)) User->DropUse(*this);
    const int32 Before=DesignIndex();
    bCompact=!bCompact;
    SwapCadence(Before);
    bHolstered=false;
    SwapReady=Clock()+.47;
    EquipUntil=Clock()+DrawClock.Remaining(DesignIndex());
    ForceNetUpdate();
}
void AShadyportCharacter::ServerDesign_Implementation(uint8 Choice,bool bToggle)
{
    if (const auto* PC=Cast<AShadyportPlayerController>(GetController()); PC && !PC->FieldOwnsDesign(Choice)) return;
    if (const auto* S=FShadyportBlockShop::For(*this); S && !S->bLab && !S->Slots.Contains(Choice)) return;
    // Choosing a weapon puts the utility away, ready or recharging, and always draws the weapon.
    const bool bStow=Utility!=0;
    const bool bSeat=Ride && !Out() && !bKnocked;
    if (Choice>=Shipyard::Count || (!ShadyportWeaponAccess::CanPrepare(*this) && !(bSeat && Ride->IsMotorcycle())) || HasCase() || (ReloadUntil && Choice==DesignIndex()) || (!bStow && SwapLocked())) return;
    if (bStow) ServerUtility_Implementation(0);
    else TickDrawClock(0.f);
    {
        if (!bStow && Choice==DesignIndex())
        {
            // In a seat there is nothing to holster: the same key keeps the weapon and its reload.
            if (bSeat || (!bToggle && !bHolstered)) return;
            CancelReload();
            if (auto* User=Cast<AShadyportPlayerController>(Controller)) User->DropUse(*this);
            bHolstered=!bHolstered;
            if (bHolstered) { bAimPose=false; EndAim(); }
            else
            {
                SwapReady=Clock()+.15;
                EquipUntil=Clock()+DrawClock.Remaining(Choice);
            }
            ForceNetUpdate();
            return;
        }
        CancelReload();
        // The hands change weapon or use the supply, never both. In a seat neither has a gesture.
        if (auto* User=Cast<AShadyportPlayerController>(Controller); User && !bSeat) User->DropUse(*this);
        const int32 Before=DesignIndex();
        bCompact=Shipyard::IsPistol(Choice);
        (bCompact ? SidearmDesign : PrimaryDesign)=Choice;
        if (!bStow) SwapCadence(Before);
        int32& Loaded=bCompact ? SpareCharge : Charge;
        Loaded=FMath::Min(Loaded,Capacity());
    }
    bHolstered=false;
    SwapReady=Clock()+.47;
    // A grenade put away leaves the weapon in the hand with the throw pose, in 0.25 s.
    EquipUntil=Clock()+(bStow ? UShadyportBodyMesh::FThrowPose::DrawSeconds : DrawClock.Remaining(Choice));
    ForceNetUpdate();
}
void AShadyportCharacter::ServerPendant_Implementation()
{
    if (!OnFootNow() || HasCase()) return;
    Pendant=(Pendant+1)%UE_ARRAY_COUNT(Shipyard::Tags);
    ForceNetUpdate();
}
// The AWX's long interval stays with the AWX: the next weapon waits only for its draw, and coming back does not skip the bolt.
void AShadyportCharacter::SwapCadence(int32 From)
{
    if (From==DesignIndex()) return;
    if (From==ShadyportBolt::Design) ServerReady=0;
    else if (DesignIndex()==ShadyportBolt::Design) ServerReady=FMath::Max(ServerReady,BoltReady);
}
// Another weapon, the holster or a grenade cuts the reload short. The rounds move only at its end, so none are lost.
void AShadyportCharacter::CancelReload()
{
    ReloadUntil=0;
    bReloadChain=false;
}
bool AShadyportCharacter::CanBreakReload() const
{
    return ReloadUntil>0 && !IsBot() && Ammo()>0 && ShadyportFps::LoadsByShell(DesignIndex());
}
void AShadyportCharacter::ServerReload_Implementation()
{
    // In a seat the hands hold nothing, so a selected grenade does not get in the way.
    const bool bSeat=Ride && !Out() && !bKnocked;
    if ((Utility && !bSeat) || FShadyportBlockShop::EmptyHands(*this)) return;
    if ((!ShadyportWeaponAccess::CanPrepare(*this) && !(bSeat && Ride->IsMotorcycle())) || HasCase() || ReloadUntil || Clock()<EquipUntil || Ammo()>=Capacity()) return;
    if (!Reserve()) return;
    // A supply in use keeps the hands: the automatic reload would otherwise cut it short.
    if (Consuming && !bSeat) return;
    bReloadChain=ShadyportFps::LoadsByShell(DesignIndex()) && Ammo()==0 && ShellFollows();
    ReloadUntil=Clock()+ShadyportFps::ReloadSeconds(DesignIndex());
    ForceNetUpdate();
}
namespace
{
    constexpr float ReloadReachCm=2000.f;

    float ReloadVolume(const AShadyportCharacter& Source)
    {
        const auto* PC=Source.GetWorld()->GetFirstPlayerController();
        const APawn* Listener=PC ? PC->GetPawnOrSpectator() : nullptr;
        if (!Listener || Listener==&Source) return 0.f;
        const double Distance=FVector::Dist(Listener->GetActorLocation(),Source.GetActorLocation());
        return .75f*FMath::Max(0.f,1.f-float(Distance/ReloadReachCm));
    }

    void TraceReload(const AShadyportCharacter& Source,const TCHAR* Event,float Gain)
    {
#if !UE_BUILD_SHIPPING
        static const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("ShadyportReloadAudioProbe"));
        if (Probe && !Source.IsBot())
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RELOAD_AUDIO event=%s local=%d design=%d gain=%.6f"),
                Event,int32(Source.IsLocallyControlled()),Source.DesignIndex(),Gain);
#endif
    }
}

void AShadyportCharacter::TickReload()
{
    const double Now=Clock();
    if (HasAuthority() && ReloadUntil>0 && (HasCase() || Now>=ReloadUntil))
    {
        if (!HasCase())
        {
            int32& Loaded=bCompact ? SpareCharge : Charge;
            const bool bShells=ShadyportFps::LoadsByShell(DesignIndex());
            const int32 Rounds=ShadyportFps::ReloadAmount(Loaded,bShells ? FMath::Min(Loaded+1,Capacity()) : Capacity(),Reserve());
            auto* Shooter=Cast<AShadyportPlayerController>(GetController());
            Loaded+=Shooter && Shooter->FieldReady() ? Shooter->TakeFieldAmmo(DesignIndex(),Rounds) : Rounds;
            bReloadChain=bReloadChain && bShells && Rounds>0 && Reserve()>0;
        }
        else bReloadChain=false;
        ReloadUntil=bReloadChain ? FMath::Max(ReloadUntil,Now-.1)+ShadyportFps::ReloadSeconds(DesignIndex()) : 0;
        bReloadChain=bReloadChain && ShellFollows();
        ForceNetUpdate();
    }
    // The next shell starts on the shared clock, without waiting for the server's update.
    if (!HasAuthority() && bReloadChain && ReloadUntil>0 && Now>=ReloadUntil && ShadyportFps::LoadsByShell(DesignIndex()))
        ReloadUntil+=ShadyportFps::ReloadSeconds(DesignIndex());

    // Both standing and seated players use the replicated end time, including each new shell.
    if (GetNetMode()==NM_DedicatedServer || (IsLocallyControlled() && !IsBot())) return;
    if (ReloadUntil<=Now && !ReloadAudioStart.IsValid() && !ReloadAudio.IsValid()) return;
    const float Volume=ReloadVolume(*this);
    if (Volume<=0.f || (ReloadUntil<=Now && Now<ReloadAudioUntil))
    {
        if (ReloadAudioStart.IsValid() || ReloadAudio.IsValid()) StopReloadAudio();
        ReloadAudioUntil=0;
        return;
    }
    if (ReloadUntil>Now && ReloadUntil!=ReloadAudioUntil)
    {
        const float Seconds=ShadyportFps::ReloadSeconds(DesignIndex());
        PlayReloadAudio(DesignIndex(),FMath::Clamp(1.f-float(ReloadUntil-Now)/Seconds,0.f,1.f),Seconds);
    }
    else if (auto* Voice=ReloadAudio.Get()) Voice->SetVolumeMultiplier(Volume);
}
void AShadyportCharacter::SeatTick(float Dt)
{
    TickReload();
    // Whatever was in the hand on the way in goes away: the hands belong to the wheel.
    ShadyportDrink::Update(*this,Dt);
    if (bSupplyShown) UpdateConsume(false);
    if (!IsLocallyControlled() || IsBot()) return;
    if (SeatModel!=INDEX_NONE && SeatModel!=DesignIndex()) FootAudio.Play(this,FShadyportFootAudio::Equip);
    SeatModel=DesignIndex();
    const double Now=Clock();
    if (ReloadUntil>Now)
    {
        const double Seconds=ShadyportFps::ReloadSeconds(DesignIndex());
        if (ReloadUntil!=ReloadCycleUntil)
            PlayReloadAudio(DesignIndex(),FMath::Clamp(1.f-float((ReloadUntil-Now)/Seconds),0.f,1.f),float(Seconds));
    }
    else if ((ReloadAudioStart.IsValid() || ReloadAudio.IsValid()) && Now<ReloadAudioUntil) StopReloadAudio();
    ReloadCycleUntil=ReloadUntil;
}
void AShadyportCharacter::LoadRig()
{
    auto Sound=[](const TCHAR* Name)
    {
        return ShadyportSfx::Load(Name);
    };
    for (const auto& Style:Shipyard::Designs)
    {
        Models.Add(LoadObject<UStaticMesh>(nullptr,*Style.MeshPath()));
        ModelSounds.Add(Sound(Style.Id));
    }
    Click=Sound(TEXT("Latch"));
    for (const TCHAR* Name : {TEXT("Hurt_Bone"),TEXT("Hurt_Vest"),TEXT("Hurt_Punch")}) HurtCues.Add(Sound(Name));
    Ping=Sound(TEXT("Ping"));
    if (ShadyportSfx::CanPlay(GetWorld()))
        if (auto* Bank=GetWorld()->GetSubsystem<UShadyportPanelAudio>()) Bank->Prepare();
    if (GetNetMode()!=NM_DedicatedServer)
    {
        for (int32 Design=0;Design<Shipyard::Count;++Design)
        {
            if (const TCHAR* Shot=Shipyard::Designs[Design].Shot)
            {
                // One approved take fills both variation slots.
                auto* Wave=LoadObject<USoundWave>(nullptr,Shot,nullptr,LOAD_NoWarn);
                ShadyportSfx::Route(Wave);
                for (int32 Take=0;Take<SnapTakeCount;++Take) SnapShots.Add(Wave);
            }
            else LoadSnapTakes(SnapShots,FString::Printf(TEXT("shot%d"),Design));
            if (const TCHAR* Reload=Shipyard::Designs[Design].Reload)
            {
                auto* Wave=LoadObject<USoundWave>(nullptr,Reload,nullptr,LOAD_NoWarn);
                ShadyportSfx::Route(Wave);
                for (int32 Take=0;Take<SnapTakeCount;++Take) SnapReloads.Add(Wave);
            }
            else LoadSnapTakes(SnapReloads,FString::Printf(TEXT("reload%d"),Design));
            const TCHAR* Empty=Shipyard::Designs[Design].ReloadEmpty;
            auto* Wave=Empty ? LoadObject<USoundWave>(nullptr,Empty,nullptr,LOAD_NoWarn) : nullptr;
            if (Wave) ShadyportSfx::Route(Wave);
            EmptyReloads.Add(Wave);
        }
        for (const TCHAR* Key : ShadyportWeaponAudio::PulpReloads)
            PulpReloads.Add(ShadyportSfx::Load(Key));
        if (auto* Bolt=LoadObject<USoundWave>(nullptr,ShadyportWeaponAudio::BoltCycle,nullptr,LOAD_NoWarn))
        {
            ShadyportSfx::Route(Bolt);
            BoltCycle=Bolt;
        }
        for (const TCHAR* Key : ShadyportWeaponAudio::PulpImpacts[0])
            PulpImpacts.Add(ShadyportSfx::Load(Key));
    }
    auto* Body=LoadObject<USkeletalMesh>(nullptr,ShadyportStreet::Driver,nullptr,LOAD_NoWarn);
    // A public checkout has no street characters: the Epic mannequin stands in for the driver.
    if (!Body) Body=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple"));
    GetMesh()->SetSkeletalMesh(Body);
    if (GetNetMode()!=NM_DedicatedServer && FApp::CanEverRender() && ShadyportStreet::Available())
        ShadyportStreet::Hide(*GetMesh());
    OuterProp->AttachToComponent(GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,TEXT("HandGrip_R"));
    for (const FString Name : {FString("Rifle"),FString("Pistol")})
    {
        const FString Base=TEXT("/Game/Characters/Mannequins/Anims/")+Name+TEXT("/");
        for (const FString& Clip : {TEXT("MF_")+Name+TEXT("_Idle_ADS"),TEXT("Jog/MF_")+Name+TEXT("_Jog_Fwd"),
                                    TEXT("MM_")+Name+TEXT("_Reload"),TEXT("MM_")+Name+TEXT("_Equip")})
            Motions.Add(LoadObject<UAnimSequence>(nullptr,*(Base+Clip)));
    }
    Motions.Add(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle")));
    Motions.Add(LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Jog/MF_Unarmed_Jog_Fwd")));
}

double AShadyportCharacter::ThrowPoseAge() const
{
    return HasAuthority() ? Clock()-ThrowAt : GetWorld()->GetTimeSeconds()-LocalReleaseTime;
}

void AShadyportCharacter::UpdateRig(float Dt)
{
    const auto* Identity=GetPlayerState<AShadyportPlayerState>();
    const bool Local=IsLocallyControlled() && !IsBot(), Carry=HasCase() || FShadyportBlockShop::EmptyHands(*this) ||
        (Identity && Identity->Profile==ShadyportCity::Civil);
#if !UE_BUILD_SHIPPING
    static const bool bTestConsume=FParse::Param(FCommandLine::Get(),TEXT("ShadyportConsumeTest"));
    if (bTestConsume) ShadyportConsumeTest::Tick(*this);
    static const bool bTestLowFire=FParse::Param(FCommandLine::Get(),TEXT("PoseLowFire"));
    if (bTestLowFire && Local && GetNetMode()==NM_Standalone) ShadyportPoseMotionTest::LowFire(*this);
    static const bool bTestAim=FParse::Param(FCommandLine::Get(),TEXT("ShadyportAimPoseTest"));
    if (bTestAim && Local && GetNetMode()==NM_Standalone) ShadyportAimPoseTest::Tick(*this);
    static const bool bTestMotion=FParse::Param(FCommandLine::Get(),TEXT("ShadyportPoseMotionTest"));
    static FString SwitchFolder;
    static const bool RecordSwitch=FParse::Value(FCommandLine::Get(),TEXT("SwitchSkin="),SwitchFolder);
    if (RecordSwitch && Local && GetNetMode()==NM_Standalone)
        ShadyportPoseSkin::Dump(*this,*GetMesh(),SwitchFolder,PerspectiveOptions.PreferredSide()<0.f ? TEXT("switch_l") : TEXT("switch"),DesignIndex(),GetWorld()->GetTimeSeconds());
    if (bTestMotion && Local && GetNetMode()==NM_Standalone) ShadyportPoseMotionTest::Tick(*this);
    static const bool bTestDown=FParse::Param(FCommandLine::Get(),TEXT("ShadyportDownPoseTest"));
    if (bTestDown && Local && GetNetMode()==NM_Standalone) ShadyportDownPoseTest::Tick(*this);
    if (Local && GetNetMode()==NM_Standalone) ShadyportStreetRunTick(*this);
#endif
    const bool bStreet=ShadyportStreet::Available();
    if (bStreet) UpdateStreet(Local);
    // Also on the server: it judges head shots against the pose.
    ShadyportDrink::Update(*this,Dt);
    ShadyportUnlock::Update(*this,Dt);
    ShadyportSmash::Update(*this,Dt);
    if (GetNetMode()!=NM_DedicatedServer && FApp::CanEverRender())
    {
        ShadyportLootGesture::Update(*this,Dt);
        // Loot can be taken without an equipped backpack.
        // Borrow the same visual only, without modifying inventory or player state.
        const bool bLooting=ShadyportLootGesture::Phase(*this)>=0.;
        const uint8 Equipped=Identity ? Identity->MarketPack : 0;
        const uint8 DisplayPack=bLooting && !Equipped ? uint8(ShadyportTrade::Duffel1) : Equipped;
        if ((Identity || bLooting) && VisiblePack!=DisplayPack)
        {
            ShadyportWearPack::Apply(this,DisplayPack);
            VisiblePack=DisplayPack;
            if (Local && Equipped && FootAudio.Started)
                FootAudio.Play(this,FShadyportFootAudio::Pack);
        }
        if (bLooting)
            if (auto* Duffel=FindComponentByClass<UShadyportDuffelPart>(); Duffel && Duffel->GetComponentTickInterval()>0)
                Duffel->SetComponentTickIntervalAndCooldown(0.f);
        if (Local) ShadyportRunnerAppearance::Atelier(Eyes.Get());
    }
    const double Now=Clock();
    const float Speed=GetVelocity().Size2D();
    const bool Running=Speed>85;
    const double LocalTime=GetWorld()->GetTimeSeconds();
    if (!HasAuthority())
    {
        if (WindingUp())
        {
            if (LocalSweepStart<0.)
                LocalSweepStart=LocalTime-(ThrowPull>.75f ? ThrowWindup-ThrowForward : 0.);
        }
        else LocalSweepStart=-1.;
        if (SeenThrowAt!=ThrowAt)
        {
            SeenThrowAt=ThrowAt;
            const bool bSawPreparation=ThrowPull>0.f || ThrowSwing>0.f;
            LocalReleaseTime=ThrowAt>=0. && (bSawPreparation || FMath::Abs(Now-ThrowAt)<1.) ? LocalTime : -10.;
        }
    }
    const double Age=ThrowPoseAge();
    const bool Releasing=!Utility && !Carry && Age>=0. && Age<.36;
    // Keep the locomotion sample running. Only the arm layer follows the release clock.
    double Swing=!Utility && Age>=0. && Age<ThrowRecovery ? ThrowForward+Age : -1.;
    if (WindingUp())
    {
        const double Phase=HasAuthority() ? ThrowWindup-FMath::Clamp(ThrowReleaseAt-Now,0.,ThrowWindup) :
            FMath::Clamp(LocalTime-LocalSweepStart,0.,ThrowWindup);
        const double Sweep=FMath::SmoothStep(ThrowWindup-ThrowForward,ThrowWindup,Phase);
        ThrowPull=float(FMath::Max(double(ThrowPull),FMath::Min(1.,Phase/(ThrowWindup-ThrowForward)))*(1.-Sweep));
        ThrowSwing=float(Sweep);
        ThrowRate=0.f;
        if (Phase>ThrowWindup-ThrowForward) Swing=Phase-(ThrowWindup-ThrowForward);
    }
    else if (Releasing)
    {
        ThrowPull=0.f;
        ThrowSwing=float(1.-FMath::SmoothStep(.035,.36,Age));
    }
    else
    {
        // The arm starts at once, but takes 50 ms to turn round when a throw is cancelled halfway.
        const float Target=HoldingThrow() ? 1.f : PreparingThrow() ? .82f : 0.f;
        constexpr float Pace=float(1./(ThrowWindup-ThrowForward));
        const float Way=Target>ThrowPull ? Pace : Target<ThrowPull ? -Pace : 0.f;
        ThrowRate=ThrowPull<=0.f || ThrowPull>=1.f || Way==0.f ? Way : FMath::FInterpConstantTo(ThrowRate,Way,Dt,Pace/.05f);
        const float Next=ThrowPull+ThrowRate*Dt;
        ThrowPull=Way*ThrowRate>0.f && (Target-Next)*Way<=0.f ? Target : FMath::Clamp(Next,0.f,1.f);
        ThrowSwing=0.f;
    }
    // A supply in use stows the weapon and takes the free-hand pose of the compact clip.
    // Reviving a squad mate also stows the weapon and frees both hands.
    const bool bReviving=OnFootNow() && Patient!=nullptr;
    // So does a lock: the pick and the wrench take both.
    const bool bConsuming=HandsTaken() || bReviving;
    // A dry press leaves the carry alone. The last real shot keeps its normal hold time.
    const bool bSightRequested=Local ? (bAiming || (bFiring && Ammo()>0)) : bAimPose;
    auto& Throw=CastChecked<UShadyportBodyMesh>(GetMesh())->Throw;
    {
        const bool bBusy=!OnFootNow() || Downed() || HasCase() || bConsuming;
        // Shooting, aiming or reloading takes the weapon at once.
        const bool bWeapon=!Utility && (ReloadUntil>Now || Now-(Local ? LastShotAt : RemoteAt)<.3 || bSightRequested);
        if (!Throw.Active()) Throw.bGun=!bThrowCarry;
        if (Throw.Tick(Utility,Swing,ThrowPull,bBusy || (bWeapon && Swing<0.),Dt))
            CastChecked<UShadyportBodyMesh>(GetMesh())->BeginPoseBlend(.14);
        if (!Utility) bThrowCarry=Carry;
    }
    // The grenade is shown until the hand reaches the belt, also while it is being put away.
    const uint8 Held=Throw.Shown;
    const int32 Model=Utility || Releasing || bConsuming || bCompact ? 1 : 0;
    // The body clip under the draw gesture leaves before the gesture ends, so the arms land on the weapon hold.
    if (EquipSeen!=EquipUntil)
    {
        EquipSeen=EquipUntil;
        const double Left=EquipUntil-Now;
        EquipShown=Now+(Left>.58 ? .47 : Left>.26 ? .15 : Left);
    }
    const int32 Action=Releasing && !Running ? 0 : ReloadUntil>Now ? 2 : EquipShown>Now ? 3 : Running ? 1 : 0;
    const int32 BasePose=Model*4;
    // The sniff's own windows fade out before and after the hand reaches the nose: underneath, the arms take the
    // empty-handed clips, not the compact hold, which would grip a hidden weapon with both hands.
    const bool bFreeHands=Carry || Unlock.bHands || (bConsuming && (SupplyInHand()==ShadyportTrade::Cocaine || ShadyportTrade::Wear(SupplyInHand())));
    const int32 Pose=bFreeHands ? (Speed>100 ? 9 : 8) : BasePose+Action;
    const int32 Design=DesignIndex();
    const auto& Style=Shipyard::Designs[Design];
    const bool bGun=!Utility && !Releasing && !Held && !Carry && !bConsuming;
    // The sights are up while firing or aiming, for the owner and for everyone watching.
    // The free hand is busy with the vial or the glass: only a shot raises the weapon.
    const bool bSightUp=!Sprinting() && !Drinking() && !Smashing() && (Now-(Local ? LastShotAt : RemoteAt)<ShadyportFps::ShotHoldSeconds(Design,bIsCrouched) ||
        bSightRequested);
    // A raised weapon that does not fit ahead is drawn in to the chest instead of going through the obstacle.
    float Barrel=bCompact ? 30.f : 62.f;
    if (bGun && bSightUp && OuterProp && OuterProp->GetStaticMesh())
    {
        // From the hand to the muzzle of the real model, suppressor included.
        const FBox Box=OuterProp->GetStaticMesh()->GetBoundingBox();
        const FVector Tip=OuterProp->GetComponentTransform().TransformPosition(FVector(Box.Max.X,Box.GetCenter().Y,Box.GetCenter().Z));
        const FVector Fist=GetMesh()->GetSocketLocation(Shoulder.Side()<0.f && OuterProp->GetAttachSocketName()==NAME_None ? TEXT("hand_l") : TEXT("hand_r"));
        Barrel=FMath::Clamp(float(FVector::DotProduct(Tip-Fist,OuterProp->GetForwardVector())),Barrel*.6f,Barrel*1.7f);
    }
    const float SightReach=Barrel+(bCompact ? 48.f : 38.f);
    float Room=SightReach;
    if (bGun && Action<2 && bSightUp)
    {
        const FRotator Facing=GetBaseAimRotation();
        const FVector Chest=ShotOrigin()-FVector(0,0,12)+FRotationMatrix(Facing).GetUnitAxis(EAxis::Y)*12.*Shoulder.Side();
        FHitResult Near;
        if (GetWorld()->SweepSingleByChannel(Near,Chest,Chest+Facing.Vector()*SightReach,FQuat::Identity,ECC_Visibility,
            FCollisionShape::MakeSphere(4.),FCollisionQueryParams(SCENE_QUERY_STAT(WeaponDrawIn),false,this))) Room=Near.Distance;
    }
    DrawIn=FMath::FInterpConstantTo(DrawIn,SightReach-Room,Dt,SightReach-Room>DrawIn ? 600.f : 240.f);
    const float ActionSeconds=Action==2 ? float(ShadyportFps::ReloadSeconds(Design)) : .47f;
    const double ActionEnd=Action==2 ? ReloadUntil : EquipShown;
    const float Phase=Action>=2 ? FMath::Clamp(1.f-float(ActionEnd-Now)/ActionSeconds,0.f,1.f) : 0.f;
    const int32 DisplayId=Releasing ? 100 : Held ? 100+Held : Design;
    const uint8 Kit=Held || Releasing ? 0 : ActiveKit();
    auto& Gesture=CastChecked<UShadyportBodyMesh>(GetMesh())->HandGesture;
    const bool bWorldGesture=OnFootNow() && !HasCase() &&
        !Utility && !Releasing && !Held && !bConsuming && Action!=2 && GetNetMode()!=NM_DedicatedServer;
    // A grenade that interrupts a draw or a holster starts from the pose on screen.
    if (Utility && Gesture.Active()) CastChecked<UShadyportBodyMesh>(GetMesh())->BeginPoseBlend(.14);
    if ((!bWorldGesture && Gesture.Initialized) || LastPose==INDEX_NONE)
    {
        Gesture={};
        // A supply in use leaves the hand empty: afterwards the weapon is drawn again with the same gesture
        // as a weapon switch, instead of reappearing already held.
        if (bConsuming) Gesture.Initialized=true;
        else OuterProp->SetVisibility(!Carry,true);
    }
#if !UE_BUILD_SHIPPING
    // Utility and release models leave the hand empty. Re-enter through
    // the normal draw clock, with the new model attached at hand-over.
    if (bWorldGesture && LastModel>=100 && ShadyportCarryLayers::WeightFor(this)>.001)
    {
        Gesture={};
        Gesture.Initialized=true;
    }
#endif
    const bool bJustShot=Now-(Local ? LastShotAt : RemoteAt)<.3;
    // A shot that interrupts a supply needs the weapon in the hand at once, without the draw.
    if (bWorldGesture && bJustShot && !Gesture.Visible() && (bSupplyShown || Unlock.Start>=0. || ShadyportConsume::ShotCancels(Consuming)))
        Gesture.Initialized=false;
    // A reload pauses this gesture. Cut short by another weapon, it resumes from the one still in the hand,
    // which goes back to the holster instead of vanishing.
    if (bWorldGesture && !Gesture.Initialized && LastPose>=0 && LastPose<8 && LastPose%4==2 && Models.IsValidIndex(LastModel))
        Gesture.Tick(LastModel,0.);
    const auto Beat=ShadyportConsume::GestureBeat(Consuming,ConsumeStart,ConsumeEnd,Now);
    const bool bPutAway=Consuming && !bJustShot && Now<ConsumeEnd && Beat!=ShadyportConsume::EBeat::Draw &&
        (Beat==ShadyportConsume::EBeat::Stow || Now-(Local ? LastShotAt : RemoteAt)<=ShadyportConsume::ShotPause(Consuming));
    // The holster gesture takes .406 s at the pace of a weapon switch: the hand leaves the holster just as the gesture takes it.
    if (bWorldGesture) Gesture.Tick(Carry || bPutAway || Unlock.bStow ? INDEX_NONE : Design,
        bPutAway ? Dt*.406/ShadyportConsume::StowTime(Consuming) : Unlock.bStow ? Dt*.406/ShadyportUnlock::Stow : Dt);
    // The recorded hands start and end over a moving arm, also with the weapons that share their clip.
    if (bSupplyShown!=bConsuming && !bReviving && Consuming &&
        (ShadyportConsume::For(Consuming)==ShadyportConsume::EGesture::Plate || ShadyportConsume::HasBeats(Consuming)))
        CastChecked<UShadyportBodyMesh>(GetMesh())->BeginPoseBlend(.14);
    // Keep the outgoing world mesh and its attachments until the hand is empty.
    const int32 WorldDesign=Gesture.Model==INDEX_NONE ? Design : Gesture.Model;
    const uint8 WorldKit=WorldDesign==Design ? Kit : ShadyportAccessories::Kit(AccessorySet,WorldDesign);
    const FTransform GrenadeGrip=Throw.Grip();
    if (DisplayId!=LastModel || Pendant!=LastPendant || LastKit!=Kit || Gesture.Shown!=WorldDesign)
    {
        Gesture.Shown=WorldDesign;
        OuterProp->SetStaticMesh(Models[WorldDesign]);
        ShadyportSCView::Dress(*OuterProp,Held || Releasing ? INDEX_NONE : WorldDesign,Local);
        Shipyard::AttachModel(OuterProp,WorldDesign,true);
        Shipyard::SetTag(RemoteTag,WorldDesign,Pendant);
        if (Held || Releasing)
        {
            RemoteTag->SetStaticMesh(nullptr);
            OuterProp->SetStaticMesh(Releasing ? nullptr : Caldera::Model(Held-1));
            OuterProp->SetRelativeTransform(GrenadeGrip);
        }
        if (GetNetMode()!=NM_DedicatedServer)
            ShadyportAccessories::Apply(OuterProp,WorldDesign,WorldKit);
        LastKit=Kit;
        LastModel=DisplayId;
        LastPendant=Pendant;
    }
    if ((ReloadAudioStart.IsValid() || ReloadAudio.IsValid()) &&
        (!OnFootNow() || !bGun || (Action!=2 && Now<ReloadAudioUntil))) StopReloadAudio();
    if (Local)
        if (const int32 Cue=CastChecked<UShadyportBodyMesh>(GetMesh())->TakePumpCue()) PlayPumpAudio(Cue>0 && bGun ? Design : INDEX_NONE);
    if (Pose!=LastPose)
    {
        const int32 PreviousPose=LastPose;
        AnimStart=Now;
        LastPose=Pose;
        // A new weapon clip (reload, equip, the other weapon model) starts in one frame. Ease the upper body
        // into it; the empty-handed carry clips are eased by the motion player.
        // The grenade's own layer already joins both holds.
        // The gait and the 215 ms aim envelope already blend a start or stop.
        // Replaying the previous upper body here leaves the barrel upright while
        // the support hand reaches for the firing grip after a long frame.
        const bool bStrideOnly=bGun && OnFootNow() && !Gesture.Active() && Action<2 &&
            PreviousPose==BasePose+1-Action;
        if (!bStrideOnly && PreviousPose>=0 && (PreviousPose<8 || Pose<8) && !Throw.Active())
            CastChecked<UShadyportBodyMesh>(GetMesh())->BeginPoseBlend(PreviousPose%4==2 && PreviousPose<8 ? .22 : .16);
        OuterProp->SetVisibility(!Carry,true);
        if (Local && bGun && Action==2)
            PlayReloadAudio(Design,Phase,ActionSeconds);
        else if (Local && !Carry && Action==3)
            FootAudio.Play(this,FShadyportFootAudio::Equip);
        for (USkeletalMeshComponent* Part : {GetMesh()})
        {
            // Share the compact jog. Keep the logical pose per model so the transition back to its own idle still blends.
            const bool bWorldJog=bGun && Action==1 && Motions[5].Get();
            const int32 ClipIndex=bWorldJog ? 5 : Pose;
            const bool bStride=Gesture.Active() && Action==3;
            auto* Clip=Motions[bStride ? 8+int32(Running) : ClipIndex].Get();
            if (!Clip) continue;
            if (Action<2 && !Carry && PreviousPose==BasePose+1-Action)
                CastChecked<UShadyportBodyMesh>(Part)->BeginStrideBlend();
            // Preserve the foot cycle when switching between the two jogging clips.
            float CycleTime=-1.f;
            if (Gesture.Active() && (Clip==Motions[5].Get() || Clip==Motions[9].Get()))
            {
                if (auto* Node=Part->GetSingleNodeInstance())
                {
                    auto* Prior=Node->GetCurrentAsset();
                    if (Prior==Clip) continue;
                    if (Prior && (Prior==Motions[5].Get() || Prior==Motions[9].Get()))
                        CycleTime=FMath::Fmod(Part->GetPosition(),.6f);
                }
            }
            Part->PlayAnimation(Clip,Action<2 || Carry || bStride);
            if (CycleTime>=0.f) Part->SetPosition(CycleTime,false);
            if (Action>=2 && !Carry && !bStride) Part->SetPosition(Phase*Clip->GetPlayLength(),false);
            const float Rate=Action>=2 ? Clip->GetPlayLength()/ActionSeconds : 1.f;
            Part->SetPlayRate(Carry || bStride ? 1.f : Rate);
        }
    }
    else if (Action==2 && bGun && ReloadUntil!=ReloadCycleUntil && ShadyportFps::LoadsByShell(Design))
    {
        // The next shell: UShadyportBodyMesh drives the hands through the new cycle.
        if (Local) PlayReloadAudio(Design,Phase,ActionSeconds);
    }
    ReloadCycleUntil=ReloadUntil;
    if (GetNetMode()!=NM_DedicatedServer && FApp::CanEverRender())
    {
        const float State=bGun && Action==2 ? Phase : -1.f;
        // Only the owner knows the magazine count, so the others always see the partial reload.
        WorldReload.Update(*OuterProp,WorldDesign,State,Local && Ammo()==0);
    }
    if (Running && Action==1 && !HasCase()) GetMesh()->SetPlayRate(FMath::Clamp(float(Speed/450.),.55f,1.85f));
    bool bEvaluateBody=FApp::CanEverRender();
#if !UE_BUILD_SHIPPING
    static const bool bMotionCheck=FParse::Param(FCommandLine::Get(),TEXT("ShadyportMotionCheck"));
    // The standalone pose test samples the local skeleton even under NullRHI.
    bEvaluateBody|=bMotionCheck || (bTestAim && Local && GetNetMode()==NM_Standalone);
#endif
    // The dedicated server judges head shots against this pose (ShadyportShot::HeadVolume), so it holds the
    // weapon the way every client draws it. Left out, it tested an idle with the weapon down: the head sat
    // ~15 cm from where the shooter saw it and shots at its edge missed.
    if (bEvaluateBody || GetNetMode()==NM_DedicatedServer)
    {
        CastChecked<UShadyportBodyMesh>(GetMesh())->bMotionFree=Carry && !HasCase() && !bConsuming && !Gesture.Active() && !Throw.Active();
        // Empty hands and a lowered weapon share the gait's torso. Keeping it through the draw and the holster
        // stops the chest from swapping clips at the start of a draw and snapping back when the holster ends.
        // A grenade leaves the other arm free, so it takes the same gait instead of a two-handed clip.
        const bool bThrowing=(Utility || Releasing || Held) && !bConsuming;
        CastChecked<UShadyportBodyMesh>(GetMesh())->SetCarry((bGun || Carry || bThrowing) && !HasCase() && Action!=2 && !bRagdoll,
            // The GR-12's drum swings on a path tied to the weapon that would cross a leaning head.
            Utility || Releasing || (Action==2 && Design==ShadyportDrum::Design),Dt);
        UpdateLowPose(Dt);
        // The held model follows the view pitch, so the shoulder view and other players
        // see the barrel on the line of fire instead of the idle clip's level hold.
        const bool bReady=bGun && Action<2 && !bRagdoll;
        auto* Body=CastChecked<UShadyportBodyMesh>(GetMesh());
        // Over the left shoulder the body holds the weapon left-handed. Consumables and the case keep their right-hand poses.
        const bool bHandHold=!HandsTaken() && !HasCase();
        // A loot gesture keeps the weapon in the hand it started with.
        const float LeftHold=ShadyportDrink::Active(*this) && !Body->bMotionFree ? (Drink.bMirror ? 1.f : 0.f) :
            ShadyportLootGesture::Phase(*this)>=0. && !Body->bMotionFree ? (Loot.bMirror ? 1.f : 0.f) : bHandHold ? (Local ? .5f*(1.f-Shoulder.Side()) : bLeftHold ? 1.f : 0.f) : 0.f;
        Body->SetHandMirror(LeftHold,Dt,false);
        // While mirrored the body places the model itself (see UShadyportBodyMesh::HeldModel).
        bool bPlaced=LeftHold>0.f || Body->HandMirror()>0.f;
        // The AWX stays put through the fitted grip and bolt operation.
        bPlaced|=bGun && WorldDesign==ShadyportBolt::Design;
        // The R-880 stays put while its hand moves to the stock.
        FTransform Stock;
        bPlaced|=bGun && Shipyard::StockGrip(WorldDesign,Stock);
#if !UE_BUILD_SHIPPING
        // The study calibrates both grips on the final pose, including the
        // right shoulder which normally bypasses PlaceHeldModel via its socket.
        bPlaced|=(bGun || bThrowing) && ShadyportCarryLayers::WeightFor(this)>.001;
#endif
        Body->HeldGrip=Held || Releasing ? GrenadeGrip : Shipyard::BodyGrip(WorldDesign);
        Body->AimChest=Model ? 12.f : 30.f;
        if (bPlaced!=(OuterProp->GetAttachSocketName()==NAME_None))
        {
            Body->HeldModel=OuterProp;
            if (bPlaced) OuterProp->AttachToComponent(GetMesh(),FAttachmentTransformRules::KeepRelativeTransform,NAME_None);
            else
            {
                OuterProp->AttachToComponent(GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,TEXT("HandGrip_R"));
                if (Held || Releasing) OuterProp->SetRelativeTransform(GrenadeGrip);
                else Shipyard::AttachModel(OuterProp,WorldDesign,true);
            }
        }
        Body->SetAim(FRotator::NormalizeAxis(GetBaseAimRotation().Pitch),bReady ? 1.f : 0.f,
            Shipyard::BodyGrip(WorldDesign).GetRotation(),Dt,Local);
        Body->SightReach=SightReach;
        Body->SightBarrel=Barrel;
        Body->SightRoom=SightReach-DrawIn;
        // Shooting on the move: the torso holds the sight pose over the stepping legs.
        // The simulated proxy must also raise and lower the pose without a shot.
        const double ShotAt=Local ? LastShotAt : RemoteAt;
        const bool bShooting=bReady && bSightUp;
        // Short visible kick for the shoulder view and other players, scaled by the model's recoil.
        const float Recoil=bReady ? Style.Motion*FMath::Square(FMath::Clamp(1.f-float(Now-ShotAt)/.13f,0.f,1.f)) : 0.f;
        Body->SetShootPose(Motions[Model*4].Get(),bShooting ? 1.f : 0.f,Recoil,Dt);
        // Carry: the up carry lets go for reloads and the ragdoll. Draws and holsters follow the
        // world gesture's clock in the body (UShadyportBodyMesh, UpGesture).
        // After a throw it starts early, to be up when the arm gets there.
        Body->SetUpCarry((bGun || (Held && !Utility && !Carry) || (Releasing && Age>.32)) && !bRagdoll && !HasCase() && Action!=2,Dt);
    }
    // The weapon comes back once the runner is up again, not while still on one knee.
    const bool bStow=Downed() || Tumbling() || bReviving || CastChecked<UShadyportBodyMesh>(GetMesh())->IsRising(Clock()+.15);
    UpdateConsume(Carry);
    // Keep the weapon on the sling during Arco. Restore the canonical socket on
    // every exit, including a shot, damage, an item switch or a live A/B change.
    if (GetNetMode()!=NM_DedicatedServer && OuterProp)
    {
        static const FName SlingTag(TEXT("PlateArcSling"));
        const bool Sling=bConsuming && !bReviving && !Carry && !Utility && !Releasing && !bStow &&
            SupplyInHand()==ShadyportTrade::Plate && ShadyportConsume::PlateB() &&
            OuterProp->GetAttachSocketName()==TEXT("HandGrip_R") && OuterProp->GetStaticMesh();
        if (Sling)
        {
            const double PlateAge=Now-ConsumeStart;
            const double Stowed=FMath::SmoothStep(0.,.24,PlateAge)*(1.-FMath::SmoothStep(1.73,2.,PlateAge));
            const FTransform Socket=GetMesh()->GetSocketTransform(TEXT("HandGrip_R"));
            const FTransform Grip=Shipyard::BodyGrip(WorldDesign);
            const FVector Side=GetActorRightVector();
            const FVector Anchor=GetMesh()->GetSocketLocation(TEXT("spine_03"))+Side*27.-GetActorForwardVector()*22.;
            const FQuat SlingTurn=GetActorQuat()*FRotator(-68.,0.,90.).Quaternion();
            OuterProp->SetRelativeLocationAndRotation(
                FMath::Lerp(Grip.GetLocation(),Socket.InverseTransformPosition(Anchor),Stowed),
                FQuat::Slerp(Grip.GetRotation(),Socket.GetRotation().Inverse()*SlingTurn,Stowed));
            OuterProp->ComponentTags.AddUnique(SlingTag);
            // The final return is already in this clip. The next carry tick adopts
            // the equipped model directly instead of starting another draw.
            Gesture.Initialized=false;
            if (!OuterProp->IsVisible()) OuterProp->SetVisibility(true,true);
        }
        else if (OuterProp->ComponentTags.Remove(SlingTag) && !Utility && !Releasing &&
            OuterProp->GetAttachSocketName()==TEXT("HandGrip_R"))
            Shipyard::AttachModel(OuterProp,WorldDesign,true);
    }
    if (GetNetMode()!=NM_DedicatedServer)
    {
        auto* Stowing=CastChecked<UShadyportBodyMesh>(GetMesh());
        if (bStow)
        {
            if (OuterProp->IsVisible()) OuterProp->SetVisibility(false,true);
            if (BodySupply && !ShowConsumeGesture() && BodySupply->IsVisible()) BodySupply->SetVisibility(false);
        }
        // Back on the feet or done reviving: the next update redraws the weapon.
        else if (Stowing->bStowed) LastPose=INDEX_NONE;
        Stowing->bStowed=bStow;
    }
    // Until the hand is at the belt the weapon stays in it, if there was one. A grenade put away goes back there.
    if (!bStow && !bConsuming && (Held || Utility))
        if (const bool bShow=Held || Throw.bGun; OuterProp->IsVisible()!=bShow) OuterProp->SetVisibility(bShow,true);
    // Seen from halfway, the weapon never went through the holster.
    if (Unlock.bHands && OuterProp->IsVisible()) OuterProp->SetVisibility(false,true);
    // Knocked, reviving or rising: the draw gesture must not bring the weapon back early.
    if (bWorldGesture && !bStow && OuterProp->IsVisible()!=Gesture.Visible())
        OuterProp->SetVisibility(Gesture.Visible(),true);
#if !UE_BUILD_SHIPPING
    static const bool bNetTest=FParse::Param(FCommandLine::Get(),TEXT("ShadyportGestureNet"));
    if (bNetTest) ShadyportGestureTest::Network(*this,Gesture,OuterProp->IsVisible(),Local ? bAiming : bAimPose,Action==3);
#endif
    if (!Local) return;
#if !UE_BUILD_SHIPPING
    static const bool bGestureTest=FParse::Param(FCommandLine::Get(),TEXT("ShadyportGestureTest"));
    if (bGestureTest && GetNetMode()==NM_Standalone)
        ShadyportGestureTest::Tick(*this,Gesture,*OuterProp,Models[WorldDesign]);
#endif
    // The third-person leg cycle remains active while walking with the sight raised.
    const bool Zoom=(PreparingThrow() || (bAiming && (Action==0 || Action==1))) && !Carry && !bConsuming && !Drinking() && !Smashing();
    Aim=FMath::Lerp(Aim,Zoom ? 1.f : 0.f,1.f-FMath::Exp(-19.f*Dt));
    if (Aim>.999f) Aim=1;
    if (Aim<.001f) Aim=0;
    CrouchBlend=FMath::Lerp(CrouchBlend,bIsCrouched ? 1.f : 0.f,1.f-FMath::Exp(-15*Dt));
    const bool Grounded=GetCharacterMovement()->IsMovingOnGround();
    const float Stride=Grounded ? FMath::Min(1.f,float(Speed/640.)) : 0.f;
    FootWeight=FMath::Lerp(FootWeight,Stride,1.f-FMath::Exp(-12*Dt));
    if(Grounded) Gait=FMath::Fmod(Gait+Dt*FMath::Min(Speed,860.f)*(.016f+.004f*CrouchBlend),2*PI);
    const float Weight=FootWeight*(1-Aim)*(1-.47f*CrouchBlend);
    const float Lift=Weight*(FMath::Cos(2*Gait)-.18f*FMath::Sin(4*Gait));
    // Critically damped return, integrated analytically so the kick survives low frame rates.
    const float Frequency=4.08f/Style.Recovery;
    const float Impulse=KickSpeed+Frequency*Kick;
    const float Damping=FMath::Exp(-Frequency*Dt);
    Kick=(Kick+Impulse*Dt)*Damping;
    KickSpeed=(KickSpeed-Frequency*Impulse*Dt)*Damping;
    float EyeZ=FMath::FInterpTo(float(Eyes->GetRelativeLocation().Z),
        LowEyeHeight()+(MovementSpread()>0 ? Lift*.7f+Kick*.7f : 0.f),Dt,20);
    {
        // Knocked, standing up or kneeling to revive: the eyes follow the body, measured from the floor.
        const auto* Standing=GetClass()->GetDefaultObject<ACharacter>();
        const float Upright=Standing->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight()+68.f;
        const float Floor=CastChecked<UShadyportBodyMesh>(GetMesh())->DownEye(*this,Upright);
        if (Floor>=0.f) EyeZ=Floor-GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
    }
    // Lying, kneeling or standing back up, the head is off the capsule's axis: the eyes go with it.
    const FVector Ahead=CastChecked<UShadyportBodyMesh>(GetMesh())->DownEyeAhead();
    Eyes->SetRelativeLocation(FVector(Ahead.X,Ahead.Y,EyeZ));
    if (bGun) Flash->SetWorldLocation(MuzzlePoint());
    Flash->SetIntensity(7.f*FMath::Square(FMath::Max(0.f,(Pulse-.44f)/.56f)));
}

void AShadyportCharacter::PlayReloadAudio(int32 Design,float Phase,float Seconds)
{
    StopReloadAudio();
    if (!ShadyportSfx::CanPlay(GetWorld())) return;
    const bool Local=IsLocallyControlled() && !IsBot();
    // Only the owner receives the round count. Observers use the standard take.
    const bool Empty=Local && Ammo()==0;
    const int32 Slot=ShadyportWeaponAudio::ReloadSlot(Design,Empty);
    auto* Cue=PulpReloads.IsValidIndex(Slot) ? PulpReloads[Slot].Get() : nullptr;
    if (!Cue && Empty && EmptyReloads.IsValidIndex(Design)) Cue=EmptyReloads[Design];
    if (!Cue) Cue=SnapTake(SnapReloads,Design);
    ReloadAudioUntil=ReloadUntil;
    if (Cue)
    {
        // Play the original take at its authored speed. Let shorter takes enter later so
        // their final mechanical contact lands near the corresponding animation accent.
        constexpr float FoleyTail=.14f;
        const float Cycle=Cue->GetDuration()-FoleyTail;
        if (Cycle>0.f)
        {
            const float Delay=FMath::Max(0.f,Seconds-Cycle)*ShadyportWeaponAudio::ReloadAccent(Design)-Seconds*Phase;
            auto Start=[this,Cue,Local](float Offset)
            {
                const float Gain=Local ? .75f : ReloadVolume(*this);
                if (Gain<=0.f) return;
                ReloadAudio=Local ? UGameplayStatics::SpawnSound2D(this,Cue,Gain,1.f,Offset) :
                    UGameplayStatics::SpawnSoundAttached(Cue,GetRootComponent(),NAME_None,FVector::ZeroVector,
                        EAttachLocation::KeepRelativeOffset,true,Gain,1.f,Offset,ShadyportSfx::Direction());
                if (ReloadAudio.IsValid()) TraceReload(*this,TEXT("start"),Gain);
            };
            if (Delay>0.f)
            {
                GetWorldTimerManager().SetTimer(ReloadAudioStart,FTimerDelegate::CreateWeakLambda(this,[this,Start]()
                {
                    ReloadAudioStart.Invalidate();
                    if ((OnFootNow() || Ride) && ReloadUntil==ReloadAudioUntil)
                        Start(0.f);
                }),Delay,false);
            }
            else if (-Delay<Cue->GetDuration())
                Start(-Delay);
            return;
        }
    }
    if (Local && Click) UGameplayStatics::PlaySound2D(this,Click,.74f);
}

void AShadyportCharacter::RunnerImpact_Implementation(AShadyportCharacter* Victim,FVector_NetQuantize10 Point,bool bHead,uint8 Take)
{
    if (!ShadyportSfx::CanPlay(GetWorld()) || Take>1) return;
    // The local attacker already hears the reliable 2D confirmation. Layering
    // the spatial body impact on top made nearby hits louder than distant ones.
    if (bConfirmSound && IsLocallyControlled() && !IsBot()) return;
    // Whoever is hit hears React's own sound and nothing on top of it.
    if (Victim && Victim->IsLocallyControlled() && !Victim->IsBot()) return;
    const int32 Slot=Take;
    if (!PulpImpacts.IsValidIndex(Slot) || !PulpImpacts[Slot]) return;
    const auto* PC=GetWorld()->GetFirstPlayerController();
    const auto* Listener=PC ? PC->GetPawnOrSpectator() : nullptr;
    if (!Listener) return;
    const float Gain=1.05f*FMath::Clamp(1.f-float(FVector::Distance(Listener->GetActorLocation(),Point))/5000.f,0.f,1.f);
    if (Gain>0.f) UGameplayStatics::PlaySoundAtLocation(this,PulpImpacts[Slot],Point,Gain,1.f,0.f,ShadyportSfx::Direction());
}

// The approved take of the cycle, at its own speed: back and forward with the fore-end (ShadyportPump::Cue).
void AShadyportCharacter::PlayPumpAudio(int32 Design)
{
    if (auto* Voice=PumpAudio.Get()) Voice->FadeOut(.025f,0.f);
    PumpAudio.Reset();
    if (Design==ShadyportBolt::Design)
    {
        if (BoltCycle && ShadyportSfx::CanPlay(GetWorld())) PumpAudio=UGameplayStatics::SpawnSound2D(this,BoltCycle,.75f);
        return;
    }
    const int32 Slot=Design==INDEX_NONE ? INDEX_NONE : ShadyportWeaponAudio::ReloadSlot(Design,false);
    if (PulpReloads.IsValidIndex(Slot) && PulpReloads[Slot] && ShadyportSfx::CanPlay(GetWorld()))
        PumpAudio=UGameplayStatics::SpawnSound2D(this,PulpReloads[Slot],.75f);
}

void AShadyportCharacter::StopReloadAudio()
{
    PlayPumpAudio(INDEX_NONE);
    if (ReloadAudioStart.IsValid()) GetWorldTimerManager().ClearTimer(ReloadAudioStart);
    if (auto* Voice=ReloadAudio.Get())
    {
        Voice->FadeOut(.025f,0.f);
        TraceReload(*this,TEXT("stop"),0.f);
    }
    ReloadAudio.Reset();
}

FVector AShadyportCharacter::MuzzlePoint() const
{
    return ShadyportAccessories::Muzzle(*OuterProp,DesignIndex());
}

void AShadyportCharacter::EmitPulse()
{
    UShadyportPanelAudio::NoteLocalShot(GetWorld());
    Pulse=1;
    LastShotAt=Clock();
    const int32 Index=DesignIndex();
    const auto& Design=Shipyard::Designs[Index];
    const float Motion=MovementSpread();
    if (Motion==0) { Kick*=.18f; KickSpeed*=.18f; }
    KickSpeed+=63.f*Design.Motion*(.17f/Design.Recovery)*(1-.46f*Aim)*ShadyportFps::VisualKick(Motion);
    const float Gain=ShadyportAccessories::Gain(ActiveKit());
    if (auto* Cue=SnapTake(SnapShots,Index))
    {
        UGameplayStatics::PlaySound2D(this,Cue,1.05f*Gain*Design.ShotGain);
        return;
    }
    USoundBase* Cue=ModelSounds[Index];
    if (!Cue) return;
    // The original cue uses a separate reflection inside the garage.
    const FVector Here=GetActorLocation();
    const float Room=FMath::Clamp(float((-11300-Here.X)/420.),0.f,1.f)*
        FMath::Clamp(float((1300-FMath::Abs(FMath::Abs(Here.Y)-11500))/270.),0.f,1.f);
    if (Room>0 && Clock()-LastEcho>.09)
    {
        LastEcho=Clock();
        FTimerHandle Tail;
        GetWorldTimerManager().SetTimer(Tail,FTimerDelegate::CreateWeakLambda(this,[this,Room,Cue,Gain](){
            if (IsLocallyControlled()) UGameplayStatics::PlaySound2D(this,Cue,.09f*Room*Gain,.86f);
        }),.067f,false);
    }
    UGameplayStatics::PlaySound2D(this,Cue,.9f*Gain,FMath::FRandRange(.974f,1.026f));
}

void AShadyportCharacter::RemotePulse_Implementation(const TArray<FVector_NetQuantize>& EndPoints)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    ShadyportLootGesture::Cancel(*this);
    const bool Local=IsLocallyControlled() && !IsBot();
    if (FApp::CanEverRender())
    {
        auto* Camera=GetWorld()->GetFirstPlayerController();
        const auto* Viewer=Camera ? Cast<AShadyportCharacter>(Camera->GetPawn()) : nullptr;
        auto* State=GetWorld()->GetGameState<AShadyportGameState>();
        if (Viewer && State)
        {
            if (!Local)
            {
                // Remote poses can differ from the firing frame. Keep the server endpoint.
                const FVector Barrel=MuzzlePoint();
                const FVector Eye=ShotOrigin();
                for (const auto& EndPoint:EndPoints)
                    State->ShowTrail(ShadyportShoulderCover::TrailStart(Barrel,EndPoint,Eye),EndPoint,DesignIndex());
            }
            else if (ShadyportRewind::Testing())
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TRAIL_TEST event=echo frame=%llu"),GFrameCounter);
            ShadyportCasings::Eject(*this,ShadyportAccessories::Port(*OuterProp,DesignIndex()),OuterProp->GetRightVector(),DesignIndex());
            const uint8 Ammo=ShadyportFieldGrid::AmmoOf(DesignIndex());
            if (Ammo==ShadyportFieldGrid::AmmoBase+ShadyportFieldGrid::ShotgunShells)
            {
                // Impact reports one contact per object. Every pellet leaves its own hole, found again at its endpoint.
                const FCollisionQueryParams Query(SCENE_QUERY_STAT(ShadyportPelletMark),false,this);
                for (const FVector EndPoint:EndPoints)
                {
                    if (FVector::DistSquared(Viewer->GetActorLocation(),EndPoint)>FMath::Square(5400.)) continue;
                    const FVector Travel=(EndPoint-ShotOrigin()).GetSafeNormal();
                    FHitResult Hit;
                    uint8 Kind=ShadyportContact::Stone;
                    uint64 Address=0;
                    ShadyportContact::Resolve(GetWorld(),EndPoint-Travel*30.,EndPoint+Travel*6.,Query,Hit,Kind,Address);
                    if (Hit.bBlockingHit && ShadyportContact::Keeps(Hit.GetActor()))
                        ShadyportBulletMarks::Add(GetWorld(),Hit.ImpactPoint,Hit.ImpactNormal,Travel,ShadyportContact::Look(Kind),Ammo);
                }
            }
        }
    }
    if (Local) return;
    RemoteAt=Clock();
    auto* PC=GetWorld()->GetFirstPlayerController();
    const APawn* Listener=PC ? PC->GetPawnOrSpectator() : nullptr;
    if (!Listener) return;
    const float Distance=FVector::Distance(Listener->GetActorLocation(),GetActorLocation());
    const float Muzzle=ShadyportAccessories::Gain(ActiveKit());
    const float Reach=Muzzle<1.f ? ShadyportWeaponAudio::SilencedReach : ShadyportWeaponAudio::ShotReach;
    if (Distance>=Reach) return;
    FShadyportArc::Emit(*this,EShadyportCue::Gunfire,GetActorLocation(),Reach);
    if (!ShadyportSfx::CanPlay(GetWorld())) return;
    const int32 Index=DesignIndex();
    const float Gain=.7f*Muzzle*ShadyportWeaponAudio::ShotLevel(Distance,Reach)*Shipyard::Designs[Index].ShotGain;
    if (auto* Cue=SnapTake(SnapShots,Index))
        UGameplayStatics::PlaySoundAtLocation(this,Cue,GetActorLocation(),Gain,1.f,0.f,ShadyportSfx::Direction(true));
    else if (ModelSounds.IsValidIndex(Index) && ModelSounds[Index])
        UGameplayStatics::PlaySoundAtLocation(this,ModelSounds[Index],GetActorLocation(),Gain,FMath::FRandRange(.95f,1.02f),0.f,ShadyportSfx::Direction(true));
}

void AShadyportCharacter::Impact_Implementation(FVector_NetQuantize10 Point,FVector_NetQuantizeNormal Normal,uint8 Surface,bool bFixed,bool bCarPanel,bool bTyre,bool bLamp)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    const uint8 Visual=ShadyportContact::Look(Surface);
    if (Visual>=ShadyportContact::Count) return;
    auto* PC=GetWorld()->GetFirstPlayerController();
    const auto* Viewer=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
    if (!Viewer || FVector::DistSquared(Viewer->GetActorLocation(),Point)>FMath::Square(5400.)) return;
    ShadyportContact::Show(GetWorld(),Point,Normal,Visual);
    // The pellets of a shotgun are marked one by one in RemotePulse.
    const uint8 Ammo=ShadyportFieldGrid::AmmoOf(DesignIndex());
    if (bFixed && Ammo!=ShadyportFieldGrid::AmmoBase+ShadyportFieldGrid::ShotgunShells)
        ShadyportBulletMarks::Add(GetWorld(),Point,Normal,Point-ShotOrigin(),Visual,Ammo);
    if (IsLocallyControlled())
        UShadyportPanelAudio::Play(this,Surface,bTyre,bLamp,bCarPanel);
    else
        UShadyportPanelAudio::PlayAt(this,Point,Surface,bTyre,bLamp,bCarPanel);
}
