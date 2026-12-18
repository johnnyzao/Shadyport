#include "ShadyportLocomotion.h"
#include "ShadyportCharacter.h"
#include "ShadyportGlideMotion.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

namespace
{
    const FName ThrustName(TEXT("ShadyportLowThrust"));
    constexpr float MinSlideEntrySpeed=640.f;
    constexpr float SlideExitSpeed=175.f;

    void ApplyThrust(UCharacterMovementComponent& Movement,const FVector& Direction,float EntrySpeed)
    {
        auto Thrust=MakeShared<FShadyportGlideMotion>();
        Thrust->InstanceName=ThrustName;
        Thrust->Direction=Direction;
        Thrust->EntrySpeed=EntrySpeed;
        Thrust->Duration=ShadyportLocomotion::SlideSeconds;
        Thrust->BrakeDelay=.07f;
        Thrust->ExitSpeed=SlideExitSpeed;
        Thrust->FinishVelocityParams.ClampVelocity=Thrust->ExitSpeed;
        Movement.RemoveRootMotionSource(ThrustName);
        Movement.ApplyRootMotionSource(Thrust);
    }
}

bool AShadyportCharacter::Sliding() const { return ShadyportLocomotion::IsSlide(LowMove.Kind); }

bool AShadyportCharacter::CanUseLowMove() const
{
    return OnFootNow() && !HasCase();
}

float AShadyportCharacter::LowEyeHeight() const
{
    return bIsCrouched ? 29.f : 68.f;
}

bool AShadyportCharacter::SetLowHeight(float HalfHeight)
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

void AShadyportCharacter::SetLowMove(EShadyportLowMove Kind, double Now)
{
    LowMove.Kind=Kind;
    LowMove.Start=Now;
    if (HasAuthority()) PublishLowMove();
}

void AShadyportCharacter::PublishLowMove()
{
    NetworkLowMove=LowMove;
    ForceNetUpdate();
}

bool AShadyportCharacter::TrySlide()
{
    if (!CanUseLowMove()) return false;
    auto* Move=GetCharacterMovement();
    const double Now=Clock();
    if (LowMove.Kind!=EShadyportLowMove::None || !Move->IsMovingOnGround() || Now<NextLowMove) return false;
    const FVector Velocity=GetVelocity();
    const FVector Direction=Velocity.GetSafeNormal2D();
    const double Speed=Velocity.Size2D();
    if (Move->MaxWalkSpeed<MinSlideEntrySpeed || Speed<MinSlideEntrySpeed || !SetLowHeight(ShadyportLocomotion::CrouchHalfHeight)) return false;
    // Sprint rotates the body towards travel. Classify the slide in the same
    // yaw-only frame as movement input, including on the authoritative server.
    const FRotationMatrix Heading(FRotator(0,GetControlRotation().Yaw,0));
    const double Side=FVector::DotProduct(Direction,Heading.GetUnitAxis(EAxis::Y));
    const auto Kind=FMath::Abs(Side)>.65 && FMath::Abs(Side)>FMath::Abs(FVector::DotProduct(Direction,Heading.GetUnitAxis(EAxis::X)))
        ? Side<0 ? EShadyportLowMove::SlideLeft : EShadyportLowMove::SlideRight : EShadyportLowMove::SlideFront;
    SetLowMove(Kind,Now);
    ApplyThrust(*Move,Direction,Speed);
    if (IsLocallyControlled()) FootAudio.Play(this,FShadyportFootAudio::Slide);
    return true;
}

void AShadyportCharacter::UpdateLowMove()
{
    if (LowMove.Kind==EShadyportLowMove::None || (!HasAuthority() && !IsLocallyControlled())) return;
    if (!CanUseLowMove())
    {
        ResetLowMove();
        UnCrouch();
        return;
    }

    const double Now=Clock();
    const double Elapsed=Now-LowMove.Start;
    const bool Grounded=GetCharacterMovement()->IsMovingOnGround();
    if (Sliding() && (Elapsed>=ShadyportLocomotion::SlideSeconds || !Grounded))
    {
        GetCharacterMovement()->RemoveRootMotionSource(ThrustName);
        NextLowMove=Now+.24;
        SetLowMove(EShadyportLowMove::None,Now);
        if (IsLocallyControlled() && !bDuckHeld) UnCrouch();
    }
}

void AShadyportCharacter::ResetLowMove()
{
    bDuckHeld=false;
    NextLowMove=0;
    auto* Move=GetCharacterMovement();
    Move->RemoveRootMotionSource(ThrustName);
    Move->SetCrouchedHalfHeight(ShadyportLocomotion::CrouchHalfHeight);
    if (LowMove.Kind!=EShadyportLowMove::None) SetLowMove(EShadyportLowMove::None,0);
}

void AShadyportCharacter::ServerLowMove_Implementation(uint16 Request)
{
    LowMove.Request=Request;
    TrySlide();
    PublishLowMove();
}

void AShadyportCharacter::OnRep_LowMove()
{
    auto* Move=GetCharacterMovement();
    if (IsLocallyControlled())
    {
        // A confirmation for an older command must not undo newer client prediction.
        if (NetworkLowMove.Request!=LowMoveRequest || !CanUseLowMove() || NetworkLowMove.Kind==LowMove.Kind) return;
        LowMove=NetworkLowMove;
        if (LowMove.Kind==EShadyportLowMove::None) Move->RemoveRootMotionSource(ThrustName);
        if (LowMove.Kind==EShadyportLowMove::None)
        {
            if (!bDuckHeld)
            {
                UnCrouch();
                return;
            }
        }
        SetLowHeight(ShadyportLocomotion::CrouchHalfHeight);
        return;
    }
    LowMove=NetworkLowMove;
    Move->SetCrouchedHalfHeight(ShadyportLocomotion::CrouchHalfHeight);
    if (bIsCrouched && !FMath::IsNearlyEqual(GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(),ShadyportLocomotion::CrouchHalfHeight,1.f))
        Move->Crouch(true);
}
