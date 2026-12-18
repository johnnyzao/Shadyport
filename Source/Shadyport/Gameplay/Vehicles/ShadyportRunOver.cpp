#include "ShadyportCar.h"
#include "ShadyportCity.h"
#include "ShadyportCharacter.h"
#include "ShadyportImpactRules.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"

namespace
{
    // A fallen body never holds a car back: cars pass over it, and do not shove it along the road.
    void IgnoreCars(AShadyportCharacter& Runner,bool bIgnore)
    {
        auto* Capsule=Runner.GetCapsuleComponent();
        if (bIgnore)
        {
            for (TActorIterator<AShadyportCar> It(Runner.GetWorld());It;++It) Capsule->IgnoreActorWhenMoving(*It,true);
            return;
        }
        TArray<AActor*> Cars;
        for (AActor* Actor:Capsule->GetMoveIgnoreActors()) if (Cast<AShadyportCar>(Actor)) Cars.Add(Actor);
        for (AActor* Car:Cars) Capsule->IgnoreActorWhenMoving(Car,false);
    }

    // How far (cm) a car's box reaches past a person's capsule; negative when the person is clear.
    // Local: the person's position in the car's frame.
    double Covers(const AShadyportCar& Car,const AShadyportCharacter& Runner,FVector& Local)
    {
        const auto* Capsule=Runner.GetCapsuleComponent();
        const float Radius=Capsule->GetScaledCapsuleRadius(), Half=Capsule->GetScaledCapsuleHalfHeight();
        const FTransform Frame(FRotator(0,Car.GetActorRotation().Yaw,0),Car.GetActorLocation());
        const FVector Box=Car.CollisionExtent();
        Local=Frame.InverseTransformPosition(Runner.GetActorLocation());
        if (FMath::Abs(Local.Z)>Box.Z+Half+60.) return -1e9;
        return FMath::Min(Box.X+Radius-FMath::Abs(Local.X),Box.Y+Radius-FMath::Abs(Local.Y));
    }

    // The car that flattened each person: its first pass rolls over them and leaves them where they
    // fell. Picked on every machine when the fall starts, so clients agree with the server.
    TMap<TWeakObjectPtr<const AShadyportCharacter>,TWeakObjectPtr<const AShadyportCar>>& FirstPass()
    {
        static TMap<TWeakObjectPtr<const AShadyportCharacter>,TWeakObjectPtr<const AShadyportCar>> Map;
        return Map;
    }

    void RememberFirstPass(const AShadyportCharacter& Runner)
    {
        const AShadyportCar* Best=nullptr;
        double BestReach=-150.;   // the car that hit is at most a capsule away from the nose
        FVector Local;
        for (TActorIterator<AShadyportCar> It(Runner.GetWorld());It;++It)
        {
            const double Reach=Covers(**It,Runner,Local);
            if (Reach>BestReach) { BestReach=Reach; Best=*It; }
        }
        for (auto It=FirstPass().CreateIterator();It;++It) if (!It.Key().IsValid() || !It.Value().IsValid()) It.RemoveCurrent();
        if (Best) FirstPass().Add(&Runner,Best); else FirstPass().Remove(&Runner);
    }

    // Never inside a car while out of action. The first pass of the car that flattened the person
    // rolls over them; if it stops on top, they get up beside it. Any later pass, by that car coming
    // back or by another, is griefing: a rolling car pushes the body aside, a parked one sets it down
    // on its nearest edge (nose and tail included). Exits blocked by a wall or another person are
    // skipped. True when the person was moved.
    bool StepOutFromUnder(AShadyportCharacter& Runner,bool bRising)
    {
        auto* Capsule=Runner.GetCapsuleComponent();
        const float Radius=Capsule->GetScaledCapsuleRadius(), Half=Capsule->GetScaledCapsuleHalfHeight();
        const FVector Here=Runner.GetActorLocation();
        const TWeakObjectPtr<const AShadyportCar>* First=FirstPass().Find(&Runner);
        for (TActorIterator<AShadyportCar> It(Runner.GetWorld());It;++It)
        {
            FVector Local;
            const bool bOver=Covers(**It,Runner,Local)>0.;
            const bool bFirst=First && First->Get()==*It;
            // The first pass is over once that car has left the body.
            if (bFirst && !bOver) { FirstPass().Remove(&Runner); First=nullptr; continue; }
            if (!bOver) continue;
            const bool bParked=It->ExitSpeedCmSec()<=ShadyportImpact::RunOver::ParkedAt;
            if (bFirst && !(bParked && bRising)) continue;
            const FTransform Car(FRotator(0,It->GetActorRotation().Yaw,0),It->GetActorLocation());
            const FVector Box=It->CollisionExtent();
            const double Gap=Radius+8.;
            TArray<TPair<double,FVector>,TInlineAllocator<4>> Exits={
                {Box.Y-Local.Y,FVector(Local.X,Box.Y+Gap,0)},{Box.Y+Local.Y,FVector(Local.X,-Box.Y-Gap,0)},
                {Box.X-Local.X,FVector(Box.X+Gap,Local.Y,0)},{Box.X+Local.X,FVector(-Box.X-Gap,Local.Y,0)}};
            // A rolling car only moves the body aside: stepping out in front of it every frame
            // would drag the body along the road.
            if (!bParked) Exits.SetNum(2);
            Exits.Sort([](const TPair<double,FVector>& A,const TPair<double,FVector>& B){ return A.Key<B.Key; });
            FCollisionQueryParams Query(SCENE_QUERY_STAT(RunOverStepOut),false,&Runner);
            Query.AddIgnoredActor(*It);
            for (const auto& Exit:Exits)
            {
                FVector To=Car.TransformPosition(Exit.Value);
                To.Z=Here.Z;
                if (Runner.GetWorld()->OverlapBlockingTestByChannel(To,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(Radius,Half),Query))
                    continue;
                Runner.SetActorLocation(To,false,nullptr,ETeleportType::TeleportPhysics);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER stepped out from under %s by %.0f cm (%s)"),*It->GetName(),FVector::Dist2D(Here,To),
                    bFirst ? TEXT("parked on top") : bParked ? TEXT("parked, later pass") : TEXT("later pass"));
                if (bFirst) FirstPass().Remove(&Runner);
                return true;
            }
        }
        return false;
    }
}

void AShadyportCar::DecayLent(const FVector& Velocity,float Step)
{
    // Lent speed fades slower than any braking, and never exceeds what the car still carries.
    Lent*=FMath::Exp(-.5f*Step);
    const double Limit=Velocity.Size();
    if (Lent.SizeSquared()>Limit*Limit) Lent=Lent.GetSafeNormal()*Limit;
    if (Lent.SizeSquared()<1.) Lent=FVector::ZeroVector;
}

AShadyportCharacter* AShadyportCar::Culprit() const
{
    if (IsValid(Driver)) return Driver;
    // A driver who jumps out still answers for the car they let roll.
    if (auto* Last=LastDriver.Get(); Last && GetWorld()->TimeSeconds-LastDriverAt<4.) return Last;
    return nullptr;
}

void AShadyportCar::RunOver(AShadyportCharacter& Runner,const FHitResult& Hit,const FVector& Velocity)
{
    using namespace ShadyportImpact::RunOver;
    FVector Into=-Hit.Normal.GetSafeNormal2D();
    if (Into.IsNearlyZero()) Into=(Runner.GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
    if (Into.IsNearlyZero()) Into=GetActorForwardVector();
    const double Closing=Velocity.Dot(Into);
    const bool bKnock=Knocks(Closing);
    if (!bKnock) return;
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER closing=%.0f driver=%d bot=%d"),Closing,int32(Culprit()!=nullptr),Runner.BotNumber);
    Struck.Add(&Runner,float(Clear));
    Speed*=float(Keep);
    ContactVelocity*=float(Keep);
    Runner.KnockOver(Into);
}

void AShadyportCharacter::Strike(const FVector& Launch)
{
    if (!HasAuthority() || !OnFootNow()) return;
    LaunchCharacter(Launch,true,true);
    // The owning client predicts its own movement. Launch there too, so it is not corrected back.
    if (!IsBot() && !IsLocallyControlled()) ClientStrike(FVector_NetQuantize10(Launch));
    ForceNetUpdate();
}

void AShadyportCharacter::ClientStrike_Implementation(FVector_NetQuantize10 Launch)
{
    if (OnFootNow()) LaunchCharacter(Launch,true,true);
}

bool AShadyportCharacter::Tumbling() const
{
    return !Out() && !Ride && !bKnocked && Clock()-TumbleAt<ShadyportImpact::RunOver::OutSeconds;
}

void AShadyportCharacter::KnockOver(const FVector& Direction)
{
    if (!HasAuthority() || !OnFootNow()) return;
    // Out of action: whatever the person was doing stops here.
    UseStart=0;
    ReloadUntil=0;
    StopRescue(true);
    Tumble(FVector_NetQuantizeNormal(Direction.GetSafeNormal2D()));
    ForceNetUpdate();
}

void AShadyportCharacter::Tumble_Implementation(FVector_NetQuantizeNormal Direction)
{
    if (Out() || Ride || bKnocked) return;
    TumbleAt=Clock();
    TumbleDirection=Direction;
    EndAim();
    bFiring=false;
    StopReloadAudio();
    ResetLowMove();
    IgnoreCars(*this,true);
    RememberFirstPass(*this);
    // Flat where they stand: no throw, no slide, the car rolls on over them.
    auto* Move=GetCharacterMovement();
    Move->StopMovementImmediately();
    Move->DisableMovement();
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TUMBLE bot=%d local=%d"),BotNumber,int32(IsLocallyControlled()));
}

void AShadyportCharacter::TumbleTick()
{
    if (!Tumbling())
    {
        // TumbleAt is -10 until the first fall; the clock itself can still be under 2 s.
        if (TumbleAt>-5. && GetCapsuleComponent()->GetMoveIgnoreActors().Num()) IgnoreCars(*this,false);
        // Back on their feet: walk again, unless something else now holds the body.
        if (TumbleAt>-5. && Clock()-TumbleAt<ShadyportImpact::RunOver::OutSeconds+1. && !Out() && !Ride &&
            GetCharacterMovement()->MovementMode==MOVE_None)
        {
            if (HasAuthority() || IsLocallyControlled()) StepOutFromUnder(*this,true);
            FirstPass().Remove(this);
            GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        }
        return;
    }
    // The first pass rolls over; later passes push the body aside (see StepOutFromUnder).
    if (HasAuthority() || IsLocallyControlled())
        StepOutFromUnder(*this,ShadyportImpact::RunOver::At(Clock()-TumbleAt)==ShadyportImpact::RunOver::Phase::Rising);
    // Out of action: no walking, jumping or crouching until the person is back up.
    ConsumeMovementInputVector();
    bPressedJump=false;
}
