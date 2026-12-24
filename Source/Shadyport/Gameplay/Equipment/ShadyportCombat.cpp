#include "ShadyportPlayerState.h"
#include "ShadyportRewind.h"
#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "ShadyportDownRules.h"
#include "Animation/AnimSequence.h"
#include "ShadyportCaldera.h"
#include "ShadyportCity.h"
#include "ShadyportSfx.h"
#include "TimerManager.h"
#include "ShadyportBlock.h"
#include "ShadyportAlpha.h"
#include "Components/StaticMeshComponent.h"
#include "ShadyportSeats.h"
#include "ShadyportCar.h"
#include "ShadyportFleetHeight.h"
#include "ShadyportPassengerPose.h"
#include "ShadyportConnection.h"
#include "ShadyportKeys.h"
#include "ShadyportNametags.h"
#include "ShadyportRunnerAppearance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "ShadyportBodyMesh.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundWave.h"
#include "UObject/StrongObjectPtr.h"

FVector AShadyportCharacter::SeatedHead() const
{
    if (!Ride) return GetActorLocation();
    // Cabin coordinates relative to each chassis pivot, in garage order.
    static const FVector FrontLeft[]={
        {}, {}, {}, {}, {}, {}, {}, // Retired IDs
        {-24,-36,25}, {-9,0,89}, {-10,0,87}, {-8,-37,60}, {-12,-35,50}, {-3,-37,46}, {-12,-35,46}, {-15,-34.5,41}, {-25,-34.5,39.5}, {-17,-34.5,38}, {24,-39,75}, {46,-41,85}
    };
    static_assert(UE_ARRAY_COUNT(FrontLeft)==AShadyportCar::LastGarageCar+1);
    const int32 Model=Ride->FleetIndex();
    static_assert(UE_ARRAY_COUNT(ShadyportDrivingPose::Profiles)<=UE_ARRAY_COUNT(FrontLeft));
    if ((RideSeat==0 && ShadyportDrivingPose::HasProfile(Model)) || ShadyportPassengerPose::HasSeat(Model,RideSeat))
    {
        const auto Occupant=ShadyportPassengerPose::Fit(Model,RideSeat);
        if (Ride->IsMotorcycle() && Ride->CabinFrame())
            return Ride->CabinFrame()->GetComponentTransform().TransformPosition(FVector(Occupant.X,Occupant.Y,Occupant.Z+59.));
        return Ride->GetActorTransform().TransformPosition(FVector(Occupant.X,Occupant.Y,Occupant.Z));
    }
    FVector Seat=FrontLeft[Model];
    // Rise with the cabin, keeping the head level with its headrest and
    // window. The pivot sits 73 cm above the road.
    Seat.Z=ShadyportFleetHeight::Raise(Model,Seat.Z+73.)-73.;
    if (RideSeat==1) Seat.Y=-Seat.Y;
    if (RideSeat==2) Seat=FVector(Seat.X-65.,-Seat.Y,Seat.Z-5.);
    return Ride->GetActorTransform().TransformPosition(Seat);
}

bool AShadyportCharacter::East() const
{
    const auto* PS=GetPlayerState<AShadyportPlayerState>();
    return IsBot() ? bBotEast : PS && PS->bEast;
}
void AShadyportPlayerController::AnnounceKill_Implementation(const FString& KillerName,const FString& KillerTag,int32 KillerLook,uint8 KillerRole,
    const FString& VictimName,const FString& VictimTag,int32 VictimLook,uint8 VictimRole,
    const FString& AssistName,const FString& AssistTag,int32 AssistLook,uint8 AssistRole,
    bool bHead,bool bSmoke,bool bBlind,uint8 WeaponId)
{
    auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    if (!IsLocalController() || !GS) return;
    auto& Kills=GS->Kills;
    const double Now=GetWorld()->GetTimeSeconds();
    Kills.RemoveAll([Now](const FShadyportKill& Row){return Now-Row.At>=3.89;});
    if (Kills.Num()>=32) Kills.RemoveAt(0);
    // Only a valid three-letter sigla reaches the feed, and the emblem only with it.
    const auto Tag=[](const FString& T){ return ShadyportGuildEmblem::ValidTag(T) ? T : FString(); };
    const auto Look=[](const FString& T,int32 L){ return ShadyportGuildEmblem::ValidTag(T) && L>=0 && L<=0xFFFF ? L : -1; };
    Kills.Add(FShadyportKill{KillerName,VictimName,AssistName,Tag(KillerTag),Tag(VictimTag),Tag(AssistTag),
        Look(KillerTag,KillerLook),Look(VictimTag,VictimLook),Look(AssistTag,AssistLook),
        KillerRole,VictimRole,AssistRole,bHead,bSmoke,bBlind,!AssistName.IsEmpty(),WeaponId,Now});
}

FShadyportKillCredit AShadyportCharacter::KillCredit(const AShadyportCharacter& Victim,bool bHead,bool bSmoke,uint8 WeaponId) const
{
    FShadyportKillCredit Credit;
    Credit.Killer=const_cast<AShadyportCharacter*>(this);
    Credit.bHead=bHead;
    Credit.bSmoke=bSmoke;
    Credit.bBlind=BlindUntil>Clock();
    Credit.WeaponId=WeaponId;
    auto* Helper=Victim.FlashSource.Get();
    if (Helper && Helper!=this && Helper!=&Victim && ShadyportAlpha::SameTeam(*Helper,*this) && Victim.BlindUntil>Clock()) Credit.Helper=Helper;
    return Credit;
}

void AShadyportCharacter::RecordKill(const AShadyportCharacter& Victim,const FShadyportKillCredit& Credit)
{
    auto* Killer=Credit.Killer.Get();
    auto* GS=Victim.GetWorld()->GetGameState<AShadyportGameState>();
    if (!Victim.HasAuthority() || !GS || !Killer || Killer==&Victim) return;
    // A reliable, damage-free notification also covers bleed-out.
    // Only the credited player receives the badge and the kill cue.
    if (!Killer->IsBot()) Killer->ConfirmOpponent(true,Credit.bHead,0,0,false,Victim.WearsRaven());
    const auto NameOf=[](const AShadyportCharacter& Runner)->FString
    {
        // The same name the nametag stamps: street bots carry theirs in the player state too.
        const auto* PS=Runner.GetPlayerState<AShadyportPlayerState>();
        const FString Name=PS ? PS->GetPlayerName().TrimStartAndEnd().Left(ShadyportNametags::MaxName) : FString();
        if (!Name.IsEmpty()) return Name;
        return Runner.IsBot() ? FString::Printf(TEXT("Bot %02d"),Runner.BotNumber) : FString(TEXT("Player"));
    };
    // The sigla the nametag stamps next to the name.
    const auto TagOf=[](const AShadyportCharacter& Runner)->FString
    {
        const auto* PS=Runner.GetPlayerState<AShadyportPlayerState>();
        return PS && PS->GuildLook>=0 && ShadyportGuildEmblem::ValidTag(PS->GuildTag) ? PS->GuildTag : FString();
    };
    const auto LookOf=[&TagOf](const AShadyportCharacter& Runner)->int32
    {
        const auto* PS=Runner.GetPlayerState<AShadyportPlayerState>();
        return PS && !TagOf(Runner).IsEmpty() ? PS->GuildLook : -1;
    };
    const auto RoleOf=[](const AShadyportCharacter& Runner)->uint8
    {
        if (const auto* PS=Runner.GetPlayerState<AShadyportPlayerState>()) return PS->Profile;
        return Runner.East() ? ShadyportCity::Police : ShadyportCity::Thief;
    };
    const auto* Helper=Credit.Helper.Get();
    const bool Assisted=Helper!=nullptr;
    const FString KillerName=NameOf(*Killer), VictimName=NameOf(Victim), HelperName=Assisted ? NameOf(*Helper) : FString();
    const FString KillerTag=TagOf(*Killer), VictimTag=TagOf(Victim), HelperTag=Assisted ? TagOf(*Helper) : FString();
    const int32 KillerLook=LookOf(*Killer), VictimLook=LookOf(Victim), HelperLook=Assisted ? LookOf(*Helper) : -1;
    const uint8 KillerRole=RoleOf(*Killer), VictimRole=RoleOf(Victim), HelperRole=Assisted ? RoleOf(*Helper) : 0;

    // Sample the victim's position at elimination, even for delayed damage and bleed-out.
    constexpr double RadiusCm=15000.;
    const FVector Origin=Victim.GetActorLocation();
    for (auto It=Victim.GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        auto* PC=Cast<AShadyportPlayerController>(It->Get());
        if (!PC) continue;
        const APawn* Viewer=PC->GetPawn();
        if (!Viewer) continue;
        const bool Participant=Viewer==Killer || Viewer==&Victim || Viewer==Helper;
        if (!Participant && FVector::DistSquared2D(Viewer->GetActorLocation(),Origin)>FMath::Square(RadiusCm)) continue;
        PC->AnnounceKill(KillerName,KillerTag,KillerLook,KillerRole,
            VictimName,VictimTag,VictimLook,VictimRole,HelperName,HelperTag,HelperLook,HelperRole,
            Credit.bHead,Credit.bSmoke,Credit.bBlind,Credit.WeaponId);
    }
}

void AShadyportCharacter::HitRunner(AShadyportCharacter* Other,TConstArrayView<FVector> Points,uint16 HeadMask,double ShotAge,uint16 LegMask)
{
    if (!HasAuthority() || !Other || Other==this || Other->Out() || Points.IsEmpty() || Downed()) return;
    if (const auto* GS=GetWorld()->GetGameState<AShadyportGameState>(); GS && GS->bCity)
    {
        const auto* A=GetPlayerState<AShadyportPlayerState>();
        const auto* B=Other->GetPlayerState<AShadyportPlayerState>();
        if (!A || !B || A->Profile==ShadyportCity::Civil || B->Profile==ShadyportCity::Civil) return;
    }
    const bool bPracticeTarget=ShadyportAlpha::IsPracticeTarget(*Other);
    const bool bSameSide=ShadyportAlpha::SameTeam(*this,*Other) && !bPracticeTarget;
    ShadyportRules::DamageEvent Event;
    FVector Point=Points[0];
    {
        const auto* Capsule=Other->GetCapsuleComponent();
        double Radius=Capsule->GetScaledCapsuleRadius(),HalfHeight=Capsule->GetScaledCapsuleHalfHeight();
        FVector Forward=Other->GetActorForwardVector(),Centre=Capsule->GetComponentLocation();
        if (ShotAge>0. && !Other->Ride)
            ShadyportRewind::BodyFrame(Other,ShotAge,Centre,Forward,Radius,HalfHeight);
        const auto& Profile=ShadyportRules::Designs[DesignIndex()];
        for (int32 Index=0;Index<Points.Num();++Index)
        {
            const FVector& Contact=Points[Index];
            const double Along=(Contact.Z-Centre.Z)/HalfHeight;
            const bool bHead=HeadMask==0x8000 ? Along>=.62 : (HeadMask&(1u<<Index))!=0;
            // A traced shot knows the volume it met. Other callers only have the height.
            const auto Part=LegMask==0x8000 ? ShadyportRules::BodyZoneAt(Along) :
                (LegMask&(1u<<Index)) ? ShadyportRules::HitZone::Legs : ShadyportRules::HitZone::Upper;
            const auto Zone=bHead ? ShadyportRules::HitZone::Head :
                Other->Ride ? ShadyportRules::HitZone::Upper : Part;
            if (bHead && !Event.Head) Point=Contact;
            Event.Add(Profile,Zone,FVector::Dist(GetActorLocation(),Contact)*.01);
        }
    }
    if (Other->Downed())
    {
        // Knock health takes the shot directly. The kill stays with whoever knocked the runner.
        const int32 Damage=bSameSide || Other->ShieldUntil>Clock() ? 0 : ShadyportRules::DamageProfile::Round(Event.Total);
        if (Damage<=0) return;
        const int32 Left=ShadyportDown::AfterHit(Other->DownHP,Damage);
        RunnerImpact(FVector_NetQuantize10(Point),Event.Head,uint8(FMath::RandRange(0,1)));
        const int32 Applied=Other->DownHP-Left;
        Other->DownHP=Left;
        Other->React((Other->GetActorLocation()-GetActorLocation()).GetSafeNormal());
        if (!Left)
        {
            if (!bPracticeTarget) ++KOs;
            // Without a knocker, as after a fall, the finisher takes it.
            if (!Other->DownCredit.Killer.IsValid())
                Other->DownCredit=KillCredit(*Other,Event.Head,Caldera::Obscured(GetWorld(),GetPawnViewLocation(),Point),uint8(DesignIndex()));
            GetWorld()->GetAuthGameMode<AShadyportGameMode>()->Eliminate(Other);
        }
        Other->ForceNetUpdate();
        if (!IsBot()) ConfirmOpponent(Left==0,Event.Head,Applied,0,false);
        return;
    }
    const ShadyportRules::Protection Before{Other->EffectiveHealth(),Other->Armor};
    const auto Result=Event.Resolve(Before,bSameSide,Other->ShieldUntil>Clock());
    if (!Result.Applied) return;
    const auto After=Result.Remaining;
    const bool Head=Event.Head;
    RunnerImpact(FVector_NetQuantize10(Point),Head,uint8(FMath::RandRange(0,1)));
    Other->ApplyEffectiveDamage(After.HP,After.Armor);
    Other->UseStart=0;
    Other->React((Other->GetActorLocation()-GetActorLocation()).GetSafeNormal());
    if (!After.HP)
    {
        const auto Credit=KillCredit(*Other,Head,Caldera::Obscured(GetWorld(),GetPawnViewLocation(),Point),uint8(DesignIndex()));
        GetWorld()->GetAuthGameMode<AShadyportGameMode>()->Fall(Other);
        if (Other->Out())
        {
            // Practice targets reach the feed but never the score.
            RecordKill(*Other,Credit);
            if (!bPracticeTarget) ++KOs;
        }
        else if (Other->Downed()) Other->RecordKnock(Credit);
    }
    Other->ForceNetUpdate();
    if (!IsBot()) ConfirmOpponent(Other->Out(),Head,Result.Applied,Before.Armor-After.Armor,Before.Armor>0 && After.Armor==0);
}
void AShadyportCharacter::React_Implementation(FVector_NetQuantizeNormal Direction)
{
    HurtAt=Clock();
    // Keep the helper aligned with the patient without losing damage feedback.
    if (!Patient)
    {
        ReactAt=HurtAt;
        Reaction=Direction;
    }
    if (IsLocallyControlled() && !IsBot() && HurtCue)
    {
        // Never the same take twice in a row. The first one is HurtCue itself.
        static constexpr const TCHAR* Takes[]={TEXT("Hurt2"),TEXT("Hurt3"),TEXT("Hurt4")};
        static TStrongObjectPtr<USoundWave> More[UE_ARRAY_COUNT(Takes)];
        static int32 Last=0;
        constexpr int32 Total=UE_ARRAY_COUNT(Takes)+1;
        Last=(Last+FMath::RandRange(1,Total-1))%Total;
        if (Last && !More[Last-1].IsValid()) More[Last-1].Reset(ShadyportSfx::Load(Takes[Last-1]));
        USoundBase* Take=Last ? static_cast<USoundBase*>(More[Last-1].Get()) : HurtCue.Get();
        UGameplayStatics::PlaySound2D(this,Take ? Take : HurtCue.Get(),.58f);
    }
}
void AShadyportCharacter::RecordKnock(const FShadyportKillCredit& Credit)
{
    DownCredit=Credit;
    auto* Knocker=Credit.Killer.Get();
    if (Knocker && Knocker!=this && !Knocker->IsBot()) Knocker->ConfirmKnock();
}
void AShadyportCharacter::ConfirmKnock_Implementation()
{
    if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportKillNet")))
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_KNOCK_CUE local=%d"),int32(IsLocallyControlled()));
    if (!IsLocallyControlled()) return;
    Feedback.Prepare();
    Feedback.KnockAt=Clock();
    if (bConfirmSound) Feedback.Announce(this,true);
}
void AShadyportCharacter::ConfirmOpponent_Implementation(bool bDown,bool bHead,int32 Damage,int32 ArmorDamage,bool bArmorBreak,bool bRaven)
{
    // Positive damage drives the marker and hit sound only. RecordKill owns the reward.
    if (bDown && Damage==0)
    {
        Feedback.Show(Clock(),0,bHead,true);
        bLastCleared=true;
        MarkerSeconds=.25f;
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportKillNet")))
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_KILL_CUE count=%d atlas=%d raven=%d"),Feedback.Count,int32(Feedback.Sheet()!=nullptr),int32(bRaven));
        if (bConfirmSound && IsLocallyControlled()) Feedback.Announce(this);
        return;
    }
    if (Damage<=0) return;
    Feedback.Show(Clock(),Damage,bHead,false);
    Feedback.ArmorRemaining=ArmorDamage>0 && !bArmorBreak;
    Feedback.ArmorDamage=ArmorDamage;
    if (bArmorBreak) Feedback.ArmorBreakAt=Feedback.HitAt;
    bLastCleared=bDown;
    bHeadMarker=bHead;
    MarkerSeconds=bDown ? .25f : .14f;
    if (bConfirmSound && IsLocallyControlled() && ShadyportSfx::CanPlay(GetWorld()))
        ShadyportSfx::PlayHitConfirmation(this,bHead,ArmorDamage>0,bArmorBreak);
}
void AShadyportGameMode::Eliminate(AShadyportCharacter* Victim,bool bArrest)
{
    if (!Victim || Victim->Out()) return;
    // Finished, bled out, gave up or lost the squad: every end of a knockdown reaches the feed here.
    if (Victim->bKnocked) AShadyportCharacter::RecordKill(*Victim,Victim->DownCredit);
    Victim->DownCredit={};
    if (Victim->Ride) Victim->Dismount(true);
    if (auto* PC=Cast<AShadyportPlayerController>(Victim->GetController()); PC &&
        (PC->bHasBase || (ShadyportAlpha::Equips(GetWorld()) && !ShadyportAlpha::Active(GetWorld()))))
        if (!bArrest) PC->LoseGoods(Victim,true,true);
    if (Holder.Get()==Victim) DropCase(false);
    Victim->ReloadUntil=Victim->EquipUntil=Victim->UseStart=0;
    const auto& Block=GetGameState<AShadyportGameState>()->Block;
    if (Block) ++Block->Falls;
    Victim->StopRescue(false);
    Victim->ReturnAt=Victim->Clock()+(Block ? 3.5 : ShadyportRules::Respawn*.001);
    Victim->ForceNetUpdate();
}
void AShadyportCharacter::ResetView_Implementation(FVector Place)
{
    Feedback.Reset();
    NextAttempt=BoltAttempt=0;
    NextAutoReload=0;
    StopFire();
    EndAim();
    UnCrouch();
    SetActorLocation(Place,false,nullptr,ETeleportType::TeleportPhysics);
}
void AShadyportCharacter::StartLife(FVector Where,FRotator Facing)
{
    ResetUtilities();
    GetCharacterMovement()->StopMovementImmediately();
    UseStart=ReturnAt=0;
    bKnocked=false;
    DownCredit={};
    DownHP=0;
    BleedCarry=0;
    Rescuer=Patient=nullptr;
    RescueStart=RescueEnd=0;
    TemporaryHP=0;
    TemporaryUntil=AdrenalineReady=0.;
    HP=100;
    PainkillerRecoveryStart=RegeneratorStart=-1.;
    Armor=0;
    // Every target in TestZone returns with a full vest.
    if (const auto* GS=GetWorld()->GetGameState<AShadyportGameState>(); IsBot() && GS && GS->Block && GS->Block->Shop.bLab)
    {
        SetPlateVest(ShadyportTrade::Harbor,true);
        Armor=ShadyportRules::PlateCapacity(PlateVest);
    }
#if !UE_BUILD_SHIPPING
    if (IsBot() && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("ShadyportPlateTest")))
    {
        SetPlateVest(ShadyportTrade::Harbor,true);
        Armor=ShadyportRules::PlateCapacity(PlateVest);
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PLATE_TEST bot armor=%d"),Armor);
    }
#endif
    ShieldUntil=IsBot() ? 0.0 : Clock()+2.5;
    // Every life starts on slot 1, the rifle. Slot 2 is the pistol.
    bCompact=false;
    RefreshPractice();
    UnCrouch();
    SetActorLocationAndRotation(Where,Facing,false,nullptr,ETeleportType::TeleportPhysics);
    if (!IsBot()) ResetView(Where);
    ThinkAt=0;
    BotFireAt=Clock()+1.1;
    Rival.Reset();
    ForceNetUpdate();
}
void AShadyportCharacter::PostNetReceiveLocationAndRotation()
{
    // Ride can replicate before attachment, or clear before the dismount tick.
    // Apply the capsule update without ACharacter's mesh correction in either gap.
    if (GetLocalRole()==ROLE_SimulatedProxy && (Ride || (GetMesh() && GetMesh()->GetAttachParent()!=GetCapsuleComponent())))
    {
        AActor::PostNetReceiveLocationAndRotation();
        return;
    }
    Super::PostNetReceiveLocationAndRotation();
}

void AShadyportCharacter::UpdateState(float Dt)
{
    const double Now=Clock();
    auto* Move=GetCharacterMovement();
    auto* BodyMesh=GetMesh();
    auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    if (!GS) return;
    if (HasAuthority() && Out() && ReturnAt<=Now)
        GetWorld()->GetAuthGameMode<AShadyportGameMode>()->ResetRunner(this);
    if (Out()!=bRagdoll || bSeated!=(Ride!=nullptr))
    {
        if (bSeated && !Ride && !Out() && IsLocallyControlled() && !HasAuthority() && Controller && CarLook.bInitialized)
        {
            Controller->SetControlRotation(CarLook.Rotation());
            SetActorRotation(FRotator(0.,CarLook.Yaw,0.),ETeleportType::TeleportPhysics);
        }
        CarLook={};
        if (bSeated && !Ride && Motions.IsValidIndex(8) && Motions[8]) BodyMesh->SetPlayRate(1.f);
        bSeated=Ride!=nullptr;
        bRagdoll=Out();
        bFiring=bAiming=false;
        Flash->SetIntensity(0);
        OuterProp->SetVisibility(false,true);
        LastPose=-1;
        if (!OnFootNow())
        {
            StopReloadAudio();
            const FVector Velocity=GetVelocity();
            Move->DisableMovement();
            GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            BodyMesh->SetVisibility(true,true);
            if (bSeated)
            {
                Move->NetworkSmoothingMode=ENetworkSmoothingMode::Disabled;
                Move->bNetworkSmoothingComplete=true;
                if (Move->HasPredictionData_Client())
                {
                    auto* Prediction=Move->GetPredictionData_Client_Character();
                    Prediction->OriginalMeshTranslationOffset=Prediction->MeshTranslationOffset=FVector::ZeroVector;
                    Prediction->OriginalMeshRotationOffset=Prediction->MeshRotationOffset=FQuat::Identity;
                    Prediction->MeshRotationTarget=FQuat::Identity;
                }
                SetOwnBodyHidden(false);
                if (Motions.IsValidIndex(8) && Motions[8])
                {
                    // Keep the idle reference still. Wheel and seat IK still evaluate every frame.
                    BodyMesh->PlayAnimation(Motions[8],true);
                    BodyMesh->SetPlayRate(0.f);
                }
            }
            OuterProp->SetVisibility(false,true);
            if (Out())
            {
                if (BodyMesh->GetAttachParent()!=GetCapsuleComponent())
                {
                    BodyMesh->AttachToComponent(GetCapsuleComponent(),FAttachmentTransformRules::KeepRelativeTransform);
                    BodyMesh->SetRelativeLocationAndRotation(FVector(0,0,-92),FRotator(0,-90,0));
                }
                CastChecked<UShadyportBodyMesh>(BodyMesh)->ForgetDown();
                BodyMesh->SetOwnerNoSee(false);
                ShadyportRunnerAppearance::UpdateOwnerVisibility(*BodyMesh);
                BodyMesh->SetCollisionProfileName(TEXT("Ragdoll"));
                BodyMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
                BodyMesh->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
                BodyMesh->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Block);
                BodyMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
                BodyMesh->SetSimulatePhysics(true);
                BodyMesh->SetAllPhysicsLinearVelocity(Velocity+Reaction*115+FVector(0,0,32));
                BodyMesh->AddImpulse(Reaction*75-GetActorRightVector()*105,TEXT("spine_03"),true);
                BodyMesh->WakeAllRigidBodies();
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FALL simulated=%d bot=%d"),int32(BodyMesh->IsSimulatingPhysics(TEXT("pelvis"))),BotNumber);
            }
        }
        else
        {
            BodyMesh->SetSimulatePhysics(false);
            BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            BodyMesh->AttachToComponent(GetCapsuleComponent(),FAttachmentTransformRules::KeepRelativeTransform);
            BodyMesh->SetRelativeLocationAndRotation(FVector(0,0,-92),FRotator(0,-90,0));
            BodyMesh->SetOwnerNoSee(false);
            ShadyportRunnerAppearance::UpdateOwnerVisibility(*BodyMesh);
            BodyMesh->SetVisibility(true,true);
            GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Move->NetworkSmoothingMode=ENetworkSmoothingMode::Exponential;
            Move->SetMovementMode(MOVE_Walking);
            Move->MaxWalkSpeedCrouched=ShadyportLocomotion::CrouchSpeed;
        }
    }
    if (Ride)
    {
        SetActorLocation(Ride->GetActorLocation()+FVector(0,0,28),false,nullptr,ETeleportType::TeleportPhysics);
        // Follow the rendered seat, including suspension, drift lean and
        // network smoothing. Keep server damage anchors in chassis space.
        const bool bCabinPose=(RideSeat==0 && ShadyportDrivingPose::HasProfile(Ride->FleetIndex())) ||
            ShadyportPassengerPose::HasSeat(Ride->FleetIndex(),RideSeat);
        auto* Frame=bCabinPose ? Ride->CabinFrame() : Ride->GetRootComponent();
        if (BodyMesh->GetAttachParent()!=Frame)
            BodyMesh->AttachToComponent(Frame,FAttachmentTransformRules::KeepWorldTransform);
        // A rider already inherits the entire bank through CabinFrame.
        const FVector Seat=Ride->IsMotorcycle() && bCabinPose
            ? Frame->GetComponentTransform().InverseTransformPosition(SeatedHead())-FVector(0,0,59.)
            : Ride->GetActorTransform().InverseTransformPosition(SeatedHead());
        BodyMesh->SetRelativeLocationAndRotation(Seat+FVector(0,0,(bCabinPose ? 59. : 0.)-SeatMeshHeight),
            FRotator(0,-90,0),false,nullptr,ETeleportType::TeleportPhysics);
        if (auto* LocalPC=Cast<AShadyportPlayerController>(Controller); LocalPC && IsLocallyControlled() &&
            !LocalPC->SettingsOpen() && !LocalPC->MapOpen() && !LocalPC->FieldOpen() && !LocalPC->Trading())
        {
            float DX=0,DY=0;
            LocalPC->GetInputMouseDelta(DX,DY);
            const float Pointer=ShadyportSeats::PointerScale(Sensitivity);
            if (!MoveSeatPointer(DX*Pointer,DY*Pointer) && !ShadyportKeys::Down(LocalPC,EShadyportAction::LookBack))
                CarLook.Update(DX,DY,Sensitivity);
        }
        if (IsLocallyControlled() && Ride->Driver==this && Now>=SendAt)
        {
            SendAt=Now+.03;
            if (auto* PC=Cast<AShadyportPlayerController>(Controller); PC && !PC->SettingsOpen())
            {
                const auto Down=[PC](EShadyportAction Action){ return ShadyportKeys::Down(PC,Action); };
                // Overlapping pedals brake to rest, without requesting a rear lock or reversing.
                const bool bAccelerate=Down(EShadyportAction::Forward);
                const bool bReverse=Down(EShadyportAction::Backward);
                const int8 PitchInput=Ride->IsMotorcycle() ? int(Down(EShadyportAction::Run))-int(Down(EShadyportAction::Crouch)) : 0;
                const int8 Pedal=bReverse ? -1 : int(bAccelerate);
                const int8 Steering=int(Down(EShadyportAction::Right))-int(Down(EShadyportAction::Left));
                const bool Hand=Down(EShadyportAction::Jump) || (bAccelerate && bReverse);
                if (!Ride->HasAuthority())
                {
                    const uint32 Command=Ride->QueueRoadInput(Pedal,Steering,Hand,PitchInput);
                    ServerRoadInput(Ride,Command,Pedal,Steering,Hand,PitchInput);
                }
                else ServerDrive(Pedal,Steering,Hand,PitchInput);
            }
        }
    }
    if (!OnFootNow()) return;
    if (IsBot() || !IsLocallyControlled())
    {
        const bool bLit=Now-RemoteAt<.07;
        if (bLit && !Utility) Flash->SetWorldLocation(MuzzlePoint());
        Flash->SetIntensity(bLit ? 11.f : 0.f);
    }
    const float Weight=FMath::Clamp(1.f-float(Now-ReactAt)*4.8f,0.f,1.f);
    const FVector Local=GetActorTransform().InverseTransformVectorNoScale(Reaction);
    BodyMesh->SetRelativeRotation(FRotator(Weight*Local.Y*13,-90,Weight*Local.X*12));
    if (IsBot() && HasAuthority() && GS->Elapsed()>=0) Think(Dt);
}
FRotator AShadyportCharacter::GetBaseAimRotation() const
{
    // Aim follows the controlled eye ray. The shoulder camera rotates back
    // towards that ray and must never feed its own angle into gameplay.
    return Controller && !InFreeCam() ? Controller->GetControlRotation() : Super::GetBaseAimRotation();
}

FVector AShadyportCharacter::ShoulderCamera(const FVector& Eye,const FRotator& Look,float ShoulderAim,float Side) const
{
    const auto* Body=CastChecked<UShadyportBodyMesh>(GetMesh());
    const float EyeAboveFeet=GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+Eyes->GetRelativeLocation().Z;
    FRotator Unused;
    return ShadyportPerspective::Place(*GetWorld(),this,Eye,Look,ShoulderAim,Unused,
        Body->ShoulderHeight()-EyeAboveFeet,Side,ShadyportPerspective::Scoped(DesignIndex(),ShoulderAim));
}

bool AShadyportCharacter::ScopeView() const
{
    return OnFootNow() && !Utility && ShadyportPerspective::Scoped(DesignIndex(),Aim);
}

float AShadyportCharacter::LookScale() const
{
    // Through the glass, the same hand movement crosses the same share of the screen, times the player's own scope sensitivity.
    if (!ScopeView())
    {
        const bool bAds=bAiming && OnFootNow() && !Utility && !bHolstered && !HasCase() &&
            !ShadyportPerspective::IsSniper(DesignIndex());
        return bAds ? ShadyportSettings::AdsSensitivity() : 1.f;
    }
    return ShadyportSettings::ScopeSensitivity()*FMath::Tan(FMath::DegreesToRadians(ScopeCurrentFov*.5f))/FMath::Tan(FMath::DegreesToRadians(BaseFov*.5f));
}

void AShadyportCharacter::StepScopeZoom(int32 Direction)
{
    ScopeZoomLevel=FMath::Clamp(ScopeZoomLevel+Direction,0,ShadyportPerspective::ScopeZoomLevels-1);
}

void AShadyportCharacter::UpdateScopeZoom(float Dt)
{
    if (ScopeView())
    {
        ScopeCurrentFov=FMath::FInterpTo(ScopeCurrentFov,ShadyportPerspective::ScopeZoomFov(ScopeZoomLevel),Dt,16.f);
    }
    else
    {
        ScopeZoomLevel=0;
        ScopeCurrentFov=ShadyportPerspective::ScopeFov;
    }
}

void AShadyportCharacter::UpdateShoulder(float DeltaSeconds)
{
    Shoulder.Update(DeltaSeconds,PerspectiveOptions.PreferredSide());
}

void AShadyportCharacter::KeepAimPoint()
{
    // Same rotation from a moved lens is a parallel ray: it would hit another point.
    // When only the rig moves (shoulder zoom or side), turn the view onto the point the reticle held.
    auto* PC=Cast<APlayerController>(Controller);
    const float Side=Shoulder.Side();
    const float PrevAim=KeptAim,PrevSide=KeptSide;
    KeptAim=Aim;
    KeptSide=Side;
    if (!PC || PrevAim<0 || (PrevAim==Aim && PrevSide==Side)) return;
    const FVector Eye=Eyes->GetComponentLocation();
    const FRotator Look=PC->GetControlRotation();
    const FVector Lens=ShoulderCamera(Eye,Look,PrevAim,PrevSide);
    // Keeping a point a step away from the lens means swinging the view onto the nearest wall or corner,
    // which reads as aim assist.
    // Closer hits are replaced by a far point on the same ray, so the view barely turns.
    // A shoulder swap moves the lens furthest sideways, so it only keeps distant points.
    const bool bOnlySide=PrevAim==Aim;
    const double NearestHeld=bOnlySide ? 2500. : 800.;
    const FVector Hit=ShadyportPerspective::Focus(*GetWorld(),this,Lens,Look);
    const double Reach=FVector::Dist(Lens,Hit);
    const FVector Held=Lens+Look.Vector()*(Reach>=NearestHeld ? Reach : 2500.);
    FRotator Solved=Look;
    for (int32 I=0;I<8;++I)
    {
        const FVector Toward=Held-ShoulderCamera(Eye,Solved,Aim,Side);
        // A point on top of the lens has no stable direction; leave the view as it is.
        if (Toward.SizeSquared()<FMath::Square(40.)) return;
        Solved=Toward.Rotation();
    }
    PC->SetControlRotation(FRotator(FMath::ClampAngle(Solved.Pitch,-84.f,84.f),Solved.Yaw,0));
}

void AShadyportCharacter::CalcCamera(float Dt,FMinimalViewInfo& View)
{
    Super::CalcCamera(Dt,View);
    const bool bScoped=ScopeView();
    if (Ride)
    {
        const auto* PC=Cast<AShadyportPlayerController>(Controller);
        if (PC && IsLocallyControlled() && !PC->SettingsOpen() && !PC->MapOpen() &&
            !PC->FieldOpen() && !PC->Trading() && ShadyportKeys::Down(PC,EShadyportAction::LookBack))
        {
            // BeginView adds the vehicle heading. Keep the normal orbit intact for release and exit.
            FShadyportCarLook Rear;
            Rear.Yaw=180.f;
            Rear.BeginView(Ride->CameraHeading());
            Ride->PlaceCamera(Rear,View);
        }
        else
        {
            if (!CarLook.bInitialized) CarLook.BeginView(Ride->CameraHeading());
            Ride->PlaceCamera(CarLook,View);
        }
        return;
    }
    if (!Out())
    {
        if (!IsLocallyControlled()) return;
        const FVector Eye=View.Location;
        const FRotator Look=GetBaseAimRotation();
        View.Rotation=Look;
        View.Location=ShoulderCamera(Eye,Look,Aim,Shoulder.Side());
        SetOwnBodyHidden(bScoped);
        View.FOV=bScoped ? FMath::Lerp(45.f,ScopeCurrentFov,ShadyportPerspective::ScopeBlend(Aim)) : BaseFov-9.f*Aim;
        return;
    }
    const FVector Anchor=GetActorLocation();
    const FVector Wanted=Anchor-GetActorForwardVector()*300+FVector(0,0,180);
    FHitResult Hit;
    View.Location=GetWorld()->LineTraceSingleByChannel(Hit,Anchor,Wanted,ECC_Camera,
        FCollisionQueryParams(SCENE_QUERY_STAT(DownView),false,this)) ? Hit.Location+Hit.Normal*12 : Wanted;
    View.Rotation=(Anchor-View.Location-FVector(0,0,39)).Rotation();
    View.FOV=90;
}

namespace
{
    void SetOwnerHidden(USceneComponent& Root,bool bHidden)
    {
        if (auto* Part=Cast<UPrimitiveComponent>(&Root); Part && Part->bOwnerNoSee!=bHidden)
            Part->SetOwnerNoSee(bHidden);
        for (USceneComponent* Child : Root.GetAttachChildren())
            if (Child) SetOwnerHidden(*Child,bHidden);
    }
}

void AShadyportCharacter::SetOwnBodyHidden(bool bHide)
{
    SetOwnerHidden(*GetMesh(),bHide);
}
