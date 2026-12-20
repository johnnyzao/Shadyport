#include "CoreMinimal.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "ShadyportBlock.h"
#include "ShadyportCharacter.h"
#include "ShadyportGameState.h"
#include "GameFramework/PlayerController.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

static FVector LamboRampStart(int32 Side)
{
    return FShadyportBlock::Origin+FVector(-6500,-4600+Side*575,73);
}

static FAutoConsoleCommand RampDriveCommand(TEXT("Shadyport.DriveRamps"),TEXT("Start a manual Lambo run in the standalone TestZone."),
    FConsoleCommandDelegate::CreateLambda([](){
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
        {
            UWorld* W=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
            if (!W || !W->HasBegunPlay()) return true;
            if (W->GetNetMode()!=NM_Standalone || !W->GetMapName().EndsWith(TEXT("TestZone"))) return false;
            auto* PC=W->GetFirstPlayerController();
            auto* P=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
            auto* GS=W->GetGameState<AShadyportGameState>();
            if (!P || !GS || !GS->Block || GS->Elapsed()<0) return W->GetTimeSeconds()<30;
            if (P->Ride) return false;
            const FVector Start=LamboRampStart(1);
            FActorSpawnParameters Params;
            Params.Owner=PC;
            auto* Car=W->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator,Params);
            if (!Car || !Car->SelectFleetCar(7))
            {
                if (Car) Car->Destroy();
                UE_LOG(LogTemp,Warning,TEXT("RAMP_DRIVE spawn failed"));
                return false;
            }
            Car->SetGarageHome(Start);
            Car->SetActorLocationAndRotation(Start,FRotator::ZeroRotator);
            Car->ResetMotion();
            Car->bEast=P->East();
            GS->Block->Shop.Fleet.Add(Car);
            P->SetActorLocation(Start+FVector(0,-180,25));
            PC->SetControlRotation(FRotator::ZeroRotator);
            P->UseCar();
            UE_LOG(LogTemp,Display,TEXT("RAMP_DRIVE model=%d driver=%d position=%s"),Car->FleetIndex(),
                int32(Car->Driver==P),*Car->GetActorLocation().ToString());
            return false;
        }),2.f);
    }));

static FAutoConsoleCommand RampThrottleCommand(TEXT("Shadyport.TestRampThrottle"),TEXT("Drive the Lambo from rest with throttle only."),
    FConsoleCommandDelegate::CreateLambda([](){
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
        {
            UWorld* W=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
            if (!W || !W->HasBegunPlay()) return true;
            if (W->GetNetMode()!=NM_Standalone || !W->GetMapName().EndsWith(TEXT("TestZone"))) return false;
            auto* PC=W->GetFirstPlayerController();
            auto* P=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
            auto* GS=W->GetGameState<AShadyportGameState>();
            if (!P || !GS || GS->Elapsed()<0) return W->GetTimeSeconds()<30;
            if (P->Ride) return false;
            for (bool Diagonal : {false,true})
            for (int32 Side : {-1,0,1})
            for (int32 Hz : {30,60,120})
            {
                if (Diagonal && !Side) continue;
                FActorSpawnParameters Params;
                Params.Owner=PC;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                const FRotator Heading(0,Diagonal ? Side*12. : 0.,0);
                const FVector Start=Diagonal ? FShadyportBlock::Origin+FVector(350, -4600+Side*90.,73)
                    -Heading.Vector()*6850. : LamboRampStart(Side);
                auto* Car=W->SpawnActor<AShadyportCar>(Start,Heading,Params);
                if (!Car || !Car->SelectFleetCar(7))
                {
                    if (Car) Car->Destroy();
                    UE_LOG(LogTemp,Error,TEXT("THROTTLE FAIL spawn"));
                    continue;
                }
                Car->SetGarageHome(Start);
                Car->SetActorLocationAndRotation(Start,Heading);
                Car->ResetMotion();
                Car->Driver=P;
                P->Ride=Car;
                double Entry=0., Bank=0.;
                bool Inverted=false, Air=false;
                for (int32 I=0;I<10*Hz;++I)
                {
                    Car->InputTime=W->GetTimeSeconds();
                    Car->Gas=1.f;
                    Car->Brake=false;
                    Car->Turn=0;
                    Car->Tick(1.f/Hz);
                    if (!Entry && Car->GetActorLocation().X>350.) Entry=Car->Speed*.036;
                    Bank=FMath::Max(Bank,FMath::Abs(Car->GetActorRotation().Roll));
                    Air|=Car->IsAirborne();
                    Inverted|=Car->GetActorUpVector().Z<0.;
                    if (Inverted || Car->GetActorLocation().X>5700.) break;
                }
                const bool Ok=Entry>0 && Air && (Side ? Inverted : !Inverted && Bank<5. && Car->GetActorLocation().X>5700.);
                UE_LOG(LogTemp,Display,TEXT("THROTTLE %s side=%d hz=%d kmh=%.1f bank=%.1f air=%d inverted=%d x=%.0f diagonal=%d"),
                    Ok ? TEXT("PASS") : TEXT("FAIL"),Side,Hz,Entry,Bank,int32(Air),int32(Inverted),Car->GetActorLocation().X,int32(Diagonal));
                P->Ride=nullptr;
                Car->Driver=nullptr;
                Car->Destroy();
            }
            return false;
        }),3.f);
    }));

static FAutoConsoleCommand EdgeFlightCommand(TEXT("Shadyport.TestEdgeFlight"),TEXT("Exit diagonally across the high ramp edge."),
    FConsoleCommandDelegate::CreateLambda([](){
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
        {
            UWorld* W=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
            if (!W || !W->HasBegunPlay()) return true;
            if (W->GetNetMode()!=NM_Standalone || !W->GetMapName().EndsWith(TEXT("TestZone"))) return false;
            for (int32 Side : {-1,1})
            for (int32 Hz : {30,60,120})
            {
                FActorSpawnParameters Params;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                const FVector Start=FShadyportBlock::Origin+FVector(350,-4600+Side*150,73);
                auto* Car=W->SpawnActor<AShadyportCar>(Start,FRotator(0,Side*18.,0),Params);
                if (!Car || !Car->SelectFleetCar(7))
                {
                    if (Car) Car->Destroy();
                    UE_LOG(LogTemp,Error,TEXT("EDGEFLIGHT FAIL spawn"));
                    continue;
                }
                int32 Frames=0, Flights=0, Settled=0;
                double Bank=0., Peak=0.;
                Car->Speed=2700;
                for (int32 I=0;I<2*Hz;++I)
                {
                    const bool Flying=Car->IsAirborne();
                    Car->Tick(1.f/Hz);
                    if (Flying!=Car->IsAirborne())
                        UE_LOG(LogTemp,Display,TEXT("EDGE_CONTACT t=%.3f air=%d pos=%s roll=%.1f"),double(I)/Hz,int32(!Flying),*Car->GetActorLocation().ToString(),Car->GetActorRotation().Roll);
                    if (!Car->IsAirborne())
                    {
                        // Stop before crossing into the neighbouring ramp lane.
                        if (Frames && ++Settled>=Hz/6) break;
                        continue;
                    }
                    Settled=0;
                    if (!Flying) ++Flights;
                    ++Frames;
                    Bank=FMath::Max(Bank,Side*Car->GetActorRotation().Roll);
                    Peak=FMath::Max(Peak,Car->GetActorLocation().Z-73.);
                }
                const bool Ok=Flights==1 && Frames>Hz/5 && Bank>5. && !Car->IsAirborne() && !Car->IsOverturned()
                    && FMath::Abs(Car->GetActorLocation().Z-73.)<1. && Car->Speed>0;
                UE_LOG(LogTemp,Display,TEXT("EDGEFLIGHT %s side=%d hz=%d seconds=%.3f bank=%.1f peak=%.1f"),
                    Ok ? TEXT("PASS") : TEXT("FAIL"),Side,Hz,double(Frames)/Hz,Bank,Peak);
                Car->Destroy();
            }
            return false;
        }));
    }));

static FAutoConsoleCommand RollTestCommand(TEXT("Shadyport.TestRollover"),TEXT("Drive both edges of the high ramp in TestZone."),
    FConsoleCommandDelegate::CreateLambda([](){
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
        {
            UWorld* W=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
            if (!W || !W->HasBegunPlay()) return true;
            if (W->GetNetMode()!=NM_Standalone || !W->GetMapName().EndsWith(TEXT("TestZone"))) return false;
            for (int32 Model:AShadyportCar::GarageCars)
            if (Model<=AShadyportCar::LastFourWheelVariant)
            for (int32 Side : {-1,1})
            for (int32 Hz : {30,60,120})
            {
                FActorSpawnParameters Params;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                const FVector Start=FShadyportBlock::Origin+FVector(350,-4600+Side*575,73);
                auto* Car=W->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator,Params);
                if (!Car || !Car->SelectFleetCar(Model))
                {
                    if (Car) Car->Destroy();
                    UE_LOG(LogTemp,Error,TEXT("TUMBLE FAIL spawn %d"),Model);
                    continue;
                }
                double MaxBank=0,PeakStep=0;
                const double Height=Car->DriveTune().CentreHeight*100.;
                const FVector LocalCentre(0,0,(Height>0 ? Height :
                    FMath::Clamp(Car->CollisionExtent().Z*.8,45.,110.))-73.);
                FVector PreviousDelta=FVector::ZeroVector;
                double Drift=0., SpinError=0.;
                bool ThreeAxes=false;
                int32 FreeSteps=0;
                bool PreviousFree=false;
                int32 Still=0;
                bool Inverted=false;
                for (int32 I=0;I<12*Hz && Still<Hz/2;++I)
                {
                    if (MaxBank<20.) Car->Speed=3600;
                    const bool Flying=Car->IsAirborne();
                    const FVector Momentum=Car->RollMomentumForTest();
                    const FQuat StartQ=Car->GetActorQuat();
                    const FRotator Before=Car->GetActorRotation();
                    const FVector From=Car->GetActorLocation();
                    Car->Tick(1.f/Hz);
                    const double Roll=Car->GetActorRotation().Roll;
                    // At 120 Hz a tick in flight contains exactly one substep.
                    // Coarser ticks can hide a bounce between two airborne samples.
                    if (Hz==120 && Flying && Car->IsAirborne())
                    {
                        const FVector Delta=Car->GetActorLocation()-From+
                            Car->GetActorQuat().RotateVector(LocalCentre)-StartQ.RotateVector(LocalCentre);
                        const FVector Turn=(Car->GetActorQuat()*StartQ.Inverse()).ToRotationVector()*Hz;
                        ThreeAxes|=FMath::Min3(FMath::Abs(Turn.X),FMath::Abs(Turn.Y),FMath::Abs(Turn.Z))>.01;
                        SpinError=FMath::Max(SpinError,(Car->RollMomentumForTest()-Momentum).Size());
                        if (PreviousFree)
                        {
                            ++FreeSteps;
                            Drift=FMath::Max(Drift,(Delta-PreviousDelta-FVector(0,0,W->GetGravityZ()/(Hz*Hz))).Size());

                        }
                        PreviousFree=true;
                        PreviousDelta=Delta;

                    }
                    else PreviousFree=false;
                    PeakStep=FMath::Max(PeakStep,FMath::RadiansToDegrees(Car->GetActorQuat().AngularDistance(StartQ)));
                    MaxBank=FMath::Max(MaxBank,Roll*Side);
                    Inverted|=Car->IsOverturned();
                    Still=From.Equals(Car->GetActorLocation(),.1) && Car->GetActorRotation().Equals(Before,.1)
                        && !Car->IsAirborne() && Car->Speed==0 ? Still+1 : 0;
                }
                const FVector End=Car->GetActorLocation();
                if (Hz==120)
                    UE_LOG(LogTemp,Display,TEXT("ROLL_FREE model=%d side=%d samples=%d drift=%.6f momentum=%.6f xyz=%d contacts=%d"),
                        Model,Side,FreeSteps,Drift,SpinError,int32(ThreeAxes),int32(Car->RollContactsForTest));
                const bool Ok=Inverted && MaxBank>90 && PeakStep<360./Hz+3 && Still>=Hz/2 && End.Z>0
                    && (Hz!=120 || (FreeSteps>0 && ThreeAxes && Car->RollContactsForTest!=0)) && Drift<.001 && SpinError<.001;
                UE_LOG(LogTemp,Display,TEXT("TUMBLE %s %d %d hz=%d max=%.1f step=%.1f final=%.1f x=%.0f z=%.1f still=%d"),
                    Ok ? TEXT("PASS") : TEXT("FAIL"),Model,Side,Hz,MaxBank,PeakStep,Car->GetActorRotation().Roll,End.X,End.Z,Still);
                Car->Destroy();
            }
            return false;
        }),3.f);
    }));

static FAutoConsoleCommand WheelTestCommand(TEXT("Shadyport.TestWheelTravel"),TEXT("Check independent suspension in TestZone."),
    FConsoleCommandDelegate::CreateLambda([](){
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
        {
            UWorld* W=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
            if (!W || !W->HasBegunPlay()) return true;
            if (W->GetNetMode()!=NM_Standalone || !W->GetMapName().EndsWith(TEXT("TestZone"))) return false;
            for (int32 Model:AShadyportCar::GarageCars)
            for (int32 Lane=0;Lane<2;++Lane)
            for (int32 Side : {-1,1})
            {
                const bool Bike=Model>AShadyportCar::LastFourWheelVariant && Model!=AShadyportCar::UrusVariant;
                if (Bike && Side<0) continue;
                FActorSpawnParameters Params;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                const FVector Start=FShadyportBlock::Origin+FVector(350,(Lane ? -2600 : -4600)+(Bike ? 0 : Side*575),73);
                auto* Car=W->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator,Params);
                if (!Car || !Car->SelectFleetCar(Model))
                {
                    if (Car) Car->Destroy();
                    UE_LOG(LogTemp,Error,TEXT("WHEEL FAIL spawn %d"),Model);
                    continue;
                }
                double Split=0,Bank=0,Residual=0,MaxStep=0;
                bool Valid=true;
                for (int32 I=0;I<700 && Car->GetActorLocation().X<6050;++I)
                {
                    const double Prev=Car->GetActorLocation().Z;
                    Car->Speed=650;
                    Car->Tick(1.f/60);
                    MaxStep=FMath::Max(MaxStep,FMath::Abs(Car->GetActorLocation().Z-Prev));
                    const double Roll=Car->GetActorRotation().Roll;
                    Bank=FMath::Max(Bank,Roll*Side);
                    double Low=12,High=-12;
                    Residual=0;
                    for (float Stroke:Car->WheelTravel)
                    {
                        Low=FMath::Min(Low,double(Stroke));
                        High=FMath::Max(High,double(Stroke));
                        Residual=FMath::Max(Residual,FMath::Abs(double(Stroke)));
                    }
                    Split=FMath::Max(Split,High-Low);
                    Valid &= Car->WheelTravel.Num()==(Bike ? 2 : Model==3 ? 6 : 4) &&
                        Low>=-12. && High<=10. && !Car->IsAirborne() && FMath::Abs(Roll)<31.;
                    if (Car->Speed==0) break;
                }
                const FVector End=Car->GetActorLocation();
                Valid &= End.X>=6050 && FMath::Abs(End.Z-73)<1 && Residual<.2 && Split>.5 &&
                    (Bike || Bank>5.) && MaxStep<6. && FMath::Abs(Car->GetActorRotation().Roll)<.1;
                UE_LOG(LogTemp,Display,TEXT("WHEEL %s %d %d %d x=%.0f split=%.2f bank=%.2f step=%.2f rest=%.2f"),
                    Valid ? TEXT("PASS") : TEXT("FAIL"),Model,Lane,Side,End.X,Split,Bank,MaxStep,Residual);
                Car->Destroy();
            }
            return false;
        }),3.f);
    }));

static FAutoConsoleCommand RampTestCommand(TEXT("Shadyport.TestRamps"),TEXT("Drive the TestZone slopes."),
    FConsoleCommandDelegate::CreateLambda([](){
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
        {
            UWorld* W=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
            if (!W || !W->HasBegunPlay()) return true;
            if (W->GetNetMode()!=NM_Standalone || !W->GetMapName().EndsWith(TEXT("TestZone"))) return false;
            for (int32 Model:AShadyportCar::GarageCars)
            if (Model<=AShadyportCar::LastFourWheelVariant)
            for (int32 Lane=0;Lane<2;++Lane)
            for (float Approach : {600.f,2000.f,3600.f})
            {
                FActorSpawnParameters Params;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                const FVector Start=FShadyportBlock::Origin+FVector(400,Lane ? -2600 : -4600,73);
                auto* Car=W->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator,Params);
                if (!Car || !Car->SelectFleetCar(Model))
                {
                    UE_LOG(LogTemp,Error,TEXT("RAMP spawn failed %d"),Model);
                    if (Car) Car->Destroy();
                    continue;
                }
                const double Target=FMath::RadiansToDegrees(FMath::Atan2(Lane ? 130. : 240.,2200.));
                bool Up=false,Down=false;
                int32 Frames=0,Landings=0,AfterLanding=0;
                double Peak=0,Compression=0;
                float LaunchSpeed=0;
                bool Inertia=true;
                for (int32 I=0;I<900;++I)
                {
                    const bool Flying=Car->IsAirborne();
                    if (!Flying) Car->Speed=Approach;
                    Car->Tick(1.f/60);
                    if (Car->IsAirborne())
                    {
                        if (!Flying) LaunchSpeed=Car->Speed;
                        Inertia &= FMath::Abs(Car->Speed-LaunchSpeed)<1;
                        ++Frames;
                        Peak=FMath::Max(Peak,Car->GetActorLocation().Z-73.-(Lane ? 130. : 240.));
                    }
                    else if (Flying) ++Landings;
                    if (Landings)
                    {
                        ++AfterLanding;
                        Compression=FMath::Max(Compression,-double(Car->SuspensionTravel));
                    }
                    const double X=Car->GetActorLocation().X, Pitch=Car->GetActorRotation().Pitch;
                    if (X>1600 && X<1700) Up=FMath::Abs(Pitch-Target)<.1;
                    if (X>4000 && X<4100 && !Car->IsAirborne()) Down=FMath::Abs(Pitch+Target)<.1;
                    if (X>=5700 && !Car->IsAirborne() && (!Landings || AfterLanding>=18) &&
                        FMath::Abs(Car->SuspensionTravel)<.1) break;
                    if (Car->Speed==0) break;
                }
                const FVector End=Car->GetActorLocation();
                const bool Contact=Approach==600 ? Frames==0 && Down :
                    Landings==1 && Frames>0 && Inertia && Peak>0 && Compression>1;
                const bool Ok=Up && Contact && End.X>=5600 && FMath::Abs(End.Z-73)<1 && FMath::Abs(Car->GetActorRotation().Pitch)<.1 && !Car->IsAirborne();
                UE_LOG(LogTemp,Display,TEXT("RAMP %d %d %.0f %s x=%.1f z=%.1f up=%d down=%d frames=%d peak=%.1f land=%d spring=%.1f inertia=%d"),Model,Lane,Approach,Ok ? TEXT("PASS") : TEXT("FAIL"),End.X,End.Z,Up,Down,Frames,Peak,Landings,Compression,Inertia);
                Car->Destroy();
            }
            return false;
        }),3.f);
    }));
#endif
