#include "Misc/DelayedAutoRegister.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportSeats.h"
#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportGameState.h"
#include "ShadyportKeys.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "UnrealClient.h"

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
            if (Stage==9) { Next(); return; }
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
        default: return;
        }
    }

    void Tick(UWorld* World,ELevelTick,float)
    {
        if (!World || !World->IsGameWorld() || World->GetNetMode()==NM_Standalone || !World->GetGameState<AShadyportGameState>()) return;
        auto* PC=Cast<AShadyportPlayerController>(World->GetFirstPlayerController());
        auto* Me=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
        if (!Me || !PC->IsLocalController()) return;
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
