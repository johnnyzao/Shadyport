#include "FugaGame.h"
#include "FugaBodyMesh.h"
#include "FugaConnection.h"
#include "FugaBlockShop.h"
#include "FugaAccessories.h"
#include "FugaCaldeira.h"
#include "FugaCity.h"
#include "FugaEstaleiro.h"
#include "FugaViewHandling.h"
#include "FugaWardrobe.h"
#include "FugaPeople.h"
#include "FugaWearPack.h"
#include "FugaRunnerAppearance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "FugaContact.h"
#include "FugaSfx.h"
#include "FugaPanelAudio.h"
#include "FugaWeaponAudio.h"
#include "TimerManager.h"
#if !UE_BUILD_SHIPPING
namespace FugaGestoTest { void Network(AFugaCharacter&,const FFugaGesto10&,bool,bool); void Tick(AFugaCharacter&,const FFugaGesto10&,UStaticMeshComponent&,UStaticMesh*); }
namespace FugaFacetPoseTest
{
    void Tick(AFugaCharacter&,USkeletalMeshComponent&,UStaticMeshComponent&,const Facetas::FView&);
}
namespace FugaConsumeTest { void Tick(AFugaCharacter&); }
namespace FugaAimPoseTest
{
    void Tick(AFugaCharacter&);
}
#endif

namespace
{
    constexpr int32 EstaloTakeCount=2;
    void LoadEstaloTakes(TArray<TObjectPtr<USoundBase>>& Cues,const FString& Key)
    {
        for (int32 Take=0;Take<EstaloTakeCount;++Take)
            Cues.Add(FugaSfx::Load(*FString::Printf(TEXT("Lambda0_%s_%d"),*Key,Take)));
    }

    USoundBase* EstaloTake(const TArray<TObjectPtr<USoundBase>>& Cues,int32 Index)
    {
        const int32 First=Index*EstaloTakeCount;
        if (!Cues.IsValidIndex(First+EstaloTakeCount-1)) return nullptr;
        const int32 Take=FMath::RandRange(0,EstaloTakeCount-1);
        USoundBase* Cue=Cues[First+Take];
        return Cue ? Cue : Cues[First+(1-Take)].Get();
    }
}

void AFugaCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(AFugaCharacter,bAimPose,COND_SkipOwner);
    DOREPLIFETIME(AFugaCharacter,bHolstered);
    DOREPLIFETIME(AFugaCharacter,bCompact);
    DOREPLIFETIME_CONDITION(AFugaCharacter,bTucked,COND_SimulatedOnly);
    DOREPLIFETIME(AFugaCharacter,PrimaryDesign);
    DOREPLIFETIME(AFugaCharacter,Pendant);
    DOREPLIFETIME(AFugaCharacter,AccessorySet);
    DOREPLIFETIME(AFugaCharacter,Facet);
    DOREPLIFETIME(AFugaCharacter,Utility);
    DOREPLIFETIME(AFugaCharacter,ThrowAt);
    DOREPLIFETIME(AFugaCharacter,BlindUntil);
    DOREPLIFETIME(AFugaCharacter,GasUntil);
    DOREPLIFETIME(AFugaCharacter,BurnUntil);
    DOREPLIFETIME_CONDITION(AFugaCharacter,UtilityReady,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(AFugaCharacter,Charge,COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(AFugaCharacter,SpareCharge,COND_OwnerOnly);
    DOREPLIFETIME(AFugaCharacter,ReloadUntil);
    DOREPLIFETIME(AFugaCharacter,EquipUntil);
    DOREPLIFETIME(AFugaCharacter,BotNumber);
    DOREPLIFETIME(AFugaCharacter,bBotEast);
    DOREPLIFETIME(AFugaCharacter,HP);
    DOREPLIFETIME(AFugaCharacter,Armor);
    DOREPLIFETIME(AFugaCharacter,PlateVest);
    DOREPLIFETIME(AFugaCharacter,KOs);
    DOREPLIFETIME(AFugaCharacter,ReturnAt);
    DOREPLIFETIME(AFugaCharacter,ShieldUntil);
    DOREPLIFETIME(AFugaCharacter,UseStart);
    DOREPLIFETIME(AFugaCharacter,Consuming);
    DOREPLIFETIME(AFugaCharacter,ConsumeStart);
    DOREPLIFETIME(AFugaCharacter,ConsumeEnd);
    DOREPLIFETIME(AFugaCharacter,Ride);
    DOREPLIFETIME(AFugaCharacter,NetworkLowMove);
}

double AFugaCharacter::Clock() const
{
    const auto* GS=GetWorld()->GetGameState<AFugaGameState>();
    return GS ? GS->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

void AFugaCharacter::RefreshPractice()
{
    bAimPose=false;
    bHolstered=false;
    ReloadUntil=EquipUntil=ServerReady=0;
    ResetLowMove();
    Charge=FugaAccessories::Capacity(FugaFps::Primary.Capacity,FugaAccessories::Kit(AccessorySet,PrimaryDesign));
    SpareCharge=FugaAccessories::Capacity(FugaFps::Compact.Capacity,FugaAccessories::Kit(AccessorySet,1));
}
void AFugaCharacter::Swap(){ ServerSwap(); }
void AFugaCharacter::Reload(){ ServerReload(); }
void AFugaCharacter::ServerSwap_Implementation()
{
    if (Utility) { ServerUtility_Implementation(0); return; }
    if (const auto* Shop=FFugaBlockShop::For(*this); Shop && !Shop->bLab) return;
    if (!OnFootNow() || HasCase() || ReloadUntil || Clock()<EquipUntil) return;
    if (const auto* PC=Cast<AFugaPlayerController>(GetController()); PC && PC->FieldReady() &&
        !PC->FieldOwnsDesign(Facet || bCompact ? PrimaryDesign : 1)) return;
    if (Facet) Facet=0;
    else bCompact=!bCompact;
    bHolstered=false;
    EquipUntil=Clock()+.47;
    ForceNetUpdate();
}
void AFugaCharacter::ServerDesign_Implementation(uint8 Choice,bool bToggle)
{
    if (const auto* PC=Cast<AFugaPlayerController>(GetController()); PC && !PC->FieldOwnsDesign(Choice)) return;
    if (const auto* S=FFugaBlockShop::For(*this); S && !S->bLab && !S->Slots.Contains(Choice)) return;
    if (Utility) return;
    if (Choice>=Estaleiro::Count+Facetas::Count || !OnFootNow() || HasCase() || ReloadUntil || Clock()<EquipUntil) return;
    if (Choice>=Estaleiro::Count)
    {
        if (const auto* Player=GetPlayerState<AFugaPlayerState>(); Player && Player->Profile==FugaCity::Civil) return;
        const uint8 Next=Choice-Estaleiro::Count+1;
        if (Facet==Next) return;
        Facet=Next;
        FacetEvent.Begin(Next,Facetas::EClip::Draw,Clock());
    }
    else
    {
        if (!Facet && Choice==DesignIndex())
        {
            if (!bToggle && !bHolstered) return;
            bHolstered=!bHolstered;
            if (bHolstered) { bAimPose=false; EndAim(); }
            ForceNetUpdate();
            return;
        }
        Facet=0;
        bCompact=Choice==1;
        if (!bCompact)
        {
            PrimaryDesign=Choice;
            Charge=FMath::Min(Charge,Capacity());
        }
    }
    bHolstered=false;
    EquipUntil=Clock()+.47;
    ForceNetUpdate();
}
void AFugaCharacter::ServerPendant_Implementation()
{
    if (!OnFootNow() || HasCase()) return;
    Pendant=(Pendant+1)%UE_ARRAY_COUNT(Estaleiro::Tags);
    ForceNetUpdate();
}
void AFugaCharacter::ServerReload_Implementation()
{
    if (Utility || FFugaBlockShop::EmptyHands(*this)) return;
    if (Facet || !OnFootNow() || HasCase() || ReloadUntil || Clock()<EquipUntil ||
        !FugaFps::ReloadAmount(Ammo(),Capacity(),Capacity())) return;
    ReloadUntil=Clock()+FugaFps::MatchSlot(bCompact).ReloadSeconds;
    ForceNetUpdate();
}
void AFugaCharacter::LoadRig()
{
    auto Sound=[](const TCHAR* Name)
    {
        return FugaSfx::Load(Name);
    };
    for (const auto& Style:Estaleiro::Designs)
    {
        Models.Add(LoadObject<UStaticMesh>(nullptr,*Style.MeshPath()));
        ModelSounds.Add(Sound(Style.Asset));
    }
    Click=Sound(TEXT("Latch"));
    HurtCue=Sound(TEXT("Hurt"));
    Ping=Sound(TEXT("Ping"));
    Chime=Sound(TEXT("Chime"));
    if (FugaSfx::CanPlay(GetWorld()))
        if (auto* Bank=GetWorld()->GetSubsystem<UFugaPanelAudio>()) Bank->Prepare();
    if (GetNetMode()!=NM_DedicatedServer)
    {
        for (int32 Design=0;Design<Estaleiro::Count;++Design)
        {
            LoadEstaloTakes(EstaloShots,FString::Printf(TEXT("shot%d"),Design));
            LoadEstaloTakes(EstaloReloads,FString::Printf(TEXT("reload%d"),Design));
        }
        for (const TCHAR* Key : FugaWeaponAudio::PolpaReloads)
            PolpaReloads.Add(FugaSfx::Load(Key));
        for (const auto& Takes : FugaWeaponAudio::PolpaImpacts)
            for (const TCHAR* Key : Takes)
                PolpaImpacts.Add(FugaSfx::Load(Key));
    }
    auto* Body=LoadObject<USkeletalMesh>(nullptr,
        FugaPeople::MainMesh);
    GetMesh()->SetSkeletalMesh(Body);
    if (GetNetMode()!=NM_DedicatedServer && FApp::CanEverRender())
        FugaWardrobe::Attach(*GetMesh(),0,0);
    Arms->SetSkeletalMesh(Body);
    Prop->AttachToComponent(Arms,FAttachmentTransformRules::SnapToTargetNotIncludingScale,TEXT("HandGrip_R"));
    OuterProp->AttachToComponent(GetMesh(),FAttachmentTransformRules::SnapToTargetNotIncludingScale,TEXT("HandGrip_R"));
    Arms->HideBoneByName(TEXT("neck_01"),PBO_None);
    Arms->HideBoneByName(TEXT("thigh_l"),PBO_None);
    Arms->HideBoneByName(TEXT("thigh_r"),PBO_None);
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

FVector AFugaCharacter::EquipmentAnchor() const
{
    return FFugaReloadView::Anchor(*Prop,DesignIndex());
}

void AFugaCharacter::UpdateRig(float Dt)
{
    const auto* Identity=GetPlayerState<AFugaPlayerState>();
    const bool Local=IsLocallyControlled() && !IsBot(), Carry=HasCase() || FFugaBlockShop::EmptyHands(*this) ||
        (Identity && Identity->Profile==FugaCity::Civil);
#if !UE_BUILD_SHIPPING
    static const bool bTestConsume=FParse::Param(FCommandLine::Get(),TEXT("FugaConsumeTest"));
    if (bTestConsume) FugaConsumeTest::Tick(*this);
    static const bool bTestFacets=FParse::Param(FCommandLine::Get(),TEXT("FugaFacetPoseTest"));
    if (bTestFacets && Local && GetNetMode()==NM_Standalone)
        FugaFacetPoseTest::Tick(*this,*Arms,*OuterProp,FacetView);
    static const bool bTestAim=FParse::Param(FCommandLine::Get(),TEXT("FugaAimPoseTest"));
    if (bTestAim && Local && GetNetMode()==NM_Standalone) FugaAimPoseTest::Tick(*this);
#endif
    if (Local && LastPose<0 && GetNetMode()==NM_Standalone && FugaPeople::Supports(FugaLook::Active()))
    {
        SoloOutfit=FugaLook::EquipSolo(GetMesh(),Arms,SoloFace);
        if (!SoloOutfit.IsEmpty()) FugaPeople::Apply(*GetMesh(),SoloOutfit,SoloFace);
    }
    if (GetNetMode()!=NM_DedicatedServer && FApp::CanEverRender())
    {
        if (Identity && VisiblePack!=Identity->MarketPack)
        {
            FugaWearPack::Apply(this,Identity->MarketPack);
            VisiblePack=Identity->MarketPack;
            if (Local && VisiblePack && FootAudio.Started)
                FootAudio.Play(this,FFugaFootAudio::Pack);
        }
        // The camera uses its own arms. The world mesh already includes the entire outfit.
        if (Local)
        {
            const int32 Look=FugaRunnerAppearance::Atelier(Eyes.Get());
            if (LastViewLook!=Look && FugaRunnerAppearance::Apply(*Arms,false,true,false,0,SoloOutfit,SoloFace))
                LastViewLook=Look;
        }
    }
    const double Now=Clock();
    const float Speed=GetVelocity().Size2D();
    const bool bSliding=Sliding();
    const bool bLowAction=bSliding;
    const bool bWorldView=!Local || !bShowingFirstPerson;
    const bool Running=!bLowAction && (bWorldView ? Speed>85 : Speed>620 && !bAiming && !bFiring);
    const bool InCollection=Facet && !Carry;
    const bool Releasing=!Utility && !Carry && !Facet && Now>=ThrowAt && Now-ThrowAt<.19;
    // Facetas use the neutral idle/jog pair. Draw is layered on the arms only.
    // A supply in use stows the weapon and takes the free-hand pose of the compact clip.
    const bool bConsuming=ShowConsumeGesture();
    const int32 Model=Utility || Releasing || bConsuming || bCompact ? 1 : 0;
    const int32 Action=InCollection ? int32(Running) : Releasing ? 0 : ReloadUntil>Now ? 2 : EquipUntil>Now ? 3 : Running ? 1 : 0;
    const int32 BasePose=InCollection ? 10 : Model*4;
    // Keep distinct state IDs when a case temporarily hides the selected facet.
    const int32 Pose=Carry ? (Speed>100 ? 9 : 8) : BasePose+Action;
    const int32 Design=DesignIndex();
    const auto& Style=Estaleiro::Designs[Design];
    const bool bGun=!InCollection && !Utility && !Releasing && !Carry && !bConsuming;
    TuckBlend=bGun && Action<2 ? FMath::FInterpConstantTo(TuckBlend,bTucked ? 1.f : 0.f,Dt,12.f) : 0.f;
    const float ActionSeconds=Action==2 ? float(FugaFps::MatchSlot(bCompact).ReloadSeconds) : .47f;
    const double ActionEnd=Action==2 ? ReloadUntil : EquipUntil;
    const float Phase=Action>=2 ? FMath::Clamp(1.f-float(ActionEnd-Now)/ActionSeconds,0.f,1.f) : 0.f;
    const int32 DisplayId=Releasing ? 100 : Utility ? 100+Utility : Design;
    const uint8 Kit=Facet || Utility || Releasing ? 0 : ActiveKit();
    auto& Gesture=CastChecked<UFugaBodyMesh>(GetMesh())->Gesto;
    const bool bWorldGesture=(!Local || !bShowingFirstPerson) && OnFootNow() && !HasCase() &&
        !Facet && !Utility && !Releasing && !bConsuming && Action!=2 && GetNetMode()!=NM_DedicatedServer;
    if ((!bWorldGesture && Gesture.Initialized) || LastPose==INDEX_NONE)
    {
        Gesture={};
        if (!bConsuming) OuterProp->SetVisibility(!Carry,true);
    }
    if (bWorldGesture) Gesture.Tick(Carry ? INDEX_NONE : Design,Dt);
    // Keep the outgoing world mesh and its attachments until the hand is empty.
    const int32 WorldDesign=Gesture.Model==INDEX_NONE ? Design : Gesture.Model;
    const uint8 WorldKit=WorldDesign==Design ? Kit : FugaAccessories::Kit(AccessorySet,WorldDesign);
    if (DisplayId!=LastModel || Pendant!=LastPendant || LastFacet!=Facet || LastKit!=Kit || Gesture.Shown!=WorldDesign)
    {
        if (LastFacet!=Facet)
        {
            LastPose=INDEX_NONE;
            FacetRemote.Stop();
            if (InCollection && !Local && GetNetMode()!=NM_DedicatedServer)
            {
                if (!HasAuthority()) FacetEvent.Begin(Facet,Facetas::EClip::Draw,Now);
                FacetRemote.Play(this,Facet-1,Facetas::EClip::Draw,0,false);
            }
        }
        LastFacet=Facet;
        Facetas::Wings(OuterProp,Facet==2);
        Gesture.Shown=WorldDesign;
        Prop->SetStaticMesh(Models[Design]);
        Estaleiro::AttachModel(Prop,Design);
        OuterProp->SetStaticMesh(Models[WorldDesign]);
        Estaleiro::AttachModel(OuterProp,WorldDesign);
        Estaleiro::SetTag(LocalTag,Design,Pendant);
        Estaleiro::SetTag(RemoteTag,WorldDesign,Facet ? 0 : Pendant);
        if (Facet)
        {
            OuterProp->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Facetas::Designs[Facet-1].Path()));
            Facetas::Outside(OuterProp,Facet-1,FacetEvent,Now);
        }
        if (Utility || Releasing)
        {
            LocalTag->SetStaticMesh(nullptr);
            RemoteTag->SetStaticMesh(nullptr);
            for (auto* Item : {Prop.Get(),OuterProp.Get()})
            {
                Item->SetStaticMesh(Releasing ? nullptr : Caldeira::Model(Utility-1));
                Item->SetRelativeLocationAndRotation(FVector(3,0,4),FRotator(5,104,-9));
            }
        }
        if (GetNetMode()!=NM_DedicatedServer)
        {
            if (Local) FugaAccessories::Apply(Prop,Design,Kit,true,true);
            FugaAccessories::Apply(OuterProp,WorldDesign,WorldKit,false,true);
        }
        LastKit=Kit;
        LastModel=DisplayId;
        LastPendant=Pendant;
    }
    if ((ReloadAudioStart.IsValid() || ReloadAudio.IsValid()) &&
        (!Local || !bGun || (Action!=2 && Now<ReloadAudioUntil))) StopReloadAudio();
    if (Pose!=LastPose)
    {
        const int32 PreviousPose=LastPose;
        AnimStart=Now;
        LastPose=Pose;
        Arms->SetVisibility(Local && !Carry && !Facet,true);
        OuterProp->SetVisibility(!Carry,true);
        if (Local && bGun && Action==2)
            PlayReloadAudio(Design,Phase,ActionSeconds);
        else if (Local && !Carry && !Facet && Action==3)
            FootAudio.Play(this,FFugaFootAudio::Equip);
        for (auto* Part : {Arms.Get(),GetMesh()})
        {
            if (Part==Arms && (!Local || InCollection)) continue;
            // The local view carries the jog through the camera-relative pose below.
            // Keep the third-person jog for the runner's actual stride.
            const bool bLocalReady=Part==Arms && bGun && Action<2;
            if (bLocalReady && (PreviousPose==Model*4 || PreviousPose==Model*4+1)) continue;
            // Share the compact jog on the world mesh only. Keep the logical pose
            // per model so the transition back to its own idle still blends.
            const bool bWorldJog=Part==GetMesh() && bGun && Action==1 && Motions[5].Get();
            const int32 ClipIndex=bWorldJog ? 5 : InCollection ? 8+Action : bLocalReady ? Model*4 : Pose;
            const bool bStride=Part==GetMesh() && Gesture.Active() && Action==3;
            auto* Clip=Motions[bStride ? 8+int32(Running) : ClipIndex].Get();
            if (!Clip) continue;
            if (Part==GetMesh() && Action<2 && !Carry && PreviousPose==BasePose+1-Action)
                CastChecked<UFugaBodyMesh>(Part)->BeginStrideBlend();
            // Preserve the foot cycle when switching between the two jogging clips.
            float CycleTime=-1.f;
            if (Part==GetMesh() && Gesture.Active() && (Clip==Motions[5].Get() || Clip==Motions[9].Get()))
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
    if (GetNetMode()!=NM_DedicatedServer && FApp::CanEverRender())
    {
        const float State=bGun && Action==2 ? Phase : -1.f;
        if (Local) ViewReload.Update(*Prop,Design,State,true,bComfort);
        WorldReload.Update(*OuterProp,WorldDesign,State,false,Local && bComfort);
    }
    if (InCollection && GetNetMode()!=NM_DedicatedServer)
        Facetas::Outside(OuterProp,Facet-1,Local ? FacetView.Gesture : FacetEvent,Now);
    if (Running && Action==1 && !HasCase()) GetMesh()->SetPlayRate(FMath::Clamp(float(Speed/450.),.55f,1.85f));
    if (GetNetMode()!=NM_DedicatedServer && FApp::CanEverRender())
    {
        UpdateLowPose(Dt);
        // The held model follows the view pitch, so the shoulder view and other players
        // see the barrel on the line of fire instead of the idle clip's level hold.
        const bool bReady=bGun && Action<2 && !bSliding && !bRagdoll;
        auto* Body=CastChecked<UFugaBodyMesh>(GetMesh());
        Body->SetAim(FRotator::NormalizeAxis(GetBaseAimRotation().Pitch)*(1.f-TuckBlend),bReady ? 1.f : 0.f,
            OuterProp->GetRelativeRotation().Quaternion(),Dt,Local);
        // Shooting on the move: the torso holds the sight pose over the stepping legs.
        // The simulated proxy must also raise and lower the pose without a shot.
        const double ShotAt=Local ? LastShotAt : RemoteAt;
        const bool bShooting=bReady && !Sprinting() && (Now-ShotAt<.45 || (Local ? (bFiring || bAiming) : bAimPose));
        // Short visible kick for the shoulder view and other players, scaled by the model's recoil.
        const float Recoil=bReady ? Style.Motion*FMath::Square(FMath::Clamp(1.f-float(Now-ShotAt)/.13f,0.f,1.f)) : 0.f;
        Body->SetShootPose(Motions[Model*4].Get(),bShooting ? 1.f : 0.f,Recoil,Dt);
    }
    UpdateConsume(Carry);
    if (bWorldGesture && OuterProp->IsVisible()!=Gesture.Visible())
        OuterProp->SetVisibility(Gesture.Visible(),true);
#if !UE_BUILD_SHIPPING
    static const bool bNetTest=FParse::Param(FCommandLine::Get(),TEXT("FugaGestoNet"));
    if (bNetTest) FugaGestoTest::Network(*this,Gesture,OuterProp->IsVisible(),Local ? bAiming : bAimPose);
#endif
    if (!Local) return;
#if !UE_BUILD_SHIPPING
    static const bool bGestoTest=FParse::Param(FCommandLine::Get(),TEXT("FugaGestoTest"));
    if (bGestoTest && GetNetMode()==NM_Standalone)
        FugaGestoTest::Tick(*this,Gesture,*OuterProp,Models[WorldDesign]);
#endif
    if (InCollection)
    {
        if (FacetView.Index!=Facet-1)
        {
            const int32 Glove=SoloOutfit.IsValidIndex(FugaWardrobe::GloveSlot) ? SoloOutfit[FugaWardrobe::GloveSlot] : 0;
            FacetView.Equip(Eyes,Facet-1,Now,true,Glove,SoloOutfit.IsEmpty() || !SoloOutfit[0] ? -1 : SoloOutfit[0],East());
        }
        Aim=0;
        Kick=KickSpeed=Pulse=0;
        Flash->SetIntensity(0);
    }
    else FacetView.Hide();
    if (!bSeated && OnFootNow() && !Carry && !Facet && !Arms->IsVisible()) Arms->SetVisibility(true,true);
    // The third-person leg cycle remains active while walking with the sight raised.
    const bool Zoom=!Facet && bAiming && (Action==0 || Action==1) && !Carry && !bSliding && !bConsuming;
    Aim=FMath::Lerp(Aim,Zoom ? 1.f : 0.f,1.f-FMath::Exp(-19.f*Dt));
    if (Aim>.999f) Aim=1;
    if (Aim<.001f) Aim=0;
    // Keep a single reference pose while the sight is raised. Recoil animates separately.
    if (Action==0 && !Carry && Arms->IsPlaying() && Arms->GetPlayRate()!=0 && Zoom)
    {
        Arms->SetPosition(0,false);
        Arms->SetPlayRate(0);
    }
    else if (!Zoom && Action==0 && Arms->GetPlayRate()==0) Arms->SetPlayRate(1);
    // Critical damping keeps slide entry and recovery continuous across frame rates.
    const float TargetSlide=bSliding ? 1.f : 0.f;
    const float Omega=TargetSlide>0 ? 23.f : 16.f;
    const float SlideDecay=FMath::Exp(-Omega*Dt);
    const float DeltaSlide=SlideBlend-TargetSlide;
    const float SlideImpulse=SlideSpeed+Omega*DeltaSlide;
    SlideBlend=TargetSlide+(DeltaSlide+SlideImpulse*Dt)*SlideDecay;
    SlideSpeed=(SlideSpeed-Omega*SlideImpulse*Dt)*SlideDecay;
    CrouchBlend=FMath::Lerp(CrouchBlend,bIsCrouched ? 1.f : 0.f,1.f-FMath::Exp(-15*Dt));
    const bool Grounded=GetCharacterMovement()->IsMovingOnGround();
    const float Stride=Grounded ? FMath::Min(1.f,float(Speed/640.)) : 0.f;
    FootWeight=FMath::Lerp(FootWeight,Stride,1.f-FMath::Exp(-12*Dt));
    if(Grounded) Gait=FMath::Fmod(Gait+Dt*FMath::Min(Speed,860.f)*(.016f+.004f*CrouchBlend),2*PI);
    const float Weight=bComfort ? 0.f : FootWeight*(1-Aim)*(1-SlideBlend)*(1-.47f*CrouchBlend);
    const float Bob=Weight*(FMath::Sin(Gait)+.14f*FMath::Sin(3*Gait));
    const float Lift=Weight*(FMath::Cos(2*Gait)-.18f*FMath::Sin(4*Gait));
    const float Settle=bComfort ? 0.f : (SlideBlend+.014f*SlideSpeed)*(1-Aim);
    const float Duck=bComfort ? 0.f : CrouchBlend*(1-SlideBlend)*(1-Aim);
    // Critically damped return, integrated analytically so the kick survives low frame rates.
    const float Frequency=4.08f/Style.Recovery;
    const float Impulse=KickSpeed+Frequency*Kick;
    const float Damping=FMath::Exp(-Frequency*Dt);
    Kick=(Kick+Impulse*Dt)*Damping;
    KickSpeed=(KickSpeed-Frequency*Impulse*Dt)*Damping;
    const float Sprint=FMath::SmoothStep(.875f,1.f,FootWeight)*(1.f-Aim)*(1.f-SlideBlend)*(1.f-CrouchBlend);
    const float Run=bComfort || !bGun ? 0.f : Sprint*(1.f-FMath::Clamp(Kick*1.6f,0.f,1.f));
    Eyes->SetFieldOfView(FMath::FInterpTo(Eyes->FieldOfView,BaseFov-(Style.Zoom+FugaAccessories::Zoom(Kit))*Aim+
        (bComfort ? 0.f : 5.f*SlideBlend+4.f*(bGun ? Run : float(Running))),Dt,17));
    Eyes->SetRelativeLocation(FVector(0,0,FMath::FInterpTo(float(Eyes->GetRelativeLocation().Z),
        LowEyeHeight()+(MovementSpread()>0 ? Lift*.7f+(bComfort ? 0 : Kick*.7f) : 0.f),Dt,20)));
    const FVector Velocity=GetActorTransform().InverseTransformVectorNoScale(GetVelocity());
    const float Free=bComfort ? 0.f : 1.f-Aim;
    Lean=FMath::FInterpTo(Lean,float(Velocity.Y/560.)*Free,Dt,10);
    Inertia=FMath::FInterpTo(Inertia,float(Velocity.X/860.)*Free,Dt,8);
    if (PrevVertical<-180 && GetCharacterMovement()->IsMovingOnGround())
        Dip=FMath::Min(2.3f,-PrevVertical*.004f)*Free;
    PrevVertical=Velocity.Z;
    Dip*=FMath::Exp(-11*Dt);
    if (InCollection)
    {
        FacetView.Pose(Now,Gait,Weight,FMath::Clamp((Speed-560.)/300.,0.,1.),Lean+Sway,Dip+Settle*2.,bComfort,Eyes->FieldOfView);
        return;
    }
    const auto& View=FugaViewHandling::Profiles[Design];
    const float ActionWeight=Action>=2 ? FMath::Square(FMath::Sin(PI*Phase)) : 0.f;
    const float Handling=bComfort ? 0.f : ActionWeight*(1.f-.26f*FMath::Sin(2*PI*Phase));
    const float Empty=Action==2 && Ammo()==0 ? Handling : 0.f;
    const float SprintPose=Run*(1.f-ActionWeight);
    const float Ready=1.f-Aim;
    const float Tilt=(Settle*(bGun ? View.SlideRoll : 12.f)+Duck*2.7f+Bob*1.6f-2.7f*Lean)*Ready+
        Handling*6.f+(bGun ? View.ReadyRoll*Ready+SprintPose*6.f : 0.f);
    const float Recoil=Kick*(1-.90f*Aim)*(bComfort ? .32f : 1.f);
    const float FollowThrough=bComfort ? 0.f : FMath::Clamp(-KickSpeed*.018f,-.5f,.5f)*(1-Aim);
    const FRotator Rotation(2+Recoil*View.RecoilPitch-Aim*2-Dip*.9f-Inertia*1.7f-Settle*4+FollowThrough-
        SprintPose*View.RunPitch-Empty*1.8f,
        (bCompact ? -94.f : -95.f)+(bCompact ? 3.94f : 8.67f)*Aim-Sway*.45f*Free-Lean*1.2f-SprintPose*5.f,Tilt);
    // The wrist rotates below the lens. Compensate for the vertical arc so
    // both the glove and the model remain in frame during the low poses.
    const float FrameLift=bGun ? (bCompact ? 5.2f : 4.7f)*SprintPose + 6.f*Settle : 0.f;
    const FVector Offset(-4-Recoil*3+(bCompact ? 0 : 13)*Aim-Inertia*1.2f+Handling*2,
        (bCompact ? 2.f : 1.f)-(bCompact ? 15.4f : 19.5f)*Aim+Bob*.9f-Sway*Free-Lean*1.3f+Settle*3.1f+SprintPose*2.5f,
        (bCompact ? -175.f : -164.f)+Aim*(bCompact ? 9.f : 7.4f)+Lift*(.60f+.36f*SprintPose)+Recoil*1.6f+FrameLift-Dip-
        Handling*View.ReloadDip-Empty*1.35f-Settle*3.6f-Duck*1.3f-(bGun ? View.ReadyDrop*Ready+View.RunDrop*SprintPose : 0.f));
    // Camera-space offsets for the two reference poses, independent of resolution.
    const FVector Centre=bCompact ? FVector(0,.53,3.10) : FVector(0,1.40,.27);
    const FQuat Alignment=FRotator(bCompact ? 0. : -1.08*Aim,bCompact ? 0. : .45*Aim,0).Quaternion();
    const FVector Pivot(0,0,145);
    // The lens overlay sits above the solid surface of each display model.
    const FVector ViewOffset=Offset+Centre*Aim+Pivot-Rotation.RotateVector(Pivot)-
        FVector(0,0,Aim*((bCompact ? 5.f : 11.f)+FugaAccessories::Top(Design,Kit,0)));
    const FQuat Fold=FRotator(-19.*TuckBlend,-24.*TuckBlend,9.*TuckBlend).Quaternion();
    Arms->SetRelativeLocationAndRotation(Fold.RotateVector(Alignment.RotateVector(ViewOffset))+
        FVector(-17,5,4)*TuckBlend,Fold*Alignment*Rotation.Quaternion());
    if (Utility || Releasing)
    {
        const float Raise=bComfort ? 0.f : FMath::Clamp(float(EquipUntil-Now)*4.f,0.f,1.f);
        const float Travel=Releasing && !bComfort ? float((Now-ThrowAt)/.19) : 0.f;
        const float Reach=FMath::Sin(PI*Travel);
        const float Lower=Releasing ? 18*Travel*Travel : 7*Raise;
        Arms->SetRelativeLocationAndRotation(FVector(-6-Inertia+Bob+10*Reach,2-Lean-5*Reach,-163+Lift-Dip-Lower+7*Reach),
            FRotator(2-(Releasing ? 0.f : 7*Raise),-89-Sway*.45f,Tilt-4*Reach));
    }
    PoseConsumeView();
    if (bGun) Flash->SetWorldLocation(MuzzlePoint(bShowingFirstPerson));
    Flash->SetIntensity(!bComfort ? 7.f*FMath::Square(FMath::Max(0.f,(Pulse-.44f)/.56f)) : 0.f);
}

void AFugaCharacter::PlayReloadAudio(int32 Design,float Phase,float Seconds)
{
    StopReloadAudio();
    if (!FugaSfx::CanPlay(GetWorld())) return;
    const int32 Slot=FugaWeaponAudio::ReloadSlot(Design,Ammo()==0);
    auto* Cue=PolpaReloads.IsValidIndex(Slot) ? PolpaReloads[Slot].Get() : nullptr;
    if (!Cue) Cue=EstaloTake(EstaloReloads,Design);
    if (Cue)
    {
        // Play the original take at its authored speed. Let shorter takes enter later so
        // their final mechanical contact lands near the corresponding animation accent.
        constexpr float FoleyTail=.14f;
        const float Cycle=Cue->GetDuration()-FoleyTail;
        if (Cycle>0.f)
        {
            const float Delay=FMath::Max(0.f,Seconds-Cycle)*FugaWeaponAudio::ReloadAccent(Design)-Seconds*Phase;
            ReloadAudioUntil=ReloadUntil;
            if (Delay>0.f)
            {
                GetWorldTimerManager().SetTimer(ReloadAudioStart,FTimerDelegate::CreateWeakLambda(this,[this,Cue]()
                {
                    ReloadAudioStart.Invalidate();
                    if (OnFootNow() && ReloadUntil==ReloadAudioUntil)
                        ReloadAudio=UGameplayStatics::SpawnSound2D(this,Cue,.75f);
                }),Delay,false);
            }
            else if (-Delay<Cue->GetDuration())
                ReloadAudio=UGameplayStatics::SpawnSound2D(this,Cue,.75f,1.f,-Delay);
            return;
        }
    }
    if (Click) UGameplayStatics::PlaySound2D(this,Click,.74f);
}

void AFugaCharacter::RunnerImpact_Implementation(FVector_NetQuantize10 Point,bool bHead,uint8 Take)
{
    if (!FugaSfx::CanPlay(GetWorld()) || Take>1) return;
    // The local attacker already hears the reliable 2D confirmation. Layering
    // the spatial body impact on top made nearby hits louder than distant ones.
    if (bConfirmSound && IsLocallyControlled() && !IsBot()) return;
    const int32 Slot=(bHead ? 2 : 0)+Take;
    if (!PolpaImpacts.IsValidIndex(Slot) || !PolpaImpacts[Slot]) return;
    const auto* PC=GetWorld()->GetFirstPlayerController();
    const auto* Listener=PC ? PC->GetPawnOrSpectator() : nullptr;
    if (!Listener) return;
    const float Gain=1.05f*FMath::Clamp(1.f-float(FVector::Distance(Listener->GetActorLocation(),Point))/5000.f,0.f,1.f);
    if (Gain>0.f) UGameplayStatics::PlaySoundAtLocation(this,PolpaImpacts[Slot],Point,Gain);
}

void AFugaCharacter::StopReloadAudio()
{
    if (ReloadAudioStart.IsValid()) GetWorldTimerManager().ClearTimer(ReloadAudioStart);
    if (auto* Voice=ReloadAudio.Get()) Voice->FadeOut(.025f,0.f);
    ReloadAudio.Reset();
}

FVector AFugaCharacter::MuzzlePoint(bool bView) const
{
    const int32 Design=DesignIndex();
    if (!bView) return FugaAccessories::Muzzle(*OuterProp,Design);
    const FVector Point=FugaAccessories::Muzzle(*Prop,Design);
    // First-person art is drawn compressed towards the lens. Use the same transform so the
    // streak leaves the barrel on screen instead of from its unscaled world position.
    const auto* PC=Cast<APlayerController>(Controller);
    return PC && PC->PlayerCameraManager ? PC->PlayerCameraManager->GetCameraCacheView().TransformWorldToFirstPerson(Point,false) : Point;
}

void AFugaCharacter::EmitPulse()
{
    UFugaPanelAudio::NoteLocalShot(GetWorld());
    Pulse=1;
    LastShotAt=Clock();
    const int32 Index=DesignIndex();
    const auto& Design=Estaleiro::Designs[Index];
    const float Motion=MovementSpread();
    if (Motion==0) { Kick*=.18f; KickSpeed*=.18f; }
    KickSpeed+=63.f*Design.Motion*(.17f/Design.Recovery)*(1-.46f*Aim)*FugaFps::VisualKick(Motion);
    const float Gain=FugaAccessories::Gain(ActiveKit());
    if (auto* Cue=EstaloTake(EstaloShots,Index))
    {
        UGameplayStatics::PlaySound2D(this,Cue,1.05f*Gain);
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

void AFugaCharacter::RemotePulse_Implementation(const TArray<FVector_NetQuantize>& EndPoints)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    const bool Local=IsLocallyControlled() && !IsBot();
    if (FApp::CanEverRender())
    {
        auto* Camera=GetWorld()->GetFirstPlayerController();
        const auto* Viewer=Camera ? Cast<AFugaCharacter>(Camera->GetPawn()) : nullptr;
        auto* State=GetWorld()->GetGameState<AFugaGameState>();
        if (Viewer && State)
        {
            // Start at the barrel the viewer actually sees: the camera model in first person,
            // the model in the body's hands in the shoulder view and for everyone else.
            const FVector Origin=MuzzlePoint(Local && bShowingFirstPerson);
            for (const auto& EndPoint:EndPoints) State->ShowTrail(Origin,EndPoint,Viewer->bComfort,DesignIndex());
        }
    }
    if (Local) return;
    RemoteAt=Clock();
    auto* PC=GetWorld()->GetFirstPlayerController();
    const APawn* Listener=PC ? PC->GetPawn() : nullptr;
    if (!Listener) return;
    const float Distance=FVector::Distance(Listener->GetActorLocation(),GetActorLocation());
    if (Distance>4900) return;
    const int32 Index=DesignIndex();
    const float Gain=.7f*FugaAccessories::Gain(ActiveKit())*(1-Distance/5000);
    if (auto* Cue=EstaloTake(EstaloShots,Index))
        UGameplayStatics::PlaySoundAtLocation(this,Cue,GetActorLocation(),Gain);
    else if (ModelSounds.IsValidIndex(Index) && ModelSounds[Index])
        UGameplayStatics::PlaySoundAtLocation(this,ModelSounds[Index],GetActorLocation(),Gain,FMath::FRandRange(.95f,1.02f));
}

void AFugaCharacter::Impact_Implementation(FVector_NetQuantize10 Point,FVector_NetQuantizeNormal Normal,uint8 Surface,bool bFixed,bool bCarPanel,bool bTyre,bool bLamp)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    const uint8 Visual=(Surface==FugaContact::Brick || Surface==FugaContact::Unmapped) ? uint8(FugaContact::Stone) : Surface;
    if (Visual>=FugaContact::Count) return;
    auto* PC=GetWorld()->GetFirstPlayerController();
    const auto* Viewer=PC ? Cast<AFugaCharacter>(PC->GetPawn()) : nullptr;
    if (!Viewer || FVector::DistSquared(Viewer->GetActorLocation(),Point)>FMath::Square(5400.)) return;
    FugaContact::Show(GetWorld(),Point,Normal,Visual,Viewer->bComfort,bFixed);
    if (!IsLocallyControlled()) return;
    UFugaPanelAudio::Play(this,Surface,bTyre,bLamp,bCarPanel);
}
