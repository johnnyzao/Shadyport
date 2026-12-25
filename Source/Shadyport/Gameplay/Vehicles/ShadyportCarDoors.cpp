#include "ShadyportCar.h"
#include "ShadyportArc.h"
#include "ShadyportCharacter.h"
#include "Engine/World.h"
#include "ShadyportDoorAudio.h"
#include "Components/StaticMeshComponent.h"

void AShadyportCar::UseSideDoor(int32 Seat, const FVector& Position, bool bExit)
{
    if (!HasAuthority() || !(bExit ? IsFourWheeled(FleetVariant) : HasScissorDoors(FleetVariant))) return;
    const double Y = GetActorTransform().InverseTransformPosition(Position).Y;
    const bool bRight = FMath::Abs(Y) <= 1. ? Seat != 0 : Y > 0.;
    // Front seats use their own door, unless a blocked side sends the exit across the car.
    const bool bAcross = bExit && (Seat == 0 ? Y > 1. : Y < -1.);
    const uint8 Door = Seat < 2 && !bAcross ? uint8(Seat) : uint8(bRight ? 1 : 0);
    AnimateSideDoor(Door,bExit,false,false);
}

void AShadyportCar::ExitHold(uint8 Seat,bool Start)
{
    if (!HasScissorDoors(FleetVariant)) return;
    // Dismount always tries the seat's own side first.
    const uint8 Door=Seat<2 ? Seat : 1;
    if (HasAuthority()) AnimateSideDoor(Door,true,Start,!Start);
    else AnimateSideDoor_Implementation(Door,true,Start,!Start);
}

void AShadyportCar::AnimateSideDoor_Implementation(uint8 Door, bool bExit, bool bPreparing, bool bCancel)
{
    if (Door >= 2 || GetNetMode() == NM_DedicatedServer || !FApp::CanEverRender()) return;
    // Signal the drop at the exit site, before the empty car can coast out of earshot.
    // The reliable event also reaches observers who missed the occupied seat.
    if (bExit && !bPreparing && !bCancel) SoundSideDoor(Door == 1, false);
    if (!HasScissorDoors(FleetVariant)) return;
    auto& Motion = SideMotion[Door];
    if ((bPreparing && Motion.Preparing) || (bCancel && !Motion.Preparing)) return;
    Motion.Preparing=bPreparing;
    Motion.Cancelling=bCancel;
    Motion.Started=GetWorld()->GetTimeSeconds();
    Motion.Age = 0.f;
    Motion.Initial = bExit && !bPreparing && !bCancel ? 30.f : Motion.Angle;
    Motion.Angle = Motion.Initial;
    Motion.bExit = bExit;
    Motion.bActive = true;
    bSideDoorMoving = true;
    // Only from shut. A door already open, held for the exit, makes no second sound.
    if (!bCancel && Motion.Initial < 1.f) SoundSideDoor(Door == 1, true);
}

void AShadyportCar::SoundSideDoor(bool bRight, bool bOpening)
{
    if (GetNetMode() == NM_DedicatedServer) return;
    const FVector Latch(-25., (bRight ? 1. : -1.) * CollisionExtent().Y, 0.);
    const FVector At = GetActorTransform().TransformPosition(Latch);
    FShadyportArc::Emit(*this, EShadyportCue::Door, At, ShadyportDoorAudio::Reach(bOpening));
    ShadyportDoorAudio::Play(GetWorld(), At, bOpening);
}

void AShadyportCar::ResetSideDoors()
{
    bSideDoorMoving = false;
    for (auto& Motion : SideMotion) Motion = {};
}

void AShadyportCar::TickSideDoors(float Dt)
{
    float Degrees[2] = {};
    uint8 Closed = 0;
    bool bMoving = false;
    for (int32 I = 0; I < 2; ++I)
    {
        auto& Motion = SideMotion[I];
        if (!Motion.bActive) continue;
        if (Motion.Preparing)
        {
            const double Elapsed=GetWorld()->GetTimeSeconds()-Motion.Started;
            const float T=FMath::Clamp(float(Elapsed/AShadyportCharacter::CarHoldSeconds),0.f,1.f);
            Degrees[I]=Motion.Angle=FMath::Lerp(Motion.Initial,30.f,T*T*(3.f-2.f*T));
            bMoving=true;
            // A disconnected rider must never leave the door hanging open.
            if (Elapsed>AShadyportCharacter::CarHoldSeconds+1.)
                AnimateSideDoor_Implementation(I,true,false,true);
            continue;
        }
        Motion.Age += Dt;
        if (Motion.Cancelling)
        {
            const float T=FMath::Clamp(Motion.Age/.22f,0.f,1.f);
            Degrees[I]=Motion.Angle=Motion.Initial*(1.f-T*T*(3.f-2.f*T));
            Motion.bActive=T<1.f;
            bMoving|=Motion.bActive;
            continue;
        }
        const float Open = (Motion.bExit ? .165f : .200f) * (1.f - Motion.Initial / 30.f);
        const float Hold = Motion.bExit ? .095f : .055f;
        const float Close = Motion.bExit ? .335f : .295f;
        const float U = FMath::Clamp((Motion.Age - Open - Hold) / Close, 0.f, 1.f);
        Motion.Angle = Motion.Age < Open
            ? 30.f - (30.f - Motion.Initial) * FMath::Cube(1.f - Motion.Age / Open)
            : 30.f * (1.f - FMath::Pow(U, 1.85f));
        Degrees[I] = Motion.Angle;
        Motion.bActive = U < 1.f;
        bMoving |= Motion.bActive;
        if (!Motion.bActive && !Motion.bExit) Closed |= 1 << I;
    }
    // The leaves are split at the front pillars. Their outward cant grows with the lift.
    if (FleetParts.Num() == 8)
        for (int32 I = 0; I < 2; ++I)
        {
            const double Lift = FMath::Clamp(Degrees[I], 0.f, 30.f);
            FleetParts[6 + I]->SetRelativeRotation(FRotator(-Lift, (I ? -1. : 1.) * Lift * 12. / 56., 0));
        }
    for (int32 I = 0; I < 2; ++I)
    {
        if (Closed & (1 << I)) SoundSideDoor(I == 1, false);
    }
    bSideDoorMoving = bMoving;
}
