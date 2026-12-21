#include "Misc/DelayedAutoRegister.h"
#include "CoreMinimal.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportKeys.h"
#include "InputKeyEventArgs.h"
#include "ShadyportFieldInventoryUI.h"
#include "ShadyportSideDoors.h"
#include "ShadyportBlock.h"
#include "ShadyportGameState.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "UnrealClient.h"

struct FShadyportDoorTest
{
    static void Network(UWorld* World,ELevelTick,float Dt)
    {
        if (!World || !World->IsGameWorld() || !World->GetMapName().EndsWith(TEXT("TestZone")) ||
            (World->GetNetMode()!=NM_ListenServer && World->GetNetMode()!=NM_Client)) return;
        auto* PC=World->GetFirstPlayerController();
        auto* Me=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
        if (!Me || !Me->IsLocallyControlled()) return;
        static TWeakObjectPtr<AShadyportCar> Target;
        static double Ready=0,End=0;
        static bool Started=false,Partial=false,Full=false,Closing=false;
        const double Now=World->GetTimeSeconds();
        const bool Client=World->GetNetMode()==NM_Client;
        if (!Target.IsValid())
        {
            if (Client) { if (Me->Ride) { Target=Me->Ride.Get(); Ready=Now; } return; }
            for (TActorIterator<AShadyportCharacter> It(World);It;++It)
            {
                if (*It==Me || !It->IsPlayerControlled() || It->IsLocallyControlled()) continue;
                if (!Ready) Ready=Now;
                if (Now-Ready<4.) return;
                auto* Vehicle=World->SpawnActor<AShadyportCar>(FShadyportBlock::Origin+FVector(-2300,0,73),FRotator::ZeroRotator);
                if (!Vehicle || !Vehicle->SelectFleetCar(1)) return;
                Target=Vehicle;
                Vehicle->Driver=*It;
                It->Ride=Vehicle;
                It->RideSeat=0;
                Me->SetActorLocation(Vehicle->GetActorLocation()+FVector(-310,-240,30));
                PC->SetControlRotation(FRotator(-10,38,0));
                break;
            }
            return;
        }
        if (Client && !Started && Now-Ready>2.) { Me->PressCar(); Started=true; }
        auto& Door=Target->SideMotion[0];
        if (Door.Preparing && Door.Angle>1 && Door.Angle<29) Partial=true;
        if (Door.Angle>=29) Full=true;
        if (Full && Door.Angle>1 && Door.Angle<28 && !Door.Preparing) Closing=true;
        if (Door.bActive)
            UE_LOG(LogTemp,Display,TEXT("EXIT_SAMPLE ring=%.3f angle=%.2f dt=%.4f"),Me->CarHoldFraction(),Door.Angle,Dt);
        if (Closing && !Door.bActive && !End)
        {
            UE_LOG(LogTemp,Display,TEXT("EXIT_NET %s"),Partial && !Target->Driver && Door.Angle==0 ? TEXT("PASS") : TEXT("FAIL"));
            End=Now;
        }
        if (End && Now-End>(Client ? .6 : 2.)) FPlatformMisc::RequestExit(false);
    }
    TWeakObjectPtr<AShadyportCar> Car;
    TWeakObjectPtr<ACameraActor> Camera;
    float Wait=0;
    int32 Model=1, Phase=0, Errors=0;
    int32 Audit=0;
    FString Folder;

    void Inspect()
    {
        // Two independent views per leaf at opening, full travel, closing and latch.
        const int32 Leaf=Audit/16, Step=(Audit/4)%4, View=(Audit/2)%2;
        const int32 Side=Leaf%2 ? 1 : -1;
        const FVector Centre=Car->GetActorLocation();
        if(Audit%2)
        {
            const FString File=FString::Printf(TEXT("d%d-%d-%d-%d.png"),Model,Leaf,Step,View);
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectDir()/TEXT("output")/Folder/File,false,false);
        }
        else
        {
            if(!View)
            {
                if(!Step) Car->UseSideDoor(Leaf,Centre+FVector(0,Side*200,0),false);
                constexpr float Times[]={.043f,.167f,.241f,.12f};
                Car->TickSideDoors(Times[Step]);
                const float Angle=Car->SideMotion[Leaf].Angle;
                if(!((Step==3 && !Car->bSideDoorMoving) || (Step==1 && Angle==30.f) ||
                    ((Step==0 || Step==2) && Angle>0 && Angle<30))) ++Errors;
            }
            constexpr double X[]={0,7,56,106,38,47,8,7};
            constexpr double Z[]={0,20,45,125,34,32,14,24};
            constexpr double Y[]={0,77,86,111,97,96,88,89};
            const double Along=Leaf<2 ? X[Model] : Model==3 ? 5 : -72;
            const FVector Aim=Centre+FVector(Along,Side*(Y[Model]+14),Z[Model]);
            const FVector Eye=View ? Centre+FVector(Along,Side*(Y[Model]-(Model==6 ? 42 : 32)),Z[Model]+26) :
                Aim+FVector(-128,Side*232,72);
            Camera->GetCameraComponent()->SetFieldOfView(View ? 122 : 56);
            Camera->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
        }
        ++Audit;
    }

    bool Tick(float Dt)
    {
        UWorld* W=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
        auto* PC=W ? W->GetFirstPlayerController() : nullptr;
        if (!PC || !W->HasBegunPlay()) return true;
        if (W->GetNetMode()!=NM_Standalone || !W->GetMapName().EndsWith(TEXT("TestZone"))) return false;
        Wait+=Dt;
        if (!Car.IsValid())
        {
            if (Wait<4.f) return true;
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            Car=W->SpawnActor<AShadyportCar>(FShadyportBlock::Origin+FVector(-2300,0,73),FRotator::ZeroRotator,Params);
            Camera=W->SpawnActor<ACameraActor>();
            if (!Car.IsValid() || !Camera.IsValid()) return false;
            Car->SetActorTickEnabled(false);
            Car->SetActorEnableCollision(false);
            if (PC->GetPawn() && FParse::Param(FCommandLine::Get(),TEXT("DoorTestExit")))
                PC->GetPawn()->SetActorHiddenInGame(true);
            Camera->GetCameraComponent()->bConstrainAspectRatio=false;
            Camera->GetCameraComponent()->SetFieldOfView(55);
            if (auto* HUD=PC->GetHUD()) HUD->bShowHUD=false;
            if (!FParse::Value(FCommandLine::Get(),TEXT("DoorOutput="),Folder) ||
                Folder.IsEmpty() || Folder.Contains(TEXT("..")) || FPaths::GetCleanFilename(Folder)!=Folder)
                Folder=TEXT("portas-ue-1218");
        }
        PC->SetViewTarget(Camera.Get());
        const bool Rear=Model>=3 && Model<=5;
        if(Model<=7 && Phase==0 && FParse::Param(FCommandLine::Get(),TEXT("DoorAudit")) && Audit<(Rear ? 64 : 32))
        {
            if(FScreenshotRequest::IsScreenshotRequested() || Wait<(Audit==1 ? .85f : .085f)) return true;
            Wait=0;
            if(!Audit && !Car->SelectFleetCar(Model)) return false;
            Inspect();
            return true;
        }
        if (Model<=7 && Phase>=5)
        {
            auto* Rider=CastChecked<AShadyportCharacter>(PC->GetPawn());
            Car->TickSideDoors(Dt);
            const float Fraction=Rider->CarHoldFraction();
            const auto& Door=Car->SideMotion[0];
            if (Phase==5 && Fraction>=.35f)
            {
                if (!Door.Preparing || FMath::Abs(Door.Angle-30.f*Fraction*Fraction*(3.f-2.f*Fraction))>.2f) ++Errors;
                Rider->ReleaseCar();
                Wait=0;
                Phase=6;
                return true;
            }
            if (Phase==6 && Wait>.3f)
            {
                if (!Rider->Ride || Door.Angle!=0.f) ++Errors;
                Rider->PressCar();
                Wait=0;
                Phase=7;
                return true;
            }
            if (Phase==7 && !Rider->Ride)
            {
                UE_LOG(LogTemp,Display,TEXT("DOOR_SYNC model=%d angle=%.2f elapsed=%.3f"),Model,Door.Angle,Wait);
                if (!Door.bExit || Door.Preparing || Door.Angle<29.f) ++Errors;
                Phase=8;
                Wait=0;
                return true;
            }
            if (Phase==8 && Wait>.55f)
            {
                if (Car->bSideDoorMoving || Door.Angle!=0.f) ++Errors;
            }
            else if (Wait<2.f) return true;
            else { ++Errors; Rider->ReleaseCar(); }
        }
        // Let newly loaded paint materials finish their first render before capture.
        if (Wait<(Phase==1 ? 1.5f : .45f) || FScreenshotRequest::IsScreenshotRequested()) return true;
        Wait=0;
        auto Check=[this](bool Pass,const TCHAR* Label)
        {
            if (!Pass) {++Errors;UE_LOG(LogTemp,Error,TEXT("DOOR_TEST model=%d phase=%d %s"),Model,Phase,Label);}
        };
        if (Model>=8)
        {
            using namespace ShadyportFieldInventoryUI;
            auto* Controller=CastChecked<AShadyportPlayerController>(PC);
            const int32 Request=100+Model;
            if (Phase==0)
            {
                if (!Car->SelectFleetCar(Model) || Car->FleetDoors.Num()!=1)
                {
                    Check(false,TEXT("missing seat"));
                    return false;
                }
                Car->SetActorTickEnabled(true);
                auto* Runner=CastChecked<AShadyportCharacter>(PC->GetPawn());
                Runner->SetActorLocation(Car->GetActorLocation()+FVector(-80,125,25),false,nullptr,ETeleportType::TeleportPhysics);
                Car->FieldStock.Reset();
                Car->FieldStock.Add(FShadyportFieldItem{900001,ShadyportFieldGrid::UtilityBase,0,false});
                Controller->ServerFieldAccess(Request,uint8(EMode::Vehicle),Car.Get());
                Check(Car->bOpen,TEXT("seat access"));
                Controller->ServerFieldMove(Request,900001,uint8(EZone::External),5);
                Check(Car->FieldStock[0].Cell==5,TEXT("sixth cell"));
                Controller->ServerFieldMove(Request,900001,uint8(EZone::External),6);
                Check(Car->FieldStock[0].Cell==5,TEXT("seventh cell blocked"));
            }
            if (Phase==1 || Phase==4)
            {
                const bool Open=Phase==1;
                const float Expected=Open ? -55.f : 0.f;
                Check(FMath::Abs(Car->FleetDoors[0]->GetRelativeRotation().Pitch-Expected)<.1,TEXT("seat angle"));
                const FVector Aim=Car->GetActorLocation()+FVector(-55,0,66);
                const FVector Dir=FVector(-.25,-1,.48).GetSafeNormal();
                Camera->GetCameraComponent()->SetFieldOfView(55);
                Camera->SetActorLocationAndRotation(Aim+Dir*255.,(-Dir).Rotation());
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectDir()/TEXT("output")/Folder/
                    FString::Printf(TEXT("seat-%d-%d.png"),Model,int32(Open)),false,false);
            }
            if (Phase==2) Controller->ServerFieldAccess(Request+1,0,nullptr);
            if (Phase==5)
            {
                auto* Runner=CastChecked<AShadyportCharacter>(PC->GetPawn());
                if (auto* HUD=PC->GetHUD()) HUD->bShowHUD=true;
                Controller->FieldInput(FInputKeyEventArgs(W->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                    ShadyportKeys::Get(EShadyportAction::Use),IE_Pressed,1.f,false,FPlatformTime::Cycles64()),*Runner);
                Check(Controller->FieldOpen() && Car->bOpen,TEXT("use key opens storage"));
            }
            if (Phase==6)
            {
                const auto View=Controller->FieldView();
                Check(View.Mode==EMode::Vehicle && View.External.Num()==1 && View.External[0].Cell==5,TEXT("stored item in UI"));
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectDir()/TEXT("output")/Folder/
                    FString::Printf(TEXT("storage-%d.png"),Model),false,false);
            }
            if (Phase==7)
            {
                Controller->CloseFieldInventory();
                if (auto* HUD=PC->GetHUD()) HUD->bShowHUD=false;
            }
            if (Phase<9) { ++Phase; return true; }
            Phase=4;
            Car->SetActorTickEnabled(false);
            Check(!Car->bOpen && Car->FieldStock[0].Cell==5,TEXT("seat closed with stock"));
            UE_LOG(LogTemp,Display,TEXT("DOOR_TEST seat=%d errors=%d"),Model,Errors);
        }
        else if (Phase==0)
        {
            Camera->GetCameraComponent()->SetFieldOfView(55);
            if (!Car->SelectFleetCar(Model)) {Check(false,TEXT("load")); return false;}
            const auto Centre=Car->GetActorLocation();
            const auto Extent=Car->CollisionExtent();
            const FVector Aim=Centre+FVector(0,-Extent.Y*.6,Model==3 ? 68. : 17.);
            const FVector Dir=FVector(-.59,-1,.29).GetSafeNormal();
            Camera->SetActorLocationAndRotation(Aim+Dir*Extent.X*1.95,(-Dir).Rotation());
            const double T=FPlatformTime::Seconds();
            Car->UseSideDoor(0,Centre,false);
            Car->TickSideDoors(.21f);
            UE_LOG(LogTemp,Display,TEXT("DOOR_TEST model=%d first_open_ms=%.2f"),Model,(FPlatformTime::Seconds()-T)*1000.);
            Check(Car->SideDoorVisual && Car->SideDoorVisual->VisibleMask()==1 && Car->SideMotion[0].Angle==30.f,TEXT("open driver"));
            if(Model==7)
            {
                const FName Mirror(TEXT("Bay192138"));
                Check(Car->FleetParts.Num()==8 &&
                    Car->FleetParts[0]->GetStaticMesh()->GetMaterialIndex(Mirror)==INDEX_NONE &&
                    Car->FleetParts[6]->GetStaticMesh()->GetMaterialIndex(Mirror)!=INDEX_NONE &&
                    Car->FleetParts[7]->GetStaticMesh()->GetMaterialIndex(Mirror)!=INDEX_NONE &&
                    FMath::IsNearlyEqual(Car->FleetParts[6]->GetRelativeRotation().Pitch,-30.,.01) &&
                    Car->FleetParts[7]->GetRelativeRotation().IsNearlyZero(),TEXT("scissor hinges and mirrors"));
            }
        }
        if (Phase==1 || Phase==3)
        {
            const FString Dir=FPaths::ProjectDir()/TEXT("output")/Folder;
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("model%d-%d.png"),Model,Phase),false,false);
        }
        if (Phase==2)
        {
            Car->TickSideDoors(.4f);
            Check(!Car->bSideDoorMoving && Car->FleetParts[0]->IsVisible(),TEXT("close driver"));
            Car->UseSideDoor(1,Car->GetActorLocation(),true);
            if (Rear)
                for (int32 Side : {-1,1}) Car->UseSideDoor(2,Car->GetActorLocation()+FVector(0,Side*200,0),true);
            Car->TickSideDoors(.2f);
            Check(Car->SideDoorVisual && Car->SideDoorVisual->VisibleMask()==(Rear ? 14 : 2),TEXT("passengers"));
            if (Rear && FParse::Param(FCommandLine::Get(),TEXT("DoorRightView")))
            {
                const FVector Aim=Car->GetActorLocation()+FVector(-70,92,42);
                const FVector Dir=FVector(-.59,1,.29).GetSafeNormal();
                Camera->SetActorLocationAndRotation(Aim+Dir*340.,(-Dir).Rotation());
            }
            else if (!Rear)
            {
                const auto Aim=Car->GetActorLocation()+FVector(0,65,20);
                const FVector Dir=FVector(-.59,1,.29).GetSafeNormal();
                Camera->SetActorLocationAndRotation(Aim+Dir*Car->CollisionExtent().X*1.95,(-Dir).Rotation());
            }
        }
        if (Phase==4 || Phase==8)
        {
            if (Model<=7) Car->TickSideDoors(.45f);
            Check(!Car->bSideDoorMoving && Car->FleetParts[0]->IsVisible(),TEXT("close passengers"));
            if (Phase==4 && Model<=7 && FParse::Param(FCommandLine::Get(),TEXT("DoorTestExit")))
            {
                auto* Runner=Cast<AShadyportCharacter>(PC->GetPawn());
                if (!Runner) { Check(false,TEXT("no player")); return false; }
                Car->bEast=Runner->East();
                Car->SetOwner(PC);
                Runner->SetActorLocation(Car->GetActorLocation()+FVector(0,-Car->CollisionExtent().Y-90,25),false,nullptr,ETeleportType::TeleportPhysics);
                Runner->ServerUseCar(FRotator::ZeroRotator);
                Check(Runner->Ride==Car.Get() && Car->SideMotion[0].bActive && !Car->SideMotion[0].bExit,TEXT("enter"));
                if (Runner->Ride==Car.Get())
                {
                    Car->TickSideDoors(.7f);
                    if (FParse::Param(FCommandLine::Get(),TEXT("ExitRingTest")))
                    {
                        Runner->PressCar();
                        Phase=5;
                        Wait=0;
                        return true;
                    }
                    Runner->ServerUseCar(FRotator::ZeroRotator);
                    Check(!Runner->Ride && Car->SideMotion[0].bActive && Car->SideMotion[0].bExit,TEXT("exit"));
                    Car->TickSideDoors(.7f);
                }
            }
            Phase=-1;
            Audit=0;
            if (++Model>(FParse::Param(FCommandLine::Get(),TEXT("BikeSeatAudit")) ? 9 : 7))
            {
                UE_LOG(LogTemp,Display,TEXT("DOOR_TEST complete errors=%d"),Errors);
                PC->SetViewTarget(PC->GetPawn());
                if (auto* HUD=PC->GetHUD()) HUD->bShowHUD=true;
                Car->Destroy();
                Camera->Destroy();
                if (FParse::Param(FCommandLine::Get(),TEXT("DoorTestExit"))) FPlatformMisc::RequestExit(false);
                return false;
            }
        }
        ++Phase;
        return true;
    }
};

static FDelayedAutoRegisterHelper GExitNetRegistration(EDelayedRegisterRunPhase::EndOfEngineInit,[]()
{
    if (FParse::Param(FCommandLine::Get(),TEXT("ExitRingNet")))
        FWorldDelegates::OnWorldTickEnd.AddStatic(&FShadyportDoorTest::Network);
});

static FAutoConsoleCommandWithWorld DoorLineupCommand(TEXT("Shadyport.DoorLineup"),TEXT("Park the six door models in the standalone testzone."),
    FConsoleCommandWithWorldDelegate::CreateLambda([](UWorld* World)
    {
        if (!World || World->GetNetMode()!=NM_Standalone || !World->GetMapName().EndsWith(TEXT("TestZone"))) return;
        auto* State=World->GetGameState<AShadyportGameState>();
        if (!State || !State->Block || !State->Block->Shop.bLab) return;
        const bool Bikes=FParse::Param(FCommandLine::Get(),TEXT("BikePair"));
        const int32 First=Bikes ? 8 : 1, Last=Bikes ? 9 : 6;
        auto Spot=[Bikes](int32 Model){return FShadyportBlock::Origin+FVector(-2300,Bikes ? (Model==8 ? -175 : 175) : 528*Model-1848,73);};
        FCollisionQueryParams Query(SCENE_QUERY_STAT(DoorLineup),false);
        for (int32 Model=First; Model<=Last; ++Model)
            if (AShadyportCar::IsParkingBlocked(*World,Model,Spot(Model),Query))
            {
                UE_LOG(LogTemp,Warning,TEXT("DOOR_LINEUP blocked=%d"),Model);
                return;
            }
        TArray<AShadyportCar*> Row;
        for (int32 Model=First; Model<=Last; ++Model)
        {
            const FVector Location=Spot(Model);
            auto* Car=World->SpawnActor<AShadyportCar>(Location,FRotator::ZeroRotator);
            if (!Car || !Car->SelectFleetCar(Model))
            {
                if (Car) Car->Destroy();
                for (auto* Other:Row) Other->Destroy();
                UE_LOG(LogTemp,Warning,TEXT("DOOR_LINEUP failed=%d"),Model);
                return;
            }
            Car->SetGarageHome(Location);
            Car->SetActorLocationAndRotation(Location,FRotator::ZeroRotator);
            Car->ResetMotion();
            Row.Add(Car);
        }
        if (Bikes)
            if (auto* PC=World->GetFirstPlayerController(); PC && PC->GetPawn())
            {
                PC->GetPawn()->SetActorLocation(FShadyportBlock::Origin+FVector(-2660,0,110),false,nullptr,ETeleportType::TeleportPhysics);
                PC->SetControlRotation(FRotator(-12,0,0));
            }
        for (auto* Car:Row)
        {
            State->Block->Shop.Fleet.Add(Car);
            UE_LOG(LogTemp,Display,TEXT("DOOR_LINEUP %s %s"),Car->FleetName(),*(Car->GetActorLocation()-FShadyportBlock::Origin).ToString());
        }
    }));

static FAutoConsoleCommand DoorTestCommand(TEXT("Shadyport.TestSideDoors"),TEXT("Check fleet doors in standalone TestZone."),
    FConsoleCommandDelegate::CreateLambda([](){
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([S=FShadyportDoorTest()](float Dt) mutable {return S.Tick(Dt);}));
    }));
#endif
