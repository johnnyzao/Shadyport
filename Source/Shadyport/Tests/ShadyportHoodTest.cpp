#include "CoreMinimal.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "ShadyportBlock.h"
#include "ShadyportFleetHeight.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputCoreTypes.h"
#include "UnrealClient.h"

namespace HoodTest
{
    struct FSession
    {
        TWeakObjectPtr<AShadyportCar> Car;
        TWeakObjectPtr<ACameraActor> Camera;
        float Time=0;
        bool Auto=true,Pressed=false;
        int32 Index=4, Check=0;
        double Yaw=22.35, Elevation=20.63;
        const bool Tidal=FParse::Param(FCommandLine::Get(),TEXT("TidalTest"));
        bool Front=false, HoodRaised=false, KeyHeld=false;
        int32 Capture=0;
        bool TickTidal(APlayerController* PC,float Dt)
        {
            Time+=FMath::Min(.08f,Dt);
            const float Phase=FMath::Fmod(Time,10.f);
            const bool BootKey=PC->IsInputKeyDown(EKeys::B);
            const bool HoodKey=PC->IsInputKeyDown(EKeys::O);
            const bool Resume=PC->IsInputKeyDown(EKeys::P);
            if (!KeyHeld && (BootKey || HoodKey || Resume))
            {
                Auto=Resume;
                if (!Resume) Front=HoodKey;
                if (BootKey) Car->bOpen=!Car->bOpen;
            }
            bool Raise=HoodKey && !KeyHeld ? !HoodRaised : HoodRaised;
            KeyHeld=BootKey || HoodKey || Resume;
            if (Auto)
            {
                Front=Phase>=5.f;
                Car->bOpen=Phase>.6f && Phase<3.65f;
                Raise=Phase>5.6f && Phase<8.65f;
            }
            if (Raise!=HoodRaised) Car->UpdateHood(0,true);
            HoodRaised=Raise;
            Car->Tick(Dt);
            Yaw+=Dt*65*(int(PC->IsInputKeyDown(EKeys::Right))-int(PC->IsInputKeyDown(EKeys::Left)));
            Elevation=FMath::Clamp(Elevation+Dt*45*(int(PC->IsInputKeyDown(EKeys::Up))-int(PC->IsInputKeyDown(EKeys::Down))),2.,80.);
            const FVector Aim=Car->GetActorLocation()+FVector(Front ? 155 : -169,0,Front ? 12 : 34);
            const FVector Dir=FRotator(Elevation,Front ? Yaw : 180-Yaw,0).Vector();
            Camera->SetActorLocationAndRotation(Aim+Dir*(Front ? 335 : 390),(-Dir).Rotation());
            const float Times[]={.4f,1.08f,2.1f,5.4f,6.1f,7.15f};
            if (Capture<6 && Time>=Times[Capture] && FParse::Param(FCommandLine::Get(),TEXT("TidalCapture")))
            {
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectDir()/TEXT("output/tidal-native")/FString::Printf(TEXT("panel%d.png"),Capture),false,false);
                UE_LOG(LogTemp,Display,TEXT("TIDAL_TEST shot=%d boot=%.1f hood=%d"),Capture,Car->OpenAngle*35.f/68.f,int(HoodRaised));
                ++Capture;
            }
            return true;
        }
        bool Tick(float Dt)
        {
            UWorld* W=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
            auto* PC=W ? W->GetFirstPlayerController() : nullptr;
            if (!PC || !W->HasBegunPlay()) return true;
            if (W->GetNetMode()!=NM_Standalone) return false;
            if (!Car.IsValid())
            {
                if ((Time+=Dt)<4) return true;
                Time=0;
                FActorSpawnParameters Settings;
                Settings.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                Car=W->SpawnActor<AShadyportCar>(Tidal ? FShadyportBlock::Origin+FVector(2321,8175,73) : FVector(-13500,10800,73),FRotator::ZeroRotator,Settings);
                Camera=W->SpawnActor<ACameraActor>();
                if (!Car.IsValid() || !Camera.IsValid()) return false;
                if (Tidal && !Car->SelectFleetCar(6)) { UE_LOG(LogTemp,Error,TEXT("TIDAL_TEST load failed"));return false; }
                Car->SetActorTickEnabled(false);
                Car->SetActorEnableCollision(false);
                Camera->GetCameraComponent()->bConstrainAspectRatio=false;
                Camera->GetCameraComponent()->FieldOfView=60;
                if (auto* HUD=PC->GetHUD()) HUD->bShowHUD=false;
                if (FParse::Param(FCommandLine::Get(),TEXT("HoodCheck"))) Check=Index=1;
            }
            if (!Camera.IsValid()) return false;
            if (PC->IsInputKeyDown(EKeys::BackSpace))
            {
                if (PC->GetPawn()) PC->SetViewTarget(PC->GetPawn());
                if (auto* HUD=PC->GetHUD()) HUD->bShowHUD=true;
                Camera->Destroy();
                Car->Destroy();
                return false;
            }
            if (PC->GetViewTarget()!=Camera.Get()) PC->SetViewTarget(Camera.Get());
            if (Tidal) return TickTidal(PC,Dt);
            const FKey Numbers[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
            for (int32 I=0;I<5;I++) if (PC->IsInputKeyDown(Numbers[I])) {Index=I+1;Check=0;}
            if (Car->FleetIndex()!=Index)
            {
                if (!Car->SelectFleetCar(Index)) { UE_LOG(LogTemp,Error,TEXT("HoodTest failed %d"),Index);return false; }
                Car->Tick(0);
                Time=0;
                Auto=true;
                UE_LOG(LogTemp,Display,TEXT("HoodTest car %d ready"),Index);
            }
            const bool Down=PC->IsInputKeyDown(EKeys::O);
            if (Down && !Pressed) { Auto=false;Check=0; }
            Time+=FMath::Min(.08f,Dt);
            const float T=FMath::Fmod(Time,4.5f);
            Car->UpdateHood(Dt,Down && !Pressed,Auto ? FMath::Clamp(FMath::Min((T-.55f)/.95f,(3.82f-T)/.72f),0.f,1.f) : -1.f);
            Pressed=Down;
            const FVector Framing[]={{0,0,0},{121,85,252},{185,109,265},{277,189,393},{184,110,324},{190.5,104,316}};
            const FVector F=Framing[Index];
            Yaw+=Dt*65*(int(PC->IsInputKeyDown(EKeys::Right))-int(PC->IsInputKeyDown(EKeys::Left)));
            Elevation=FMath::Clamp(Elevation+Dt*45*(int(PC->IsInputKeyDown(EKeys::Up))-int(PC->IsInputKeyDown(EKeys::Down))),2.,80.);
            const FVector Aim=Car->GetActorLocation()+FVector(F.X,0,ShadyportFleetHeight::Raise(Index,F.Y+10.5)-73);
            const FVector Dir=FRotator(Elevation,Yaw,0).Vector();
            Camera->SetActorLocationAndRotation(Aim+Dir*F.Z*1.08,(-Dir).Rotation());
            if (Check && Time>2.25f)
            {
                FScreenshotRequest::RequestScreenshot(FPaths::ProjectDir()/TEXT("output/hood-qu17")/FString::Printf(TEXT("hood%d.png"),Index),false,false);
                if (++Check>5) {Check=0;Index=4;} else Index=Check;
            }
            return true;
        }
    };
    FAutoConsoleCommand Start(TEXT("Shadyport.HoodTest"),TEXT("Local bonnet test. 1-5 select, arrows orbit, O toggle, Backspace exit."),
        FConsoleCommandDelegate::CreateLambda([](){
            FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([S=FSession()](float Dt) mutable {return S.Tick(Dt);}));
        }));
}
#endif
