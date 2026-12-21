#include "CoreMinimal.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "UnrealClient.h"
#include "TimerManager.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

static FAutoConsoleCommand NorthWallTest(TEXT("Shadyport.TestNorthWall"),TEXT("Drive the fleet across North Wall in standalone Bay."),
    FConsoleCommandDelegate::CreateLambda([](){
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
        {
            UWorld* W=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
            if (!W || !W->HasBegunPlay()) return true;
            if (W->GetNetMode()!=NM_Standalone || !W->GetMapName().EndsWith(TEXT("Baia"))) return false;
            FString Shot;
            FParse::Value(FCommandLine::Get(),TEXT("NorthShot="),Shot);
            auto Floor=[&](FVector P)
            {
                FHitResult H;
                return W->LineTraceSingleByChannel(H,{P.X,P.Y,550},{P.X,P.Y,-100},ECC_WorldStatic)
                    && H.ImpactNormal.Z>.9 ? H.ImpactPoint.Z : -999.;
            };
            auto Drive=[&](int32 Model,FVector Start,double Yaw,float Pace,double Length)
            {
                Start.Z=Floor(Start)+73;
                FActorSpawnParameters Params;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                auto* Car=W->SpawnActor<AShadyportCar>(Start,FRotator(0,Yaw,0),Params);
                if (!Car || !Car->SelectFleetCar(Model))
                {
                    UE_LOG(LogTemp,Error,TEXT("NORTH spawn failed model=%d"),Model);
                    if (Car) Car->Destroy();
                    return;
                }
                FVector P=Start;
                bool Air=false;
                double Slow=1.;
                int32 Frames=0;
                for (;Frames<900;++Frames)
                {
                    if (FVector::Dist2D(P,Start)>=Length && !Car->IsAirborne()) break;
                    if (!Car->IsAirborne()) Car->Speed=Pace;
                    Car->Tick(1.f/60);
                    Air|=Car->IsAirborne();
                    P=Car->GetActorLocation();
                    Slow=FMath::Min(Slow,double(Car->Speed/Pace));
                    if (Car->Speed<Pace*.8f) break;
                }
                const bool Ok=FVector::Dist2D(P,Start)>=Length && !Car->IsAirborne() &&
                    FMath::Abs(P.Z-73.)<1. && Air==(Start.Z>100.) && Slow>.8 && Car->Integrity==100;
                UE_LOG(LogTemp,Display,TEXT("NORTH %d %s start=%s yaw=%.1f pace=%.0f end=%s dist=%.0f air=%d min=%.3f hp=%d frames=%d"),
                    Model,Ok ? TEXT("PASS") : TEXT("FAIL"),*Start.ToString(),Yaw,Pace,*P.ToString(),FVector::Dist2D(P,Start),Air,Slow,Car->Integrity,Frames);
                if (Shot.IsEmpty()) Car->Destroy();
            };
            if (!Shot.IsEmpty())
            {
                auto* PC=W->GetFirstPlayerController();
                if (!PC) return false;
                Drive(3,{5085,-21800,0},90,600,2100);
                auto* Cam=W->SpawnActor<ACameraActor>(FVector(3830,-20500,710),FRotator(-26,12,0));
                Cam->GetCameraComponent()->bConstrainAspectRatio=false;
                PC->SetViewTarget(Cam);
                if (auto* HUD=PC->GetHUD()) HUD->bShowHUD=false;
                FTimerHandle Timer;
                W->GetTimerManager().SetTimer(Timer,[Shot](){
                    FScreenshotRequest::RequestScreenshot(Shot,false,false);
                },3.f,false);
                return false;
            }
            const FVector Runs[]={{3900,-21300,0},{4600,-21500,0},{4800,-21700,0},
                {4900,-21800,30},{4900,-21800,60},{4900,-21800,90},
                {5100,-21800,90},{5300,-21800,90},{5500,-21800,90}};
            for (int32 Model:AShadyportCar::GarageCars)
            {
                for (const FVector& Run:Runs)
                    for (float Pace : {400.f,1200.f,2400.f})
                        Drive(Model,Run,Run.Z,Pace,Run.Z<45 ? 2200 : 1650);
                for (double Y : {-20600.,-20200.})
                {
                    Drive(Model,{3300,Y,0},0,1200,4000);
                    Drive(Model,{7300,Y,0},180,1200,4000);
                }
            }
            UE_LOG(LogTemp,Display,TEXT("NORTH_DONE"));
            return false;
        }),4.f);
    }));
#endif
