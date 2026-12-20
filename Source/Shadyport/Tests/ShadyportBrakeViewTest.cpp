#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "GameFramework/WorldSettings.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "UnrealClient.h"
#include "UObject/UnrealType.h"

namespace
{
    void CaptureBrakes(UWorld* World,ELevelTick,float)
    {
        if (!World || !World->IsGameWorld() || !World->GetMapName().EndsWith(TEXT("TestZone")) ||
            World->GetNetMode()!=NM_Standalone) return;
        auto* PC=World->GetFirstPlayerController();
        if (!PC || !PC->GetPawn() || World->TimeSeconds<2.) return;
        static TWeakObjectPtr<AShadyportCar> Car;
        static TWeakObjectPtr<ACameraActor> Camera;
        static int32 Frame=0;
        const bool Rough=FParse::Param(FCommandLine::Get(),TEXT("BrakeRough"));
        const bool Switchback=Rough || FParse::Param(FCommandLine::Get(),TEXT("BrakeSwitchback"));
        const bool Powered=Switchback || FParse::Param(FCommandLine::Get(),TEXT("BrakePowerDrift"));
        const bool Drift=Powered || FParse::Param(FCommandLine::Get(),TEXT("BrakeDrift"));
        const bool Fast=Drift || FParse::Param(FCommandLine::Get(),TEXT("BrakeCorner"));
        const bool Moving=Fast || FParse::Param(FCommandLine::Get(),TEXT("BrakeDrive"));
        // End before the outside barrier on the 120 km/h right turn.
        const int32 FramesPerPass=Switchback ? 132 : Fast ? 39 : 48;
        const int32 Pass=Frame/FramesPerPass;
        if (Fast && Pass>=24) { FPlatformMisc::RequestExit(false); return; }
        const int32 Run=Fast ? Pass%12 : Pass;
        const int32 EntryKmh=Pass<12 ? 80 : 120;
        const int32 Step=Frame%FramesPerPass;
        const int32 Shot=Moving ? Run/2*3+Run%2*2 : Frame/28;
        if (Shot>=18) { FPlatformMisc::RequestExit(false); return; }
        const int32 Model=3+Shot/6;
        const int32 Side=Shot%6<3 ? -1 : 1;
        const int32 Lock=Shot%3-1;
        const FVector Course(-6000,44175,6073);
        if (Switchback && !Frame)
        {
            // Same isolated flat support as the tyre tests, clear of the barriers.
            auto* Floor=NewObject<UBoxComponent>(World->GetWorldSettings());
            Floor->InitBoxExtent(FVector(20000,20000,50));
            Floor->SetCollisionObjectType(ECC_WorldStatic);
            Floor->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Floor->SetCollisionResponseToAllChannels(ECR_Block);
            Floor->SetWorldLocation(Course-FVector(0,0,123));
            Floor->RegisterComponent();
            if (Rough)
            {
                auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
                // Joined slopes in centimetres. The top faces meet at the profile knots.
                const FVector2D Profile[]={{0,0},{1050,0},{1190,4},{1330,1},{1500,7},{1640,2},
                    {1800,5},{1970,0},{2110,6},{2310,2},{2440,7},{2640,1},{2810,5},{3000,0},
                    {3400,0},{3500,5},{3600,10},{3700,5},{3800,0},
                    {4700,0},{4800,6},{4900,12},{5000,6},{5100,0},{13000,0}};
                for (int32 K=1;K<int32(UE_ARRAY_COUNT(Profile));++K)
                {
                    const auto Mid=(Profile[K]+Profile[K-1])*.5;
                    const auto Span=Profile[K]-Profile[K-1];
                    const FRotator Slope=FVector(Span.X,0,Span.Y).Rotation();
                    auto* Surface=NewObject<UStaticMeshComponent>(World->GetWorldSettings());
                    Surface->SetStaticMesh(Cube);
                    Surface->SetWorldScale3D(FVector(Span.Size()/100.,180.,.1));
                    Surface->SetWorldLocationAndRotation(Course+FVector(Mid.X,0,Mid.Y-73.)-
                        Slope.RotateVector(FVector(0,0,5)),Slope);
                    Surface->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                    Surface->SetCollisionObjectType(ECC_WorldStatic);
                    Surface->SetCollisionResponseToAllChannels(ECR_Ignore);
                    Surface->SetCollisionResponseToChannel(ECC_WorldStatic,ECR_Block);
                    Surface->RegisterComponent();
                }
            }
        }
        if (!Car.IsValid())
        {
            const FVector Start=PC->GetPawn()->GetActorLocation()+FVector(800,0,500);
            Car=World->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator);
            Camera=World->SpawnActor<ACameraActor>();
            if (!Car.IsValid() || !Camera.IsValid()) { FPlatformMisc::RequestExit(false); return; }
            Camera->GetCameraComponent()->SetFieldOfView(63.f);
            Camera->GetCameraComponent()->bConstrainAspectRatio=false;
            if (PC->GetHUD()) PC->GetHUD()->bShowHUD=false;
        }
        if (!Moving && Frame%168==0 && !Car->SelectFleetCar(Model)) { FPlatformMisc::RequestExit(false); return; }
        if (Moving)
        {
            static TWeakObjectPtr<AShadyportCharacter> Driver;
            if (!Driver.IsValid())
                Driver=World->SpawnActor<AShadyportCharacter>(FVector(-1300,43700,100),FRotator::ZeroRotator);
            if (!Driver.IsValid()) { FPlatformMisc::RequestExit(false); return; }
            if (!Step)
            {
                Driver->Ride=nullptr;
                Car->Driver=nullptr;
                if (Drift) Car->Park();
                Car->Speed=0;
                if (!Car->SelectFleetCar(Model)) { FPlatformMisc::RequestExit(false); return; }
                Car->SetActorLocationAndRotation(Switchback ? Course : FVector(Fast ? -2200 : -1300,44175,73),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
                Driver->Ride=Car.Get();
                Driver->RideSeat=0;
                Car->Driver=Driver.Get();
                Car->Speed=Fast ? EntryKmh/.036f : 800.f;
                Car->Slip=Car->Rack=0;
            }
            // S applies the service brake. Brake is the separate handbrake.
            if (Fast)
                UE_LOG(LogTemp,Display,TEXT("CORNER pass=%d step=%d input=%.2f hp=%d"),Pass,Step,Car->Gas,int32(Car->Integrity));
            if (Powered && Step>0)
                UE_LOG(LogTemp,Display,TEXT("POWER_INPUT pass=%d step=%d gas=%.2f hand=%d turn=%.2f"),
                    Pass,Step,Car->Gas,int32(Car->Brake),Car->Turn);
            Car->Gas=Fast && Step>=16 ? -1.f : .25f;
            Car->Turn=Step>=4 ? Lock : 0;
            if (Switchback && Step>=36 && Step<84) Car->Turn=-Lock;
            Car->Brake=Drift && Step>=8;
            if (Car->Brake) Car->Gas=Powered ? 1.f : 0.f;
            Car->InputTime=World->TimeSeconds;
        }
        else
        {
            Car->Handwheel=Lock;
            Car->Speed=0;
        }
        const auto GetParts=[](FName Name) -> const TArray<TObjectPtr<UStaticMeshComponent>>&
        {
            const auto* Prop=FindFProperty<FArrayProperty>(AShadyportCar::StaticClass(),Name);
            check(Prop);
            return *Prop->ContainerPtrToValuePtr<TArray<TObjectPtr<UStaticMeshComponent>>>(Car.Get());
        };
        const auto& Wheels=GetParts(TEXT("FleetWheels"));
        const auto& Brakes=GetParts(TEXT("FleetBrakes"));
        if (Drift && Step>0)
        {
            static const auto* RearLock=FindFProperty<FBoolProperty>(AShadyportCar::StaticClass(),TEXT("bRearLocked"));
            double MaxAxis=0.,MaxOffset=0.;
            for (int32 J=0;J<Wheels.Num() && Brakes.IsValidIndex(J);++J)
            {
                MaxAxis=FMath::Max(MaxAxis,FVector::Distance(Wheels[J]->GetRightVector(),Brakes[J]->GetRightVector()));
                MaxOffset=FMath::Max(MaxOffset,FVector::Distance(Wheels[J]->GetComponentLocation(),Brakes[J]->GetComponentLocation()));
            }
            UE_LOG(LogTemp,Display,TEXT("DRIFT_CHECK pass=%d step=%d slip=%.2f locked=%d wheels=%d brakes=%d axis=%.6f gap=%.5f hp=%d"),
                Pass,Step,Car->Slip,int32(RearLock && RearLock->GetPropertyValue_InContainer(Car.Get())),
                Wheels.Num(),Brakes.Num(),MaxAxis,MaxOffset,int32(Car->Integrity));
        }
        for (int32 I=0;I<Wheels.Num();++I)
        {
            const auto* Wheel=Wheels[I].Get();
            const auto Hub=Wheel->GetRelativeLocation();
            if (Hub.X<=0 || Hub.Y*Side<=0 || !Brakes.IsValidIndex(I)) continue;
            const FVector Centre=Wheel->GetComponentLocation();
            const FVector Offset=Car->GetActorQuat().RotateVector(FVector(-.18,Side,.05)*(Model==3 ? 205. : 137.));
            Camera->SetActorLocationAndRotation(Centre+Offset,(-Offset).Rotation());
            PC->SetViewTarget(Camera.Get());
            if (Fast && PC->PlayerCameraManager) PC->PlayerCameraManager->UpdateCamera(0.f);
            if (Moving)
            {
                const auto Axis=Wheel->GetRightVector();
                UE_LOG(LogTemp,Display,TEXT("BRAKE_DRIVE run=%d step=%d speed=%.2f heading=%.2f x=%.1f y=%.1f spin=%.2f steer=%.3f axis=%.6f delta=%.4f"),
                    Pass,Step,Car->Speed*.036,Car->GetActorRotation().Yaw,Car->GetActorLocation().X,Car->GetActorLocation().Y,
                    Wheel->GetRelativeRotation().Pitch,Brakes[I]->GetRelativeRotation().Yaw,
                    FVector::Distance(Axis,Brakes[I]->GetRightVector()),FVector::Distance(Centre,Brakes[I]->GetComponentLocation()));
            }
            const bool AtSwitch=Step==36 || Step==38 || Step==42 || Step==82 ||
                                Step==84 || Step==86 || Step==90 || Step==130;
            static int32 Sample=0;
            if (Step==0) Sample=0;
            constexpr double Stations[]={1500,2100,2600,3510,3600,3770,4040,4800,4900,5070,5350};
            const double Along=Centre.X-Course.X;
            if (Rough)
                UE_LOG(LogTemp,Display,TEXT("ROUGH pass=%d step=%d along=%.1f stroke=%.3f rise=%.2f"),Pass,Step,Along,
                    Car->WheelStroke(I),Car->GetActorLocation().Z-Course.Z);
            if (Rough ? (Sample<int32(UE_ARRAY_COUNT(Stations)) && Along>=Stations[Sample]) :
                Switchback ? AtSwitch : Moving ? (Step==14 || Step==28 || Step==(Fast ? 36 : 44)) : Frame%28==25)
            {
                FString Folder;
                FParse::Value(FCommandLine::Get(),TEXT("BrakeShots="),Folder);
                FString Label=FString::Printf(TEXT("car%d_side%d_turn%d"),Model,Side,Lock);
                if (Moving) Label+=FString::Printf(TEXT("_f%d"),Rough ? Sample++ : Step);
                if (Fast) Label=FString::Printf(TEXT("v%d_"),EntryKmh)+Label;
                UE_LOG(LogTemp,Display,TEXT("BRAKE_VIEW %s wheel=%.3f caliper=%.3f delta=%.3f"),*Label,
                    Wheel->GetRelativeRotation().Yaw,Brakes[I]->GetRelativeRotation().Yaw,
                    FVector::Distance(Centre,Brakes[I]->GetComponentLocation()));
                FScreenshotRequest::RequestScreenshot(Folder/(Label+TEXT(".png")),false,false);
            }
            break;
        }
        ++Frame;
    }
    FDelayedAutoRegisterHelper BrakeViewHook(EDelayedRegisterRunPhase::EndOfEngineInit,[]()
    {
        FString Folder;
        if (FParse::Value(FCommandLine::Get(),TEXT("BrakeShots="),Folder))
            FWorldDelegates::OnWorldPostActorTick.AddStatic(&CaptureBrakes);
    });
}
#endif
