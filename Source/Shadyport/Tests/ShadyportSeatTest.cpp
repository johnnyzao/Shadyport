#include "Misc/DelayedAutoRegister.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportSeats.h"
#include "Heists/HouseRules.h"
#include "ShadyportBlock.h"
#include "ShadyportInteraction.h"
#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportPlayerState.h"
#include "ShadyportTradeRules.h"
#include "ShadyportFieldInventoryUI.h"
#include "ShadyportKeys.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

// The rounds in the hand's weapon, for the reload in a seat.
struct FShadyportSeatTest
{
    static void Empty(AShadyportCharacter& Runner)
    {
        (Runner.bCompact ? Runner.SpareCharge : Runner.Charge)=0;
        Runner.EquipUntil=0;
        Runner.ForceNetUpdate();
    }
};

// -ShadyportSeatTest on a listen server and one client (Tests/seats_network.py).
// The client only presses keys. The host checks who really holds each seat.
namespace
{
    int32 Stage=0;
    double Since=0;
    TWeakObjectPtr<AShadyportCar> Car;

    void Verdict(bool bOk,const TCHAR* What,const AShadyportCharacter& Guest)
    {
        UE_LOG(LogTemp,Display,TEXT("SEAT_TEST %s %s seat=%d riding=%d driver=%s"),bOk ? TEXT("ok") : TEXT("FAIL"),What,
            int32(Guest.RideSeat),int32(Guest.Ride!=nullptr),Guest.Ride ? *GetNameSafe(Guest.Ride->Driver) : TEXT("-"));
    }

    void Host(UWorld& World,AShadyportCharacter& Me,double Now)
    {
        AShadyportCharacter* Guest=nullptr;
        for (TActorIterator<AShadyportCharacter> It(&World);It;++It)
            if (*It!=&Me && !It->IsBot() && Cast<APlayerController>(It->GetController())) Guest=*It;
        if (!Guest) return;
        for (auto* Runner:{&Me,Guest}) { Runner->HP=100; Runner->ShieldUntil=Runner->Clock()+60; }
        const double Age=Now-Since;
        const auto Next=[&]{ ++Stage; Since=Now; };
        const bool bGuestDrives=Car.IsValid() && Guest->Ride==Car.Get() && Car->Driver==Guest && Guest->RideSeat==0;
        // Each request gets a deadline. A state that must not change gets a fixed wait.
        const auto Expect=[&](bool bOk,const TCHAR* What)
        {
            if (!bOk && Age<12) return false;
            Verdict(bOk,What,*Guest);
            Next();
            return bOk;
        };
        switch (Stage)
        {
        case 0:
            if (!Since) Since=Now;
            if (Now-Since<6) return;
            Car=World.SpawnActor<AShadyportCar>(FVector(Me.GetActorLocation().X,Me.GetActorLocation().Y+500,73),FRotator::ZeroRotator);
            if (!Car.IsValid()) { UE_LOG(LogTemp,Display,TEXT("SEAT_TEST FAIL spawn")); Stage=99; return; }
            Car->bEast=Me.East();
            Me.Ride=Car.Get(); Me.RideSeat=0; Car->Driver=&Me;
            Guest->Ride=Car.Get(); Guest->RideSeat=1;
            Next();
            return;
        case 1:
            if (Age<2) return;
            Me.Dismount(false,FRotator::ZeroRotator);
            UE_LOG(LogTemp,Display,TEXT("SEAT_TEST %s driver_left"),Me.Ride ? TEXT("FAIL") : TEXT("ok"));
            Next();
            return;
        case 2:
            if (Age<3) return;
            Verdict(Guest->Ride==Car.Get() && Guest->RideSeat==1 && !Car->Driver,TEXT("passenger_stays"),*Guest);
            Next();
            return;
        case 3:
            Expect(bGuestDrives,TEXT("key_takes_wheel"));
            return;
        case 4:
            Expect(Guest->RideSeat==2 && !Car->Driver,TEXT("key_goes_back"));
            return;
        case 5:
            Me.SetActorLocation(Car->GetActorLocation()+FVector(0,-210,25),false,nullptr,ETeleportType::TeleportPhysics);
            Me.UseCar();
            Verdict(Me.Ride==Car.Get() && Me.RideSeat==0 && Car->Driver==&Me,TEXT("outsider_gets_first_free"),*Guest);
            Me.ServerDrive_Implementation(1,0,false,0);
            Verdict(Car->Gas==0 && FMath::IsNearlyEqual(Car->DriveReadyAt-Now,1.5,.01),TEXT("ignition_forward"),*Guest);
            Me.ServerDrive_Implementation(-1,1,true,0);
            Verdict(Car->Gas==0 && Car->Turn==1 && Car->Brake,TEXT("ignition_reverse"),*Guest);
            Me.ServerDrive_Implementation(0,0,false,0);
            // Straight to the server, as a modified client would ask.
            Guest->ServerChangeSeat_Implementation(0);
            Guest->ServerChangeSeat_Implementation(3);
            Verdict(Guest->RideSeat==2 && Car->Driver==&Me,TEXT("taken_seat_refused"),*Guest);
            Next();
            return;
        case 6:
            if (Age<1.5) return;
            // The client now sees the host at the wheel and moves beside them with the mouse.
            if (!Expect(Guest->RideSeat==1 && Car->Driver==&Me,TEXT("click_moves"))) return;
            Me.ServerDrive_Implementation(1,0,false,0);
            Verdict(Car->Gas==1,TEXT("ignition_ready"),*Guest);
            Me.ServerDrive_Implementation(0,0,false,0);
            Car->Speed=900;
            Me.ServerChangeSeat_Implementation(2);
            Verdict(Me.RideSeat==2 && !Car->Driver && Car->Speed==900,TEXT("driver_moves_while_rolling"),*Guest);
            return;
        case 7:
            if (Age<2) return;
            Verdict(!Car->Driver && Guest->RideSeat==1,TEXT("empty_wheel_stays_empty"),*Guest);
            Next();
            return;
        case 8:
        case 10:
        {
            const int32 Variant=Stage==8 ? 8 : 9;
            auto* Bike=World.SpawnActor<AShadyportCar>(Guest->GetActorLocation()+
                FVector(0,Stage==8 ? 450 : -450,0),FRotator::ZeroRotator);
            if (!Bike || !Bike->SelectFleetCar(Variant) || !Bike->IsMotorcycle())
            {
                UE_LOG(LogTemp,Display,TEXT("SEAT_TEST FAIL spawn bike"));
                Stage=99;
                return;
            }
            Car=Bike;
            Me.Ride=Bike;
            Me.RideSeat=0;
            Bike->TakeWheel(&Me);
            Me.ServerDrive_Implementation(1,0,false,0);
            Verdict(Bike->Gas==0 && FMath::IsNearlyEqual(Bike->DriveReadyAt-Now,1.2,.01),
                Stage==8 ? TEXT("wind_start") : TEXT("spark_start"),*Guest);
            Next();
            return;
        }
        case 9:
        case 11:
            if (Age<1.21) return;
            Me.ServerDrive_Implementation(1,0,false,0);
            Verdict(Car->Gas==1,Stage==9 ? TEXT("wind_ready") : TEXT("spark_ready"),*Guest);
            Me.ServerDrive_Implementation(0,0,false,0);
            Next();
            return;
        case 12:
            // The guest still sits in the first car and presses the reload key when the weapon is empty.
            if (Age<1) return;
            Guest->Utility=0;
            FShadyportSeatTest::Empty(*Guest);
            Next();
            return;
        case 13:
            Expect(Guest->Ride && Guest->ReloadUntil>Guest->Clock(),TEXT("seat_reload_starts"));
            return;
        case 14:
            Expect(Guest->Ride && Guest->Ammo()>0,TEXT("seat_reload_fills"));
            return;
        case 15:
            // The fixture gets its two weapons and the real hotbar. The guest then presses the number of the pistol
            // with a reload running.
            CastChecked<AShadyportPlayerController>(Guest->GetController())->bHasBase=true;
            CastChecked<AShadyportPlayerController>(Guest->GetController())->FieldTick(*Guest);
            Guest->SelectDesign(uint8(Guest->PrimaryDesign));
            Guest->ReloadUntil=Guest->Clock()+30;
            Next();
            return;
        case 16:
            Expect(Guest->bCompact && !Guest->ReloadUntil && Guest->Ride && Guest->RideSeat==1,TEXT("seat_number_takes_pistol"));
            return;
        case 17:
            Expect(!Guest->bCompact && Guest->Ride && Guest->RideSeat==1,TEXT("seat_number_takes_rifle"));
            return;
        case 18:
        {
            using namespace ShadyportTrade;
            auto* PC=CastChecked<AShadyportPlayerController>(Guest->GetController());
            auto* Seat=Guest->Ride.Get();
            const auto Takes=[&](int32 Id)
            {
                PC->InterruptUse(*Guest);
                PC->StartUse(*Guest,Id);
                PC->TradeTick(Guest);
                return PC->Applying==Id && Guest->Consuming==Id;
            };
            Guest->HP=50;
            Guest->Armor=0;
            Guest->PlateVest=Harbor;
            Seat->Integrity=60;
            for (const float Speed:{0.f,900.f})
            {
                Seat->Speed=Speed;
                for (const int32 Id:{int32(MedicKit),int32(Cocaine),int32(Plate),int32(Pills),Adrenaline,Regenerator})
                    if (!Takes(Id))
                    {
                        UE_LOG(LogTemp,Display,TEXT("SEAT_TEST FAIL seat_supply id=%d speed=%.0f"),Id,Speed);
                        Stage=99;
                    }
            }
            const bool bMoving=Takes(RepairKit);
            Seat->Speed=0;
            const bool bStopped=Takes(RepairKit);
            Verdict(!bMoving && !bStopped,TEXT("seat_refuses_repair_kit"),*Guest);
            const bool bTaking=Takes(MedicKit);
            Guest->HP-=20;
            PC->TradeTick(Guest);
            Verdict(bTaking && !PC->Applying && !Guest->Consuming && !Guest->ConsumeEnd,TEXT("seat_damage_interrupts"),*Guest);
            if (Stage!=99) Verdict(true,TEXT("seat_supplies"),*Guest);
            if (Stage!=99) Next();
            return;
        }
        case 19:
            // Leaves the guest time to see the item go back to the bar.
            if (Age<3) return;
            UE_LOG(LogTemp,Display,TEXT("SEAT_TEST done"));
            Stage=99;
            return;
        default: return;
        }
    }

    void Guest(UWorld& World,AShadyportPlayerController& PC,AShadyportCharacter& Me,double Now)
    {
        if (!Me.Ride || !World.GetGameViewport()) { Since=Now; return; }
        const auto Tap=[&](const FKey& Key)
        {
            for (const auto Event:{IE_Pressed,IE_Released})
                PC.InputKey(FInputKeyEventArgs(World.GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                    Key,Event,Event==IE_Pressed ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
        };
        const double Age=Now-Since;
        const auto Next=[&]{ ++Stage; Since=Now; };
        const bool bEmptyWheel=!Me.Ride->Occupant(0);
        switch (Stage)
        {
        case 0:
            if (!bEmptyWheel) { Since=Now; return; }
            if (Age<4) return;
            UE_LOG(LogTemp,Display,TEXT("SEAT_CLIENT %s number_needs_picker"),Me.RideSeat==1 ? TEXT("ok") : TEXT("FAIL"));
            Tap(ShadyportKeys::Get(EShadyportAction::Slot1));
            Next();
            return;
        case 1:
            if (Age<1) return;
            if (Me.RideSeat!=1) UE_LOG(LogTemp,Display,TEXT("SEAT_CLIENT FAIL number moved without the picker"));
            Tap(ShadyportKeys::Get(EShadyportAction::Swap));
            UE_LOG(LogTemp,Display,TEXT("SEAT_CLIENT %s picker_opens"),ShadyportSeats::IsOpen(Me) ? TEXT("ok") : TEXT("FAIL"));
            // Real mouse counts through the same path as the player's mouse.
            PC.InputKey(FInputKeyEventArgs(World.GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                EKeys::MouseX,-165.f*.12f/Me.Sensitivity,World.GetDeltaSeconds(),1,FPlatformTime::Cycles64()));
            Next();
            return;
        case 2:
            if (Age<.5) return;
            UE_LOG(LogTemp,Display,TEXT("SEAT_CLIENT %s pointer_speed x=%.1f"),ShadyportSeats::Pointed(3)==0 ? TEXT("ok") : TEXT("FAIL"),ShadyportSeats::Pointer().X);
            {
                FString Shot;
                if (FParse::Value(FCommandLine::Get(),TEXT("SeatShot="),Shot)) FScreenshotRequest::RequestScreenshot(Shot,true,false);
            }
            Next();
            return;
        case 3:
            if (Age<1.5) return;
            Tap(ShadyportKeys::Get(EShadyportAction::Slot1));
            Next();
            return;
        case 4:
            if (Me.RideSeat!=0 || Age<2) return;
            UE_LOG(LogTemp,Display,TEXT("SEAT_CLIENT %s picker_closes"),ShadyportSeats::IsOpen(Me) ? TEXT("FAIL") : TEXT("ok"));
            Tap(ShadyportKeys::Get(EShadyportAction::Swap));
            Tap(ShadyportKeys::Get(EShadyportAction::Slot3));
            Next();
            return;
        case 5:
            if (Me.RideSeat!=2 || bEmptyWheel || Age<1) return;
            Tap(ShadyportKeys::Get(EShadyportAction::Swap));
            // The wheel is taken: that click must do nothing.
            Me.MoveSeatPointer(-165,82);
            Tap(EKeys::LeftMouseButton);
            Me.MoveSeatPointer(165,0);
            Next();
            return;
        case 6:
            if (Age<.5) return;
            {
                FString Shot;
                if (FParse::Value(FCommandLine::Get(),TEXT("SeatShot="),Shot)) FScreenshotRequest::RequestScreenshot(Shot.Replace(TEXT(".png"),TEXT("-ocupado.png")),true,false);
            }
            Next();
            return;
        case 7:
            if (Age<1.5) return;
            UE_LOG(LogTemp,Display,TEXT("SEAT_CLIENT %s taken_click_ignored"),Me.RideSeat==2 ? TEXT("ok") : TEXT("FAIL"));
            Tap(EKeys::LeftMouseButton);
            Next();
            return;
        case 8:
            if (Me.Ammo()>0 || Age<1) return;
            Tap(ShadyportKeys::Get(EShadyportAction::Reload));
            Next();
            return;
        case 9:
            if (!PC.FieldReady() || Me.bCompact || Me.ReloadUntil<Me.Clock()+15 || Age<1) return;
            UE_LOG(LogTemp,Display,TEXT("SEAT_CLIENT %s bar_marks_rifle"),PC.FieldView().ActiveSlot==0 ? TEXT("ok") : TEXT("FAIL"));
            Tap(ShadyportKeys::Get(EShadyportAction::Slot2));
            Next();
            return;
        case 10:
            if (!Me.bCompact || Age<1) return;
            UE_LOG(LogTemp,Display,TEXT("SEAT_CLIENT %s bar_marks_pistol"),PC.FieldView().ActiveSlot==1 ? TEXT("ok") : TEXT("FAIL"));
            Tap(ShadyportKeys::Get(EShadyportAction::Slot1));
            Next();
            return;
        case 11:
            if (PC.InterruptedKind!=ShadyportTrade::MedicKit || Now-PC.InterruptedAt>.5) return;
            UE_LOG(LogTemp,Display,TEXT("SEAT_CLIENT %s bar_shows_interruption"),PC.FieldView().ReturnProgress>=0 ? TEXT("ok") : TEXT("FAIL"));
            Next();
            return;
        default: return;
        }
    }

    // Two Tartan Mulligans. The guest owns the neighbour. The target hull is closer in both layouts.
    void AimPair(UWorld& World,AShadyportPlayerController& PC,AShadyportCharacter& Me,double Now)
    {
        static TWeakObjectPtr<AShadyportCar> Closer;
        const bool CityReturn=FParse::Param(FCommandLine::Get(),TEXT("GarageReturnPair"));
        if (CityReturn && World.GetNetMode()==NM_Client) return;
        const FVector Spot=FShadyportBlock::Origin+FVector(2094,8175,73);
        const FVector Behind=Spot+FVector(-343,110,28),Beside=Spot+FVector(20,-195,28);
        const FVector RearNeighbour=Spot+FVector(0,310,0),SideNeighbour=Spot+FVector(0,-450,0);
        const auto Next=[&]{ ++Stage; Since=Now; };
        if (Stage==99) return;
        if (!Since) Since=Now;
        const double Age=Now-Since;
        if (World.GetNetMode()!=NM_Client)
        {
            if (Stage>=6)
            {
                if (Stage==6)
                {
                    if (Closer.IsValid() && Closer->GetOwner() && Age<30.) return;
                    if (!Closer.IsValid() || !Closer->HasRemainingRiders())
                    {
                        UE_LOG(LogTemp,Display,TEXT("SEAT_TEST FAIL owner_departure"));
                        UE_LOG(LogTemp,Display,TEXT("SEAT_TEST done"));
                        Stage=99;
                        return;
                    }
                    Next();
                }
                else if (Stage==7 && Age>1.)
                {
                    Me.ServerDrive_Implementation(0,1,false,0);
                    Verdict(Closer.IsValid() && Me.Ride==Closer.Get() && Closer->Driver==&Me &&
                        Closer->Turn==1 && !Me.SquadId(),TEXT("owner_departure"),Me);
                    if (CityReturn)
                    {
                        Stage=9;
                        Since=Now;
                        return;
                    }
                    Me.Dismount(true);
                    Next();
                }
                else if (Stage==8 && Age>2.)
                {
                    Verdict(Closer.IsValid() && !Me.Ride && Closer->AllowsStorage(Me) &&
                        !Closer->RetireDelivery(),TEXT("borrowed_parked"),Me);
                    if (Closer.IsValid())
                    {
                        Me.TeleportTo(SideNeighbour+FVector(0,-195,28),FRotator(0,90,0));
                        Me.ServerUseVehicle_Implementation(Closer.Get(),FRotator::ZeroRotator);
                    }
                    Verdict(Closer.IsValid() && Me.Ride==Closer.Get() && Closer->Driver==&Me,TEXT("borrowed_reentry"),Me);
                    Next();
                }
                else if (Stage==9)
                {
                    auto* Buyer=Closer.IsValid() ? Cast<AShadyportPlayerController>(Closer->GetOwner()) : nullptr;
                    if (!Buyer && Age<300.) return;
                    int32 Owned=0;
                    for (TActorIterator<AShadyportCar> It(&World);It;++It)
                        if (Buyer && It->GetOwner()==Buyer) ++Owned;
                    Verdict(Buyer && Buyer!=&PC && Owned==1 && Buyer->GarageVehicle.Get()==Closer.Get() &&
                        Closer->FleetIndex()==AShadyportCar::DefaultCar,
                        TEXT("same_vehicle"),Me);
                    Me.ServerDrive_Implementation(0,-1,false,0);
                    Verdict(Closer.IsValid() && Me.Ride==Closer.Get() && Closer->Driver==&Me && Closer->Turn==-1,
                        TEXT("uninterrupted_driver"),Me);
                    if (Buyer) Buyer->ClientTravel(TEXT("/Game/Shadyport/Maps/Menu?Base"),TRAVEL_Absolute);
                    Next();
                }
                else if (Stage==10 && Age>1.)
                {
                    if (Closer.IsValid() && Closer->GetOwner() && Age<20.) return;
                    World.GetAuthGameMode<AShadyportGameMode>()->LeavePlay(&PC);
                    Next();
                }
                else if (Stage==11 && Age>1.)
                {
                    Verdict(!Closer.IsValid() && !Me.Ride,TEXT("borrower_return"),Me);
                    UE_LOG(LogTemp,Display,TEXT("SEAT_TEST done"));
                    Stage=99;
                }
                return;
            }
            AShadyportCharacter* Guest=nullptr;
            for (TActorIterator<AShadyportCharacter> It(&World);It;++It)
                if (*It!=&Me && !It->IsBot() && Cast<APlayerController>(It->GetController())) Guest=*It;
            if (!Guest) { Since=Now; return; }
            Guest->ShieldUntil=Guest->Clock()+60;
            auto* HostState=Me.GetPlayerState<AShadyportPlayerState>();
            auto* GuestState=Guest->GetPlayerState<AShadyportPlayerState>();
            if (!HostState || !GuestState || CastChecked<AShadyportPlayerController>(Guest->GetController())->GarageAccount.IsEmpty()) return;
            if (CityReturn)
            {
                auto* Buyer=CastChecked<AShadyportPlayerController>(Guest->GetController());
                if (!Buyer->GarageVehicle.IsValid() || Age<5.) return;
                Closer=Buyer->GarageVehicle;
                HostState->Squad=GuestState->Squad=702;
                Me.Ride=Closer.Get();
                Me.RideSeat=0;
                Closer->TakeWheel(&Me);
                Buyer->ClientTravel(TEXT("/Game/Shadyport/Maps/Menu?Base"),TRAVEL_Absolute);
                Stage=6;
                Since=Now;
                return;
            }
            if (Stage==0)
            {
                if (Age<6) return;
                const auto Spawn=[&](FVector Point)
                {
                    auto* Vehicle=World.SpawnActor<AShadyportCar>(Point,FRotator::ZeroRotator);
                    if (Vehicle)
                    {
                        Vehicle->SetGarageHome(Point);
                        Vehicle->Park();
                        Vehicle->bEast=Guest->East();
                        Vehicle->SelectFleetCar(AShadyportCar::DefaultCar);
                    }
                    return Vehicle;
                };
                // A network TestZone guest has no saved base. Give the fixture an empty
                // in-memory profile so the normal inventory RPCs are available.
                auto* GuestPC=CastChecked<AShadyportPlayerController>(Guest->GetController());
                GuestPC->bHasBase=true;
                GuestPC->FieldTick(*Guest);
                Car=Spawn(Spot);
                Closer=Spawn(RearNeighbour);
                if (!Car.IsValid() || !Closer.IsValid()) { UE_LOG(LogTemp,Display,TEXT("SEAT_TEST FAIL spawn")); Stage=99; return; }
                Closer->SetOwner(Guest->GetController());
                Guest->TeleportTo(Behind,FRotator::ZeroRotator);
                Car->SetOwner(Me.GetController());
                for (int32 Model : AShadyportCar::GarageCars)
                {
                    const bool Passed=Car->SelectFleetCar(Model) && Car->AllowsOccupant(Me) &&
                        Car->AllowsStorage(Me) && !Car->AllowsOccupant(*Guest) && !Car->AllowsStorage(*Guest);
                    Verdict(Passed,*FString::Printf(TEXT("locked_model_%d"),Model),*Guest);
                    HostState->Squad=GuestState->Squad=701;
                    Verdict(Car->AllowsOccupant(*Guest) && Car->AllowsStorage(*Guest),
                        *FString::Printf(TEXT("squad_model_%d"),Model),*Guest);
                    HostState->Squad=GuestState->Squad=0;
                }
                Car->SelectFleetCar(AShadyportCar::DefaultCar);
                HostState->Squad=GuestState->Squad=701;
                Guest->ServerHatch_Implementation(Car.Get());
                Verdict(Car->bOpen && !GuestPC->FieldCarries(BayHeists::PickKind),TEXT("squad_hatch"),*Guest);
                Guest->ServerHatch_Implementation(Car.Get());
                HostState->Squad=GuestState->Squad=0;
                Verdict(Closer->AllowsOccupant(*Guest) && Closer->AllowsStorage(*Guest),TEXT("owner_access"),*Guest);
                Guest->ServerHatch_Implementation(Car.Get());
                Verdict(!Car->bOpen && Car->CanAccessBoot(*Guest),TEXT("locked_hatch"),*Guest);
                GuestPC->ServerFieldAccess_Implementation(0,uint8(ShadyportFieldInventoryUI::EMode::Vehicle),Car.Get());
                Verdict(!Car->bOpen && GuestPC->GrantHeistItem(BayHeists::PickKind),TEXT("locked_inventory"),*Guest);
                Next();
            }
            else if (Age>60 || Closer->Driver || Closer->bOpen)
            {
                UE_LOG(LogTemp,Display,TEXT("SEAT_TEST FAIL stage=%d guest=%s wrong_boot=%d wrong_driver=%d"),Stage,
                    *(Guest->GetActorLocation()-Spot).ToString(),int(Closer->bOpen),int(Closer->Driver!=nullptr));
                UE_LOG(LogTemp,Display,TEXT("SEAT_TEST done"));
                Stage=99;
            }
            else if (Stage==1 && Car->bOpen)
            {
                Verdict(!Guest->Ride && Guest->GetDistanceTo(Closer.Get())>Guest->GetDistanceTo(Car.Get()) &&
                    FVector::Dist(Guest->GetActorLocation(),Closer->Boot())>FVector::Dist(Guest->GetActorLocation(),Car->Boot()),
                    TEXT("target_boot"),*Guest);
                Next();
            }
            else if (Stage==2 && !Car->bOpen)
            {
                Guest->TeleportTo(Beside,FRotator(0,90,0));
                bool AllDenied=true;
                for (int32 Model : AShadyportCar::GarageCars)
                {
                    const bool Selected=Car->SelectFleetCar(Model);
                    Guest->ServerUseVehicle_Implementation(Car.Get(),FRotator::ZeroRotator);
                    AllDenied &= Selected && Car->AllowsStorage(*Guest) && !Car->AllowsOccupant(*Guest) &&
                        !Guest->Ride && !Car->Driver;
                    if (Guest->Ride) break;
                }
                Verdict(AllDenied && Car->SelectFleetCar(AShadyportCar::DefaultCar),TEXT("pick_no_entry"),*Guest);
                Guest->Ride=Car.Get();
                Guest->RideSeat=1;
                Guest->ServerChangeSeat_Implementation(0);
                Verdict(Guest->RideSeat==1 && !Car->Driver,TEXT("private_wheel"),*Guest);
                Guest->Ride=nullptr;
                Guest->RideSeat=0;
                HostState->Squad=GuestState->Squad=701;
                Me.Ride=Car.Get();
                Me.RideSeat=0;
                Car->TakeWheel(&Me);
                Guest->ServerUseVehicle_Implementation(Car.Get(),FRotator::ZeroRotator);
                Verdict(Guest->Ride==Car.Get() && Guest->RideSeat==1 && Car->Driver==&Me,TEXT("squad_passenger"),*Guest);
                Me.Ride=nullptr;
                Car->ReleaseDriver(false);
                Guest->ServerChangeSeat_Implementation(0);
                Guest->ServerDrive_Implementation(0,1,false,0);
                Verdict(Car->Driver==Guest && Car->Turn==1,TEXT("squad_driver"),*Guest);
                World.GetAuthGameMode<AShadyportGameMode>()->LeaveSquad(GuestState);
                Next();
            }
            else if (Stage==3 && Age>.5)
            {
                Verdict(!Guest->Ride && !Car->Driver && !Car->AllowsOccupant(*Guest),TEXT("squad_left"),*Guest);
                Closer->SetGarageHome(SideNeighbour);
                Closer->Park();
                Guest->TeleportTo(Beside,FRotator(0,90,0));
                Car->SetOwner(nullptr);
                Next();
            }
            else if (Stage==4 && Guest->Ride)
            {
                Verdict(Guest->Ride==Car.Get() && Car->Driver==Guest && !Car->bOpen,TEXT("target_driver"),*Guest);
                Next();
            }
            else if (Stage==5 && Age>3)
            {
                HostState->Squad=GuestState->Squad=702;
                Me.Ride=Closer.Get();
                Me.RideSeat=0;
                Closer->TakeWheel(&Me);
                CastChecked<APlayerController>(Guest->GetController())->ClientTravel(
                    TEXT("/Game/Shadyport/Maps/Menu?Base"),TRAVEL_Absolute);
                Next();
            }
            return;
        }
        static double LastReport=0;
        if (Now-LastReport>3.)
        {
            LastReport=Now;
            UE_LOG(LogTemp,Display,TEXT("SEAT_CLIENT waiting stage=%d pos=%s ready=%d cars=%d,%d owner=%d inventory=%d"),Stage,
                *(Me.GetActorLocation()-Spot).ToString(),int(PC.FieldReady()),int(Car.IsValid()),int(Closer.IsValid()),
                int(Closer.IsValid() && Closer->GetOwner()==&PC),int(PC.FieldOpen()));
        }
        if (!World.GetGameViewport() || !PC.FieldReady()) return;
        const auto Tap=[&](FKey Key)
        {
            for (const auto Event:{IE_Pressed,IE_Released})
                PC.InputKey(FInputKeyEventArgs(World.GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                    Key,Event,Event==IE_Pressed ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
        };
        if (Stage==0 || Stage==3)
        {
            const bool Boot=Stage==0;
            if (FVector::Dist2D(Me.GetActorLocation(),Boot ? Behind : Beside)>12.) return;
            for (TActorIterator<AShadyportCar> It(&World);It;++It)
            {
                if (FVector::Dist2D(It->GetActorLocation(),Spot)<10.) Car=*It;
                if (FVector::Dist2D(It->GetActorLocation(),Boot ? RearNeighbour : SideNeighbour)<10.) Closer=*It;
            }
            if (!Car.IsValid() || !Closer.IsValid() || Closer->GetOwner()!=&PC ||
                FVector::Dist2D(Closer->GetActorLocation(),Boot ? RearNeighbour : SideNeighbour)>10.) return;
            PC.SetControlRotation(Boot ? FRotator(-46,-56,0) : FRotator(0,90,0));
            Next();
        }
        else if ((Stage==1 || Stage==4) && Age>1.)
        {
            const FShadyportInteractionRay Ray(Me);
            const bool Rear=Stage==1;
            bool SelectedBoot=false;
            const bool Correct=AShadyportCar::UnderCrosshair(Me,SelectedBoot)==Car.Get() && SelectedBoot==Rear &&
                Me.GetDistanceTo(Closer.Get())>Me.GetDistanceTo(Car.Get()) &&
                (Rear ? Ray.Score(Car->Boot(),FVector(34,66,24),Car->GetActorQuat())==DBL_MAX :
                    FMath::Abs(Ray.Direction.Z)<.01 && Ray.Origin.Z>Car->GetActorLocation().Z+Car->CollisionExtent().Z);
            UE_LOG(LogTemp,Display,TEXT("SEAT_CLIENT %s %s near=%.1f target=%.1f ray=%s"),Correct ? TEXT("ok") : TEXT("FAIL"),
                Rear ? TEXT("bumper_not_lid") : TEXT("adjacent_owned_car"),Me.GetDistanceTo(Closer.Get()),Me.GetDistanceTo(Car.Get()),*Ray.Direction.ToString());
            Tap(EKeys::E);
            Next();
        }
        else if (Stage==2 && PC.FieldOpen() && Car->bOpen && Age>1.)
        {
            UE_LOG(LogTemp,Display,TEXT("SEAT_CLIENT %s target_inventory"),!Closer->bOpen && !Me.Ride ? TEXT("ok") : TEXT("FAIL"));
            Tap(EKeys::Escape);
            Next();
        }
        else if (Stage==5 && Me.Ride)
        {
            UE_LOG(LogTemp,Display,TEXT("SEAT_CLIENT %s target_ride"),Me.Ride==Car.Get() && !PC.FieldOpen() ? TEXT("ok") : TEXT("FAIL"));
            Stage=99;
        }
    }

    void Tick(UWorld* World,ELevelTick,float)
    {
        if (!World || !World->IsGameWorld() || World->GetNetMode()==NM_Standalone || !World->GetGameState<AShadyportGameState>()) return;
        auto* PC=Cast<AShadyportPlayerController>(World->GetFirstPlayerController());
        auto* Me=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
        if (!Me || !PC->IsLocalController()) return;
        if (FParse::Param(FCommandLine::Get(),TEXT("VehicleAimPair")))
            return AimPair(*World,*PC,*Me,World->GetTimeSeconds());
        if (World->GetNetMode()==NM_Client) Guest(*World,*PC,*Me,World->GetTimeSeconds());
        else Host(*World,*Me,World->GetTimeSeconds());
    }

    // The packaged executable initializes its command line after static construction.
    FDelayedAutoRegisterHelper GSeatTestStart(EDelayedRegisterRunPhase::EndOfEngineInit,[]()
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportSeatTest"))) FWorldDelegates::OnWorldTickEnd.AddStatic(&Tick);
    });
}
#endif
