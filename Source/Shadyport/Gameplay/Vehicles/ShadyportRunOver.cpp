#include "ShadyportCar.h"
#include "ShadyportCity.h"
#include "ShadyportGame.h"
#include "ShadyportImpactRules.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
    // Mirrors the weapon rules: in the city a civilian neither hurts nor is hurt.
    bool CityTruce(const AShadyportCharacter& Source,const AShadyportCharacter& Victim)
    {
        const auto* GS=Victim.GetWorld()->GetGameState<AShadyportGameState>();
        if (!GS || !GS->bCity) return false;
        const auto* A=Source.GetPlayerState<AShadyportPlayerState>();
        const auto* B=Victim.GetPlayerState<AShadyportPlayerState>();
        return !A || !B || A->Profile==ShadyportCity::Civil || B->Profile==ShadyportCity::Civil;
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
    const double OwnSpeed=Own(Closing,Lent.Dot(Into));
    const auto Throw=Fling(Closing,OwnSpeed);
    const FVector Right=GetActorRightVector();
    const FVector Aside=Right*((Runner.GetActorLocation()-GetActorLocation()).Dot(Right)>=0. ? 1. : -1.);
    const FVector Launch=Into*Throw.Along+Aside*Throw.Aside+FVector(0,0,Throw.Lift);
    Struck.Add(&Runner,float(Clear));
    const float Kept=float(Keep(OwnSpeed));
    Speed*=Kept;
    ContactVelocity*=Kept;

    const int32 Amount=Damage(OwnSpeed);
    AShadyportCharacter* Source=Culprit();
    bool bHarm=Amount>0 && Source!=&Runner;
    if (bHarm && Source && (Source->East()==Runner.East() || CityTruce(*Source,Runner))) bHarm=false;
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER tier=%d closing=%.0f lent=%.0f own=%.0f damage=%d harm=%d bot=%d"),
        int32(Classify(OwnSpeed)),Closing,Lent.Dot(Into),OwnSpeed,Amount,int32(bHarm),Runner.BotNumber);
    if (bHarm) Runner.CarHit(Amount,Source,Into);
    else if (Amount>0) Runner.React(Into);
    Runner.Strike(Launch);
}

bool AShadyportCar::ClearPath(AShadyportCharacter& Runner,const FHitResult& Hit,const FVector& Travel)
{
    // Push the person out of the volume the car is about to sweep, in this very step.
    // The car never passes through anyone, and nobody is left inside the body.
    FVector Into=-Hit.Normal.GetSafeNormal2D();
    if (Into.IsNearlyZero()) Into=(Runner.GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
    if (Into.IsNearlyZero()) return true;
    const double Need=Travel.Dot(Into)+(Hit.bStartPenetrating ? Hit.PenetrationDepth : 0.)+2.;
    if (Need<=0.) return true;
    auto* Capsule=Runner.GetCapsuleComponent();
    Capsule->IgnoreActorWhenMoving(this,true);
    FHitResult Wall;
    Runner.AddActorWorldOffset(Into*Need,true,&Wall,ETeleportType::None);
    Capsule->IgnoreActorWhenMoving(this,false);
    // Pinned against something solid: the person holds the car like a wall.
    return !Wall.bBlockingHit || Wall.Time>.85f;
}

void AShadyportCharacter::CarHit(int32 Amount,AShadyportCharacter* Source,const FVector& Direction)
{
    if (!HasAuthority() || Amount<=0 || !OnFootNow() || ShieldUntil>Clock()) return;
    const auto After=ShadyportImpact::RunOver::Apply(HP,Armor,Amount);
    const int32 Taken=HP+Armor-After.HP-After.Armor;
    const bool bArmorHit=After.Armor<Armor, bArmorBreak=Armor>0 && After.Armor==0;
    HP=After.HP;
    Armor=After.Armor;
    HealAt=Clock()+4;
    UseStart=0;
    React(Direction);
    if (Source && Source!=this && !Source->IsBot()) Source->ConfirmOpponent(false,false,Taken,bArmorHit,bArmorBreak);
    ForceNetUpdate();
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
