#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "ShadyportImpactRules.h"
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

// Shadyport.TestRunOver in the TestZone: a car flattens people on the spot and rolls on over them.
// No damage and no push at any speed. Someone a crawling car meets holds it like a wall.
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

        // 2. Out of action for 1.5 s, then back on foot and walking.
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

        // 6. A crawling car is held like a wall: no push, nobody flattened.
        Prepare(*Car,3/.036f,FVector::ZeroVector,false);
        Before=Target->GetActorLocation();
        Through=Drive(*Car);
        Check(TEXT("crawl"),!Through && !Target->Tumbling() && Target->OnFootNow() && Stayed(Before),Target->HP,Launched());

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
struct FShadyportRunOverDrive
{
    static void Run(UWorld* World)
    {
        if (!World || !World->GetAuthGameMode<AShadyportGameMode>() || !World->GetMapName().EndsWith(TEXT("TestZone"))) return;
        AShadyportCharacter* Mark=nullptr;
        for (TActorIterator<AShadyportCharacter> It(World);It;++It) if (It->BotNumber==FShadyportBlock::RigLast) Mark=*It;
        if (!Mark) { UE_LOG(LogTemp,Error,TEXT("SHADYPORT_RUNOVER_DRIVE FAIL no mark")); return; }
        const FVector Start=Mark->GetActorLocation()-FVector(1500,0,19);
        auto* Car=World->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator);
        if (!Car) { UE_LOG(LogTemp,Error,TEXT("SHADYPORT_RUNOVER_DRIVE FAIL spawn")); return; }
        Mark->TumbleAt=-10;
        TWeakObjectPtr<AShadyportCar> WeakCar=Car;
        TWeakObjectPtr<AShadyportCharacter> WeakMark=Mark;
        const double Began=World->GetTimeSeconds();
        double LastLog=-1, SeenTumble=-10, FellAt=0;
        FVector Fell=FVector::ZeroVector;
        int32 Knocks=0;
        bool bCarried=false;
        int32 InsideFrames=0;
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([=](float) mutable
        {
            AShadyportCar* C=WeakCar.Get();
            AShadyportCharacter* M=WeakMark.Get();
            if (!C || !M) return false;
            const double T=C->GetWorld()->GetTimeSeconds()-Began;
            C->bCoasting=true;
            C->Speed=50/.036f;
            if (M->TumbleAt!=SeenTumble && M->TumbleAt>0) { SeenTumble=M->TumbleAt; ++Knocks; FellAt=T; Fell=M->GetActorLocation(); }
            const FVector Local=C->GetActorTransform().InverseTransformPosition(M->GetActorLocation());
            const FVector Box=C->CollisionExtent();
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
            const bool bPass=Knocks==1 && !bCarried && InsideFrames>0;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RUNOVER_DRIVE %s knocks=%d carried=%d inside=%d aside=%.0f"),bPass ? TEXT("PASS") : TEXT("FAIL"),Knocks,int32(bCarried),InsideFrames,M->GetActorLocation().Y-Fell.Y);
            C->Destroy();
            return false;
        }));
    }
};

// Shadyport.TestRunOverShots <folder>: flattens the local player where it stands and captures the fall,
// the ground and the "Levantar sozinho" stand-up from two sides. Logs head, hands and feet above the floor.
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
            // Times from the hit; the stand-up starts at 0.4 s and ends at 2 s.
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
            const FString Name=FString::Printf(TEXT("%02d_%s_%.2f"),Shot,bProfile ? TEXT("perfil") : TEXT("frente"),At[Shot]);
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
