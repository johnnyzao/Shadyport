#include "ShadyportSeats.h"
#include "ShadyportCar.h"
#include "ShadyportPassengerPose.h"
#include "ShadyportCharacter.h"
#include "ShadyportKeys.h"
#include "EngineUtils.h"
#include "Engine/World.h"

namespace
{
    // Only the local player opens the picker, so one per process is enough.
    struct
    {
        TWeakObjectPtr<const AShadyportCharacter> Who;
        TWeakObjectPtr<const AShadyportCar> Car;
        uint8 From=0;
        FVector2D Pointer=FVector2D::ZeroVector;
    } GPicker;
}

bool ShadyportSeats::IsOpen(const AShadyportCharacter& Runner)
{
    // Arriving at another seat closes the picker.
    return GPicker.Who==&Runner && Runner.Ride && GPicker.Car==Runner.Ride.Get() &&
        GPicker.From==Runner.RideSeat && !Runner.Out() && !Runner.bKnocked;
}
FVector2D ShadyportSeats::Pointer() { return GPicker.Pointer; }
int32 ShadyportSeats::Pointed(int32 Count)
{
    for (int32 Seat=0;Seat<Count;++Seat)
        if (Tile(Seat).IsInsideOrOn(GPicker.Pointer)) return Seat;
    return INDEX_NONE;
}
void ShadyportSeats::Close(const AShadyportCharacter& Runner)
{
    if (GPicker.Who==&Runner) GPicker={};
}

int32 AShadyportCar::SeatCount() const { return IsMotorcycle() ? 1 : ShadyportPassengerPose::HasSeat(FleetVariant,2) ? 3 : 2; }
AShadyportCharacter* AShadyportCar::Occupant(int32 Seat) const
{
    for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
        if (It->Ride==this && It->RideSeat==Seat) return *It;
    return nullptr;
}

bool AShadyportCharacter::SeatInput(const FKey& Key)
{
    if (!Ride || Out() || bKnocked) return false;
    const bool bOpen=ShadyportSeats::IsOpen(*this);
    if (ShadyportKeys::Is(EShadyportAction::Swap,Key))
    {
        if (bOpen) ShadyportSeats::Close(*this);
        else
        {
            const FBox2D Own=ShadyportSeats::Tile(RideSeat);
            GPicker={this,Ride.Get(),RideSeat,FVector2D(Own.Max.X-14,Own.GetCenter().Y)};
        }
        return true;
    }
    if (!bOpen) return false;
    if (Key==EKeys::Escape) { ShadyportSeats::Close(*this); return true; }
    const bool bClick=Key==EKeys::LeftMouseButton;
    const int32 Slot=ShadyportKeys::SlotOf(Key);
    if (!bClick && Slot==INDEX_NONE) return false;
    const int32 Seat=bClick ? ShadyportSeats::Pointed(Ride->SeatCount()) : Slot;
    if (Seat>=0 && Seat<Ride->SeatCount() && !Ride->Occupant(Seat)) ServerChangeSeat(uint8(Seat));
    return true;
}
bool AShadyportCharacter::MoveSeatPointer(float DX,float DY)
{
    if (!ShadyportSeats::IsOpen(*this)) return false;
    GPicker.Pointer.X=FMath::Clamp(GPicker.Pointer.X+DX,0.,double(ShadyportSeats::Width));
    GPicker.Pointer.Y=FMath::Clamp(GPicker.Pointer.Y-DY,0.,double(ShadyportSeats::Height(Ride->SeatCount())));
    return true;
}
void AShadyportCharacter::ServerChangeSeat_Implementation(uint8 Seat)
{
    auto* Car=Ride.Get();
    if (!Car || !Car->AllowsOccupant(*this) || Out() || bKnocked || Seat>=Car->SeatCount() || Car->Occupant(Seat)) return;
    const bool bLeavesWheel=Car->Driver==this;
    RideSeat=Seat;
    if (Seat==2) Car->bRearAccessLeft=false; // Moved from inside: the rear seat is on the right.
    // The car rolls on as it does when the driver jumps out.
    if (bLeavesWheel) Car->ReleaseDriver(true);
    if (Seat==0)
    {
        Car->TakeWheel(this);
        Car->Gas=Car->Turn=0;
        Car->Brake=false;
        Car->InputTime=GetWorld()->TimeSeconds;
        Car->ForceNetUpdate();
    }
    ForceNetUpdate();
}
