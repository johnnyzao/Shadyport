#include "ShadyportDamageNet.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportShot.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/HUD.h"
#include "GameFramework/WorldSettings.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

// Real shots on the server, then the same tyres read back on each client.
// Files carry acknowledgements only. Every car value travels over Unreal replication.
namespace
{
    const FVector TyreTestAt(-12000,-11500,5073);
    constexpr int32 TyreModels=AShadyportCar::LastGarageCar+1;
    struct FTyreStep { int32 Shots; bool Armoured; bool Fit; bool Repair; ShadyportTyres::State State; };
    const FTyreStep TyreSteps[]={
        {3,false,false,false,ShadyportTyres::State::Sound},
        {1,false,false,false,ShadyportTyres::State::Rim},
        {0,false,false,true,ShadyportTyres::State::Sound},
        {11,true,true,false,ShadyportTyres::State::Sound},
        {1,true,false,false,ShadyportTyres::State::Rim}
    };
    // Wheels at rest, front left, front right, rear left, rear right and all of them.
    constexpr int32 TyreRuns=6;

    AShadyportCar* TyreTestCar(UWorld* World)
    {
        for (TActorIterator<AShadyportCar> It(World);It;++It)
            if (It->GetActorLocation().Z>4000) return *It;
        return nullptr;
    }
    TArray<UStaticMeshComponent*> TyreTestWheels(const AShadyportCar& Car)
    {
        TArray<UStaticMeshComponent*> Out;
        TInlineComponentArray<UStaticMeshComponent*> Parts(&Car);
        for (auto* Part:Parts)
        {
            const int32 Index=Car.TyreIndex(Part);
            if (Index==INDEX_NONE) continue;
            if (Out.Num()<=Index) Out.SetNumZeroed(Index+1);
            Out[Index]=Part;
        }
        return Out;
    }
    int32 TyreTestFrontRight(const AShadyportCar& Car,const TArray<UStaticMeshComponent*>& Wheels)
    {
        for (int32 I=0;I<Wheels.Num();++I)
        {
            const FVector Hub=Car.GetActorTransform().InverseTransformPosition(Wheels[I]->GetComponentLocation());
            if (Hub.X>0 && Hub.Y>0) return I;
        }
        return INDEX_NONE;
    }
}

// Drives with the real chase camera while the master output is recorded. Four seconds each:
// sound tyres, then a bare rim front left, front right, rear left, rear right and on all four.
void FShadyportDamageNet::ProbeRims(UWorld* World)
{
    FTimerHandle Timer;
    World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(World,[World]()
    {
        auto* PC=World->GetFirstPlayerController();
        auto* Runner=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
        if (!Runner) return;
        static TWeakObjectPtr<AShadyportCar> Car;
        static double Start=0;
        static int32 Phase=-1;
        const double Now=World->GetTimeSeconds();
        if (!Car.IsValid())
        {
            auto* Box=NewObject<UBoxComponent>(World->GetWorldSettings());
            Box->InitBoxExtent(FVector(60000,60000,50));
            Box->SetCollisionObjectType(ECC_WorldStatic);
            Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Box->SetCollisionResponseToAllChannels(ECR_Block);
            Box->SetWorldLocation(TyreTestAt-FVector(0,0,123));
            Box->RegisterComponent();
            Car=World->SpawnActor<AShadyportCar>(TyreTestAt,FRotator::ZeroRotator);
            if (!Car.IsValid()) return;
            Start=Now;
        }
        // The start of the round takes everyone out of the cars.
        Runner->Ride=Car.Get();
        Runner->RideSeat=0;
        Car->Driver=Runner;
        const int32 Next=int32((Now-Start)/4.);
        if (Next!=Phase && Next<TyreRuns)
        {
            Phase=Next;
            Car->SetArmouredTyres(false);
            const auto Wheels=TyreTestWheels(*Car);
            for (int32 I=0;I<Wheels.Num();++I)
                if (Phase==5 || Phase==I+1)
                    for (int32 Hit=0;Hit<ShadyportTyres::Hits;++Hit) Car->HitTyre(Wheels[I]);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RIM phase=%d hits=%u"),Phase,Car->TyreHits);
        }
        Car->Gas=.45f;
        Car->Turn=0;
        Car->Brake=false;
        Car->InputTime=Now;
        static double Said=0;
        if (Now-Said<1.) return;
        Said=Now;
        const auto* Left=Car->RimVoice(false);
        const auto* Right=Car->RimVoice(true);
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RIM phase=%d t=%.2f speed=%.0f left=%d right=%d camera=%s car=%s"),Phase,Now-Start,Car->Speed*.036f,
            int(Left && Left->IsPlaying()),int(Right && Right->IsPlaying()),
            *PC->PlayerCameraManager->GetCameraLocation().ToCompactString(),*Car->GetActorLocation().ToCompactString());
    }),.02f,true);
}

void FShadyportDamageNet::TickTyres(AShadyportCharacter& Runner)
{
    UWorld* World=Runner.GetWorld();
    const bool Server=World->GetNetMode()==NM_DedicatedServer;
    if (!Server && (World->GetNetMode()!=NM_Client || !Runner.IsLocallyControlled())) return;
    const auto* GS=World->GetGameState<AShadyportGameState>();
    if (!GS || !Runner.GetController() || Runner.IsBot()) return;
    static TWeakObjectPtr<AShadyportCharacter> Lead;
    if (Server)
    {
        if (!Lead.IsValid()) Lead=&Runner;
        if (Lead.Get()!=&Runner) return;
    }
    static const bool Late=FParse::Param(FCommandLine::Get(),TEXT("ShadyportTyreLate"));
    static const FString Dir=[]()
    {
        FString Log;
        FParse::Value(FCommandLine::Get(),TEXT("abslog="),Log);
        FPaths::NormalizeFilename(Log);
        return FPaths::GetPath(Log);
    }();
    if (!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("tyre-net-"))) return;
    static int32 Model=AShadyportCar::FirstGarageCar,Step=0,Run=0;
    static double Since=0;
    static bool bActed=false,bDone=false;
    if (bDone) return;
    const double Now=World->GetTimeSeconds();
    const auto Path=[&](const TCHAR* Kind,int32 A,int32 B){ return Dir/FString::Printf(TEXT("%s-%d-%d.ok"),Kind,A,B); };
    const auto Signal=[&](const FString& File){ FFileHelper::SaveStringToFile(TEXT("ok"),*File); };
    const auto Fail=[&](const TCHAR* Why)
    {
        UE_LOG(LogTemp,Error,TEXT("TYRE_NET FAIL %s server=%d model=%d step=%d run=%d"),Why,int(Server),Model,Step,Run);
        bDone=true;
    };
    AShadyportCar* Car=TyreTestCar(World);
    const bool Shooting=Model<TyreModels && Step<UE_ARRAY_COUNT(TyreSteps);

    if (Server)
    {
        static TWeakObjectPtr<UBoxComponent> Floor;
        if (!Floor.IsValid())
        {
            // The simulation runs here only, so the clients need no ground of their own.
            auto* Box=NewObject<UBoxComponent>(World->GetWorldSettings());
            Box->InitBoxExtent(FVector(60000,60000,50));
            Box->SetCollisionObjectType(ECC_WorldStatic);
            Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Box->SetCollisionResponseToAllChannels(ECR_Block);
            Box->SetWorldLocation(TyreTestAt-FVector(0,0,123));
            Box->RegisterComponent();
            Floor=Box;
        }
        if (!Car)
        {
            Car=World->SpawnActor<AShadyportCar>(TyreTestAt,FRotator::ZeroRotator);
            if (!Car || !Car->SelectFleetCar(Model<TyreModels ? Model : AShadyportCar::IronhornVariant)) return Fail(TEXT("spawn"));
            if (Model>=TyreModels)
            {
                // Already damaged before the last client joins. One armoured tyre burst and another one shot away from it.
                Car->SetArmouredTyres(true);
                const auto Wheels=TyreTestWheels(*Car);
                for (int32 I=0;I<ShadyportTyres::ArmouredHits;++I) Car->HitTyre(Wheels[0]);
                for (int32 I=0;I<ShadyportTyres::ArmouredHits-1;++I) Car->HitTyre(Wheels[3]);
                UE_LOG(LogTemp,Display,TEXT("TYRE_SERVER LATE hits=%u armoured=1"),Car->TyreHits);
                return;
            }
            Runner.GetCharacterMovement()->DisableMovement();
            Since=Now;
            return;
        }
        if (Shooting)
        {
            if (Now-Since<.25) return;
            const auto Wheels=TyreTestWheels(*Car);
            const int32 Target=TyreTestFrontRight(*Car,Wheels);
            if (Target==INDEX_NONE) return Fail(TEXT("wheel"));
            const auto& S=TyreSteps[Step];
            if (!bActed)
            {
                if (S.Fit) Car->SetArmouredTyres(true);
                if (S.Repair && !Car->RepairInPlace()) return Fail(TEXT("repair"));
                const FVector Hub=Wheels[Target]->GetComponentLocation();
                // High enough for the gun to clear the ground beside the lowest wheels.
                const FVector Offset(0,600,60);
                Runner.SetActorLocation(Hub+Offset-FVector(0,0,Runner.LowEyeHeight()),false,nullptr,ETeleportType::TeleportPhysics);
                for (int32 Shot=0;Shot<S.Shots;++Shot)
                {
                    Runner.Utility=0;
                    Runner.PrimaryDesign=0;
                    Runner.bCompact=false;
                    Runner.Charge=Runner.Capacity();
                    Runner.ReloadUntil=Runner.EquipUntil=Runner.ServerReady=0;
                    const uint32 Before=Car->TyreHits;
                    Runner.ResolveAttempt((-Offset).Rotation(),0,0,false);
                    if (Car->TyreHits==Before)
                    {
                        FHitResult Hit;
                        uint8 Kind=0;
                        uint64 Address=0;
                        ShadyportShot::Resolve(World,Hub+Offset,Hub-Offset,FCollisionQueryParams::DefaultQueryParam,Hit,Kind,Address);
                        UE_LOG(LogTemp,Error,TEXT("TYRE_SERVER missed actor=%s tyre=%d kind=%d at=%s hub=%s ammo=%d foot=%d tucked=%d eye=%s"),
                            *GetNameSafe(Hit.GetActor()),Car->TyreIndex(Hit.GetComponent()),int(Kind),*Hit.ImpactPoint.ToString(),
                            *Hub.ToString(),Runner.Ammo(),int(Runner.OnFootNow()),int(Runner.bTucked),*Runner.GetPawnViewLocation().ToString());
                        return Fail(TEXT("shot"));
                    }
                }
                if (Car->TyreState(Target)!=S.State || Car->bArmouredTyres!=S.Armoured || Car->Integrity!=100 || Car->CriticalCount())
                    return Fail(TEXT("state"));
                // Shots knock on rubber until it bursts, and on sheet metal afterwards.
                if (Car->IsAudioTyre(Wheels[Target])!=(S.State==ShadyportTyres::State::Sound) || Car->IsAudioPanel(Wheels[Target])==Car->IsAudioTyre(Wheels[Target]))
                    return Fail(TEXT("material"));
                for (int32 I=0;I<Wheels.Num();++I)
                    if (I!=Target && Car->TyreState(I)!=ShadyportTyres::State::Sound) return Fail(TEXT("neighbour"));
                UE_LOG(LogTemp,Display,TEXT("TYRE_SERVER model=%d step=%d hits=%u armoured=%d state=%d"),
                    Model,Step,Car->TyreHits,int(Car->bArmouredTyres),int(Car->TyreState(Target)));
                bActed=true;
                Since=Now;
                return;
            }
            if (Now-Since>40.) return Fail(TEXT("timeout"));
            if (!FPaths::FileExists(Path(TEXT("step"),Model,Step))) return;
            bActed=false;
            Since=Now;
            if (++Step==UE_ARRAY_COUNT(TyreSteps)) { Car->SetArmouredTyres(false); Run=0; }
            return;
        }
        if (Model<TyreModels)
        {
            if (!bActed)
            {
                const auto Wheels=TyreTestWheels(*Car);
                Car->Park();
                Car->SetActorLocationAndRotation(TyreTestAt,FRotator::ZeroRotator);
                Car->ResetMotion();
                const FTransform Pose=Car->GetActorTransform();
                for (int32 I=0;I<Wheels.Num();++I)
                {
                    const FVector Hub=Pose.InverseTransformPosition(Wheels[I]->GetComponentLocation());
                    const int32 Corner=1+(Hub.X>0 ? 0 : 2)+(Hub.Y>0 ? 1 : 0);
                    if (Run==5 || Run==Corner)
                        for (int32 Hit=0;Hit<ShadyportTyres::Hits;++Hit) Car->HitTyre(Wheels[I]);
                }
                Runner.Ride=Car;
                Car->Driver=&Runner;
                bActed=true;
                Since=Now;
                return;
            }
            const double Elapsed=Now-Since;
            static bool bReported=false;
            // The slower cars cannot cover 20 m in 3 s even on sound tyres.
            // Compare launch speed at 3 s, then finish the same 20 m minimum.
            static float CleanSpeed=0.f;
            static bool LaunchChecked=false;
            const double Distance=FVector::Dist2D(Car->GetActorLocation(),TyreTestAt);
            if (!LaunchChecked && Elapsed>=3.)
            {
                if (!Run) CleanSpeed=Car->Speed;
                UE_LOG(LogTemp,Display,TEXT("TYRE_LAUNCH model=%d run=%d speed=%.1f clean=%.1f distance=%.0f"),Model,Run,Car->Speed,CleanSpeed,Distance);
                if (Car->Speed<=CleanSpeed*.75f) return Fail(TEXT("launch"));
                LaunchChecked=true;
            }
            if (Elapsed<3. || (Distance<2000. && Elapsed<4.5))
            {
                Car->Gas=1.f;
                Car->Turn=0.f;
                Car->Brake=false;
                Car->InputTime=Now;
                return;
            }
            // Hold the final pose for the client to compare against.
            Car->Speed=Car->Slip=Car->Gas=0;
            if (!bReported)
            {
                const double Yaw=Car->GetActorRotation().Yaw;

                const double Side=Run==1 || Run==3 ? -1. : Run==2 || Run==4 ? 1. : 0.;
                UE_LOG(LogTemp,Display,TEXT("TYRE_DRIVE server model=%d run=%d yaw=%.1f distance=%.0f hits=%u"),Model,Run,Yaw,Distance,Car->TyreHits);
                // With every tyre gone the tail wanders by itself, so only the sound car must hold its line.
                const bool Straight=Side!=0 ? Yaw*Side>2. : Run==5 ? FMath::Abs(Yaw)<60. : FMath::Abs(Yaw)<.1;
                if (Distance<2000. || !Straight) return Fail(TEXT("drive"));
                FFileHelper::SaveStringToFile(FString::Printf(TEXT("%.2f %u"),Yaw,Car->TyreHits),*Path(TEXT("drive"),Model,Run));
                bReported=true;
            }
            if (Elapsed>40.) return Fail(TEXT("timeout"));
            if (!FPaths::FileExists(Path(TEXT("drove"),Model,Run))) return;
            LaunchChecked=bReported=bActed=false;
            Since=Now;
            if (++Run<TyreRuns) return;
            Runner.Ride=nullptr;
            Car->Driver=nullptr;
            Car->Destroy();
            Run=Step=0;
            do { ++Model; } while (Model<=AShadyportCar::LastGarageCar && !AShadyportCar::IsGarageCar(Model));
            return;
        }
        return;
    }

    if (!Late && Model>=TyreModels) return;
    if (!Car || (!Late && Car->FleetIndex()!=Model)) return;
    const auto Wheels=TyreTestWheels(*Car);
    if (Late)
    {
        if (Wheels.Num()<6 || !Car->TyreHits) { Since=Now; return; }
        if (Now-Since<1.) return;
        const double Left=Wheels[0]->GetComponentLocation().Z, Axle=Wheels[1]->GetComponentLocation().Z;
        UE_LOG(LogTemp,Display,TEXT("TYRE_LATE hits=%u armoured=%d first=%d fourth=%d gap=%.1f"),Car->TyreHits,
            int(Car->bArmouredTyres),int(Car->TyreState(0)),int(Car->TyreState(3)),Axle-Left);
        bDone=true;
        return;
    }
    const int32 Target=TyreTestFrontRight(*Car,Wheels);
    if (Target==INDEX_NONE) return;
    if (Shooting)
    {
        const auto& S=TyreSteps[Step];
        int32 Expected=0;
        for (int32 I=0;I<=Step;++I)
        {
            if (TyreSteps[I].Fit || TyreSteps[I].Repair) Expected=0;
            Expected+=TyreSteps[I].Shots;
        }
        if (Car->bArmouredTyres!=S.Armoured || Car->TyreHits!=uint32(Expected)<<(ShadyportTyres::HitBits*Target)) { Since=Now; return; }
        static TWeakObjectPtr<ACameraActor> Camera;
        auto* PC=Cast<APlayerController>(Runner.GetController());
        if (PC)
        {
            if (!Camera.IsValid())
            {
                Camera=World->SpawnActor<ACameraActor>();
                // Something to stand on in the captures.
                auto* Ground=NewObject<UStaticMeshComponent>(Camera.Get());
                Ground->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube")));
                Ground->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_paving")));
                Ground->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Ground->SetWorldLocationAndRotation(TyreTestAt-FVector(0,0,123),FRotator::ZeroRotator);
                Ground->SetWorldScale3D(FVector(400,400,1));
                Ground->RegisterComponent();
            }
            if (auto* HUD=PC->GetHUD()) HUD->bShowHUD=false;
            const FVector Aim=Car->GetActorLocation()+FVector(90,20,-10), Eye=Aim+FVector(250,470,45)*(Model==AShadyportCar::IronhornVariant ? 1.5 : 1.);
            Camera->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
            Camera->GetCameraComponent()->FieldOfView=46;
            Camera->GetCameraComponent()->bConstrainAspectRatio=false;
            if (PC->GetViewTarget()!=Camera.Get()) PC->SetViewTarget(Camera.Get());
        }
        const FString Burst=Dir/FString::Printf(TEXT("burst%d-%d.png"),Model,Step);
        static double Caught=-1;
        if (Step==1 && Caught!=Model*10+Step)
        {
            if (Now-Since<.09) return;
            Caught=Model*10+Step;
            FScreenshotRequest::RequestScreenshot(Burst,false,false);
            return;
        }
        if (Now-Since<1.9) return;
        // Hub heights above the ground, in the world. Only the struck corner sinks.
        static TArray<double> Rest;
        TArray<double> Height;
        for (const auto* Wheel:Wheels) Height.Add(Wheel->GetComponentLocation().Z-Car->GetActorLocation().Z+73.);
        if (Step==0) Rest=Height;
        bool bOk=Car->Integrity==100 && Rest.Num()==Height.Num();
        double Drop=0;
        for (int32 I=0;bOk && I<Height.Num();++I)
        {
            const double Sunk=Rest[I]-Height[I];
            const double Goal=Car->TyreDrop(I);
            if (I==Target) Drop=Sunk;
            bOk=FMath::Abs(Sunk-Goal)<.4;
        }
        const double Roll=Wheels[Target]->GetAttachParent()->GetComponentRotation().Roll;
        if (S.State!=ShadyportTyres::State::Sound) bOk&=Roll>.2;
        const FString Image=Dir/FString::Printf(TEXT("car%d-%d.png"),Model,Step);
        if (Step<3 && !FPaths::FileExists(Image))
        {
            if (!FScreenshotRequest::IsScreenshotRequested()) FScreenshotRequest::RequestScreenshot(Image,false,false);
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("TYRE_CLIENT %s model=%d step=%d hits=%u state=%d drop=%.1f roll=%.2f"),
            bOk ? TEXT("OK") : TEXT("FAIL"),Model,Step,Car->TyreHits,int(Car->TyreState(Target)),Drop,Roll);
        if (!bOk) return Fail(TEXT("pose"));
        Signal(Path(TEXT("step"),Model,Step));
        Since=Now;
        ++Step;
        return;
    }
    if (Run==2 && Car->TyreState(Target)==ShadyportTyres::State::Rim && FMath::Abs(Car->Speed)>300.f)
    {
        // Follow the bare rim for a couple of frames.
        static int32 Shots=0;
        static double Next=0;
        const FTransform Pose=Car->GetActorTransform();
        if (auto* PC=Cast<APlayerController>(Runner.GetController()); PC && PC->GetViewTarget())
        {
            const FVector Aim=Pose.TransformPosition(FVector(60,60,-20)), Eye=Pose.TransformPosition(FVector(-260,520,40));
            PC->GetViewTarget()->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
        }
        if (!Next) Next=Now+.2;
        if (Shots<3 && Now>Next)
        {
            Next=Now+.5;
            FScreenshotRequest::RequestScreenshot(Dir/FString::Printf(TEXT("roll-%d.png"),Shots++),false,false);
        }
    }
    FString Report;
    if (!FFileHelper::LoadFileToString(Report,*Path(TEXT("drive"),Model,Run))) { Since=Now; return; }
    if (Now-Since<.7) return;
    TArray<FString> Values;
    Report.ParseIntoArrayWS(Values);
    if (Values.Num()!=2) return;
    const double Yaw=Car->GetActorRotation().Yaw;
    // Actor rotation replicates in steps of 360/256 degrees.
    const bool bSame=FMath::Abs(Yaw-FCString::Atod(*Values[0]))<.75 && Car->TyreHits==uint32(FCString::Strtoui64(*Values[1],nullptr,10));
    UE_LOG(LogTemp,Display,TEXT("TYRE_DRIVE client %s model=%d run=%d yaw=%.1f hits=%u"),bSame ? TEXT("OK") : TEXT("FAIL"),Model,Run,Yaw,Car->TyreHits);
    if (!bSame) return Fail(TEXT("drive"));
    Signal(Path(TEXT("drove"),Model,Run));
    Since=Now;
    if (++Run==TyreRuns) { Run=Step=0; do { ++Model; } while (Model<=AShadyportCar::LastGarageCar && !AShadyportCar::IsGarageCar(Model)); }
}
#endif
