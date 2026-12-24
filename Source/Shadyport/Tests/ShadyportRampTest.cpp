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
#include "Camera/CameraActor.h"
#include "Components/BoxComponent.h"
#include "TimerManager.h"
#include "UnrealClient.h"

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
            const bool RampBikes=FParse::Param(FCommandLine::Get(),TEXT("RampBikes"));
            const FVector Start=LamboRampStart(RampBikes ? 0 : 1);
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
            if (RampBikes)
            {
                for (int32 Model : {8,9})
                {
                    const FVector Spot=Start+FVector(100,Model==8 ? -450. : 450.,0);
                    auto* Bike=W->SpawnActor<AShadyportCar>(Spot,FRotator::ZeroRotator,Params);
                    if (!Bike || !Bike->SelectFleetCar(Model))
                    {
                        if (Bike) Bike->Destroy();
                        UE_LOG(LogTemp,Warning,TEXT("RAMP_BIKE failed model=%d"),Model);
                        continue;
                    }
                    Bike->SetGarageHome(Spot);
                    Bike->SetActorLocationAndRotation(Spot,FRotator::ZeroRotator);
                    Bike->ResetMotion();
                    Bike->bEast=P->East();
                    GS->Block->Shop.Fleet.Add(Bike);
                    UE_LOG(LogTemp,Display,TEXT("RAMP_BIKE model=%d position=%s"),Bike->FleetIndex(),*Bike->GetActorLocation().ToString());
                }
            }
            UE_LOG(LogTemp,Display,TEXT("RAMP_DRIVE model=%d driver=%d position=%s"),Car->FleetIndex(),
                int32(Car->Driver==P),*Car->GetActorLocation().ToString());
            return false;
        }),2.f);
    }));

static FAutoConsoleCommand FleetDriveCommand(TEXT("Shadyport.TestRoadDynamics"),TEXT("Check driven vehicles on the TestZone straight."),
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
            for (int32 Model:AShadyportCar::GarageCars)
            for (int32 Hz:{30,60,120})
            for (int32 Side:{-1,0,1})
            {
                const FVector Start=FShadyportBlock::Origin+FVector(-1700,8175,73);
                FActorSpawnParameters Params;
                Params.Owner=PC;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                auto* Car=W->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator,Params);
                if (!Car || !Car->SelectFleetCar(Model))
                {
                    if (Car) Car->Destroy();
                    UE_LOG(LogTemp,Error,TEXT("ROAD FAIL spawn %d"),Model);
                    continue;
                }
                Car->SetActorLocationAndRotation(Start,FRotator::ZeroRotator);
                Car->Driver=P;
                P->Ride=Car;
                float Peak=0,Slip=0,Lift=0;
                bool Ok=true;
                for (int I=0;I<4*Hz;++I)
                {
                    const float T=float(I)/Hz;
                    Car->InputTime=W->GetTimeSeconds();
                    Car->Gas=T<2 ? 1 : -1;
                    Car->Brake=T>=2;
                    Car->Turn=T>1.3f && T<1.6f ? Side : 0;
                    Car->BikePitchInput=!Side && T<1.8f ? 1 : 0;
                    Car->Tick(1.f/Hz);
                    Peak=FMath::Max(Peak,Car->Speed);
                    Slip=FMath::Max(Slip,FMath::Abs(Car->Slip));
                    Lift=FMath::Max(Lift,Car->WheeliePhase);
                    Ok&=FMath::IsFinite(Car->Speed) && Car->Speed>=0 && !Car->IsAirborne() && !Car->IsOverturned();
                }
                const float Yaw=Car->GetActorRotation().Yaw;
                Ok&=Peak>650 && Car->Speed==0 && Slip<45 && (Side ? Side*Yaw>1.f : FMath::Abs(Yaw)<.5f);
                if (!Side && Car->IsMotorcycle()) Ok&=Lift>.7f && Car->WheeliePhase==0;
                UE_LOG(LogTemp,Display,TEXT("ROAD %s model=%d hz=%d side=%d peak=%.1f yaw=%.1f slip=%.2f lift=%.2f end=%.1f"),
                    Ok ? TEXT("PASS") : TEXT("FAIL"),Model,Hz,Side,Peak,Yaw,Slip,Lift,Car->Speed);
                P->Ride=nullptr;
                Car->Driver=nullptr;
                Car->Destroy();
            }
            return false;
        }),3.f);
    }));

static FAutoConsoleCommand ContactReleaseCommand(TEXT("Shadyport.TestContactRelease"),TEXT("Reverse out of bumper and pole overlaps in TestZone."),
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

            const FVector Start=FShadyportBlock::Origin+FVector(-1700,8175,73);
            FActorSpawnParameters Params;
            Params.Owner=PC;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            for (int32 Model:AShadyportCar::GarageCars)
            for (int32 Hz:{30,60,120})
            {
                auto* Lead=W->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator,Params);
                if (!Lead || !Lead->SelectFleetCar(Model))
                {
                    if (Lead) Lead->Destroy();
                    UE_LOG(LogTemp,Error,TEXT("RELEASE FAIL spawn %d"),Model);
                    continue;
                }
                if (Lead->IsMotorcycle()) { Lead->Destroy(); continue; }
                Lead->SetActorLocationAndRotation(Start,FRotator::ZeroRotator);
                // Seed the contact left by rotation, independent of the impact impulse.
                double Nose=0.,Tail=0.;
                TInlineComponentArray<UBoxComponent*> Boxes(Lead);
                for (const auto* Box:Boxes)
                {
                    if (Box->GetCollisionEnabled()==ECollisionEnabled::NoCollision) continue;
                    Nose=FMath::Max(Nose,Box->GetRelativeLocation().X+Box->GetScaledBoxExtent().X);
                    Tail=FMath::Max(Tail,-Box->GetRelativeLocation().X+Box->GetScaledBoxExtent().X);
                }
                const FVector Behind=Start+FVector(5.-Nose-Tail,55.,0.);
                auto* Rear=W->SpawnActor<AShadyportCar>(Behind,FRotator::ZeroRotator,Params);
                if (!Rear || !Rear->SelectFleetCar(Model))
                {
                    if (Rear) Rear->Destroy();
                    Lead->Destroy();
                    UE_LOG(LogTemp,Error,TEXT("RELEASE FAIL rear %d"),Model);
                    continue;
                }
                Rear->SetActorLocationAndRotation(Behind,FRotator::ZeroRotator);
                auto* Pole=W->SpawnActor<AActor>();
                auto* Post=NewObject<UBoxComponent>(Pole);
                Pole->SetRootComponent(Post);
                Post->InitBoxExtent(FVector(10,10,150));
                Post->SetCollisionProfileName(TEXT("BlockAll"));
                Post->SetWorldLocation(Start+FVector(Nose+10.-27.,-35.,70.));
                Post->RegisterComponent();

                const auto Drive=[&](AShadyportCar* Car,int Frames,float Pedal)
                {
                    Car->Driver=P;
                    P->Ride=Car;
                    const double X=Car->GetActorLocation().X;
                    for (int I=0;I<Frames;++I)
                    {
                        Car->InputTime=W->GetTimeSeconds();
                        Car->Gas=Pedal;
                        Car->Brake=false;
                        Car->Tick(1.f/Hz);
                    }
                    P->Ride=nullptr;
                    Car->Driver=nullptr;
                    return Car->GetActorLocation().X-X;
                };
                const double RearTravel=-Drive(Rear,2*Hz,-1.f);
                const double Clearance=-Drive(Lead,Hz/2,1.f)-27.;
                const double LeadTravel=-Drive(Lead,Hz,-1.f);
                const bool Ok=RearTravel>LeadTravel+32. && LeadTravel>60. && Clearance>=-2. && Clearance<5.;
                UE_LOG(LogTemp,Display,TEXT("RELEASE %s model=%d hz=%d rear=%.1f lead=%.1f gap=%.1f"),
                    Ok ? TEXT("PASS") : TEXT("FAIL"),Model,Hz,RearTravel,LeadTravel,Clearance);
                Pole->Destroy();
                Rear->Destroy();
                Lead->Destroy();
            }
            return false;
        }),3.f);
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
            // Same throttle and run-up, varying only where the tyres meet
            // the ramp. The inside lanes and shallow crossing stay on deck.
            for (int Path : {0,1,2,3})
            for (int32 Side : {-1,0,1})
            for (int32 Hz : {30,60,120})
            {
                if (Path && !Side) continue;
                FActorSpawnParameters Params;
                Params.Owner=PC;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                const double Angle=Path==1 ? 12. : Path==3 ? 2. : 0.;
                const FRotator Heading(0,Side*Angle,0);
                const double Offset=Path==0 ? 575. : Path==2 ? 350. : 90.;
                const FVector Start=FShadyportBlock::Origin+FVector(350,-4600+Side*Offset,73)
                    -Heading.Vector()*6850.;
                const bool FullSupport=!Side || Path>=2;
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
                    if (FullSupport ? Car->GetActorLocation().X>5700. && Air && !Car->IsAirborne() :
                        Inverted || Car->GetActorLocation().X>5700.) break;
                }
                const bool Level=!Inverted && Bank<5. && !Car->IsAirborne() &&
                    Car->GetActorLocation().X>5700. && FMath::Abs(Car->GetActorLocation().Z-73.)<3.;
                const bool Ok=Entry>0 && Air && (FullSupport ? Level : Bank>15. && (Inverted || Car->RollContactsForTest));
                UE_LOG(LogTemp,Display,TEXT("THROTTLE %s side=%d hz=%d kmh=%.1f bank=%.1f air=%d inverted=%d x=%.0f path=%d"),
                    Ok ? TEXT("PASS") : TEXT("FAIL"),Side,Hz,Entry,Bank,int32(Air),int32(Inverted),Car->GetActorLocation().X,Path);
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
            for (float Approach : {2700.f,3055.f})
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
                Car->Speed=Approach;
                int FreeFrames=0;
                bool Conserved=true;
                for (int32 I=0;I<2*Hz;++I)
                {
                    const bool Flying=Car->IsAirborne();
                    const FVector Momentum=Car->RollMomentumForTest();
                    Car->Tick(1.f/Hz);
                    if (Flying && Car->IsAirborne() && !Car->RollContactsForTest)
                    {
                        ++FreeFrames;
                        Conserved &= Car->HasFreeBodyForTest() && Car->RollMomentumForTest().Equals(Momentum,.001);
                    }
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
                const bool Ok=Flights>=1 && Frames>Hz/5 && Bank>5. && FreeFrames>Hz/8 && Conserved
                    && Car->RollContactsForTest && Car->GetActorLocation().Z>0 && Car->Speed>0;
                UE_LOG(LogTemp,Display,TEXT("EDGEFLIGHT %s side=%d hz=%d seconds=%.3f bank=%.1f peak=%.1f speed=%.0f free=%d conserved=%d hits=%d"),
                    Ok ? TEXT("PASS") : TEXT("FAIL"),Side,Hz,double(Frames)/Hz,Bank,Peak,Approach,FreeFrames,int32(Conserved),int32(Car->RollContactsForTest));
                Car->Destroy();
            }
            return false;
        }));
    }));

static FAutoConsoleCommand RecoveryTestCommand(TEXT("Shadyport.TestRollRecovery"),TEXT("Recover from a roof landing using both steering directions."),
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
            // Approach the outer wall of each ramp from below. Measure the
            // actual body corners, then drive away in the opposite gear.
            for (int Side : {-1,1})
            for (int Angle : {55,90})
            for (int Gear : {-1,1})
            for (int Hz : {30,60,120})
            {
                FActorSpawnParameters Params;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                const double Edge=FShadyportBlock::Origin.Y+(Side<0 ? -4600 : -2600)+Side*550;
                const FVector Start(2220+FShadyportBlock::Origin.X,Edge+Side*510,73.);
                const FRotator Heading(0,-Side*Angle+(Gear<0 ? 180 : 0),0);
                auto* Car=W->SpawnActor<AShadyportCar>(Start,Heading,Params);
                if (!Car || !Car->SelectFleetCar(7))
                {
                    if (Car) Car->Destroy();
                    UE_LOG(LogTemp,Error,TEXT("SIDEWALL FAIL spawn"));
                    continue;
                }
                Car->SetActorLocationAndRotation(Start,Heading);
                Car->Driver=P;
                P->Ride=Car;
                Car->Speed=Gear*(Gear<0 ? 800.f : 1350.f);
                TInlineComponentArray<UBoxComponent*> Boxes(Car);
                double MinGap=1000.,Rise=0.,AtHit=0.;
                for (int I=0;I<Hz*2;++I)
                {
                    Car->InputTime=W->GetTimeSeconds();
                    Car->Gas=I<Hz ? 0 : -Gear;
                    Car->Brake=false;
                    Car->Tick(1.f/Hz);
                    const double Gap=Side*(Car->GetActorLocation().Y-Edge);
                    const FVector Axis=Car->GetActorQuat().UnrotateVector(FVector(0,Side,0));
                    for (const auto* Box:Boxes)
                        if (Box->GetCollisionEnabled()!=ECollisionEnabled::NoCollision)
                        MinGap=FMath::Min(MinGap,Gap+Axis.Dot(Box->GetRelativeLocation())-Axis.GetAbs().Dot(Box->GetScaledBoxExtent()));
                    Rise=FMath::Max(Rise,Car->GetActorLocation().Z-73.);
                    if (I==Hz-1) AtHit=Gap;
                }
                const double Away=Side*(Car->GetActorLocation().Y-Edge)-AtHit;
                const bool Ok=MinGap>=-1. && MinGap<10. && Rise<5. && Away>30.;
                UE_LOG(LogTemp,Display,TEXT("SIDEWALL %s side=%d angle=%d gear=%d hz=%d clearance=%.2f rise=%.2f away=%.1f"),
                    Ok ? TEXT("PASS") : TEXT("FAIL"),Side,Angle,Gear,Hz,MinGap,Rise,Away);
                P->Ride=nullptr;
                Car->Driver=nullptr;
                Car->Destroy();
            }
            // Seed the approach once. No throttle, brake or recovery after release.
            for (int Kmh : {60,75,80,100,110,120,130,140})
            for (int Grade=Kmh==75 ? 10 : 18;Grade<=18;Grade+=2)
            for (int Side : {-1,1})
            for (int Hz : {30,60,120})
            {
                FActorSpawnParameters Params;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                // Include a diagonal departure at the speed seen in the replay.
                const bool Diagonal=Kmh==75;
                const FVector Start=FShadyportBlock::Origin+FVector(350,-4600+Side*(Diagonal ? 150 : 575),73);
                auto* Car=W->SpawnActor<AShadyportCar>(Start,FRotator(0,Diagonal ? Side*double(Grade) : 0.,0),Params);
                if (!Car || !Car->SelectFleetCar(7))
                {
                    if (Car) Car->Destroy();
                    UE_LOG(LogTemp,Error,TEXT("SCRAPE FAIL spawn"));
                    continue;
                }
                Car->Driver=P;
                P->Ride=Car;
                Car->Speed=Kmh/.036;
                int Hit=-1,Stop=-1,Exit=-1;
                double Before=0.,After=0.,Half=-1.,One=-1.,Distance=0.,Peak=0.;
                bool Boundary=false;
                for (int I=0;I<10*Hz;++I)
                {
                    const FVector From=Car->GetActorLocation();
                    const double Speed=FMath::Abs(Car->Speed)*.036;
                    Car->InputTime=W->GetTimeSeconds();
                    Car->Gas=Car->Turn=0;
                    Car->Brake=false;
                    Car->Tick(1.f/Hz);
                    Peak=FMath::Max(Peak,FMath::Abs(Car->GetActorRotation().Roll));
                    if (Hit<0 && (Car->RollContactsForTest&6))
                    {
                        Hit=I;
                        Before=Speed;
                        After=FMath::Abs(Car->Speed)*.036;
                    }
                    if (Hit<0) continue;
                    if (I==Hit+Hz/2) Half=FMath::Abs(Car->Speed)*.036;
                    if (I==Hit+Hz) One=FMath::Abs(Car->Speed)*.036;
                    if (Exit<0)
                    {
                        Distance+=FVector::Dist2D(From,Car->GetActorLocation())*.01;
                        Boundary|=Car->GetActorLocation().X>=15599.;
                        if (!Car->HasFreeBodyForTest())
                        {
                            Exit=I;
                            Stop=Car->Speed==0 ? 1 : 0;
                        }
                    }
                    if (Exit>=0 && One>=0.) break;
                }
                // A full rotation can clear the roof and land directly on tyres.
                const bool OnWheels=(Car->RollContactsForTest&1) && !Car->IsAirborne() &&
                    !Car->HasFreeBodyForTest() && Car->GetActorUpVector().Z>.99;
                const bool Ok=Hit<0 ? OnWheels : Exit>=0 && !Boundary && Distance>0. &&
                    One>=0. && One<Before && (Stop!=1 || Before<50. || One<Before-15.);
                UE_LOG(LogTemp,Display,TEXT("SCRAPE %s kmh=%d heading=%d side=%d hz=%d peak=%.0f parts=%d before=%.1f after=%.1f half=%.1f one=%.1f metres=%.2f seconds=%.2f stopped=%d boundary=%d"),
                    Ok ? TEXT("PASS") : TEXT("FAIL"),Kmh,Diagonal ? Grade : 0,Side,Hz,Peak,int(Car->RollContactsForTest),Before,After,Half,One,Distance,double(Exit-Hit)/Hz,Stop,int(Boundary));
                P->Ride=nullptr;
                Car->Driver=nullptr;
                Car->Destroy();
            }
            // A banked departure can lose split support before the centre probe leaves the ramp.
            for (int Hz : {30,60,120})
            for (int Side : {-1,1})
            {
                FActorSpawnParameters Params;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                const FVector Start=LamboRampStart(0)+FVector(0,0,220);
                const FRotator Pose(0,0,Side*18.);
                auto* Car=W->SpawnActor<AShadyportCar>(Start,Pose,Params);
                if (!Car || !Car->SelectFleetCar(7))
                {
                    if (Car) Car->Destroy();
                    UE_LOG(LogTemp,Error,TEXT("BANKLAND FAIL spawn"));
                    continue;
                }
                Car->SetActorLocationAndRotation(Start,Pose);
                Car->ResetMotion();
                Car->Driver=P;
                P->Ride=Car;
                Car->Speed=2889;
                Car->StartBankedFlightForTest();
                for (int I=0;I<Hz*2;++I)
                {
                    Car->InputTime=W->GetTimeSeconds();
                    Car->Brake=false;
                    Car->Tick(1.f/Hz);
                }
                const bool Ok=!Car->IsAirborne() && !Car->HasFreeBodyForTest() && Car->GetActorUpVector().Z>.999 &&
                    Car->Speed>500 && Car->Speed<2888;
                UE_LOG(LogTemp,Display,TEXT("BANKLAND %s hz=%d side=%d up=%.3f speed=%.1f air=%d body=%d end=%s"),
                    Ok ? TEXT("PASS") : TEXT("FAIL"),Hz,Side,Car->GetActorUpVector().Z,Car->Speed,int(Car->IsAirborne()),int(Car->HasFreeBodyForTest()),*Car->GetActorLocation().ToString());
                P->Ride=nullptr;
                Car->Driver=nullptr;
                Car->Destroy();
            }
            // Start clear of the ramp so steering on the ground cannot bias the heading.
            for (int32 Model : AShadyportCar::GarageCars)
            for (int Side : {-1,1})
            for (int Hz : {30,60,120})
            {
                FActorSpawnParameters Params;
                Params.Owner=PC;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                const FVector Start=FShadyportBlock::Origin+FVector(400,-4600,523);
                auto* Car=W->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator,Params);
                if (!Car || !Car->SelectFleetCar(Model))
                {
                    if (Car) Car->Destroy();
                    UE_LOG(LogTemp,Error,TEXT("STRAIGHTAIR FAIL spawn %d"),Model);
                    continue;
                }
                Car->Driver=P;
                P->Ride=Car;
                Car->Speed=1200;
                Car->StartBankedFlightForTest();
                double Heading=0.,Deviation=0.,Bank=0.;
                int Frames=0;
                for (;Frames<Hz/3 && Car->IsAirborne();++Frames)
                {
                    Car->Turn=Side;
                    Car->Gas=0;
                    Car->Brake=false;
                    Car->InputTime=W->GetTimeSeconds();
                    Car->Tick(1.f/Hz);
                    Heading=FMath::Max(Heading,FMath::Abs(Car->GetActorRotation().Yaw));
                    Bank=FMath::Max(Bank,FMath::Abs(Car->GetActorRotation().Roll));
                    Deviation=FMath::Max(Deviation,FMath::Abs(Car->GetActorLocation().Y-Start.Y));
                }
                const double Travel=Car->GetActorLocation().X-Start.X;
                const bool Ok=Car->IsAirborne() && Frames==Hz/3 && Travel>350. && Heading<.1 && Deviation<1. && Bank<.1;
                UE_LOG(LogTemp,Display,TEXT("STRAIGHTAIR %s model=%d side=%d hz=%d heading=%.3f deviation=%.3f roll=%.3f travel=%.1f frames=%d"),
                    Ok ? TEXT("PASS") : TEXT("FAIL"),Model,Side,Hz,Heading,Deviation,Bank,Travel,Frames);
                P->Ride=nullptr;
                Car->Driver=nullptr;
                Car->Destroy();
            }
            double SoloPitch=0.;
            // Same run-up for all controls. Apply input only after take-off.
            for (int Model : {8,9})
            for (int Hz : {30,60,120})
            for (int Input : {-1,0,1,2,3,4})
            {
                FActorSpawnParameters Params;
                Params.Owner=PC;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                const FVector Start=FShadyportBlock::Origin+FVector(400,-4600,73);
                auto* Bike=W->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator,Params);
                if (!Bike || !Bike->SelectFleetCar(Model))
                {
                    if (Bike) Bike->Destroy();
                    UE_LOG(LogTemp,Error,TEXT("BIKEAIR FAIL spawn %d"),Model);
                    continue;
                }
                Bike->Driver=P;
                P->Ride=Bike;
                int Frames=0,Settling=0,Touches=0;
                double FrontPeak=0.,RearPeak=0.;
                double Pitch=0.,Bank=0.,Drift=0.,LaunchPitch=0.,Takeoff=0.;
                const int Sign=Input>2 ? 0 : FMath::Clamp(Input,-1,1);
                for (int I=0;I<Hz*4;++I)
                {
                    const bool Air=Bike->IsAirborne();
                    if (!Frames && !Air) Bike->Speed=3000;
                    Bike->Gas=Air ? (Input==4 ? -1 : int(Input==2 || Input==3)) : 0;
                    Bike->Turn=Air ? Sign : 0;
                    Bike->BikePitchInput=Air ? Sign : 0;
                    Bike->InputTime=W->GetTimeSeconds();
                    Bike->Brake=false;
                    Bike->Tick(1.f/Hz);
                    if (Bike->IsAirborne())
                    {
                        if (!Frames) { LaunchPitch=Bike->GetActorRotation().Pitch; Takeoff=Bike->Speed; }
                        ++Frames;
                        Pitch=Bike->GetActorRotation().Pitch-LaunchPitch;
                        Bank=FMath::Max(Bank,FMath::Abs(Bike->GetActorRotation().Roll));
                        Drift=FMath::Max(Drift,FMath::Abs(Bike->Speed-Takeoff));
                    }
                    // First tyre contact precedes settling the other axle.
                    if (Frames && !Bike->IsAirborne())
                    {
                        if (Air) ++Touches;
                        FrontPeak=FMath::Max(FrontPeak,double(Bike->WheelStroke(0)));
                        RearPeak=FMath::Max(RearPeak,double(Bike->WheelStroke(1)));
                        if (++Settling>=Hz/2) break;
                    }
                }
                if (Input==1) SoloPitch=Pitch;
                const bool Control=Sign ? Sign*Pitch>(Sign>0 ? 18. : 8.) && Bank<.1 &&
                    (Input!=2 || FMath::Abs(Pitch-SoloPitch)<.01) :
                    FMath::Abs(Bank)<.1 && FMath::Abs(Pitch)<.1;
                const bool Ok=Touches==1 && FrontPeak>1. && RearPeak>1. && FMath::Max(FrontPeak,RearPeak)>3. &&
                    Control && Frames>Hz/3 && Drift<1. && !Bike->IsAirborne() &&
                    Bike->GetActorUpVector().Z>.999 && FMath::Abs(Bike->GetActorLocation().Z-73.)<1.;
                UE_LOG(LogTemp,Display,TEXT("BIKEAIR %s model=%d hz=%d input=%d pitch=%.1f roll=%.1f frames=%d drift=%.2f contacts=%d front=%.2f rear=%.2f end=%s"),
                    Ok ? TEXT("PASS") : TEXT("FAIL"),Model,Hz,Input,Pitch,Bank,Frames,Drift,Touches,FrontPeak,RearPeak,*Bike->GetActorLocation().ToString());
                P->Ride=nullptr;
                Bike->Driver=nullptr;
                Bike->Destroy();
            }
            for (int32 Model:AShadyportCar::GarageCars)
            if (AShadyportCar::IsFourWheeled(Model))
            for (int32 Side : {-1,1})
            for (int32 Hz : {30,60,120})
            for (bool Early : {false,true})
            {
                FActorSpawnParameters Params;
                Params.Owner=PC;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                const FVector Start=LamboRampStart(0)+FVector(0,0,140);
                const FRotator Roof(0,0,180);
                auto* Car=W->SpawnActor<AShadyportCar>(Start,Roof,Params);
                if (!Car || !Car->SelectFleetCar(Model))
                {
                    if (Car) Car->Destroy();
                    UE_LOG(LogTemp,Error,TEXT("RECOVER FAIL spawn %d"),Model);
                    continue;
                }
                Car->SetActorLocationAndRotation(Start,Roof);
                Car->ResetMotion();
                Car->Driver=P;
                P->Ride=Car;
                Car->DropInvertedForTest(Early ? 850. : 0.);
                const auto Drive=[&](int Gas,int Steer)
                {
                    Car->InputTime=W->GetTimeSeconds();
                    Car->Gas=Gas;
                    Car->Turn=Steer;
                    Car->Brake=false;
                    Car->Tick(1.f/Hz);
                };
                if (Early) Drive(0,0);
                else for (int I=0;I<5*Hz;++I) Drive(1,Side);
                const FQuat Rest=Car->GetActorQuat();
                bool Ok=Car->GetActorUpVector().Z<-.9;
                if (!Early)
                {
                    double BeforeGas[6]={};
                    for (int I=0;I<6;++I) BeforeGas[I]=Car->WheelAngleForTest(I);
                    for (int I=0;I<Hz/2;++I) Drive(1,0);
                    bool Spun=false;
                    for (int I=0;I<6;++I) Spun|=FMath::Abs(BeforeGas[I]-Car->WheelAngleForTest(I))>.01;
                    Ok &= Spun;
                    for (int I=0;I<Hz/2;++I) Drive(0,Side);
                    Ok &= Side*Car->Handwheel>.5 && Rest.AngularDistance(Car->GetActorQuat())<.01 && !Car->HasFreeBodyForTest();
                }
                const FVector Origin=Car->GetActorLocation();
                double Towards=0.,Peak=0.,LocalRoll=0.;
                int Frames=0;
                for (;Frames<6*Hz;++Frames)
                {
                    const FQuat Before=Car->GetActorQuat();
                    const bool Hold=Car->GetActorUpVector().Z<.96;
                    Drive(Hold,Hold ? Side : 0);
                    FQuat Delta=Before.Inverse()*Car->GetActorQuat();
                    Delta.EnforceShortestArcWith(FQuat::Identity);
                    LocalRoll-=Side*Delta.ToRotationVector().X;
                    if (Frames+1==Hz/10) Ok &= Early ? Car->RecoveryForTest() && Car->Speed>100. :
                        Car->HasFreeBodyForTest() && Rest.AngularDistance(Car->GetActorQuat())>.001;
                    Peak=FMath::Max(Peak,Before.AngularDistance(Car->GetActorQuat())*Hz);
                    Towards=FMath::Max(Towards,-Side*Car->GetActorUpVector().Y);
                    if (!Car->HasFreeBodyForTest() && Car->GetActorUpVector().Z>.98) break;
                }
                const double Travel=Side*(Car->GetActorLocation().Y-Origin.Y);
                // Sliding vehicles can yaw while rotating. Measure the roll
                // about the chassis axis independently of world-space drift.
                const bool Direction=Early ? LocalRoll>1.5 : Towards>.8 && Travel>0;
                Ok &= Frames<6*Hz && Direction && Peak<6. && !Car->IsAirborne()
                    && FMath::Abs(Car->GetActorLocation().Z-73.)<6.;
                UE_LOG(LogTemp,Display,TEXT("RECOVER %s model=%d side=%d hz=%d early=%d seconds=%.2f travel=%.1f peak=%.2f up=%.2f z=%.1f roll=%.2f"),
                    Ok ? TEXT("PASS") : TEXT("FAIL"),Model,Side,Hz,int32(Early),double(Frames)/Hz,Travel,Peak,Car->GetActorUpVector().Z,Car->GetActorLocation().Z,LocalRoll);
                P->Ride=nullptr;
                Car->Driver=nullptr;
                Car->Destroy();
            }
            return false;
        }),3.f);
    }));

static FAutoConsoleCommand RollTestCommand(TEXT("Shadyport.TestRollover"),TEXT("Drive both edges of the high ramp in TestZone."),
    FConsoleCommandDelegate::CreateLambda([](){
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
        {
            UWorld* W=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
            if (!W || !W->HasBegunPlay()) return true;
            if (W->GetNetMode()!=NM_Standalone || !W->GetMapName().EndsWith(TEXT("TestZone"))) return false;
            for (int32 Model:AShadyportCar::GarageCars)
            if (AShadyportCar::IsFourWheeled(Model))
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

static FAutoConsoleCommand LedgeTestCommand(TEXT("Shadyport.TestRampLedge"),TEXT("Check side support and reversing against a high ramp edge."),
    FConsoleCommandDelegate::CreateLambda([](){
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
        {
            UWorld* W=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
            if (!W || !W->HasBegunPlay()) return true;
            if (W->GetNetMode()!=NM_Standalone || !W->GetMapName().EndsWith(TEXT("TestZone"))) return false;
            for (int32 Model:AShadyportCar::GarageCars)
            if (AShadyportCar::IsGarageCar(Model))
            for (int32 Side : {-1,1})
            for (bool Reverse : {false,true})
            if (Reverse || (Model!=8 && Model!=9))
            {
                FActorSpawnParameters Params;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                const FVector Start=FShadyportBlock::Origin+FVector(Reverse ? 2600 : 350,-4600+Side*(Reverse ? 1080 : 575),73);
                auto* Car=W->SpawnActor<AShadyportCar>(Start,FRotator(0,Reverse ? Side*90. : 0.,0),Params);
                if (!Car || !Car->SelectFleetCar(Model))
                {
                    if (Car) Car->Destroy();
                    UE_LOG(LogTemp,Error,TEXT("LEDGE FAIL spawn %d"),Model);
                    continue;
                }
                double Peak=0,Height=0,MaxStep=0;
                int32 Free=0;
                for (int32 I=0;I<600;++I)
                {
                    const double Prev=Car->GetActorLocation().Z;
                    if (!Free) Car->Speed=Reverse ? -1100.f : 650.f;
                    Car->Tick(1.f/60);
                    const FVector At=Car->GetActorLocation();
                    Peak=FMath::Max(Peak,FMath::Abs(Car->GetActorRotation().Roll));
                    Height=FMath::Max(Height,At.Z-73.);
                    MaxStep=FMath::Max(MaxStep,At.Z-Prev);
                    if (Reverse && (Car->Speed==0 || I>=42)) break;
                    if (!Reverse && (Free || Car->HasFreeBodyForTest()) && ++Free>240) break;
                }
                const FVector End=Car->GetActorLocation();
                const bool Ok=Reverse ? Height<5 && MaxStep<3 && Car->Speed==0 &&
                    FMath::Abs(End.Y-FShadyportBlock::Origin.Y+4600)>550. :
                    Free>240 && Peak>20 && !Car->IsAirborne() && !Car->IsOverturned() &&
                    FMath::Abs(Car->GetActorRotation().Roll)<5 && End.Z<85 && MaxStep<8;
                UE_LOG(LogTemp,Display,TEXT("LEDGE %s %d side=%d reverse=%d peak=%.1f rise=%.1f step=%.1f end=%s roll=%.1f"),
                    Ok ? TEXT("PASS") : TEXT("FAIL"),Model,Side,int32(Reverse),Peak,Height,MaxStep,*End.ToString(),Car->GetActorRotation().Roll);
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
                const bool Bike=!AShadyportCar::IsFourWheeled(Model);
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
                    Valid &= Car->WheelTravel.Num()==(Bike ? 2 : 4) &&
                        Low>=(Bike ? -16. : -15.1) && High<=(Bike ? 13. : 18.1) && !Car->IsAirborne() && FMath::Abs(Roll)<31.;
                    if (!Bike && Bank>=18.) break;
                    if (Car->Speed==0) break;
                }
                const FVector End=Car->GetActorLocation();
                Valid &= Split>.5 && MaxStep<6. && (Bike ?
                    End.X>=6050 && FMath::Abs(End.Z-73)<1 && Residual<.2 && FMath::Abs(Car->GetActorRotation().Roll)<.1 :
                    Bank>=18. && End.X<3000.);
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
            // A short kerb on an empty stretch of the run-up, with both
            // transitions under the same two wheels.
            for (int32 Model : {8,9})
            for (double Height : {6.,12.,30.})
            {
                const FVector Base=LamboRampStart(0)+FVector(2500,0,0);
                auto* Kerb=W->SpawnActor<AActor>();
                auto* Box=NewObject<UBoxComponent>(Kerb);
                Kerb->SetRootComponent(Box);
                Box->InitBoxExtent(FVector(300,300,Height*.5));
                Box->SetCollisionProfileName(TEXT("BlockAll"));
                Box->SetWorldLocation(Base+FVector(0,0,Height*.5-73.));
                Box->RegisterComponent();
                auto* Bike=W->SpawnActor<AShadyportCar>(Base-FVector(700,0,0),FRotator::ZeroRotator);
                bool Ok=Bike && Bike->SelectFleetCar(Model);
                double Peak=0.,Jump=0.;
                for (int I=0;Ok && I<160 && Bike->GetActorLocation().X<Base.X+650.;++I)
                {
                    const double Prev=Bike->GetActorLocation().Z;
                    Bike->Speed=650;
                    Bike->Tick(1.f/60);
                    Peak=FMath::Max(Peak,Bike->GetActorLocation().Z-Base.Z);
                    Jump=FMath::Max(Jump,FMath::Abs(Bike->GetActorLocation().Z-Prev));
                    Ok=Bike->Speed>0;
                }
                if (Height>13.) Ok=Bike && !Ok && Bike->FleetIndex()==Model && Bike->GetActorLocation().X<Base.X-300. && Peak<1.;
                else Ok=Ok && Bike->GetActorLocation().X>=Base.X+650. && FMath::Abs(Bike->GetActorLocation().Z-Base.Z)<1. &&
                    FMath::Abs(Peak-Height)<2. && Jump<8.;
                UE_LOG(LogTemp,Display,TEXT("KERB %s model=%d height=%.0f peak=%.1f step=%.1f"),Ok ? TEXT("PASS") : TEXT("FAIL"),Model,Height,Peak,Jump);
                if (Bike) Bike->Destroy();
                Kerb->Destroy();
            }
            // Drop the side panel across the join between the two slopes.
            // Corner-only support misses the crest directly under the doors.
            for (int32 Model:AShadyportCar::GarageCars)
            if (AShadyportCar::IsFourWheeled(Model))
            for (int32 Side : {-1,1})
            for (int32 Lane=0;Lane<2;++Lane)
            {
                FActorSpawnParameters Params;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                const FVector Ridge=FShadyportBlock::Origin+FVector(3000,Lane ? -2600 : -4600,Lane ? 130 : 240);
                const FRotator Pose(0,0,Side*90.);
                auto* Car=W->SpawnActor<AShadyportCar>(Ridge+FVector(0,0,210),Pose,Params);
                if (!Car || !Car->SelectFleetCar(Model))
                {
                    if (Car) Car->Destroy();
                    UE_LOG(LogTemp,Error,TEXT("RIDGE FAIL spawn %d"),Model);
                    continue;
                }
                const double Width=Car->CollisionExtent().Y;
                Car->SetActorLocationAndRotation(Ridge+FVector(0,0,Width+12.),Pose);
                Car->ResetMotion();
                Car->DropInvertedForTest();
                int32 I=0;
                do { Car->Tick(1.f/120); ++I; } while (Car->IsAirborne() && I<60);
                const double Clearance=Car->GetActorLocation().Z-Ridge.Z-Width;
                const bool Ok=I<60 && Clearance>=-.5 && Clearance<4.;
                UE_LOG(LogTemp,Display,TEXT("RIDGE %s model=%d side=%d lane=%d gap=%.2f"),Ok ? TEXT("PASS") : TEXT("FAIL"),Model,Side,Lane,Clearance);
                FString Shot;
                if (Model==7 && Side==-1 && !Lane && FParse::Value(FCommandLine::Get(),TEXT("CrestShot="),Shot))
                {
                    auto* PC=W->GetFirstPlayerController();
                    const FVector Eye=Ridge+FVector(95,-400,220);
                    auto* View=W->SpawnActor<ACameraActor>(Eye,(Car->GetActorLocation()-Eye).Rotation());
                    Car->SetActorTickEnabled(false);
                    PC->SetViewTarget(View);
                    FTimerHandle Capture;
                    W->GetTimerManager().SetTimer(Capture,[Shot](){
                        FScreenshotRequest::RequestScreenshot(Shot,false,false);
                    },2.f,false);
                    return false;
                }
                Car->Destroy();
            }
            for (int32 Model:AShadyportCar::GarageCars)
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
                        Compression=FMath::Max(Compression,Car->IsMotorcycle() ? -double(Car->SuspensionTravel) : 73.-Car->GetActorLocation().Z);
                    }
                    const double X=Car->GetActorLocation().X, Pitch=Car->GetActorRotation().Pitch;
                    const double Settle=Car->IsMotorcycle() ? .1 : 1.5; // the springs may still be moving
                    if (X>1600 && X<1700) Up=FMath::Abs(Pitch-Target)<Settle;
                    if (X>4000 && X<4100 && !Car->IsAirborne()) Down=FMath::Abs(Pitch+Target)<Settle;
                    if (X>=5700 && !Car->IsAirborne() && (!Landings || AfterLanding>=18) &&
                        FMath::Abs(Car->SuspensionTravel)<.1 && FMath::Abs(Car->GetActorLocation().Z-73)<1) break;
                    if (Car->Speed==0) break;
                }
                const FVector End=Car->GetActorLocation();
                const bool Contact=Approach==600 ? Frames==0 && Down :
                    Landings==1 && Frames>0 && Inertia && Peak>0 && Compression>1;
                const bool Ok=Up && Contact && End.X>=5600 && FMath::Abs(End.Z-73)<1 && FMath::Abs(Car->GetActorRotation().Pitch)<.1 && !Car->IsAirborne() && Car->GetActorUpVector().Z>.999;
                UE_LOG(LogTemp,Display,TEXT("RAMP %d %d %.0f %s x=%.1f z=%.1f up=%d down=%d frames=%d peak=%.1f land=%d spring=%.1f inertia=%d"),Model,Lane,Approach,Ok ? TEXT("PASS") : TEXT("FAIL"),End.X,End.Z,Up,Down,Frames,Peak,Landings,Compression,Inertia);
                Car->Destroy();
            }
            return false;
        }),3.f);
    }));
#endif
