#include "FugaGame.h"
#include "FugaCity.h"
#include "FugaBlock.h"
#include "Components/StaticMeshComponent.h"
#include "FugaCar.h"
#include "FugaConnection.h"
#include "FugaRunnerAppearance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

bool AFugaCharacter::East() const
{
    const auto* PS=GetPlayerState<AFugaPlayerState>();
    return IsBot() ? bBotEast : PS && PS->bEast;
}
void AFugaCharacter::HitRunner(AFugaCharacter* Other,const FVector& Point)
{
    if (!Other || Other==this || !Other->OnFootNow()) return;
    if (const auto* GS=GetWorld()->GetGameState<AFugaGameState>(); GS && GS->bCity)
    {
        const auto* A=GetPlayerState<AFugaPlayerState>();
        const auto* B=Other->GetPlayerState<AFugaPlayerState>();
        if (!A || !B || A->Profile==FugaCity::Civil || B->Profile==FugaCity::Civil) return;
    }
    const int32 Updated=FugaRules::AfterHit(Other->HP,East()==Other->East(),Other->ShieldUntil>Clock(),bCompact,IsBot());
    if (Updated==Other->HP) return;
    // The visibility trace hits the runner's capsule; its upper cap determines the audio zone.
    const auto* Capsule=Other->GetCapsuleComponent();
    const double Neck=Capsule->GetComponentLocation().Z+Capsule->GetScaledCapsuleHalfHeight()-.88*Capsule->GetScaledCapsuleRadius();
    RunnerImpact(FVector_NetQuantize10(Point),Point.Z>=Neck,uint8(FMath::RandRange(0,1)));
    Other->HP=Updated;
    Other->HealAt=Clock()+4;
    Other->UseStart=0;
    Other->React((Other->GetActorLocation()-GetActorLocation()).GetSafeNormal());
    if (!Updated)
    {
        ++KOs;
        GetWorld()->GetAuthGameMode<AFugaGameMode>()->Eliminate(Other);
    }
    Other->ForceNetUpdate();
    if (!IsBot()) ConfirmOpponent(Updated==0);
}
void AFugaCharacter::React_Implementation(FVector_NetQuantizeNormal Direction)
{
    HurtAt=ReactAt=Clock();
    Reaction=Direction;
    if (IsLocallyControlled() && !IsBot() && Click) UGameplayStatics::PlaySound2D(this,Click,.64f,.68f);
}
void AFugaCharacter::ConfirmOpponent_Implementation(bool bDown)
{
    bLastOpponent=true;
    bLastCleared=bDown;
    MarkerSeconds=bDown ? .32f : .155f;
    if (bDown) ConfirmAt=Clock();
    if (bConfirmSound) UGameplayStatics::PlaySound2D(this,bDown ? Chime.Get() : Ping.Get(),.93f,bDown ? .84f : 1.05f);
}
void AFugaGameMode::Eliminate(AFugaCharacter* Victim)
{
    if (!Victim || Victim->Out()) return;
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
    NextAttempt=SlideEnd=0;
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
    ShieldUntil=Clock()+2.5;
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
            const FVector Velocity=GetVelocity();
            Move->DisableMovement();
            GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            BodyMesh->SetVisibility(!bSeated,true);
            OuterProp->SetVisibility(false,true);
            if (Out())
            {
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
            Move->MaxWalkSpeedCrouched=300;
        }
    }
    if (Ride)
    {
        SetActorLocation(Ride->GetActorLocation()+FVector(0,0,28),false,nullptr,ETeleportType::TeleportPhysics);
        if (IsLocallyControlled() && Ride->Driver==this && Now>=SendAt)
        {
            SendAt=Now+.03;
            if (auto* PC=Cast<AFugaPlayerController>(Controller); PC && !PC->SettingsOpen())
                ServerDrive(int(PC->IsInputKeyDown(EKeys::W))-int(PC->IsInputKeyDown(EKeys::S)),
                    int(PC->IsInputKeyDown(EKeys::D))-int(PC->IsInputKeyDown(EKeys::A)),PC->IsInputKeyDown(EKeys::SpaceBar));
        }
    }
    if (!OnFootNow()) return;
    if (IsBot() || !IsLocallyControlled())
        Flash->SetIntensity(Now-RemoteAt<.07 ? 11.f : 0.f);
    const float Weight=FMath::Clamp(1.f-float(Now-ReactAt)*4.8f,0.f,1.f);
    const FVector Local=GetActorTransform().InverseTransformVectorNoScale(Reaction);
    BodyMesh->SetRelativeRotation(FRotator(Weight*Local.Y*13,-90,Weight*Local.X*12));
    if (IsBot() && HasAuthority() && !GS->Outcome && GS->Elapsed()>=0) Think(Dt);
}
void AFugaCharacter::CalcCamera(float Dt,FMinimalViewInfo& View)
{
    Super::CalcCamera(Dt,View);
    if (Ride) {Ride->Follow(Dt,View); return;}
    if (!Out()) return;
    const FVector Anchor=GetActorLocation();
    const FVector Wanted=Anchor-GetActorForwardVector()*300+FVector(0,0,180);
    FHitResult Hit;
    View.Location=GetWorld()->LineTraceSingleByChannel(Hit,Anchor,Wanted,ECC_Camera,
        FCollisionQueryParams(SCENE_QUERY_STAT(DownView),false,this)) ? Hit.Location+Hit.Normal*12 : Wanted;
    View.Rotation=(Anchor-View.Location-FVector(0,0,39)).Rotation();
    View.FOV=90;
}
