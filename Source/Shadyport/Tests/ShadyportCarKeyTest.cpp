#include "CoreMinimal.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportBlock.h"
#include "Components/BoxComponent.h"
#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportKeys.h"
#include "Containers/Ticker.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"

// Shadyport.TestCarKey in the TestZone, with -ShadyportKeys and a private -UserDir.
// One key interacts and enters the car. Real key presses, one step at a time.
namespace
{
    struct FCarKeyTest
    {
        TWeakObjectPtr<UWorld> World;
        TWeakObjectPtr<AShadyportCar> Car,Other;
        int32 Step=0,Checks=0,Failed=0;
        double Changed=0;

        void Check(bool bOk,const TCHAR* Name)
        {
            ++Checks;
            if (!bOk) ++Failed;
            UE_LOG(LogTemp,Display,TEXT("CAR_KEY %s %s"),bOk ? TEXT("ok") : TEXT("FAIL"),Name);
        }

        // Loads a saved map with these keys. A zero layout is a profile from before the change.
        static void Saved(const TCHAR* CarKey,const TCHAR* ReloadKey,int32 Layout)
        {
            const TCHAR* Section=TEXT("Shadyport.Keys");
            GConfig->SetString(Section,TEXT("Use"),ReloadKey==FString(TEXT("E")) ? TEXT("O") : TEXT("E"),GGameUserSettingsIni);
            GConfig->SetString(Section,TEXT("Car"),CarKey,GGameUserSettingsIni);
            GConfig->SetString(Section,TEXT("Reload"),ReloadKey,GGameUserSettingsIni);
            if (Layout) GConfig->SetInt(Section,TEXT("Layout"),Layout,GGameUserSettingsIni);
            else GConfig->RemoveKey(Section,TEXT("Layout"),GGameUserSettingsIni);
            ShadyportKeys::Load();
        }

        bool Tick(float)
        {
            using A=EShadyportAction;
            auto* W=World.Get();
            auto* PC=W ? Cast<AShadyportPlayerController>(W->GetFirstPlayerController()) : nullptr;
            auto* Runner=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
            if (!Runner || Runner->Out() || !PC->FieldReady()) return W!=nullptr;
            const double Now=W->GetTimeSeconds(),Age=Now-Changed;
            const FVector Spot=FShadyportBlock::Origin+FVector(2094,8175,73);
            const auto Key=[&](const FKey& Button,bool bDown)
            {
                PC->InputKey(FInputKeyEventArgs(W->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                    Button,bDown ? IE_Pressed : IE_Released,bDown ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
            };
            const auto Tap=[&](const FKey& Button){ Key(Button,true); Key(Button,false); };
            const auto Next=[&]{ ++Step; Changed=Now; };
            // Local offset from the car: X forward, Y right.
            const auto Place=[&](double X,double Y)
            { Runner->SetActorLocation(Spot+FVector(X,Y,28),false,nullptr,ETeleportType::TeleportPhysics); };
            const bool bIn=Runner->Ride && Runner->Ride==Car.Get();
            switch (Step)
            {
            case 0:
                if (Now<4) break;
                Saved(TEXT("F"),TEXT("R"),0);
                Check(ShadyportKeys::Get(A::Car)==EKeys::E && ShadyportKeys::Get(A::Use)==EKeys::E,TEXT("old_default_moves_to_e"));
                Saved(TEXT("F"),TEXT("R"),2);
                Check(ShadyportKeys::Get(A::Car)==EKeys::F,TEXT("chosen_f_stays"));
                Saved(TEXT("F"),TEXT("E"),0);
                Check(ShadyportKeys::Get(A::Car)==EKeys::F && ShadyportKeys::Get(A::Reload)==EKeys::E,TEXT("busy_e_keeps_f"));
                Saved(TEXT("T"),TEXT("R"),0);
                Check(ShadyportKeys::Get(A::Car)==EKeys::T,TEXT("custom_key_stays"));
                ShadyportKeys::Reset();
                Check(ShadyportKeys::IsDefault() && ShadyportKeys::CarSharesUse(),TEXT("default_is_e"));
                Car=W->SpawnActor<AShadyportCar>(Spot,FRotator::ZeroRotator);
                if (!Car.IsValid()) { Check(false,TEXT("spawn")); return Finish(); }
                Car->SetGarageHome(Spot);
                Car->Park();
                Car->bEast=Runner->East();
                Check(Car->SelectFleetCar(AShadyportCar::DefaultCar),TEXT("model"));
                Place(20,-134);
                // Looking completely away from the car beside the door still boards in the blue zone.
                PC->SetControlRotation(FRotator(0,-90,0));
                Next();
                break;
            case 1:
                if (Age<1) break;
                {
                    bool Boot=false;
                    Check(AShadyportCar::UnderCrosshair(*Runner,Boot)==Car.Get() && !Boot,TEXT("look_away_beside_door"));
                }
                Tap(EKeys::E);
                Next();
                break;
            case 2:
                if (Age<.5) break;
                Check(bIn && Car->Driver==Runner && !Car->bOpen,TEXT("e_enters_looking_away"));
                Tap(EKeys::E);
                Next();
                break;
            case 3:
                if (Age<.5) break;
                Check(bIn && Car->bOpen,TEXT("tap_opens_trunk"));
                Tap(EKeys::E);
                Next();
                break;
            case 4:
                if (Age<.5) break;
                Check(bIn && !Car->bOpen,TEXT("tap_closes_trunk"));
                Key(EKeys::E,true);
                Next();
                break;
            case 5:
                if (Age<.45) break;
                Key(EKeys::E,false);
                Next();
                break;
            case 6:
                if (Age<.8) break;
                Check(bIn && !Car->bOpen,TEXT("short_hold_does_nothing"));
                Key(EKeys::E,true);
                Next();
                break;
            case 7:
                if (Age<1.2) break;
                Check(!Runner->Ride && !Car->bOpen,TEXT("hold_leaves"));
                Key(EKeys::E,false);
                Next();
                break;
            case 8:
                if (Age<.5) break;
                Check(!Runner->Ride && !Car->bOpen,TEXT("release_after_exit_is_quiet"));
                // Engine end (front of a rear-trunk car) is in the blue zone, not the boot zone.
                Place(Car->CollisionExtent().X+70,0);
                PC->SetControlRotation(FRotator(0,0,0));
                Step=80;
                Changed=Now;
                break;
            case 80:
                if (Age<.5) break;
                {
                    bool Boot=false;
                    Check(AShadyportCar::UnderCrosshair(*Runner,Boot)==Car.Get() && !Boot && !PC->FieldNearbyBoot(*Runner),TEXT("engine_end_is_blue_zone"));
                }
                // Behind the trunk looking away still selects the red boot zone.
                Place(-Car->CollisionExtent().X-70,-40);
                PC->SetControlRotation(FRotator(25,180,0));
                Next();
                break;
            case 81:
                if (Age<.5) break;
                Check(PC->FieldNearbyBoot(*Runner)==Car.Get(),TEXT("look_away_in_boot_zone"));
                // Standing at the rear quarter / corner angle of the trunk also opens the boot.
                Place(-Car->CollisionExtent().X*.72,Car->CollisionExtent().Y+40.);
                Check(PC->FieldNearbyBoot(*Runner)==Car.Get(),TEXT("boot_corner_angle"));
                Step=8;
                Place(-Car->CollisionExtent().X-44,-18);
                PC->SetControlRotation(FRotator(0,180,0));
                Next();
                break;
            case 9:
                if (Age<.5) break;
                Check(PC->FieldNearbyBoot(*Runner)==Car.Get(),TEXT("bumper_boot_zone"));
                Tap(EKeys::E);
                Next();
                break;
            case 10:
                if (Age<.6) break;
                Check(!Runner->Ride && PC->FieldOpen() && Car->bOpen,TEXT("trunk_before_door"));
                Tap(EKeys::Escape);
                Next();
                break;
            case 11:
                if (Age<.6) break;
                Check(!PC->FieldOpen(),TEXT("trunk_closes"));
                ShadyportKeys::Set(A::Car,EKeys::F);
                Check(!ShadyportKeys::CarSharesUse() && ShadyportKeys::Get(A::Use)==EKeys::E,TEXT("keys_can_split"));
                Place(20,-195);
                PC->SetControlRotation(FRotator(-27,-90,0));
                Next();
                break;
            case 12:
                if (Age<.5) break;
                Tap(EKeys::E);
                Next();
                break;
            case 13:
                if (Age<.5) break;
                Check(!Runner->Ride,TEXT("split_e_does_not_enter"));
                Tap(EKeys::F);
                Next();
                break;
            case 14:
                if (Age<.5) break;
                Check(bIn,TEXT("split_f_enters"));
                Key(EKeys::F,true);
                Next();
                break;
            case 15:
                if (Age<1.2) break;
                Check(!Runner->Ride,TEXT("split_f_leaves"));
                Key(EKeys::F,false);
                ShadyportKeys::Reset();
                // Front-trunk supercar (Lambo): nose is red boot zone, rear and sides are blue boarding zone.
                Check(Car->SelectFleetCar(7),TEXT("lambo_model"));
                Place(Car->CollisionExtent().X+65,0);
                PC->SetControlRotation(FRotator(0,0,0));
                Next();
                break;
            case 16:
                if (Age<.5) break;
                Check(PC->FieldNearbyBoot(*Runner)==Car.Get(),TEXT("lambo_nose_is_boot"));
                Place(-Car->CollisionExtent().X-65,0);
                Next();
                break;
            case 17:
                if (Age<.4) break;
                {
                    bool Boot=false;
                    Check(AShadyportCar::UnderCrosshair(*Runner,Boot)==Car.Get() && !Boot && !PC->FieldNearbyBoot(*Runner),TEXT("lambo_rear_is_blue"));
                }
                Other=W->SpawnActor<AShadyportCar>(Spot+FVector(0,-380,0),FRotator::ZeroRotator);
                if (!Other.IsValid()) { Check(false,TEXT("second_car")); return Finish(); }
                Other->SetGarageHome(Spot+FVector(0,-380,0));
                Other->Park();
                Other->bEast=Runner->East();
                Other->SetOwner(PC);
                Other->SelectFleetCar(AShadyportCar::DefaultCar);
                // Closer to Car than Other.
                Place(20,-140);
                PC->SetControlRotation(FRotator(0,-90,0));
                Next();
                break;
            case 18:
                if (Age<.5) break;
                {
                    bool Boot=false;
                    Check(AShadyportCar::UnderCrosshair(*Runner,Boot)==Car.Get() && !Boot,TEXT("closer_car_wins"));
                }
                // Wall between player and Car blocks Car; Other is still further away.
                Place(20,-195);
                Next();
                break;
            case 19:
            {
                if (Age<.5) break;
                auto* Wall=W->SpawnActor<AActor>();
                auto* Box=NewObject<UBoxComponent>(Wall);
                Wall->SetRootComponent(Box);
                Box->SetBoxExtent(FVector(130,5,170));
                Box->SetCollisionProfileName(TEXT("BlockAll"));
                Box->RegisterComponent();
                Wall->SetActorLocation(Spot+FVector(0,-138,0));
                bool Boot=false;
                Check(AShadyportCar::UnderCrosshair(*Runner,Boot)!=Car.Get(),TEXT("wall_blocks_selection"));
                Runner->ServerUseVehicle(Car.Get(),FRotator::ZeroRotator);
                Check(!Runner->Ride,TEXT("server_rejects_wall"));
                Wall->Destroy();
                Other->Destroy();
                Check(AShadyportCar::UnderCrosshair(*Runner,Boot)==Car.Get() && !Boot,TEXT("clear_after_wall"));
                Tap(EKeys::E);
                Next();
                break;
            }
            case 20:
                if (Age<.5) break;
                Check(bIn,TEXT("enters_after_wall_removed"));
                return Finish();
            }
            return true;
        }

        bool Finish()
        {
            UE_LOG(LogTemp,Display,TEXT("CAR_KEY_TEST %s checks=%d failed=%d"),Failed ? TEXT("FAIL") : TEXT("PASS"),Checks,Failed);
            return false;
        }
    };

    void TestCarKey(UWorld* World)
    {
        // The saved-map checks rewrite the key settings, so they never run on a player's profile.
        FString Folder;
        if (!World || World->GetNetMode()!=NM_Standalone || !World->GetMapName().EndsWith(TEXT("TestZone")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("ShadyportKeys")) || !FParse::Value(FCommandLine::Get(),TEXT("UserDir="),Folder)) return;
        auto Test=MakeShared<FCarKeyTest>();
        Test->World=World;
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Test](float Dt){ return Test->Tick(Dt); }));
    }

    FAutoConsoleCommandWithWorld CarKeyTest(TEXT("Shadyport.TestCarKey"),TEXT("Check the key shared by interacting and the car."),
        FConsoleCommandWithWorldDelegate::CreateStatic(&TestCarKey));
}
#endif
