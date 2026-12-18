#include "ShadyportGame.h"
#include "ShadyportDownRules.h"
#include "Animation/AnimSequence.h"
#include "ShadyportCaldeira.h"
#include "ShadyportCity.h"
#include "ShadyportSfx.h"
#include "TimerManager.h"
#include "ShadyportBlock.h"
#include "Components/StaticMeshComponent.h"
#include "ShadyportCar.h"
#include "ShadyportFleetHeight.h"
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

FVector AShadyportCharacter::SeatedHead() const
{
    if (!Ride) return GetActorLocation();
    // Cabin coordinates relative to each chassis pivot, in garage order.
    static const FVector FrontLeft[]={
        {-22,-35,35}, {-4,-33,45}, {57,-40,87},
        {83,-50,153}, {4,-42,70}, {-1,-40,58}, {-22,-35,35}
    };
    static_assert(UE_ARRAY_COUNT(FrontLeft)==AShadyportCar::LastGarageCar+1);
    const int32 Model=Ride->FleetIndex();
    FVector Seat=FrontLeft[Model];
    // Rise with the cabin, keeping the head level with its headrest and
    // window. The pivot sits 73 cm above the road.
    Seat.Z=ShadyportFleetHeight::Raise(Model,Seat.Z+73.)-73.;
    if (RideSeat==1) Seat.Y=-Seat.Y;
    if (RideSeat==2) Seat=FVector(Seat.X-65.,0.,Seat.Z-5.);
    return Ride->GetActorTransform().TransformPosition(Seat);
}

bool AShadyportCharacter::East() const
{
    const auto* PS=GetPlayerState<AShadyportPlayerState>();
    return IsBot() ? bBotEast : PS && PS->bEast;
}
void AShadyportGameState::AnnounceKill_Implementation(const FString& KillerName,const FString& KillerTag,int32 KillerLook,uint8 KillerRole,
    const FString& VictimName,const FString& VictimTag,int32 VictimLook,uint8 VictimRole,
    const FString& AssistName,const FString& AssistTag,int32 AssistLook,uint8 AssistRole,
    bool bHead,bool bSmoke,bool bBlind,uint8 WeaponId)
{
    if (GetNetMode()==NM_DedicatedServer) return;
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

void AShadyportCharacter::RecordKill(AShadyportCharacter& Victim,bool bHead,bool bSmoke,uint8 WeaponId)
{
    auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    if (!HasAuthority() || !GS) return;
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
    const double Now=Clock();
    const auto* Helper=Victim.FlashSource.Get();
    const bool Assisted=Helper && Helper!=this && Helper!=&Victim && Helper->East()==East() && Victim.BlindUntil>Now;
    GS->AnnounceKill(NameOf(*this),TagOf(*this),LookOf(*this),RoleOf(*this),
        NameOf(Victim),TagOf(Victim),LookOf(Victim),RoleOf(Victim),
        Assisted ? NameOf(*Helper) : FString(),Assisted ? TagOf(*Helper) : FString(),Assisted ? LookOf(*Helper) : -1,
        Assisted ? RoleOf(*Helper) : 0,
        bHead,bSmoke,BlindUntil>Now,WeaponId);
}

void AShadyportCharacter::HitRunner(AShadyportCharacter* Other,TConstArrayView<FVector> Points,uint8 HeadMask)
{
    if (!HasAuthority() || !Other || Other==this || Other->Out() || Points.IsEmpty() || Downed()) return;
    if (const auto* GS=GetWorld()->GetGameState<AShadyportGameState>(); GS && GS->bCity)
    {
        const auto* A=GetPlayerState<AShadyportPlayerState>();
        const auto* B=Other->GetPlayerState<AShadyportPlayerState>();
        if (!A || !B || A->Profile==ShadyportCity::Civil || B->Profile==ShadyportCity::Civil) return;
    }
    ShadyportRules::DamageEvent Event;
    FVector Point=Points[0];
    {
        const auto* Capsule=Other->GetCapsuleComponent();
        const double Radius=Capsule->GetScaledCapsuleRadius();
        const FVector Forward=Other->GetActorForwardVector();
        const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward);
        const auto& Profile=ShadyportRules::Designs[DesignIndex()];
        for (int32 Index=0;Index<Points.Num();++Index)
        {
            const FVector& Contact=Points[Index];
            const FVector Offset=Contact-Capsule->GetComponentLocation();
            const double Along=Offset.Z/Capsule->GetScaledCapsuleHalfHeight();
            const bool bHead=HeadMask==0x80 ? Along>=.62 : (HeadMask&(1u<<Index))!=0;
            const auto Zone=bHead ? ShadyportRules::HitZone::Head :
                Other->Ride ? ShadyportRules::HitZone::Torso : ShadyportRules::BodyZoneAt(Along,Offset.Dot(Right)/Radius);
            if (bHead && !Event.Head) Point=Contact;
            Event.Add(Profile,Zone,FVector::Dist(GetActorLocation(),Contact)*.01);
        }
    }
    if (Other->Downed())
    {
        // Knock health takes the shot directly. Finishing the runner counts as the elimination.
        const int32 Damage=East()==Other->East() || Other->ShieldUntil>Clock() ? 0 : ShadyportRules::DamageProfile::Round(Event.Total);
        if (Damage<=0) return;
        const int32 Left=ShadyportDown::AfterHit(Other->DownHP,Damage);
        RunnerImpact(FVector_NetQuantize10(Point),Event.Head,uint8(FMath::RandRange(0,1)));
        const int32 Applied=Other->DownHP-Left;
        Other->DownHP=Left;
        Other->React((Other->GetActorLocation()-GetActorLocation()).GetSafeNormal());
        if (!Left)
        {
            ++KOs;
            GetWorld()->GetAuthGameMode<AShadyportGameMode>()->Eliminate(Other);
        }
        Other->ForceNetUpdate();
        if (!IsBot()) ConfirmOpponent(Left==0,Event.Head,Applied,false,false);
        return;
    }
    const ShadyportRules::Protection Before{Other->HP,Other->Armor};
    const auto Result=Event.Resolve(Before,East()==Other->East(),Other->ShieldUntil>Clock());
    if (!Result.Applied) return;
    const auto After=Result.Remaining;
    const bool Head=Event.Head;
    RunnerImpact(FVector_NetQuantize10(Point),Head,uint8(FMath::RandRange(0,1)));
    Other->HP=After.HP;
    Other->Armor=After.Armor;
    Other->HealAt=Clock()+4;
    Other->UseStart=0;
    Other->React((Other->GetActorLocation()-GetActorLocation()).GetSafeNormal());
    if (!After.HP)
    {
        GetWorld()->GetAuthGameMode<AShadyportGameMode>()->Fall(Other);
        if (Other->Out())
        {
            RecordKill(*Other,Head,Caldeira::Obscured(GetWorld(),GetPawnViewLocation(),Point),uint8(DesignIndex()));
            ++KOs;
        }
    }
    Other->ForceNetUpdate();
    if (!IsBot()) ConfirmOpponent(Other->Out(),Head,Result.Applied,Before.Armor>After.Armor,Before.Armor>0 && After.Armor==0);
}
void AShadyportCharacter::React_Implementation(FVector_NetQuantizeNormal Direction)
{
    HurtAt=ReactAt=Clock();
    Reaction=Direction;
    if (IsLocallyControlled() && !IsBot() && HurtCue) UGameplayStatics::PlaySound2D(this,HurtCue,.58f);
}
void AShadyportCharacter::ConfirmOpponent_Implementation(bool bDown,bool bHead,int32 Damage,bool bArmorHit,bool bArmorBreak)
{
    Feedback.Show(Clock(),Damage,bHead,bDown);
    Feedback.ArmorHit=bArmorHit;
    if (bArmorBreak && Damage>0) Feedback.ArmorBreakAt=Feedback.HitAt;
    if (Damage>0)
    {
        bLastCleared=bDown;
        MarkerSeconds=bDown ? .25f : .14f;
    }
    if (!bConfirmSound || !IsLocallyControlled() || !ShadyportSfx::CanPlay(GetWorld())) return;
    if (Damage>0) ShadyportSfx::PlayHitConfirmation(this,bHead,bArmorHit,bArmorBreak);
}
void AShadyportGameMode::Eliminate(AShadyportCharacter* Victim)
{
    if (!Victim || Victim->Out()) return;
    if (Victim->Ride) Victim->Dismount(true);
    if (auto* PC=Cast<AShadyportPlayerController>(Victim->GetController()); PC && PC->bHasBase)
        PC->LoseGoods(Victim,true);
    if (Holder.Get()==Victim) DropCase(false);
    Victim->ReloadUntil=Victim->EquipUntil=Victim->UseStart=0;
    const auto& Block=GetGameState<AShadyportGameState>()->Block;
    if (Block) ++Block->Falls;
    Victim->StopRescue(false);
    Victim->ReturnAt=Victim->Clock()+(Block ? 3.5 : ShadyportRules::Respawn*.001);
    Victim->ForceNetUpdate();
    CheckSquadWipe(Victim->SquadId());
}
void AShadyportCharacter::ResetView_Implementation(FVector Place)
{
    Feedback.Reset();
    NextAttempt=0;
    NextAutoReload=0;
    ResetLowMove();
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
    DownHP=0;
    BleedCarry=0;
    Rescuer=Patient=nullptr;
    RescueStart=RescueEnd=0;
    HP=100;
    Armor=0;
    // Every target in Pátio da Foz returns with a full vest.
    if (const auto* GS=GetWorld()->GetGameState<AShadyportGameState>(); IsBot() && GS && GS->Block && GS->Block->Shop.bLab)
    {
        SetPlateVest(ShadyportTrade::Lota,true);
        Armor=ShadyportRules::PlateCapacity(PlateVest);
    }
#if !UE_BUILD_SHIPPING
    if (IsBot() && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("ShadyportPlateTest")))
    {
        SetPlateVest(6,true);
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
void AShadyportCharacter::UpdateState(float Dt)
{
    const double Now=Clock();
    auto* Move=GetCharacterMovement();
    auto* BodyMesh=GetMesh();
    auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    if (!GS) return;
    if (HasAuthority() && Out() && ReturnAt<=Now)
        GetWorld()->GetAuthGameMode<AShadyportGameMode>()->ResetRunner(this);
    const auto* Customer=Cast<AShadyportPlayerController>(Controller);
    if (HasAuthority() && OnFootNow() && HP<100 && Now>=HealAt &&
        !(Customer && (Customer->Meals || Customer->Applying==ShadyportTrade::Posto ||
            Customer->Applying==ShadyportTrade::Dobra || Customer->Applying==ShadyportTrade::Conserva)))
    {
        HP=FMath::Min(100,HP+5);
        HealAt=Now+.25;
    }
    if (Out()!=bRagdoll || bSeated!=(Ride!=nullptr))
    {
        if (bSeated && !Ride && !Out() && IsLocallyControlled() && !HasAuthority() && Controller && CarLook.bInitialized)
        {
            Controller->SetControlRotation(CarLook.Rotation());
            SetActorRotation(FRotator(0.,CarLook.Yaw,0.),ETeleportType::TeleportPhysics);
        }
        CarLook={};
        bSeated=Ride!=nullptr;
        bRagdoll=Out();
        bFiring=bAiming=false;
        Flash->SetIntensity(0);
        Arms->SetVisibility(false,true);
        OuterProp->SetVisibility(false,true);
        LastPose=-1;
        if (!OnFootNow())
        {
            StopReloadAudio();
            ResetLowMove();
            const FVector Velocity=GetVelocity();
            Move->DisableMovement();
            GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            BodyMesh->SetVisibility(true,true);
            if (bSeated)
            {
                SetPerspectiveVisibility(false);
                if (Motions.IsValidIndex(8) && Motions[8]) BodyMesh->PlayAnimation(Motions[8],true);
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
            BodyMesh->SetOwnerNoSee(true);
            ShadyportRunnerAppearance::UpdateOwnerVisibility(*BodyMesh);
            BodyMesh->SetVisibility(true,true);
            GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Move->SetMovementMode(MOVE_Walking);
            Move->MaxWalkSpeedCrouched=ShadyportLocomotion::CrouchSpeed;
        }
    }
    if (Ride)
    {
        SetActorLocation(Ride->GetActorLocation()+FVector(0,0,28),false,nullptr,ETeleportType::TeleportPhysics);
        // The chassis moves in PostPhysics, after characters have updated.
        if (BodyMesh->GetAttachParent()!=Ride->GetRootComponent())
            BodyMesh->AttachToComponent(Ride->GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);
        BodyMesh->SetWorldLocationAndRotation(SeatedHead()-FVector(0,0,SeatMeshHeight),
            Ride->GetActorQuat()*FRotator(0,-90,0).Quaternion(),false,nullptr,ETeleportType::TeleportPhysics);
        if (auto* LocalPC=Cast<AShadyportPlayerController>(Controller); LocalPC && IsLocallyControlled() &&
            !LocalPC->SettingsOpen() && !LocalPC->MapOpen() && !LocalPC->FieldOpen() && !LocalPC->Trading())
        {
            float DX=0,DY=0;
            LocalPC->GetInputMouseDelta(DX,DY);
            if (!ShadyportKeys::Down(LocalPC,EShadyportAction::LookBack))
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
                ServerDrive(bReverse ? -1 : int(bAccelerate),
                    int(Down(EShadyportAction::Right))-int(Down(EShadyportAction::Left)),Down(EShadyportAction::Jump) || (bAccelerate && bReverse));
            }
        }
    }
    if (!OnFootNow()) return;
    if (IsBot() || !IsLocallyControlled())
    {
        const bool bLit=Now-RemoteAt<.07;
        if (bLit && !Utility) Flash->SetWorldLocation(MuzzlePoint(false));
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

FVector AShadyportCharacter::ShoulderCamera(const FVector& Eye,const FRotator& Look,float Third,float ShoulderAim,float Side) const
{
    const auto* Body=CastChecked<UShadyportBodyMesh>(GetMesh());
    const float EyeAboveFeet=GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+Eyes->GetRelativeLocation().Z;
    FRotator Unused;
    return ShadyportPerspective::Place(*GetWorld(),this,Eye,Look,Third,ShoulderAim,Unused,
        Body->ShoulderHeight()-EyeAboveFeet,Side);
}

void AShadyportCharacter::UpdateShoulder(float DeltaSeconds)
{
    Shoulder.Update(DeltaSeconds,PerspectiveOptions.PreferredSide());
}

void AShadyportCharacter::KeepAimPoint()
{
    // Same rotation from a moved lens is a parallel ray: it would hit another point.
    // When only the rig moves (perspective, shoulder zoom or side), turn the view onto the point the reticle held.
    auto* PC=Cast<APlayerController>(Controller);
    const float Third=Perspective.ThirdWeight();
    const float Side=Shoulder.Side();
    const float PrevThird=KeptThird,PrevAim=KeptAim,PrevSide=KeptSide;
    KeptThird=Third;
    KeptAim=Aim;
    KeptSide=Side;
    if (!PC || PrevThird<0 || (PrevThird==Third && PrevAim==Aim && PrevSide==Side) || (PrevThird<=0 && Third<=0)) return;
    const FVector Eye=Eyes->GetComponentLocation();
    const FRotator Look=PC->GetControlRotation();
    const FVector Lens=ShoulderCamera(Eye,Look,PrevThird,PrevAim,PrevSide);
    // Keeping a point a step away from the lens means swinging the view onto the nearest wall or corner,
    // which reads as aim assist.
    // Closer hits are replaced by a far point on the same ray, so the view barely turns.
    // A shoulder swap moves the lens furthest sideways, so it only keeps distant points.
    const bool bOnlySide=PrevThird==Third && PrevAim==Aim;
    const double NearestHeld=bOnlySide ? 2500. : 800.;
    const FVector Hit=ShadyportPerspective::Focus(*GetWorld(),this,Lens,Look);
    const double Reach=FVector::Dist(Lens,Hit);
    const FVector Held=Lens+Look.Vector()*(Reach>=NearestHeld ? Reach : 2500.);
    FRotator Solved=Look;
    for (int32 I=0;I<8;++I)
    {
        const FVector Toward=Held-ShoulderCamera(Eye,Solved,Third,Aim,Side);
        // A point on top of the lens has no stable direction; leave the view as it is.
        if (Toward.SizeSquared()<FMath::Square(40.)) return;
        Solved=Toward.Rotation();
    }
    PC->SetControlRotation(FRotator(FMath::ClampAngle(Solved.Pitch,-84.f,84.f),Solved.Yaw,0));
}

void AShadyportCharacter::CalcCamera(float Dt,FMinimalViewInfo& View)
{
    Super::CalcCamera(Dt,View);
    if (Ride)
    {
        bShowingFirstPerson=false;
        const auto* PC=Cast<AShadyportPlayerController>(Controller);
        if (PC && IsLocallyControlled() && !PC->SettingsOpen() && !PC->MapOpen() &&
            !PC->FieldOpen() && !PC->Trading() && ShadyportKeys::Down(PC,EShadyportAction::LookBack))
        {
            // BeginView adds the vehicle heading. Keep the normal orbit intact for release and exit.
            FShadyportCarLook Rear;
            Rear.Yaw=180.f;
            Ride->Follow(0.f,Rear,View);
        }
        else Ride->Follow(Dt,CarLook,View);
        return;
    }
    if (!Out())
    {
        if (!IsLocallyControlled()) return;
        const float Third=Perspective.ThirdWeight();
        const FVector Eye=View.Location;
        const FRotator Look=GetBaseAimRotation();
        View.Rotation=Look;
        View.Location=ShoulderCamera(Eye,Look,Third,Aim,Shoulder.Side());
        SetPerspectiveVisibility(FVector::DistSquared(View.Location,Eye)<FMath::Square(88.));
        if (!bShowingFirstPerson)
            View.FOV=FMath::Lerp(View.FOV,BaseFov-9.f*Aim,Third);
        return;
    }
    bShowingFirstPerson=false;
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

void AShadyportCharacter::SetPerspectiveVisibility(bool bFirstPerson)
{
    bShowingFirstPerson=bFirstPerson;
    // Knocked, standing back up or reviving in first person: the player sees their own body play the
    // Caído clips, with the head folded away (UShadyportBodyMesh), and the camera arms stay hidden.
    const bool bBody=bFirstPerson && CastChecked<UShadyportBodyMesh>(GetMesh())->ShowsOwnBody();
    SetOwnerHidden(*GetMesh(),bFirstPerson && !bBody);
    // Hair and face parts ride the head socket rigidly and do not fold with the head: hide them.
    for (USceneComponent* Child : GetMesh()->GetAttachChildren())
        if (Child && Child->GetAttachSocketName()==TEXT("head")) SetOwnerHidden(*Child,bFirstPerson);
    SetOwnerHidden(*Eyes,!bFirstPerson || bBody);
}
