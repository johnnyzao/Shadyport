#include "ShadyportCar.h"
#include "ShadyportSideDoors.h"
#include "ShadyportDoorAudio.h"
#include "Components/StaticMeshComponent.h"

void AShadyportCar::UseSideDoor(int32 Seat, const FVector& Position, bool bExit)
{
    if (!HasAuthority() || FleetVariant < 1 || FleetVariant > 7) return;
    const bool bRight = GetActorTransform().InverseTransformPosition(Position).Y > 0.;
    const bool bRear = Seat >= 2 && FleetVariant >= 3 && FleetVariant <= 5;
    const uint8 Door = Seat < 2 ? uint8(Seat) : uint8((bRear ? 2 : 0) + (bRight ? 1 : 0));
    AnimateSideDoor(Door, bExit);
}

void AShadyportCar::AnimateSideDoor_Implementation(uint8 Door, bool bExit)
{
    if (Door >= 4 || FleetVariant < 1 || FleetVariant > 7 ||
        GetNetMode() == NM_DedicatedServer || !FApp::CanEverRender()) return;
    if (!SideDoorVisual) SideDoorVisual = MakeShared<FShadyportSideDoors>();
    auto& Motion = SideMotion[Door];
    Motion.Age = 0.f;
    Motion.Initial = Motion.Angle;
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
        Motion.Age += Dt;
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
    SideDoorVisual->Update(FleetVariant, Degrees, Body.Get(), Lenses.Get(), FleetParts);
    for (int32 I = 0; I < 4; ++I)
    {
        if (!(Closed & (1 << I))) continue;
        const FVector Latch(I >= 2 ? -100. : -25., (I & 1 ? 1. : -1.) * CollisionExtent().Y, 0.);
        ShadyportDoorAudio::Play(GetWorld(), GetActorTransform().TransformPosition(Latch));
    }
    bSideDoorMoving = bMoving;
}
