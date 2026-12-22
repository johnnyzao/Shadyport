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

    // The next box down that reaches further out at that end (Sign 1 nose, -1 tail), or none.
    int32 StepBelow(TConstArrayView<FShadyportCarShape> Shapes,int32 Shape,double Sign)
    {
        const auto End=[&](int32 I){ return Sign*Shapes[I].Centre.X+Shapes[I].Extent.X; };
        const auto Top=[&](int32 I){ return Shapes[I].Centre.Z+Shapes[I].Extent.Z; };
        int32 Below=INDEX_NONE;
        for (int32 I=0;I<Shapes.Num();++I)
            if (End(I)>End(Shape)+1. && Top(I)<Top(Shape)-1. && (Below==INDEX_NONE || Top(I)>Top(Below))) Below=I;
        return Below;
    }

    // Up per unit forward of the normal of the slope that joins a box to the one below it. Zero with none.
    double StepSlope(TConstArrayView<FShadyportCarShape> Shapes,int32 Shape,double Sign)
    {
        const int32 Below=Shapes.IsValidIndex(Shape) ? StepBelow(Shapes,Shape,Sign) : INDEX_NONE;
        if (Below==INDEX_NONE) return 0.;
        const auto& A=Shapes[Shape];
        const auto& B=Shapes[Below];
        return (Sign*(B.Centre.X-A.Centre.X)+B.Extent.X-A.Extent.X)/(A.Centre.Z+A.Extent.Z-B.Centre.Z-B.Extent.Z);
    }

    // Moves a person out of a car's way, sliding along whatever stands behind them.
    // True when they are squeezed between the two.
    bool Shove(AShadyportCharacter& Runner,AShadyportCar& Car,const FVector& Into,double Depth)
    {
        auto* Capsule=Runner.GetCapsuleComponent();
        auto* Move=Runner.GetCharacterMovement();
        // On the ground the floor carries the vertical part.
        FVector Way=Into;
        if (!Move->IsFalling() && Way.Z<-ShadyportImpact::RunOver::AxisDot) return false;
        if (!Move->IsFalling() && Way.Z<0.) Way=Way.GetSafeNormal2D();
        if (Way.IsNearlyZero()) return false;
        const bool bIgnored=Capsule->GetMoveIgnoreActors().Contains(&Car);
        Capsule->IgnoreActorWhenMoving(&Car,true);
        const FVector From=Runner.GetActorLocation();
        FHitResult Block;
        Runner.SetActorLocation(From+Way*(Depth+.1),true,&Block);
        const double Left=Depth-(Runner.GetActorLocation()-From).Dot(Way);
        const bool bPinned=Block.bBlockingHit && ShadyportImpact::RunOver::Pins(Way.Dot(Block.Normal),Left);
        if (Block.bBlockingHit && !bPinned && Left>0.)
        {
            const FVector Along=FVector::VectorPlaneProject(Way*Left,Block.Normal);
            if (!Along.IsNearlyZero()) Runner.SetActorLocation(Runner.GetActorLocation()+Along,true);
        }
        if (!bIgnored) Capsule->IgnoreActorWhenMoving(&Car,false);
        // Their own speed into the car ends at the contact.
        const double Against=Move->Velocity.Dot(Way);
        if (Against<0.) Move->Velocity-=Way*Against;
        return bPinned;
    }

    // Lifts a person's feet to the car's outline below them: box tops joined by the slopes between them.
    void RideOver(AShadyportCharacter& Runner,AShadyportCar& Car,TConstArrayView<FShadyportCarShape> Shapes,const FTransform& Pose)
    {
        auto* Capsule=Runner.GetCapsuleComponent();
        const double Half=Capsule->GetScaledCapsuleHalfHeight(), Radius=Capsule->GetScaledCapsuleRadius();
        const FVector Local=Pose.InverseTransformPosition(Runner.GetActorLocation());
        double Top=-BIG_NUMBER;
        for (int32 I=0;I<Shapes.Num();++I)
        {
            const auto& S=Shapes[I];
            if (FMath::Abs(Local.Y-S.Centre.Y)>S.Extent.Y+Radius) continue;
            const double Roof=S.Centre.Z+S.Extent.Z;
            if (FMath::Abs(Local.X-S.Centre.X)<=S.Extent.X) { Top=FMath::Max(Top,Roof); continue; }
            const double Sign=Local.X>S.Centre.X ? 1. : -1.;
            const double Slope=StepSlope(Shapes,I,Sign), Past=Sign*(Local.X-S.Centre.X)-S.Extent.X;
            const int32 Below=StepBelow(Shapes,I,Sign);
            if (Below==INDEX_NONE || Slope<=0.) continue;
            const double Foot=Shapes[Below].Centre.Z+Shapes[Below].Extent.Z;
            if (Past<=Slope*(Roof-Foot)) Top=FMath::Max(Top,Roof-Past/Slope);
        }
        const double Lift=Top+Half+2.-Local.Z;
        if (Top==-BIG_NUMBER || Lift<=0.) return;
        const bool bIgnored=Capsule->GetMoveIgnoreActors().Contains(&Car);
        Capsule->IgnoreActorWhenMoving(&Car,true);
        Runner.SetActorLocation(Runner.GetActorLocation()+Pose.GetUnitAxis(EAxis::Z)*Lift,true);
        if (!bIgnored) Capsule->IgnoreActorWhenMoving(&Car,false);
        auto* Move=Runner.GetCharacterMovement();
        Move->Velocity.Z=FMath::Max(0.,Move->Velocity.Z);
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

void AShadyportCar::RunOver(AShadyportCharacter& Runner,const FHitResult& Hit,const FVector& Velocity,
                            const FVector& Motion,int32 Shape,const FRotator& Facing)
{
    using namespace ShadyportImpact::RunOver;
    auto* Move=Runner.GetCharacterMovement();
    const FVector Nose=Facing.Vector();
    FVector Into=-Hit.Normal.GetSafeNormal();
    if (Into.IsNearlyZero()) Into=(Runner.GetActorLocation()-GetActorLocation()).GetSafeNormal2D();
    const auto Shapes=CollisionShapes(FleetVariant);
    // Bonnet and glass are slopes, the boxes standing in for them are steps. Give the contact the slope.
    // Only for feet already level with the step below: whoever stands on the road meets the upright bodywork.
    const double Sign=Into.Dot(Nose)>=0. ? 1. : -1.;
    const double Slope=StepSlope(Shapes,Shape,Sign);
    bool bSlope=Slope>0. && FMath::Abs(Into.Dot(Nose))>AxisDot;
    if (bSlope)
    {
        const auto& Below=Shapes[StepBelow(Shapes,Shape,Sign)];
        const FVector Local=FTransform(Facing,Hit.Location).InverseTransformPosition(Runner.GetActorLocation());
        bSlope=Local.Z-Runner.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()>=Below.Centre.Z+Below.Extent.Z-FootSlack;
    }
    if (bSlope) Into=(Into.GetSafeNormal2D()+FVector::UpVector*Slope).GetSafeNormal();

    const double Depth=(Hit.bStartPenetrating ? double(Hit.PenetrationDepth) : 0.)+Motion.Dot(Into);
    const double Closing=Velocity.Dot(Into);
    const TCHAR* Why=nullptr;
    if (Crushes(Into.Z,Depth,!Move->IsFalling())) Why=TEXT("crushed");
    else if (Hits(Into.Dot(Nose),Closing)) Why=TEXT("hit");
    else if (Depth>.1 && Shove(Runner,*this,Into,Depth)) Why=TEXT("pinned");
    if (Why && !Struck.Contains(&Runner))
    {
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER %s closing=%.0f up=%.2f depth=%.0f driver=%d bot=%d"),Why,Closing,Into.Z,Depth,
            int32(Culprit()!=nullptr),Runner.BotNumber);
        Struck.Add(&Runner,float(Clear));
        Runner.KnockOver((Runner.GetActorLocation()-GetActorLocation()).GetSafeNormal2D());
        return;
    }
    // Carried up the slope: the feet follow the bonnet and the glass instead of catching on the next box.
    if (bSlope) RideOver(Runner,*this,Shapes,FTransform(Facing,Hit.Location+Motion));
}

void AShadyportCharacter::SetBase(FMovementBaseInterfaceData* Base,const FName Bone,bool bNotify)
{
    const bool bCar=Base && Base->IsValid() && Cast<AShadyportCar>(Base->GetMovementBaseObjectOwner());
    Super::SetBase(bCar ? nullptr : Base,bCar ? FName(NAME_None) : Bone,bNotify);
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
    IgnoreCars(*this,true);
    RememberFirstPass(*this);
    // Down where they stand: no throw, no slide. Caught in the air they drop first (TumbleTick holds them on landing).
    auto* Move=GetCharacterMovement();
    const bool bAirborne=Move->IsFalling();
    Move->StopMovementImmediately();
    if (!bAirborne) Move->DisableMovement();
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
    if (auto* Move=GetCharacterMovement(); Move->IsMovingOnGround() || Move->IsSwimming())
    {
        Move->StopMovementImmediately();
        Move->DisableMovement();
    }
    // Out of action: no walking, jumping or crouching until the person is back up.
    ConsumeMovementInputVector();
    bPressedJump=false;
}
