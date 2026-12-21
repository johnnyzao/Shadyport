#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "Engine/World.h"
#include "ShadyportSideDoors.h"
#include "ShadyportDoorAudio.h"
#include "Components/StaticMeshComponent.h"

void AShadyportCar::UseSideDoor(int32 Seat, const FVector& Position, bool bExit)
{
    if (!HasAuthority() || FleetVariant < 1 || FleetVariant > 7) return;
    const double Y = GetActorTransform().InverseTransformPosition(Position).Y;
    const bool bRight = Y > 0.;
    const bool bRear = Seat >= 2 && FleetVariant >= 3 && FleetVariant <= 5;
    // Front seats use their own door, unless a blocked side sends the exit across the car.
    const bool bAcross = bExit && (Seat == 0 ? Y > 1. : Y < -1.);
    const uint8 Door = Seat < 2 && !bAcross ? uint8(Seat) : uint8((bRear ? 2 : 0) + (bRight ? 1 : 0));
    AnimateSideDoor(Door,bExit,false,false);
}

void AShadyportCar::ExitHold(uint8 Seat,bool Start)
{
    if (FleetVariant<1 || FleetVariant>7) return;
    // Dismount always tries the seat's own side first. The rear seat is on the right.
    const uint8 Door=Seat<2 ? Seat : (FleetVariant>=3 && FleetVariant<=5 ? 3 : 1);
    if (HasAuthority()) AnimateSideDoor(Door,true,Start,!Start);
    else AnimateSideDoor_Implementation(Door,true,Start,!Start);
}

void AShadyportCar::AnimateSideDoor_Implementation(uint8 Door, bool bExit, bool bPreparing, bool bCancel)
{
    if (Door >= 4 || FleetVariant < 1 || FleetVariant > 7 ||
        GetNetMode() == NM_DedicatedServer || !FApp::CanEverRender()) return;
    if (!SideDoorVisual) SideDoorVisual = MakeShared<FShadyportSideDoors>();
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
}

void AShadyportCar::ResetSideDoors()
{
    if (SideDoorVisual) SideDoorVisual->Reset();
    SideDoorVisual.Reset();
    bSideDoorMoving = false;
    for (auto& Motion : SideMotion) Motion = {};
}

void AShadyportCar::TickSideDoors(float Dt)
{
    if (DoorCrumple != Crumple || DoorFolds != SideFolds || DoorPitCount != Pits.Num() || DoorPanes != BrokenPanes)
    {
        SideDoorVisual->Reset();
        DoorCrumple = Crumple;
        DoorFolds = SideFolds;
        DoorPitCount = Pits.Num();
        DoorPanes = BrokenPanes;
    }
    float Degrees[4] = {};
    uint8 Closed = 0;
    bool bMoving = false;
    for (int32 I = 0; I < 4; ++I)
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
        if (!Motion.bActive) Closed |= 1 << I;
    }
    SideDoorVisual->Update(FleetVariant, Degrees, Body.Get(), nullptr, FleetParts);
    for (int32 I = 0; I < 4; ++I)
    {
        if (!(Closed & (1 << I))) continue;
        const FVector Latch(I >= 2 ? -100. : -25., (I & 1 ? 1. : -1.) * CollisionExtent().Y, 0.);
        ShadyportDoorAudio::Play(GetWorld(), GetActorTransform().TransformPosition(Latch));
    }
    bSideDoorMoving = bMoving;
}
