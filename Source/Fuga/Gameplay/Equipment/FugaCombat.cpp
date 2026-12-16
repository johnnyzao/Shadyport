#include "FugaGame.h"
#include "Animation/AnimSequence.h"
#include "FugaCity.h"
#include "FugaSfx.h"
#include "TimerManager.h"
#include "FugaBlock.h"
#include "Components/StaticMeshComponent.h"
#include "FugaCar.h"
#include "FugaConnection.h"
#include "FugaKeys.h"
#include "FugaRunnerAppearance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "FugaBodyMesh.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

FVector AFugaCharacter::SeatedHead() const
{
    if (!Ride) return GetActorLocation();
    // Cabin coordinates relative to each chassis pivot, in garage order.
    static const FVector FrontLeft[]={
        {-22,-35,35}, {-4,-33,45}, {57,-40,87},
        {83,-50,153}, {4,-42,70}, {-1,-40,58}
    };
    static_assert(UE_ARRAY_COUNT(FrontLeft)==AFugaCar::LastGarageCar+1);
    FVector Seat=FrontLeft[Ride->FleetIndex()];
    if (RideSeat==1) Seat.Y=-Seat.Y;
    if (RideSeat==2) Seat=FVector(Seat.X-65.,0.,Seat.Z-5.);
    return Ride->GetActorTransform().TransformPosition(Seat);
}

bool AFugaCharacter::East() const
{
    const auto* PS=GetPlayerState<AFugaPlayerState>();
    return IsBot() ? bBotEast : PS && PS->bEast;
}
void AFugaCharacter::HitRunner(AFugaCharacter* Other,TConstArrayView<FVector> Points,uint8 HeadMask)
{
    if (!HasAuthority() || !Other || Other==this || Other->Out() || Points.IsEmpty()) return;
    if (const auto* GS=GetWorld()->GetGameState<AFugaGameState>(); GS && GS->bCity)
    {
        const auto* A=GetPlayerState<AFugaPlayerState>();
        const auto* B=Other->GetPlayerState<AFugaPlayerState>();
        if (!A || !B || A->Profile==FugaCity::Civil || B->Profile==FugaCity::Civil) return;
    }
    FugaRules::DamageEvent Event;
    FVector Point=Points[0];
    {
        const auto* Capsule=Other->GetCapsuleComponent();
        const double Radius=Capsule->GetScaledCapsuleRadius();
        const FVector Forward=Other->GetActorForwardVector();
        const FVector Right=FVector::CrossProduct(FVector::UpVector,Forward);
        const auto& Profile=FugaRules::Designs[DesignIndex()];
        for (int32 Index=0;Index<Points.Num();++Index)
        {
            const FVector& Contact=Points[Index];
            const FVector Offset=Contact-Capsule->GetComponentLocation();
            const double Along=Offset.Z/Capsule->GetScaledCapsuleHalfHeight();
            const bool bHead=HeadMask==0x80 ? Along>=.62 : (HeadMask&(1u<<Index))!=0;
            const auto Zone=bHead ? FugaRules::HitZone::Head :
                Other->Ride ? FugaRules::HitZone::Torso : FugaRules::BodyZoneAt(Along,Offset.Dot(Right)/Radius);
            if (bHead && !Event.Head) Point=Contact;
            Event.Add(Profile,Zone,FVector::Dist(GetActorLocation(),Contact)*.01);
        }
    }
    const FugaRules::Protection Before{Other->HP,Other->Armor};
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
        ++KOs;
        GetWorld()->GetAuthGameMode<AFugaGameMode>()->Eliminate(Other);
    }
    Other->ForceNetUpdate();
    if (!IsBot()) ConfirmOpponent(After.HP==0,Head,Result.Applied,Before.Armor>After.Armor,Before.Armor>0 && After.Armor==0);
}
void AFugaCharacter::React_Implementation(FVector_NetQuantizeNormal Direction)
{
    HurtAt=ReactAt=Clock();
    Reaction=Direction;
    if (IsLocallyControlled() && !IsBot() && HurtCue) UGameplayStatics::PlaySound2D(this,HurtCue,.58f);
}
void AFugaCharacter::ConfirmOpponent_Implementation(bool bDown,bool bHead,int32 Damage,bool bArmorHit,bool bArmorBreak)
{
    Feedback.Show(Clock(),Damage,bHead,bDown);
    Feedback.ArmorHit=bArmorHit;
    if (bArmorBreak && Damage>0) Feedback.ArmorBreakAt=Feedback.HitAt;
    if (Damage>0)
    {
        bLastCleared=bDown;
        MarkerSeconds=bDown ? .25f : .14f;
    }
    if (!bConfirmSound || !IsLocallyControlled() || !FugaSfx::CanPlay(GetWorld())) return;
    if (Damage>0) FugaSfx::PlayHitConfirmation(this,bHead,bArmorHit,bArmorBreak);
}
void AFugaGameMode::Eliminate(AFugaCharacter* Victim)
{
    if (!Victim || Victim->Out()) return;
    if (Victim->Ride) Victim->Dismount(true);
    if (auto* PC=Cast<AFugaPlayerController>(Victim->GetController()); PC && PC->bHasBase)
        PC->LoseGoods(Victim,true);
    if (Holder.Get()==Victim) DropCase(false);
    Victim->ReloadUntil=Victim->EquipUntil=Victim->UseStart=0;
    const auto& Block=GetGameState<AFugaGameState>()->Block;
    if (Block) ++Block->Falls;
    Victim->ReturnAt=Victim->Clock()+(Block ? 3.5 : FugaRules::Respawn*.001);
    Victim->ForceNetUpdate();
}
void AFugaCharacter::ResetView_Implementation(FVector Place)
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
void AFugaCharacter::StartLife(FVector Where,FRotator Facing)
{
    ResetUtilities();
    GetCharacterMovement()->StopMovementImmediately();
    UseStart=ReturnAt=0;
    HP=100;
    Armor=0;
    // Every target in Pátio da Foz returns with a full vest.
    if (const auto* GS=GetWorld()->GetGameState<AFugaGameState>(); IsBot() && GS && GS->Block && GS->Block->Shop.bLab)
    {
        SetPlateVest(FugaTrade::Lota,true);
        Armor=FugaRules::PlateCapacity(PlateVest);
    }
#if !UE_BUILD_SHIPPING
    if (IsBot() && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("FugaTraining")) &&
        FParse::Param(FCommandLine::Get(),TEXT("FugaPlateTest")))
    {
        SetPlateVest(6,true);
        Armor=FugaRules::PlateCapacity(PlateVest);
        UE_LOG(LogTemp,Display,TEXT("FUGA_PLATE_TEST bot armor=%d"),Armor);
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
void AFugaCharacter::UpdateState(float Dt)
{
    const double Now=Clock();
    auto* Move=GetCharacterMovement();
    auto* BodyMesh=GetMesh();
    auto* GS=GetWorld()->GetGameState<AFugaGameState>();
    if (!GS) return;
    if (HasAuthority() && Out() && ReturnAt<=Now && !GS->Outcome)
        GetWorld()->GetAuthGameMode<AFugaGameMode>()->ResetRunner(this);
    const auto* Customer=Cast<AFugaPlayerController>(Controller);
    if (HasAuthority() && OnFootNow() && HP<100 && Now>=HealAt &&
        !(Customer && (Customer->Meals || Customer->Applying==FugaTrade::Posto ||
            Customer->Applying==FugaTrade::Dobra || Customer->Applying==FugaTrade::Conserva)))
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
                BodyMesh->SetOwnerNoSee(false);
                FugaRunnerAppearance::UpdateOwnerVisibility(*BodyMesh);
                BodyMesh->SetCollisionProfileName(TEXT("Ragdoll"));
                BodyMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
                BodyMesh->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
                BodyMesh->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Block);
                BodyMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
                BodyMesh->SetSimulatePhysics(true);
                BodyMesh->SetAllPhysicsLinearVelocity(Velocity+Reaction*115+FVector(0,0,32));
                BodyMesh->AddImpulse(Reaction*75-GetActorRightVector()*105,TEXT("spine_03"),true);
                BodyMesh->WakeAllRigidBodies();
                UE_LOG(LogTemp,Display,TEXT("FUGA_FALL simulated=%d bot=%d"),int32(BodyMesh->IsSimulatingPhysics(TEXT("pelvis"))),BotNumber);
            }
        }
        else
        {
            BodyMesh->SetSimulatePhysics(false);
            BodyMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            BodyMesh->AttachToComponent(GetCapsuleComponent(),FAttachmentTransformRules::KeepRelativeTransform);
            BodyMesh->SetRelativeLocationAndRotation(FVector(0,0,-92),FRotator(0,-90,0));
            BodyMesh->SetOwnerNoSee(true);
            FugaRunnerAppearance::UpdateOwnerVisibility(*BodyMesh);
            BodyMesh->SetVisibility(true,true);
            GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Move->SetMovementMode(MOVE_Walking);
            Move->MaxWalkSpeedCrouched=FugaLocomotion::CrouchSpeed;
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
        if (auto* LocalPC=Cast<AFugaPlayerController>(Controller); LocalPC && IsLocallyControlled() &&
            !LocalPC->SettingsOpen() && !LocalPC->MapOpen() && !LocalPC->FieldOpen() && !LocalPC->Trading())
        {
            float DX=0,DY=0;
            LocalPC->GetInputMouseDelta(DX,DY);
            CarLook.Update(DX,DY,Sensitivity);
        }
        if (IsLocallyControlled() && Ride->Driver==this && Now>=SendAt)
        {
            SendAt=Now+.03;
            if (auto* PC=Cast<AFugaPlayerController>(Controller); PC && !PC->SettingsOpen())
            {
                const auto Down=[PC](EFugaAction Action){ return FugaKeys::Down(PC,Action); };
                ServerDrive(int(Down(EFugaAction::Forward))-int(Down(EFugaAction::Backward)),
                    int(Down(EFugaAction::Right))-int(Down(EFugaAction::Left)),Down(EFugaAction::Jump));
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
    if (IsBot() && HasAuthority() && !GS->Outcome && GS->Elapsed()>=0) Think(Dt);
}
FRotator AFugaCharacter::GetBaseAimRotation() const
{
    // Aim follows the controlled eye ray. The shoulder camera rotates back
    // towards that ray and must never feed its own angle into gameplay.
    return Controller && !InFreeCam() ? Controller->GetControlRotation() : Super::GetBaseAimRotation();
}

FVector AFugaCharacter::ShoulderCamera(const FVector& Eye,const FRotator& Look,float Third,float ShoulderAim,float Side) const
{
    const auto* Body=CastChecked<UFugaBodyMesh>(GetMesh());
    const float EyeAboveFeet=GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+Eyes->GetRelativeLocation().Z;
    FRotator Unused;
    return FugaPerspective::Place(*GetWorld(),this,Eye,Look,Third,ShoulderAim,Unused,
        Body->ShoulderHeight()-EyeAboveFeet,Side);
}

void AFugaCharacter::UpdateShoulder(float DeltaSeconds)
{
    // Both booms are probed even in first person, so leaving the sight already lands on the open side.
    const float Preferred=PerspectiveOptions.PreferredSide();
    float PreferredRoom=1.f,OtherRoom=1.f;
    if (PerspectiveOptions.AvoidsWalls() && Controller)
    {
        const auto* Body=CastChecked<UFugaBodyMesh>(GetMesh());
        const float EyeAboveFeet=GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+Eyes->GetRelativeLocation().Z;
        const float Height=Body->ShoulderHeight()-EyeAboveFeet;
        const FVector Eye=Eyes->GetComponentLocation();
        const FRotator Look=GetBaseAimRotation();
        PreferredRoom=FugaPerspective::Room(*GetWorld(),this,Eye,Look,Aim,Height,Preferred);
        OtherRoom=FugaPerspective::Room(*GetWorld(),this,Eye,Look,Aim,Height,-Preferred);
    }
    Shoulder.Update(DeltaSeconds,Preferred,PerspectiveOptions.AvoidsWalls(),PreferredRoom,OtherRoom);
}

void AFugaCharacter::KeepAimPoint()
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
    const FVector Hit=FugaPerspective::Focus(*GetWorld(),this,Lens,Look);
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

void AFugaCharacter::CalcCamera(float Dt,FMinimalViewInfo& View)
{
    Super::CalcCamera(Dt,View);
    if (Ride)
    {
        bShowingFirstPerson=false;
        Ride->Follow(CarLook,View);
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
            View.FOV=FMath::Lerp(View.FOV,BaseFov-7.f*Aim,Third);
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

void AFugaCharacter::SetPerspectiveVisibility(bool bFirstPerson)
{
    bShowingFirstPerson=bFirstPerson;
    SetOwnerHidden(*GetMesh(),bFirstPerson);
    SetOwnerHidden(*Eyes,!bFirstPerson);
}
