#include "FugaLocomotion.h"
#include "FugaGame.h"
#include "FugaBlockShop.h"
#include "FugaConnection.h"
#include "FugaGlideMotion.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace
{
    const FName ThrustName(TEXT("FugaLowThrust"));
    constexpr float SlideSpeed=640.f;
    constexpr float DiveSpeed=590.f;
    constexpr float SlideExitSpeed=175.f;

    void ApplyThrust(UCharacterMovementComponent& Movement,const FVector& Direction,float EntrySpeed,bool bDive)
    {
        auto Thrust=MakeShared<FFugaGlideMotion>();
        Thrust->InstanceName=ThrustName;
        Thrust->Direction=Direction;
        Thrust->EntrySpeed=EntrySpeed;
        Thrust->Duration=bDive ? FugaLocomotion::DiveSeconds : FugaLocomotion::SlideSeconds;
        Thrust->BrakeDelay=bDive ? .13f : .07f;
        Thrust->ExitSpeed=bDive ? FugaLocomotion::CrawlSpeed : SlideExitSpeed;
        Thrust->FinishVelocityParams.ClampVelocity=Thrust->ExitSpeed;
        Movement.RemoveRootMotionSource(ThrustName);
        Movement.ApplyRootMotionSource(Thrust);
    }
}

bool AFugaCharacter::Sliding() const { return FugaLocomotion::IsSlide(LowMove.Kind); }

bool AFugaCharacter::CanUseLowMove() const
{
    return OnFootNow() && !HasCase();
}

float AFugaCharacter::LowEyeHeight() const
{
    return FugaLocomotion::IsFlat(LowMove.Kind) ? 5.f : bIsCrouched ? 29.f : 68.f;
}

bool AFugaCharacter::SetLowHeight(float HalfHeight)
{
    auto* Move=GetCharacterMovement();
    const float PreviousHeight=Move->GetCrouchedHalfHeight();
    Move->SetCrouchedHalfHeight(HalfHeight);
    Crouch();
    if (!FMath::IsNearlyEqual(GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(),HalfHeight,.01f))
        Move->Crouch(false);
    if (FMath::IsNearlyEqual(GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(),HalfHeight,.01f)) return true;
    Move->SetCrouchedHalfHeight(PreviousHeight);
    return false;
}

void AFugaCharacter::SetLowMove(EFugaLowMove Kind, double Now, FVector Direction)
{
    LowMove.Kind=Kind;
    LowMove.Start=Now;
    LowMove.Direction=Direction;
    auto* Move=GetCharacterMovement();
    Move->MaxWalkSpeedCrouched=FugaLocomotion::IsFlat(Kind) ? FugaLocomotion::CrawlSpeed : FugaLocomotion::CrouchSpeed;
    if (HasAuthority()) PublishLowMove();
}

void AFugaCharacter::PublishLowMove()
{
    NetworkLowMove=LowMove;
    ForceNetUpdate();
}

void AFugaCharacter::StartDive()
{
    if (const auto* PC=Cast<AFugaPlayerController>(Controller);
        PC && (PC->SettingsOpen() || PC->MapOpen() || PC->FieldOpen() || PC->Trading())) return;
    if (const auto* Shop=FFugaBlockShop::For(*this); Shop && Shop->Open()) return;
    RequestLowMove(Prone() || Diving() ? EFugaLowCommand::Recover : EFugaLowCommand::Dive);
}

void AFugaCharacter::RequestLowMove(EFugaLowCommand Command)
{
    if (!TryLowMove(Command)) return;
    if (!HasAuthority()) ServerLowMove(Command,++LowMoveRequest);
}

bool AFugaCharacter::TryLowMove(EFugaLowCommand Command)
{
    if (!CanUseLowMove()) return false;
    if (Command==EFugaLowCommand::Recover)
    {
        if (bRecoverLow || (!Prone() && !Diving())) return false;
        bRecoverLow=true;
        return true;
    }

    auto* Move=GetCharacterMovement();
    const double Now=Clock();
    if (LowMove.Kind!=EFugaLowMove::None || !Move->IsMovingOnGround() || Now<NextLowMove) return false;
    const FVector Velocity=GetVelocity();
    const FVector Direction=Velocity.GetSafeNormal2D();
    const double Speed=Velocity.Size2D();
    if (Command==EFugaLowCommand::Slide)
    {
        if (Speed<SlideSpeed || !SetLowHeight(FugaLocomotion::CrouchHalfHeight)) return false;
        const double Side=FVector::DotProduct(Direction,GetActorRightVector());
        const auto Kind=FMath::Abs(Side)>.65 && FMath::Abs(Side)>FMath::Abs(FVector::DotProduct(Direction,GetActorForwardVector()))
            ? Side<0 ? EFugaLowMove::SlideLeft : EFugaLowMove::SlideRight : EFugaLowMove::SlideFront;
        SetLowMove(Kind,Now,Direction);
        ApplyThrust(*Move,Direction,Speed,false);
        if (Skid && IsLocallyControlled()) UGameplayStatics::PlaySound2D(this,Skid,.57f);
        return true;
    }
    if (Command!=EFugaLowCommand::Dive || !SetLowHeight(FugaLocomotion::ProneHalfHeight)) return false;

    if (Speed<DiveSpeed)
    {
        SetLowMove(EFugaLowMove::Prone,Now,GetActorForwardVector());
        return true;
    }
    SetLowMove(EFugaLowMove::Dive,Now,Direction);
    StopFire();
    bPressPending=false;
    BurstLeft=ServerBurstLeft=0;
    ApplyThrust(*Move,Direction,Speed,true);
    LaunchCharacter(FVector(0,0,158),false,true);
    return true;
}

void AFugaCharacter::UpdateLowMove()
{
    if (LowMove.Kind==EFugaLowMove::None || (!HasAuthority() && !IsLocallyControlled())) return;
    if (!CanUseLowMove())
    {
        ResetLowMove();
        UnCrouch();
        return;
    }

    const double Now=Clock();
    const double Elapsed=Now-LowMove.Start;
    const bool Grounded=GetCharacterMovement()->IsMovingOnGround();
    if (Sliding() && (Elapsed>=FugaLocomotion::SlideSeconds || !Grounded))
    {
        GetCharacterMovement()->RemoveRootMotionSource(ThrustName);
        NextLowMove=Now+.24;
        SetLowMove(EFugaLowMove::None,Now);
        if (IsLocallyControlled() && !bDuckHeld) UnCrouch();
    }
    if (Diving() && Grounded && Elapsed>=FugaLocomotion::DiveSeconds)
        SetLowMove(EFugaLowMove::Prone,Now,LowMove.Direction);
    if (Prone() && Grounded && bRecoverLow && SetLowHeight(FugaLocomotion::CrouchHalfHeight))
    {
        bRecoverLow=false;
        NextLowMove=Now+.25;
        SetLowMove(EFugaLowMove::None,Now);
    }
}

void AFugaCharacter::ResetLowMove()
{
    bDuckHeld=bRecoverLow=false;
    NextLowMove=0;
    auto* Move=GetCharacterMovement();
    Move->RemoveRootMotionSource(ThrustName);
    Move->SetCrouchedHalfHeight(FugaLocomotion::CrouchHalfHeight);
    if (LowMove.Kind!=EFugaLowMove::None) SetLowMove(EFugaLowMove::None,0);
}

void AFugaCharacter::ServerLowMove_Implementation(EFugaLowCommand Command,uint16 Request)
{
    LowMove.Request=Request;
    if (TryLowMove(Command) && Command==EFugaLowCommand::Recover) UpdateLowMove();
    PublishLowMove();
}

void AFugaCharacter::OnRep_LowMove()
{
    auto* Move=GetCharacterMovement();
    const bool bFlat=FugaLocomotion::IsFlat(NetworkLowMove.Kind);
    const float Height=bFlat ? FugaLocomotion::ProneHalfHeight : FugaLocomotion::CrouchHalfHeight;
    if (IsLocallyControlled())
    {
        // A confirmation for an older command must not undo newer client prediction.
        if (NetworkLowMove.Request!=LowMoveRequest || !CanUseLowMove() || NetworkLowMove.Kind==LowMove.Kind ||
            (Prone() && NetworkLowMove.Kind==EFugaLowMove::Dive)) return;
        LowMove=NetworkLowMove;
        if (LowMove.Kind==EFugaLowMove::None || Prone()) Move->RemoveRootMotionSource(ThrustName);
        Move->MaxWalkSpeedCrouched=bFlat ? FugaLocomotion::CrawlSpeed : FugaLocomotion::CrouchSpeed;
        if (LowMove.Kind==EFugaLowMove::None)
        {
            bRecoverLow=false;
            if (!bDuckHeld)
            {
                Move->SetCrouchedHalfHeight(Height);
                UnCrouch();
                return;
            }
        }
        SetLowHeight(Height);
        return;
    }
    LowMove=NetworkLowMove;
    Move->SetCrouchedHalfHeight(Height);
    if (bIsCrouched && !FMath::IsNearlyEqual(GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(),Height,1.f))
        Move->Crouch(true);
}
