#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HighResScreenshot.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Developer-only shop photographs: Shadyport.Showroom <folder> renders every garage car
// alone, with the same three-quarter camera, and writes a colour image and its
// custom-depth mask. Tools/Atelier/showroom.py composes the studio backdrop.
namespace
{
    struct FShowroom
    {
        TWeakObjectPtr<UWorld> World;
        TWeakObjectPtr<AShadyportCar> Car;
        TWeakObjectPtr<ACameraActor> Camera;
        FString Folder;
        int32 Variant=-1, Phase=-1; // -1 warms the mask pass up, then 0..LastGarageCar
        double Since=0;
    };
    TUniquePtr<FShowroom> Run;
    const FVector Stage(0,0,80000);

    bool Stop(bool Ok)
    {
        if (Run && Run->Car.IsValid()) Run->Car->Destroy();
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SHOWROOM %s"),Ok ? TEXT("done") : TEXT("failed"));
        Run.Reset();
        FPlatformMisc::RequestExit(false);
        return false;
    }

    bool Tick(float)
    {
        auto& S=*Run;
        // ExecCmds may run before the travel: always follow the viewport's current world.
        UWorld* World=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
        if (World!=S.World.Get())
        {
            if (!World) return S.Phase<0 ? true : Stop(false);
            if (S.Phase>=0) return Stop(false);
            S.World=World;
            S.Since=FPlatformTime::Seconds();
        }
        APlayerController* PC=World ? World->GetFirstPlayerController() : nullptr;
        if (!PC || !World->GetGameViewport()) return S.Phase<0 ? true : Stop(false);
        const double Now=FPlatformTime::Seconds();
        if (S.Phase<0)
        {
            // Let the level, materials and the player settle before the first car.
            if (Now-S.Since<6) return true;
            S.Phase=0;
        }
        const bool ApexCabin=FParse::Param(FCommandLine::Get(),TEXT("ApexCabinTest"));
        const bool FleetCabin=FParse::Param(FCommandLine::Get(),TEXT("FleetCabinTest"));
        const bool Cabin=ApexCabin || FleetCabin;
        if (S.Variant>(ApexCabin ? 1 : FleetCabin ? 2*AShadyportCar::GarageCount-1 : AShadyportCar::GarageCount-1)) return Stop(true);
        const int32 Model=ApexCabin ? 4 : AShadyportCar::GarageCars[FMath::Max(S.Variant,0)/(FleetCabin ? 2 : 1)];
        if (S.Phase==0)
        {
            if (S.Car.IsValid()) S.Car->Destroy();
            auto* Car=World->SpawnActor<AShadyportCar>(Stage,FRotator::ZeroRotator);
            if (!Car || (Model && !Car->SelectFleetCar(Model))) return Stop(false);
            Car->Tick(0.f); // applies the stock paint scheme once
            Car->SetActorTickEnabled(false);
            Car->ForEachComponent<UPrimitiveComponent>(false,[](UPrimitiveComponent* P)
            {
                P->SetSimulatePhysics(false);
                P->SetRenderCustomDepth(true);
            });
            if (!S.Camera.IsValid()) S.Camera=World->SpawnActor<ACameraActor>();
            if (!S.Camera.IsValid()) return Stop(false);
            S.Camera->GetCameraComponent()->bConstrainAspectRatio=false;
            PC->SetViewTarget(S.Camera.Get());
            if (auto* HUD=PC->GetHUD()) HUD->bShowHUD=false;
            S.Car=Car;
            S.Phase=1;
            S.Since=Now;
        }
        AShadyportCar* Car=S.Car.Get();
        if (!Car) return Stop(false);
        Car->SetActorLocationAndRotation(Stage,FRotator::ZeroRotator);
        Car->ResetMotion();

        // Front three-quarter view with the nose to the right, as in the VÃ©rtice study.
        const FBox Box=Car->GetComponentsBoundingBox(true);
        const FVector Centre=Box.GetCenter();
        const double Radius=Box.GetExtent().Size();
        constexpr double Fov=30, Azimuth=38, Elevation=11;
        const double VerticalHalf=FMath::Atan(FMath::Tan(FMath::DegreesToRadians(Fov*.5))*.625);
        const FVector Dir=FRotator(Elevation,Azimuth,0).Vector();
        const FVector Eye=Centre+Dir*(Radius/FMath::Sin(VerticalHalf));
        S.Camera->SetActorLocationAndRotation(Eye,(Centre-Eye).Rotation());
        S.Camera->GetCameraComponent()->SetFieldOfView(Fov);
        // -ApexCabinTest with Shadyport.Showroom checks both the windscreen and side glass.
        if (Cabin)
        {
            const FVector Target=Stage+FVector(Model==3 ? 68 : Model==2 ? 27 : 0,0,Box.Max.Z-Stage.Z-52);
            const FVector View=Target+(S.Variant%2==1 ? FVector(40,350,55) : FVector(390,55,155));
            S.Camera->SetActorLocationAndRotation(View,(Target-View).Rotation());
            S.Camera->GetCameraComponent()->SetFieldOfView(46.f);
        }
        if (PC->GetViewTarget()!=S.Camera.Get()) PC->SetViewTarget(S.Camera.Get());

        if (S.Phase==1 && Now-S.Since>(FleetCabin ? 1.2 : 3.))
        {
            auto& Config=GetHighResScreenshotConfig();
            if (Cabin) Config.SetResolution(1280,800);
            else Config.SetResolution(2560,1600);
            Config.SetFilename(S.Folder/(S.Variant<0 ? FString(TEXT("Warm.png")) : FString::Printf(TEXT("Showroom_%d.png"),S.Variant)));
            Config.bMaskEnabled=!Cabin;
            Config.bDumpBufferVisualizationTargets=false;
            Config.SetHDRCapture(false);
            World->GetGameViewport()->Viewport->TakeHighResScreenShot();
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SHOWROOM car=%d %s radius=%.0f"),S.Variant,Car->FleetName(),Radius);
            S.Phase=2;
            S.Since=Now;
        }
        else if (S.Phase==2 && Now-S.Since>(FleetCabin ? 1. : 2.5))
        {
            ++S.Variant;
            S.Phase=0;
        }
        return true;
    }

    FAutoConsoleCommandWithWorldAndArgs ShowroomCommand(
        TEXT("Shadyport.Showroom"),
        TEXT("Render every garage car for the shop photographs: Shadyport.Showroom <folder>"),
        FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
        {
            if (Run || !World || Args.Num()!=1) return;
            Run=MakeUnique<FShowroom>();
            Run->World=World;
            Run->Folder=Args[0];
            Run->Since=FPlatformTime::Seconds();
            FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick),0);
        }));
}
#endif
