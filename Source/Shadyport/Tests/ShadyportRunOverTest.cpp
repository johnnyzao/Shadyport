#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "ShadyportImpactRules.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Containers/Ticker.h"
#include "EngineUtils.h"
#include "ShadyportBlock.h"
#include "Camera/CameraActor.h"
#include "GameFramework/WorldSettings.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

// Shadyport.TestRunOver in the TestZone: a car at 25 km/h or more knocks down whoever its nose or tail meets
// and rolls on over them, without damage. Slower, it shoves them. Feet level with the bonnet go over it.
// Someone a car stops on gets up beside it, on the nearest side.
struct FShadyportRunOverTest
{
    static void Run(UWorld* World)
    {
        if (!World || World->GetNetMode()!=NM_Standalone || !World->GetAuthGameMode<AShadyportGameMode>() ||
            !World->GetMapName().EndsWith(TEXT("TestZone"))) return;
        using namespace ShadyportImpact::RunOver;
        TGuardValue<bool> Training(World->GetGameState<AShadyportGameState>()->bCity,false);
        const FVector Centre(0,0,12000);
        const FRotator Facing(0,0,0);
        const FVector Ahead=Facing.Vector();
        auto* Driver=World->SpawnActor<AShadyportCharacter>(Centre-FVector(0,3000,0),Facing);
        auto* Target=World->SpawnActor<AShadyportCharacter>(Centre+FVector(0,3000,0),Facing);
        auto* Car=World->SpawnActor<AShadyportCar>(Centre,Facing);
        auto* Parked=World->SpawnActor<AShadyportCar>(Centre+FVector(0,-6000,0),Facing);
        if (!Driver || !Target || !Car || !Parked)
        {
            for (AActor* Actor:TArray<AActor*>{Driver,Target,Car,Parked}) if (Actor) Actor->Destroy();
            UE_LOG(LogTemp,Error,TEXT("SHADYPORT_RUNOVER_TEST FAIL spawn"));
            return;
        }
        Driver->BotNumber=1;
        Target->BotNumber=2;
        Target->bBotEast=true;
        int32 Failed=0;
        auto Check=[&](const TCHAR* Case,bool bPass,int32 HP,const FVector& Launch)
        {
            if (!bPass) ++Failed;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER_TEST %s %s hp=%d armor=%d out=%d tumble=%d launch=%.0f,%.0f,%.0f mode=%d"),
                bPass ? TEXT("PASS") : TEXT("FAIL"),Case,HP,Target->Armor,int32(Target->Out()),int32(Target->Tumbling()),Launch.X,Launch.Y,Launch.Z,
                int32(Target->GetCharacterMovement()->MovementMode));
        };
        // Place the target just ahead of the car, reset everything that a previous case touched.
        auto Prepare=[&](AShadyportCar& Striker,float Speed,const FVector& Lent,bool bSameTeam)
        {
            Target->StartLife(Striker.GetActorLocation()+Ahead*(Striker.CollisionExtent().X+70),Facing);
            Target->Armor=0;
            Target->ShieldUntil=0;
            Target->TumbleAt=-10;
            // A knock in an earlier case leaves cars ignored until the next tick clears them.
            Target->GetCapsuleComponent()->ClearMoveIgnoreActors();
            // Stand the runner up as in a match. A character spawned without a tick has no movement mode yet.
            Target->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            Target->GetCharacterMovement()->PendingLaunchVelocity=FVector::ZeroVector;
            Driver->bBotEast=bSameTeam;
            Striker.ClearContact();
            Striker.Struck.Reset();
            Striker.Speed=Speed;
            Striker.Slip=0;
            Striker.Lent=Lent;
            Striker.LastDriver=Driver;
            Striker.LastDriverAt=World->TimeSeconds;
        };
        auto Drive=[&](AShadyportCar& Striker,double Sign=1.)
        {
            FRotator Face=Striker.GetActorRotation();
            const FVector From=Striker.GetActorLocation();
            // As in the game: the drive direction is the nose, a negative speed reverses.
            const FVector To=Striker.SweepDrive(From,From+Ahead*(160*Sign),Face,Ahead,160.f/FMath::Max(1.f,FMath::Abs(Striker.Speed)));
            // The car carries on: the person never acts as a wall.
            return FVector::Dist(From,To)>150.;
        };
        auto Launched=[&]{ return Target->GetCharacterMovement()->PendingLaunchVelocity; };

        const int32 KOs=Driver->KOs;
        auto Stayed=[&](const FVector& Before){ return FVector::Dist2D(Target->GetActorLocation(),Before)<5. && Launched().IsNearlyZero(); };
        FVector Before;
        // 1. Driven at 60 km/h: flattened where they stood, never hurt, never pushed, the car rolls on.
        Prepare(*Car,60/.036f,FVector::ZeroVector,false);
        Before=Target->GetActorLocation();
        bool Through=Drive(*Car);
        Check(TEXT("driven60"),Through && Target->HP==100 && Target->Tumbling() && !Target->OnFootNow() && !Target->Out() &&
            Stayed(Before) && Target->GetCharacterMovement()->MovementMode==MOVE_None,Target->HP,Launched());

        // 2. Out of action for 2 s, then back on foot and walking.
        Target->TumbleAt=Target->Clock()-(OutSeconds-.1);
        const bool bStillDown=Target->Tumbling();
        Target->TumbleAt=Target->Clock()-(OutSeconds+.05);
        Target->TumbleTick();
        Check(TEXT("back-up"),bStillDown && !Target->Tumbling() && Target->OnFootNow() &&
            Target->GetCharacterMovement()->MovementMode==MOVE_Walking,Target->HP,Launched());

        // 3. A shunted car flattens too, and still never hurts.
        Prepare(*Car,60/.036f,Ahead*(60/.036f),false);
        Before=Target->GetActorLocation();
        Through=Drive(*Car);
        Check(TEXT("shunted"),Through && Target->HP==100 && Target->Tumbling() && Stayed(Before),Target->HP,Launched());

        // 4. 200 km/h, a vest and a teammate change nothing.
        Prepare(*Car,200/.036f,FVector::ZeroVector,true);
        Target->Armor=50;
        Before=Target->GetActorLocation();
        Through=Drive(*Car);
        Check(TEXT("top200"),Through && Target->HP==100 && Target->Armor==50 && Target->Tumbling() && !Target->Out() &&
            Driver->KOs==KOs && Stayed(Before),Target->HP,Launched());

        // 5. Reversing over someone flattens them too.
        Prepare(*Car,-40/.036f,FVector::ZeroVector,false);
        Target->SetActorLocation(Car->GetActorLocation()-Ahead*(Car->CollisionExtent().X+70));
        Before=Target->GetActorLocation();
        Through=Drive(*Car,-1.);
        Check(TEXT("reverse"),Through && Target->Tumbling() && Stayed(Before),Target->HP,Launched());

        // 6. Under 25 km/h the car shoves the person ahead and is not held.
        Prepare(*Car,24/.036f,FVector::ZeroVector,false);
        Before=Target->GetActorLocation();
        Through=Drive(*Car);
        Check(TEXT("shove24"),Through && !Target->Tumbling() && Target->OnFootNow() &&
            FVector::DotProduct(Target->GetActorLocation()-Before,Ahead)>50.,Target->HP,Launched());

        // 6b. In the air with the feet over the bonnet's edge: over the car, not knocked. Low in the air: knocked.
        const auto Jump=[&](double Above)
        {
            Prepare(*Car,60/.036f,FVector::ZeroVector,false);
            const auto Shapes=AShadyportCar::CollisionShapes(Car->FleetVariant);
            double Nose=-BIG_NUMBER, Edge=0;
            for (const auto& Shape:Shapes)
                if (Shape.Centre.X+Shape.Extent.X>Nose) { Nose=Shape.Centre.X+Shape.Extent.X; Edge=Shape.Centre.Z+Shape.Extent.Z; }
            FVector At=Car->GetActorLocation()+Ahead*(Nose+70);
            At.Z+=Edge+Above+Target->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
            Target->SetActorLocation(At);
            Target->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
            return Drive(*Car);
        };
        Through=Jump(-5);
        Check(TEXT("jump-over"),Through && !Target->Tumbling() && Target->OnFootNow(),Target->HP,Launched());
        Through=Jump(-45);
        Check(TEXT("jump-low"),Through && Target->Tumbling(),Target->HP,Launched());

        // 6c. A car sliding sideways into someone shoves them at any speed.
        Prepare(*Car,0,FVector::ZeroVector,false);
        {
            const FVector Right=Car->GetActorRightVector(), From=Car->GetActorLocation();
            Target->SetActorLocation(From+Right*(Car->CollisionExtent().Y+70));
            Before=Target->GetActorLocation();
            Car->Speed=40/.036f;
            FRotator Face=Car->GetActorRotation();
            Through=FVector::Dist(From,Car->SweepDrive(From,From+Right*160.,Face,Right,160.f/Car->Speed))>150.;
        }
        Check(TEXT("side40"),Through && !Target->Tumbling() && !Target->GetActorLocation().Equals(Before,50.),Target->HP,Launched());

        // 6d. A slow car pressing someone against a wall pins them. With the wall further off it only shoves them.
        const auto Press=[&](double Gap)
        {
            Prepare(*Car,10/.036f,FVector::ZeroVector,false);
            const FVector Extent(20,300,300);
            const double Radius=Target->GetCapsuleComponent()->GetScaledCapsuleRadius();
            auto* Wall=World->SpawnActor<AActor>();
            auto* Box=NewObject<UBoxComponent>(Wall);
            Wall->SetRootComponent(Box);
            Box->SetBoxExtent(Extent);
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            Box->RegisterComponent();
            Wall->SetActorLocation(Target->GetActorLocation()+Ahead*(Radius+Gap+Extent.X));
            Drive(*Car);
            Wall->Destroy();
        };
        Press(5);
        Check(TEXT("pinned"),Target->Tumbling() && Target->HP==100,Target->HP,Launched());
        Press(300);
        Check(TEXT("not-pinned"),!Target->Tumbling() && Target->OnFootNow(),Target->HP,Launched());

        // 6e. A car coming down on someone crushes them on the ground, never in the air.
        const auto Land=[&](EMovementMode Mode)
        {
            Prepare(*Car,0,FVector::ZeroVector,false);
            const auto Shapes=AShadyportCar::CollisionShapes(Car->FleetVariant);
            double Bottom=BIG_NUMBER;
            for (const auto& Shape:Shapes) Bottom=FMath::Min(Bottom,Shape.Centre.Z-Shape.Extent.Z);
            const FVector From=Car->GetActorLocation();
            Target->SetActorLocation(From+FVector(0,0,Bottom-10.-Target->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
            Target->GetCharacterMovement()->SetMovementMode(Mode);
            FRotator Face=Car->GetActorRotation();
            Car->SweepDrive(From,From-FVector(0,0,60),Face,Ahead,.05f);
        };
        Land(MOVE_Walking);
        Check(TEXT("crushed"),Target->Tumbling() && Target->HP==100,Target->HP,Launched());
        Land(MOVE_Falling);
        Check(TEXT("crush-air"),!Target->Tumbling() && Target->OnFootNow(),Target->HP,Launched());

        // 6f. Knocked in the air: they keep falling, and are only held once on the ground.
        Prepare(*Car,60/.036f,FVector::ZeroVector,false);
        Target->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
        Target->KnockOver(Ahead);
        const bool bDrops=Target->GetCharacterMovement()->IsFalling();
        Target->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
        Target->TumbleTick();
        Check(TEXT("air-knock"),bDrops && Target->Tumbling() && Target->GetCharacterMovement()->MovementMode==MOVE_None,Target->HP,Launched());

        // 7. The car that flattened someone stopped on top: they stay under it until getting up,
        //    then teleport to its nearest side.
        Prepare(*Car,0,FVector::ZeroVector,false);
        {
            const FVector Right=Car->GetActorRightVector(), Box=Car->CollisionExtent();
            FVector Under=Car->GetActorLocation()+Right*30.+Ahead*20.;
            Under.Z=Target->GetActorLocation().Z;
            Target->SetActorLocation(Under);
            Target->KnockOver(Ahead);
            Target->TumbleTick();
            const bool bStayedFlat=Target->GetActorLocation().Equals(Under,1.);
            Target->TumbleAt=Target->Clock()-(FallSeconds+GroundSeconds+.05);
            Target->TumbleTick();
            const FVector Local=FTransform(FRotator(0,Car->GetActorRotation().Yaw,0),Car->GetActorLocation()).InverseTransformPosition(Target->GetActorLocation());
            const double Radius=Target->GetCapsuleComponent()->GetScaledCapsuleRadius();
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER_TEST under local=%.0f,%.0f box=%.0f,%.0f"),Local.X,Local.Y,Box.X,Box.Y);
            Check(TEXT("under"),bStayedFlat && Target->Tumbling() && Local.Y>Box.Y+Radius && FMath::Abs(Local.X-20.)<2.,Target->HP,Launched());
        }

        // 8. The first pass rolls over and leaves the body where it fell; a later pass (griefing,
        //    here the same car coming back) pushes it aside, never along the road.
        Prepare(*Car,20/.036f,FVector::ZeroVector,false);
        {
            const FVector Right=Car->GetActorRightVector(), Box=Car->CollisionExtent();
            FVector Under=Car->GetActorLocation()+Right*30.+Ahead*(Box.X-40.);
            Under.Z=Target->GetActorLocation().Z;
            Target->SetActorLocation(Under);
            Target->KnockOver(Ahead);
            for (int32 Frame=0;Frame<10;++Frame) Target->TumbleTick();
            const bool bFirstStays=Target->GetActorLocation().Equals(Under,1.);
            // The car leaves the body (here the body is moved clear of it), then comes back over it.
            Target->SetActorLocation(Under+Right*(Box.Y+300.));
            Target->TumbleTick();
            Target->SetActorLocation(Under);
            for (int32 Frame=0;Frame<10;++Frame) Target->TumbleTick();
            const FVector Moved=Target->GetActorLocation()-Under;
            const double Radius=Target->GetCapsuleComponent()->GetScaledCapsuleRadius();
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER_TEST rolling first=%d aside=%.0f along=%.0f"),int32(bFirstStays),FVector::DotProduct(Moved,Right),FVector::DotProduct(Moved,Ahead));
            Check(TEXT("rolling"),bFirstStays && Target->Tumbling() && FMath::Abs(FVector::DotProduct(Moved,Ahead))<1. &&
                FVector::DotProduct(Moved,Right)>Box.Y-30.+Radius,Target->HP,Launched());
        }

        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER_TEST %s failed=%d"),Failed ? TEXT("FAIL") : TEXT("PASS"),Failed);
        for (AActor* Actor:TArray<AActor*>{Driver,Target,Car,Parked}) Actor->Destroy();
    }
};

// Shadyport.TestRunOverDrive in the TestZone: a real drive through the open-lane mark at 50 km/h, with the world ticking.
// The car flattens the mark once and rolls on over the body. It never pushes or carries it.
// Then twice more with the mark jumping: in time the car passes under it, too late it is knocked down.
// Last, the mark stands on the roof: a moving car leaves it behind on the road, a parked one holds it.
struct FShadyportRunOverDrive
{
    static void Run(UWorld* World) { Drive(World,0,FVector::ZeroVector); }

    static void Drive(UWorld* World,int32 Pass,FVector Home)
    {
        if (!World || !World->GetAuthGameMode<AShadyportGameMode>() || !World->GetMapName().EndsWith(TEXT("TestZone"))) return;
        AShadyportCharacter* Mark=nullptr;
        for (TActorIterator<AShadyportCharacter> It(World);It;++It) if (It->BotNumber==FShadyportBlock::RigLast) Mark=*It;
        if (!Mark) { UE_LOG(LogTemp,Error,TEXT("SHADYPORT_RUNOVER_DRIVE FAIL no mark")); return; }
        if (Pass) { Mark->SetActorLocation(Home); Mark->GetCharacterMovement()->StopMovementImmediately(); }
        else Home=Mark->GetActorLocation();
        // Distance (cm) from the car's centre at which the mark jumps: .3 s and .05 s before contact.
        const double JumpAt=Pass==1 ? 680. : Pass==2 ? 330. : 0.;
        const float Pace=Pass==4 ? 0.f : 50/.036f;
        // The mark walks back to its lane when moved off it, so on the roof it starts right above its place.
        const FVector Start=Mark->GetActorLocation()-FVector(Pass>=3 ? 0 : 1500,0,19);
        auto* Car=World->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator);
        if (!Car) { UE_LOG(LogTemp,Error,TEXT("SHADYPORT_RUNOVER_DRIVE FAIL spawn")); return; }
        Mark->TumbleAt=-10;
        if (Pass>=3)
        {
            double Roof=-BIG_NUMBER;
            for (const auto& Shape:AShadyportCar::CollisionShapes(Car->FleetVariant))
                if (FMath::Abs(Shape.Centre.X)<Shape.Extent.X) Roof=FMath::Max(Roof,Shape.Centre.Z+Shape.Extent.Z);
            Mark->SetActorLocation(Start+FVector(0,0,Roof+Mark->GetSimpleCollisionHalfHeight()+3.));
        }
        const double FromX=Mark->GetActorLocation().X;
        TWeakObjectPtr<AShadyportCar> WeakCar=Car;
        TWeakObjectPtr<AShadyportCharacter> WeakMark=Mark;
        const double Began=World->GetTimeSeconds();
        double LastLog=-1, SeenTumble=-10, FellAt=0;
        FVector Fell=FVector::ZeroVector;
        int32 Knocks=0;
        bool bCarried=false, bJumped=false;
        double Highest=0;
        int32 InsideFrames=0;
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([=](float) mutable
        {
            AShadyportCar* C=WeakCar.Get();
            AShadyportCharacter* M=WeakMark.Get();
            if (!C || !M) return false;
            const double T=C->GetWorld()->GetTimeSeconds()-Began;
            C->bCoasting=true;
            C->Speed=Pace;
            if (M->TumbleAt!=SeenTumble && M->TumbleAt>0) { SeenTumble=M->TumbleAt; ++Knocks; FellAt=T; Fell=M->GetActorLocation(); }
            const FVector Local=C->GetActorTransform().InverseTransformPosition(M->GetActorLocation());
            const FVector Box=C->CollisionExtent();
            if (JumpAt>0. && !bJumped && Local.X<JumpAt) { bJumped=true; M->LaunchCharacter(FVector(0,0,M->GetCharacterMovement()->JumpZVelocity),false,true); }
            Highest=FMath::Max(Highest,M->GetActorLocation().Z-Home.Z);
            const bool bInside=FMath::Abs(Local.X)<Box.X+40 && FMath::Abs(Local.Y)<Box.Y+40;
            // Once flattened, the mark stays where it fell while the car that hit it rolls on over it.
            if (Knocks && FVector::Dist2D(M->GetActorLocation(),Fell)>30.) bCarried=true;
            if (Knocks && M->Tumbling() && FMath::Abs(Local.X)<Box.X && FMath::Abs(Local.Y)<Box.Y) ++InsideFrames;
            if (T-LastLog>=.2)
            {
                LastLog=T;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER_DRIVE t=%.2f car=%.0f mark=%.0f,%.0f,%.0f local=%.0f inside=%d tumble=%d knocks=%d"),
                    T,C->GetActorLocation().X,M->GetActorLocation().X,M->GetActorLocation().Y,M->GetActorLocation().Z,Local.X,
                    int32(bInside),int32(M->Tumbling()),Knocks);
            }
            if (T<4.) return true;
            const bool bPass=Pass==4 ? Knocks==0 && FMath::Abs(Local.X)<30. && Local.Z>Box.Z :
                Pass==1 || Pass==3 ? Knocks==0 && Local.X<-Box.X && !M->GetCharacterMovement()->IsFalling() &&
                    FMath::Abs(M->GetActorLocation().X-FromX)<200. && FMath::Abs(M->GetActorLocation().Z-Home.Z)<10. :
                Knocks==1 && (Pass==2 || (!bCarried && InsideFrames>0));
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER_DRIVE %s pass=%d knocks=%d highest=%.0f local=%.0f moved=%.0f carried=%d inside=%d aside=%.0f"),bPass ? TEXT("PASS") : TEXT("FAIL"),Pass,Knocks,Highest,Local.X,M->GetActorLocation().X-FromX,int32(bCarried),InsideFrames,M->GetActorLocation().Y-Fell.Y);
            UWorld* W=C->GetWorld();
            C->Destroy();
            if (Pass<4) Drive(W,Pass+1,Home);
            else UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER_DRIVE done"));
            return false;
        }));
    }
};

// Shadyport.TestRunOverShots <folder>: flattens the local player where it stands and captures the fall,
// the ground and the Self-rise stand-up from two sides. Logs head, hands and feet above the floor.
struct FShadyportRunOverShots
{
    static void Run(const TArray<FString>& Args,UWorld* World)
    {
        auto* PC=World ? World->GetFirstPlayerController() : nullptr;
        auto* R=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
        if (!R) { UE_LOG(LogTemp,Error,TEXT("SHADYPORT_RUNOVER_SHOTS no local player")); return; }
        const FString Folder=Args.Num() ? Args[0] : FString();
        auto* Lens=World->SpawnActor<ACameraActor>();
        Lens->GetCameraComponent()->SetFieldOfView(55);
        Lens->GetCameraComponent()->PostProcessSettings.bOverride_MotionBlurAmount=true;
        Lens->GetCameraComponent()->PostProcessSettings.MotionBlurAmount=0.f;
        Lens->GetCameraComponent()->PostProcessBlendWeight=1.f;
        if (PC->MyHUD) PC->MyHUD->bShowHUD=false;
        const double Start=FPlatformTime::Seconds();
        int32 Next=0;
        bool bKnocked=false;
        const FVector Fwd=R->GetActorForwardVector(), Right=R->GetActorRightVector();
        const FVector Floor=R->GetActorLocation()-FVector(0,0,R->GetSimpleCollisionHalfHeight());
        TWeakObjectPtr<AShadyportCharacter> Who=R;
        TWeakObjectPtr<ACameraActor> Cam=Lens;
        TWeakObjectPtr<APlayerController> Ctrl=PC;
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([=](float) mutable
        {
            auto* M=Who.Get();
            auto* C=Cam.Get();
            auto* P=Ctrl.Get();
            if (!M || !C || !P) return false;
            const double T=FPlatformTime::Seconds()-Start;
            // Slow motion while capturing: each screenshot frame is long next to a 2 s stand-up.
            if (!bKnocked && T>=1.) { M->GetWorldSettings()->SetTimeDilation(.1f); M->KnockOver(-Fwd); bKnocked=true; }
            // Times from the hit; the stand-up starts at 1 s and ends at 2 s.
            static const double At[]={.05,.25,.45,.65,.85,1.05,1.25,1.45,1.65,1.85,1.98,2.2};
            // Game clock, not wall clock: a slow frame must not skip the stand-up.
            const double Since=M->Clock()-M->TumbleAt;
            if (Next>=int32(UE_ARRAY_COUNT(At))*2) { UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER_SHOTS done")); M->GetWorldSettings()->SetTimeDilation(1.f); C->Destroy(); return false; }
            const int32 Shot=Next/2;
            const bool bProfile=Next%2==1;
            if (Since<At[Shot]+(bProfile ? .0 : .0) || !bKnocked) return true;
            const FVector Eye=bProfile ? Floor-Right*260.+FVector(0,0,70) : Floor+Fwd*220.-Right*160.+FVector(0,0,120);
            C->SetActorLocationAndRotation(Eye,(Floor+FVector(0,0,45)-Eye).Rotation());
            P->SetViewTarget(C);
            const FString Name=FString::Printf(TEXT("%02d_%s_%.2f"),Shot,bProfile ? TEXT("profile") : TEXT("front"),At[Shot]);
            if (!Folder.IsEmpty()) FScreenshotRequest::RequestScreenshot(Folder/Name+TEXT(".png"),false,false);
            auto Z=[&](const TCHAR* Bone){ return M->GetMesh()->GetBoneLocation(Bone).Z-Floor.Z; };
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER_SHOTS %s since=%.2f tumble=%d head=%.1f handL=%.1f handR=%.1f footL=%.1f footR=%.1f kneeL=%.1f kneeR=%.1f ballL=%.1f ballR=%.1f pelvis=%.1f"),
                *Name,Since,int32(M->Tumbling()),Z(TEXT("head")),Z(TEXT("hand_l")),Z(TEXT("hand_r")),Z(TEXT("foot_l")),Z(TEXT("foot_r")),Z(TEXT("calf_l")),Z(TEXT("calf_r")),Z(TEXT("ball_l")),Z(TEXT("ball_r")),Z(TEXT("pelvis")));
            ++Next;
            return true;
        }));
    }
};

namespace
{
    FAutoConsoleCommandWithWorldAndArgs RunOverShots(TEXT("Shadyport.TestRunOverShots"),TEXT("Capture the run-over fall and stand-up. Arg: folder."),
        FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&FShadyportRunOverShots::Run));
    FAutoConsoleCommandWithWorld RunOverTest(TEXT("Shadyport.TestRunOver"),TEXT("Check car impacts on people on foot."),
        FConsoleCommandWithWorldDelegate::CreateStatic(&FShadyportRunOverTest::Run));
    FAutoConsoleCommandWithWorld RunOverDrive(TEXT("Shadyport.TestRunOverDrive"),TEXT("Drive through a run-over mark with the world ticking."),
        FConsoleCommandWithWorldDelegate::CreateStatic(&FShadyportRunOverDrive::Run));
}
#endif
