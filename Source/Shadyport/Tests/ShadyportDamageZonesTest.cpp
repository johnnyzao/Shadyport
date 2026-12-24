#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "ShadyportFalloffTest.h"
#include "ShadyportFpsRules.h"
#include "ShadyportConnection.h"
#include "ShadyportTrade.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/GameViewportClient.h"
#include "Components/StaticMeshComponent.h"
#include "ShadyportFleetMeshes.h"
#include "ShadyportContact.h"
#include "ShadyportShot.h"
#include "ShadyportShoulderCover.h"
#include "ShadyportShipyard.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Components/CapsuleComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "EngineUtils.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraActor.h"

#include "../Gameplay/Equipment/ShadyportPairSupport.h"
struct FShadyportDamageTest
{
    static void FleetSync(UWorld* World,ELevelTick TickType,float Dt);
    static void RepairNet(UWorld* World,ELevelTick TickType,float Dt);
    using HitZone=ShadyportRules::HitZone;
    static_assert(ShadyportRules::BodyZoneAt(.61)==HitZone::Upper);
    static_assert(ShadyportRules::BodyZoneAt(-.15)==HitZone::Upper);
    static_assert(ShadyportRules::BodyZoneAt(-.16)==HitZone::Legs);

    // Exercise the real swept chassis at parking speed, away from map geometry.
    static void TestBumperPush(UWorld* World)
    {
        if (!World || World->GetNetMode()!=NM_Standalone) return;
        for (int32 Model : {AShadyportCar::TartanVariant,AShadyportCar::LamboVariant})
        {
            const FVector Start(0,Model*2000,12000);
            auto* A=World->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator);
            auto* B=World->SpawnActor<AShadyportCar>(Start+FVector(1000,0,0),FRotator::ZeroRotator);
            if (!A || !B || !A->SelectFleetCar(Model) || !B->SelectFleetCar(AShadyportCar::IronhornVariant))
            {
                if (A) A->Destroy();
                if (B) B->Destroy();
                UE_LOG(LogTemp,Error,TEXT("BUMPER_PUSH spawn failed"));
                return;
            }
            const FVector Origin=Start+FVector(A->CollisionExtent().X+B->CollisionExtent().X+1,0,0);
            B->SetActorLocation(Origin);
            constexpr float Dt=1.f/120;
            for (int32 N=0;N<240;++N)
            {
                for (auto* C : {A,B})
                {
                    if (C==B && !C->Lent.IsZero())
                        C->Speed=ShadyportDriving::RollUnderPush(C->Speed,Dt);
                    else
                        ShadyportDriving::Advance(Dt,C==A ? 1.f : 0.f,0,C==B,C->Speed,C->Rack,C->Slip,
                            C->DriveTune(),C->DriveMotion,C->TyreFlats());
                    const FVector From=C->GetActorLocation();
                    FRotator Face=FRotator::ZeroRotator;
                    const FVector V=FVector::ForwardVector*C->Speed+C->ContactVelocity;
                    if (!V.IsZero()) C->SetActorLocation(C->SweepDrive(From,From+V*Dt,Face,FVector::ForwardVector,Dt));
                    C->DecayLent(FVector::ForwardVector*C->Speed+C->ContactVelocity,Dt);
                }
            }
            B->UpdateTyres(Dt);
            B->bRearLocked=ShadyportDriving::RearWheelsLocked(B->Driver!=nullptr,true,0,false,B->Speed);
            B->MoveFleetParts(Dt);
            const auto Before=B->WheelAngles;
            B->MoveFleetParts(Dt);
            int32 RollingRear=0;
            for (int32 I=0;I<Before.Num();++I)
                if (B->WheelHub(I).X<=0 && Before[I]!=B->WheelAngles[I]) ++RollingRear;
            UE_LOG(LogTemp,Display,TEXT("BUMPER_PUSH model=%d rollingRear=%d"),Model,RollingRear);
            const double Moved=B->GetActorLocation().X-Origin.X;
            UE_LOG(LogTemp,Display,TEXT("BUMPER_PUSH model=%d cm=%.2f %s"),Model,Moved,Moved>10 && RollingRear==2 ? TEXT("PASS") : TEXT("FAIL"));
            A->Destroy();
            B->Destroy();
        }
    }

    static void TestPanelContact(UWorld* World)
    {
        if (!World || World->GetNetMode()!=NM_Standalone) return;
        const FVector Origin(0,0,12000);
        auto* Car=World->SpawnActor<AShadyportCar>(Origin,FRotator::ZeroRotator);
        if (!Car) { UE_LOG(LogTemp,Error,TEXT("PANEL_CONTACT spawn failed")); return; }
        bool Ok=true;
        for (int32 Model:{8,9,11,7,8})
        {
            if (!Car->SelectFleetCar(Model)) { Ok=false; break; }
            int32 Hits=0;
            for (int32 Z=-35;Z<=65;Z+=5)
            {
                FHitResult Hit;
                uint64 Anchor=0;
                uint8 Kind=0;
                if (Car->PanelContact(Origin+FVector(0,-300,Z),Origin+FVector(0,300,Z),Hit,Anchor,Kind)) ++Hits;
            }
            Ok &= Hits>0;
            UE_LOG(LogTemp,Display,TEXT("PANEL_CONTACT model=%d hits=%d"),Model,Hits);
            if (!Model) continue;
            const auto Saved=Car->Panels;
            for (int32 Missing=0;Missing<2;++Missing)
            {
                TArray<TSharedPtr<FShadyportPanelSource>> Empty;
                if (Missing) Empty.SetNum(Car->FleetParts.Num());
                Car->PrepareFleetPanels(Empty);
                FHitResult Hit;
                Hit.bBlockingHit=true;
                Hit.ImpactPoint=Origin+FVector(0,250,0);
                uint64 Anchor=123;
                uint8 Kind=47;
                Ok &= !Car->PanelContact(Origin-FVector(0,300,0),Origin+FVector(0,300,0),Hit,Anchor,Kind);
                Ok &= Hit.bBlockingHit && Hit.ImpactPoint.Y==250 && Anchor==123 && Kind==47;
            }
            Car->Panels=Saved;
        }
        Car->Destroy();
        UE_LOG(LogTemp,Display,TEXT("PANEL_CONTACT %s"),Ok ? TEXT("PASS") : TEXT("FAIL"));
    }

    static void TestFleetCollisions(UWorld* World)
    {
        if (!World || World->GetNetMode()!=NM_Standalone) return;
        const FVector Start(0,0,12000);
        auto* Car=World->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator);
        auto* Peer=World->SpawnActor<AShadyportCar>(Start+FVector(1000,2000,0),FRotator::ZeroRotator);
        auto* Wall=World->SpawnActor<AActor>();
        if (!Car || !Peer || !Wall)
        {
            UE_LOG(LogTemp,Error,TEXT("FLEET_COLLISION spawn failed"));
            if (Car) Car->Destroy();
            if (Peer) Peer->Destroy();
            if (Wall) Wall->Destroy();
            return;
        }
        auto* Box=NewObject<UBoxComponent>(Wall);
        Wall->SetRootComponent(Box);
        Box->InitBoxExtent(FVector(20,500,500));
        Box->SetWorldLocation(Start+FVector(1000,0,0));
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Block);
        Box->RegisterComponent();
        // Variant order: seven retired, Lambo, Wind RS, Spark 600, Auroch, Tartan, Stern, Nightline, Kouki, Sopra, Rennard, Proxity, Ironhorn.
        constexpr int32 FleetSize=AShadyportCar::LastGarageCar+1;
        constexpr int32 Hits[][4]={
            {},{},{},{},{},{},{},
            {17,14,10,8},{10,7,5,4},{10,7,5,4},{20,16,13,10},{14,11,8,6},{20,16,13,10},{17,14,10,8},{17,14,10,8},{17,14,10,8},{17,14,10,8},{23,19,15,12},{27,23,19,15}
        };
        static_assert(UE_ARRAY_COUNT(Hits)==FleetSize);
        constexpr float PairSpeeds[]={10,20,29.99f,30,40,60,80,100,120,160,180};
        // Peer yaw for nose, rear, left and right flank respectively.
        constexpr float PeerYaw[]={180,0,-90,90};
        int32 Pairs=0;
        bool Ok=true;
        for (int32 I:AShadyportCar::GarageCars)
        {
            Car->Speed=0;
            if (!Car->SelectFleetCar(I)) { Ok=false; break; }
            Car->ResetDamage();
            if (I==AShadyportCar::TartanVariant)
            {
                // Match the playable FleetProfile trial in Tests/rules.cpp (75 km/h, one second).
                const FVector Origin=Start+FVector(0,-5000,0);
                Car->SetActorLocationAndRotation(Origin,FRotator::ZeroRotator);
                Car->Speed=75.f/.036f;
                Car->Rack=Car->Slip=0;
                Car->DriveMotion={};
                Car->ClearContact();
                constexpr float Dt=1.f/120;
                auto Drive=[&](bool Slide)
                {
                    const float Yaw=ShadyportDriving::Advance(Dt,1,Slide ? -1.f : 0.f,Slide,
                        Car->Speed,Car->Rack,Car->Slip,Car->DriveTune(),Car->DriveMotion,Car->TyreFlats());
                    FRotator Face=Car->GetActorRotation()+FRotator(0,Yaw,0);
                    const FVector From=Car->GetActorLocation();
                    const FVector Travel=FRotator(0,Face.Yaw+Car->Slip,0).Vector();
                    const FVector To=Car->SweepDrive(From,From+Travel*Car->Speed*Dt,Face,Travel,Dt);
                    Car->SetActorLocationAndRotation(To,Face);
                };
                for (int32 N=0;N<120;++N) Drive(true);
                const double Angle=-Car->GetActorRotation().Yaw;
                const double Distance=FVector::Dist2D(Origin,Car->GetActorLocation());
                const float DriftSlip=Car->Slip, DriftSpeed=Car->Speed;
                for (int32 N=0;N<120;++N) Drive(false);
                const bool Stable=Angle>=70 && DriftSlip>23 && DriftSlip<33 &&
                    DriftSpeed*.036f>68 && DriftSpeed*.036f<73 &&
                    Distance>=700 && Car->Contacts.IsEmpty() && FMath::Abs(Car->Slip)<3 && FMath::Abs(Car->DriveMotion.Spin)<.1f;
                UE_LOG(LogTemp,Display,TEXT("FLEET_COLLISION Tartan %s yaw=%.2f slip=%.2f speed=%.1f distance=%.1f release=%.2f"),
                    Stable ? TEXT("PASS") : TEXT("FAIL"),Angle,DriftSlip,DriftSpeed,Distance,Car->Slip);
                Ok &= Stable;
                Car->DriveMotion={};
                Car->Rack=0;
            }
            if (Car->IsMotorcycle())
            {
                const auto Tune=Car->DriveTune();
                for (int32 Side=-1;Side<=1;Side+=2)
                {
                    ShadyportDriving::Motion Motion;
                    float Speed=150.f/.036f,Rack=0,Slip=0,Peak=0,Yaw=0;
                    for (int32 N=0;N<240;++N)
                    {
                        Yaw+=ShadyportDriving::Advance(1.f/120,1,Side,false,Speed,Rack,Slip,Tune,Motion);
                        Peak=FMath::Max(Peak,FMath::Abs(Slip));
                    }
                    Ok &= Tune.SingleTrack && Peak<27 && Speed>0 && Yaw*Side>25;
                    UE_LOG(LogTemp,Display,TEXT("FLEET_COLLISION bike=%d side=%d peak=%.2f yaw=%.2f"),I,Side,Peak,Yaw);
                }
            }
            auto Strike=[&](bool Pair,float Kmh)
            {
                const FVector From=Start+FVector(0,Pair ? 2000 : 0,0);
                FRotator Facing=FRotator::ZeroRotator;
                Car->SetActorLocationAndRotation(From,Facing);
                Car->ClearContact();
                Car->Speed=Kmh/.036f;
                Car->Slip=0;
                Car->SweepDrive(From,From+FVector(1100,0,0),Facing,FVector::ForwardVector,1100.f/Car->Speed);
            };
            const float LimitKmh=Car->DriveTune().ForwardSpeed*.036f;
            const float Top=FMath::Clamp(LimitKmh,70.f,100.f);
            const float High=FMath::Min(80.f,Top-5.f);
            const float Speeds[]={10,20,29.99f,30,40,60,High,Top,80,100,120,LimitKmh};
            const int32 Expected[]={0,0,0,2*Hits[I][0],Hits[I][0],Hits[I][1],Hits[I][2],Hits[I][3],
                Hits[I][Top<=80 ? 3 : 2],Hits[I][3],Hits[I][3],Hits[I][LimitKmh<70 ? 2 : 3]};
            static_assert(UE_ARRAY_COUNT(Speeds)==UE_ARRAY_COUNT(Expected));
            if (I==AShadyportCar::ProxityVariant)
            {
                Car->ResetDamage();
                int32 VanHits=0;
                while (Car->Running() && VanHits<20) { Strike(false,85); ++VanHits; }
                Ok &= VanHits==(Top<=85 ? 12 : 14) && !Car->Running();
                UE_LOG(LogTemp,Display,TEXT("FLEET_WALL Proxity kmh=85 hits=%d hp=%d"),VanHits,Car->Integrity);
            }
            for (int32 K=0;K<UE_ARRAY_COUNT(Speeds);++K)
            {
                Car->ResetDamage();
                // The wall impulse solver caps recorded normal speed at 4000 cm/s.
                const float RecordedKmh=FMath::Min(Speeds[K],4000.f*.036f);
                bool ContactsValid=true;
                const int32 Limit=Expected[K] ? Expected[K] : 60;
                int32 Count=0;
                while (Car->Running() && Count<Limit)
                {
                    Strike(false,Speeds[K]);
                    ++Count;
                    ContactsValid &= !Car->Contacts.IsEmpty() && !Car->Contacts.Last().Pair &&
                        FMath::Abs(Car->Contacts.Last().Closing*.036f-RecordedKmh)<.01f;
                }
                const bool Passed=ContactsValid && (Expected[K] ? Count==Limit && !Car->Running() :
                    Car->Integrity==100 && !Car->CollisionRemainder && !Car->Crumple);
                Ok &= Passed;
                UE_LOG(LogTemp,Display,TEXT("FLEET_WALL model=%d kmh=%.2f hits=%d hp=%d %s"),
                    I,Speeds[K],Count,Car->Integrity,Passed ? TEXT("PASS") : TEXT("FAIL"));
            }
            const int32 Before=Pairs;
            for (int32 J:AShadyportCar::GarageCars)
            {
                Peer->Speed=Peer->Slip=0;
                if (!Peer->SelectFleetCar(J)) { Ok=false; break; }
                for (int32 Panel=0;Panel<UE_ARRAY_COUNT(PeerYaw);++Panel)
                for (float Kmh:PairSpeeds)
                {
                    Peer->SetActorLocationAndRotation(Start+FVector(1000,2000,0),FRotator(0,PeerYaw[Panel],0),false,nullptr,ETeleportType::TeleportPhysics);
                    Peer->ClearContact();
                    Peer->ResetDamage();
                    Car->ResetDamage();
                    // Head-on: equal opposing speeds. Rear: target moving in the same direction.
                    const float Lead=Panel==1 && Kmh>30 ? 10.f : 0.f;
                    Peer->Speed=(Panel==0 ? Kmh*.5f : Lead)/.036f;
                    Peer->Slip=0;
                    Strike(true,Panel==0 ? Kmh*.5f : Kmh+Lead);
                    auto Units=[](AShadyportCar* A)
                    {
                        return (100-A->Integrity)*ShadyportDriving::DamageScale+A->CollisionRemainder;
                    };
                    auto Check=[Kmh,Units](AShadyportCar* A,AShadyportCar* B,int32 Zone)
                    {
                        if (A->Contacts.Num()!=1) return false;
                        const auto& Hit=A->Contacts.Last();
                        const int32 Target=A->DriveTune().CollisionUnits(Hit.Closing,B->DriveTune().Mass,Zone);
                        return Hit.Pair && Hit.Panel==Zone && FMath::Abs(Hit.Closing*.036f-Kmh)<.01f &&
                            Units(A)==Target && (Kmh<30 ? Units(A)==0 : Units(A)>0);
                    };
                    const bool Passed=Check(Car,Peer,0) && Check(Peer,Car,Panel);
                    if (Passed) ++Pairs;
                    UE_LOG(LogTemp,Display,TEXT("FLEET_PAIR %s a=%d b=%d zone=%d kmh=%.2f units=%d/%d actual=%d/%d"),
                        Passed ? TEXT("PASS") : TEXT("FAIL"),I,J,Panel,Kmh,Units(Car),Units(Peer),
                        Car->Contacts.IsEmpty() ? -1 : int(Car->Contacts.Last().Panel),
                        Peer->Contacts.IsEmpty() ? -1 : int(Peer->Contacts.Last().Panel));
                }
            }
            UE_LOG(LogTemp,Display,TEXT("FLEET_COLLISION model=%d pairs=%d"),I,Pairs-Before);
        }
        constexpr int32 ExpectedPairs=AShadyportCar::GarageCount*AShadyportCar::GarageCount*UE_ARRAY_COUNT(PairSpeeds)*UE_ARRAY_COUNT(PeerYaw);
        UE_LOG(LogTemp,Display,TEXT("FLEET_COLLISION %s pairs=%d"),Ok && Pairs==ExpectedPairs ? TEXT("PASS") : TEXT("FAIL"),Pairs);
        Car->Destroy();
        Peer->Destroy();
        Wall->Destroy();
    }

    static void TestRepairHood(UWorld* World)
    {
        if (!World || World->GetNetMode()!=NM_Standalone || !World->GetMapName().EndsWith(TEXT("TestZone"))) return;
        auto* PC=Cast<AShadyportPlayerController>(World->GetFirstPlayerController());
        if (!PC || !PC->GetPawn() || PC->Applying) return;
        const FVector Centre(0,0,12000);
        auto* Car=World->SpawnActor<AShadyportCar>(Centre,FRotator::ZeroRotator);
        auto* Mechanic=World->SpawnActor<AShadyportCharacter>(Centre+FVector(-310,0,0),FRotator::ZeroRotator);
        if (Car && Mechanic)
        {
            Mechanic->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
            for (int32 Model:AShadyportCar::GarageCars)
            {
                const bool Selected=Car->SelectFleetCar(Model);
                if (!AShadyportCar::IsFourWheeled(Model)) continue; // motorcycles have no bonnet
                int32 Passed=0;
                const FVector Edge=Car->CollisionExtent()+FVector(90,90,0);
                for (const FVector Offset:{FVector(-Edge.X,0,0),FVector(Edge.X,0,0),FVector(0,Edge.Y,0),FVector(0,-Edge.Y,0)})
                {
                    Mechanic->SetActorLocation(Centre+Offset);
                    Car->BrokenPanes=1;
                    PC->StartUse(*Mechanic,ShadyportTrade::RepairKit);
                    if (!PC->Applying)
                        UE_LOG(LogTemp,Error,TEXT("SHADYPORT_KIT_START model=%d grounded=%d speed=%.2f onfoot=%d"),
                            Model,int(Mechanic->GetCharacterMovement()->IsMovingOnGround()),Mechanic->GetVelocity().Size2D(),int(Mechanic->OnFootNow()));
                    Car->UpdateHood(.5f);
                    const bool Moving=Car->Bonnet && Car->HoodPhase>0 && Car->HoodPhase<1;
                    Car->UpdateHood(.6f);
                    const bool Open=Moving && Car->bRepairHood && Car->Bonnet->GetRelativeRotation().Pitch*Car->EngineEnd()>39; // hinged at the other end when the engine is behind
                    Mechanic->GetCharacterMovement()->Velocity=FVector(15,0,0);
                    PC->TradeTick(Mechanic);
                    Mechanic->GetCharacterMovement()->StopMovementImmediately();
                    Car->UpdateHood(.8f);
                    if (Selected && Open && !Car->bRepairHood && Car->HoodPhase==0) ++Passed;
                    else UE_LOG(LogTemp,Display,TEXT("SHADYPORT_REPAIR_HOOD step model=%d applying=%d moving=%d open=%d repair=%d phase=%.2f"),
                        Model,int(PC->Applying),int(Moving),int(Open),int(Car->bRepairHood),Car->HoodPhase);
                }
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_REPAIR_HOOD %s model=%d directions=%d/4"),
                    Passed==4 ? TEXT("PASS") : TEXT("FAIL"),Model,Passed);
            }
            PC->RepairTarget.Reset();
            if (auto* Player=Cast<AShadyportCharacter>(PC->GetPawn()))
            {
                TGuardValue<bool> City(World->GetGameState<AShadyportGameState>()->bCity,true);
                TGuardValue<bool> Ready(PC->bFieldReady,true);
                TGuardValue<TArray<FShadyportFieldItem>> Pack(PC->FieldPack,TArray<FShadyportFieldItem>());
                TGuardValue<TArray<int32>> Keys(PC->FieldShortcuts,TArray<int32>({0,0,0,0}));
                TGuardValue<int32> SelectedItem(PC->FieldSelected,90001);
                auto& Kit=PC->FieldPack.AddDefaulted_GetRef();
                Kit.Id=90001;
                Kit.Kind=ShadyportTrade::RepairKit;
                auto* Move=Player->GetCharacterMovement();
                const FVector OldPosition=Player->GetActorLocation(),OldVelocity=Move->Velocity;
                const auto OldMode=Move->MovementMode;
                Move->SetMovementMode(MOVE_Walking);
                Move->StopMovementImmediately();
                const FVector Near=Centre+FVector(0,Car->CollisionExtent().Y+90,0);
                Player->SetActorLocation(Near);
                PC->ServerFieldUse(90001);
                const bool Unbound=!PC->Applying;
                PC->FieldShortcuts[2]=90001;
                PC->FieldButton(0);
                const bool Inventory=!PC->Applying;
                const auto Press=[&]()
                {
                    PC->FieldInput(FInputKeyEventArgs(World->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                        ShadyportKeys::Get(EShadyportAction::Slot3),IE_Pressed,1.f,false,FPlatformTime::Cycles64()),*Player);
                };
                Player->SetActorLocation(Near+FVector(0,150,0));
                Press();
                const bool Far=!PC->Applying;
                Player->SetActorLocation(Near);
                Move->Velocity=FVector(60,0,0);
                Press();
                const bool Walking=!PC->Applying;
                Move->StopMovementImmediately();
                Press();
                const bool Started=PC->Applying==ShadyportTrade::RepairKit && PC->RepairTarget.Get()==Car;
                Move->Velocity=FVector(10,0,0);
                PC->TradeTick(Player);
                const bool Kept=!PC->Applying && PC->FieldPack.Num()==1 && PC->FieldShortcuts[2]==90001 && Car->BrokenPanes;
                Move->StopMovementImmediately();
                Press();
                PC->ApplyEnd=0;
                PC->TradeTick(Player);
                const bool Done=PC->FieldPack.IsEmpty() && !Car->BrokenPanes && !PC->FieldShortcuts[2];
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_KIT_SLOT %s unbound=%d inventory=%d far=%d walking=%d start=%d keep=%d done=%d"),
                    Unbound && Inventory && Far && Walking && Started && Kept && Done ? TEXT("PASS") : TEXT("FAIL"),
                    int(Unbound),int(Inventory),int(Far),int(Walking),int(Started),int(Kept),int(Done));
                Player->SetActorLocation(OldPosition);
                Move->SetMovementMode(OldMode);
                Move->Velocity=OldVelocity;
                PC->RepairTarget.Reset();
            }
        }
        if (Mechanic) Mechanic->Destroy();
        if (Car) Car->Destroy();
    }

    static void TestDamageZones(UWorld* World)
    {
        if (!World || World->GetNetMode()!=NM_Standalone || !World->GetAuthGameMode<AShadyportGameMode>() ||
            !World->GetMapName().EndsWith(TEXT("TestZone"))) return;

        bool Falloff=ShadyportCheckFalloff();
        for (int Model : {2,6})
        {
            const auto& Pattern=ShadyportFps::Patterns[Model];
            Falloff &= Pattern.Trigger==ShadyportFps::ETrigger::Tap && Pattern.Samples==8 &&
                Pattern.Interval==(Model==2 ? .72 : .25);
            for (int Sequence=0;Sequence<16;++Sequence)
            for (int Sample=0;Sample<8;++Sample)
            for (const float Aimed : {0.f,1.f})
            {
                const FVector Ray=ShadyportFps::SampleDirection(FRotator::ZeroRotator,Model,Sample,Sequence,{},Aimed,
                    ShadyportFps::SpreadSeed(FRotator::ZeroRotator,Sequence));
                const double Radius=FMath::Sqrt(Ray.Y*Ray.Y+Ray.Z*Ray.Z)/Ray.X;
                // No pellet in the centre, and none beyond the ring plus its own square.
                Falloff &= Aimed>0.f ? Radius>.0013 && Radius<.0158 : Radius>.0056 && Radius<.0643;
            }
        }
        // Standing still and aiming are exact, slow and crouched almost, running and the air are not.
        bool Spread=true;
        for (int Sequence=0;Sequence<64;++Sequence)
        {
            const auto Off=[&](double Speed,float Drift,bool bAimed,bool bCrouched,bool bAir)
            {
                const auto Ray=ShadyportFps::SampleDirection(FRotator::ZeroRotator,0,0,Sequence,
                    ShadyportFps::Spread(Speed,Drift,bAimed,bCrouched,bAir),0.f,ShadyportFps::SpreadSeed(FRotator::ZeroRotator,Sequence));
                return FMath::Max(FMath::Abs(Ray.Y),FMath::Abs(Ray.Z))/Ray.X;
            };
            Spread&=Off(0,0,false,false,false)==0. && Off(295,0,true,false,false)==0. &&
                Off(175,0,false,false,false)<=.0031 && Off(0,0,false,true,false)<=.0031 &&
                Off(440,1,false,false,false)<=.0372 && Off(0,0,true,false,true)<=.0651;
        }
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SPREAD %s"),Spread ? TEXT("PASS") : TEXT("FAIL"));
        Falloff&=Spread;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FALLOFF %s"),Falloff ? TEXT("PASS") : TEXT("FAIL"));
        // Synthetic runners have no city profiles. Restore city rules when the command ends.
        TGuardValue<bool> Training(World->GetGameState<AShadyportGameState>()->bCity,false);
        const FVector Centre(0,0,12000);
        const FRotator Facing(0,90,0);
        auto* Source=World->SpawnActor<AShadyportCharacter>(Centre+FVector(500,0,0),Facing);
        auto* Target=World->SpawnActor<AShadyportCharacter>(Centre,Facing);
        if (!Source || !Target)
        {
            if (Source) Source->Destroy();
            if (Target) Target->Destroy();
            UE_LOG(LogTemp,Error,TEXT("SHADYPORT_DAMAGE FAIL spawn"));
            return;
        }
        Target->BotNumber=1;
        Target->bBotEast=true;
        Target->StartLife(Centre,Facing);
        Target->Armor=0; // TestZone spawns wear a vest, these checks measure unarmoured damage.
        // Independent expected HP deltas in documentation order: head, chest, both arms, legs.
        constexpr int Expected[][5]={
            {35,30,30,30,22},{28,20,20,20,15},{22,18,18,18,13},{150,95,95,95,62},
            {40,33,33,33,25},{29,21,21,21,16},{13,10,10,10,7},{25,18,18,18,13},{71,38,38,38,27}
        };
        int Passed=0;
        for (const float Half : {92.f,ShadyportLocomotion::CrouchHalfHeight})
        {
            Target->GetCapsuleComponent()->SetCapsuleHalfHeight(Half);
            const FVector Points[]={{0,0,.8*Half},{0,0,0},{0,-30,0},{0,30,0},{0,0,-.5*Half}};
            for (int Bot=0;Bot<2;++Bot)
            for (int Profile=0;Profile<9;++Profile)
            {
                Source->bCompact=Shipyard::IsPistol(Profile);
                Source->PrimaryDesign=Source->bCompact ? 0 : Profile;
                Source->SidearmDesign=Source->bCompact ? Profile : 1;
                Source->BotNumber=Bot;
                for (int Index=0;Index<5;++Index)
                {
                    Target->HP=200; // Measure the full 150 before checking the normal HP cap.
                    FHitResult Hit;
                    const FVector End=Centre+Facing.RotateVector(Points[Index]);
                    World->LineTraceSingleByChannel(Hit,End+Facing.Vector()*150,End,ECC_Visibility);
                    const FVector Point=Hit.ImpactPoint;
                    if (Hit.GetActor()==Target) Source->HitRunner(Target,MakeArrayView(&Point,1));
                    const int Applied=200-Target->HP;
                    if (Applied==Expected[Profile][Index] && (Source->IsBot() ||
                        (Source->Feedback.Damage==Applied && Source->Feedback.Head==(Index==0)))) ++Passed;
                    else UE_LOG(LogTemp,Error,TEXT("SHADYPORT_DAMAGE half=%.0f profile=%d point=%d applied=%d feedback=%d"),
                        Half,Profile,Index,Applied,Source->Feedback.Damage);
                }
            }
        }
        // Exercise the real server dispatch at fixed geometry, including all fan samples.
        auto* GS=World->GetGameState<AShadyportGameState>();
        const double SavedStart=GS->StartSeconds;
        GS->StartSeconds=-1;
        Target->GetCapsuleComponent()->SetCapsuleHalfHeight(92);
        Source->SetActorLocationAndRotation(Centre-Facing.Vector()*82,Facing);
        Source->AimBot=Facing.Vector();
        Source->BotNumber=1;
        // Shoulder camera sees the far head, but the eye path crosses another bot.
        bool ShoulderPassed=false;
        if (auto* NearBot=World->SpawnActor<AShadyportCharacter>(Centre+FVector(800,0,0),Facing))
        {
            NearBot->BotNumber=2;
            NearBot->bBotEast=true;
            NearBot->StartLife(NearBot->GetActorLocation(),Facing);
            Source->bCompact=true;
            Source->SidearmDesign=1;
            Source->SetActorLocation(Centre-Facing.Vector()*500);
            const FVector Eye=Source->GetActorLocation()+FVector(0,0,Source->LowEyeHeight());
            const FVector Lens=Source->ShoulderCamera(Eye,Facing,1,1);
            const FVector AimPoint=Lens+Facing.Vector()*1200;
            Target->SetActorLocation(AimPoint-FVector(0,0,80));
            const FVector Gun=ShadyportShoulderCover::Gun(Eye,Lens,FRotationMatrix(Facing).GetUnitAxis(EAxis::Y));
            NearBot->SetActorLocation(Gun+(AimPoint-Gun)*.13-FVector(0,0,68));
            Target->HP=NearBot->HP=100;
            Target->Armor=NearBot->Armor=0;
            FCollisionQueryParams Query(SCENE_QUERY_STAT(ShoulderTest),false,Source);
            FHitResult Sight,Path;
            uint8 Surface=0;
            uint64 Key=0;
            ShadyportShot::Resolve(World,Lens,AimPoint+Facing.Vector()*100,Query,Sight,Surface,Key);
            ShadyportShot::Resolve(World,Gun,Sight.ImpactPoint,Query,Path,Surface,Key);
            auto Shoot=[&]()
            {
                Source->ServerReady=0;
                Source->ResolveAttempt(Facing,1,1,1);
            };
            Shoot();
            const int FarHP=Target->HP;
            const bool Clear=Sight.GetActor()==Target && ShadyportShot::IsHead(Sight) &&
                Path.GetActor()==NearBot && FarHP==100 && NearBot->HP<100;
            // Isolate the wall from the closer player who intercepted the first round.
            NearBot->HP=100;
            NearBot->SetActorLocation(Centre+FVector(0,0,500));
            auto* Obstacle=World->SpawnActor<AActor>();
            auto* Cover=NewObject<UBoxComponent>(Obstacle);
            Obstacle->SetRootComponent(Cover);
            Cover->InitBoxExtent(FVector(9,3,150));
            Cover->SetWorldLocation(Gun+(AimPoint-Gun)*.2); // Within the blocking range of the weapon.
            Cover->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Cover->SetCollisionResponseToAllChannels(ECR_Block);
            Cover->RegisterComponent();
            Shoot();
            const bool Protected=Target->HP==FarHP && NearBot->HP==100;
            Obstacle->Destroy();
            NearBot->SetActorLocation(Lens+Facing.Vector()*500-FVector(0,0,80));
            Shoot();
            const bool Front=Target->HP==FarHP && NearBot->HP==100-Expected[1][0];
            ShoulderPassed=Clear && Protected && Front;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SHOULDER %s sight=%d head=%d path=%d hp=%d wall=%d front=%d near=%d"),
                ShoulderPassed ? TEXT("PASS") : TEXT("FAIL"),Sight.GetActor()==Target,
                ShadyportShot::IsHead(Sight),Path.GetActor()==NearBot,FarHP,Protected,Front,int(NearBot->HP));
            NearBot->Destroy();
            Source->bCompact=false;
            Source->SetActorLocation(Centre-Facing.Vector()*82);
            Target->SetActorLocation(Centre);
        }

        Source->PrimaryDesign=0;
        Source->ServerReady=0;
        Source->ShieldUntil=Source->Clock()+10;
        const int Initial=Source->Ammo();
        Target->HP=100;
        Target->Armor=0;
        // Beside someone the trigger still fires and hits them.
        Source->ServerAttempt_Implementation();
        const bool Close=Source->Ammo()==Initial-1 && Target->HP<100 && !Source->ShieldUntil;
        Source->SetActorLocation(Centre-Facing.Vector()*300);
        // Its own actor: a wall owned by the target would count as hitting the target.
        auto* Screen=World->SpawnActor<AActor>();
        auto* Wall=NewObject<UBoxComponent>(Screen);
        Screen->SetRootComponent(Wall);
        Wall->InitBoxExtent(FVector(100,3,150));
        Wall->SetWorldLocation(Source->GetActorLocation()+Facing.Vector()*49);
        Wall->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Wall->SetCollisionResponseToAllChannels(ECR_Block);
        Wall->RegisterComponent();
        Target->HP=100;
        Source->ServerReady=0;
        Source->ServerAttempt_Implementation();
        // The round is spent on the wall and never reaches whoever is behind it.
        const bool AtWall=Source->Ammo()==Initial-2 && Target->HP==100;
        Screen->Destroy();
        const bool Clearance=Close && AtWall;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CLEARANCE %s player=%d wall=%d ammo=%d/%d behind=%d"),
            Clearance ? TEXT("PASS") : TEXT("FAIL"),Close,AtWall,Source->Ammo(),Initial,int(Target->HP));
        // Clear of the proximity threshold while retaining all eight torso contacts.
        Source->SetActorLocationAndRotation(Centre-Facing.Vector()*100-FVector(0,0,43),Facing);
        for (const int Profile : {2,6})
        {
            Target->HP=200;
            Source->PrimaryDesign=Profile;
            Source->Charge=Source->Capacity();
            Source->ServerReady=0;
            Source->ServerAttempt_Implementation();
            if (Target->HP==(Profile==2 ? 56 : 120)) ++Passed;
            else UE_LOG(LogTemp,Error,TEXT("SHADYPORT_DAMAGE fan=%d hp=%d"),Profile,Target->HP);
        }
        // A fired shell must hit the stationary target inside the cone and miss beyond reach.
        // Check the magazine too, so a blocked trigger cannot pass the out-of-range case.
        for (const int Profile : {2,6})
        for (const int Metres : {5,12,21})
        {
            Source->SetActorLocation(Centre-Facing.Vector()*(100.*Metres)-FVector(0,0,68));
            Source->PrimaryDesign=Profile;
            Source->Charge=Source->Capacity();
            Source->ServerReady=0;
            Target->HP=200;
            Source->ServerAttempt_Implementation();
            const int Loss=200-Target->HP;
            const bool Fired=Source->Ammo()==Source->Capacity()-1;
            const bool InRange=Metres<20;
            if (Fired && (InRange ? Loss>0 : Loss==0)) ++Passed;
            else UE_LOG(LogTemp,Error,TEXT("SHADYPORT_DAMAGE cone=%d metres=%d fired=%d loss=%d"),Profile,Metres,Fired,Loss);
        }
        Source->SetActorLocation(Centre-Facing.Vector()*100-FVector(0,0,68));
        Source->BotNumber=0;
        Target->HP=100;
        const FVector Mixed[]={Centre,Centre+FVector(0,0,75),Centre-FVector(0,0,40)};
        Source->HitRunner(Target,Mixed);
        if (Target->HP==70 && Source->Feedback.Damage==30 && Source->Feedback.Head) ++Passed;
        GS->StartSeconds=SavedStart;
        // Distance falloff measured from the shooter to each contact.
        struct FRange { int Profile; double Metres; bool Head; int Expected; };
        constexpr FRange Ranges[]={{0,15,true,35},{5,50,true,12},{0,150,true,23},{0,100,false,21},{3,100,true,150},{2,30,false,0},{5,5,false,21},{7,5,false,18},{5,150,false,5},{7,150,false,4}};
        for (const FRange& R : Ranges)
        {
            Source->PrimaryDesign=R.Profile;
            Source->BotNumber=0;
            Source->SetActorLocation(Centre-Facing.Vector()*R.Metres*100.);
            Target->HP=200;
            const FVector Contact=R.Head ? Centre+FVector(0,0,75) : Centre;
            Source->HitRunner(Target,MakeArrayView(&Contact,1));
            const int Applied=200-Target->HP;
            if (Applied==R.Expected && (!Applied || (Source->Feedback.Damage==Applied && Source->Feedback.Head==R.Head))) ++Passed;
            else UE_LOG(LogTemp,Error,TEXT("SHADYPORT_DAMAGE range profile=%d metres=%.0f applied=%d expected=%d"),R.Profile,R.Metres,Applied,R.Expected);
        }
        Source->SetActorLocation(Centre+FVector(500,0,0));
        Source->PrimaryDesign=3;
        // Explicit server masks take precedence over the height fallback.
        const FVector High=Centre+FVector(0,0,75);
        Target->HP=100;
        Target->Armor=100;
        Source->HitRunner(Target,MakeArrayView(&High,1),0);
        const bool BodyOnly=Target->HP==100 && Target->Armor==5 &&
            Source->Feedback.Damage==95 && Source->Feedback.ArmorDamage==95 && !Source->bHeadMarker && !Source->Feedback.Head;
        Target->HP=100;
        Target->Armor=100;
        Source->HitRunner(Target,MakeArrayView(&Centre,1),1);
        const bool ThroughVest=Target->HP==50 && Target->Armor==0 &&
            Source->Feedback.Damage==150 && Source->Feedback.ArmorDamage==100 && Source->bHeadMarker && Source->Feedback.Head;
        // The HUD emits digits from right to left. Rebuild the number and how much of it is blue.
        const auto CheckDigits=[](int32 Total,int32 Absorbed,bool Head)
        {
            FShadyportHitFeedback Hit;
            Hit.Show(1.,Total,Head,false);
            Hit.ArmorDamage=Absorbed;
            FString Result;
            float Blue=-1;
            Hit.Draw(1.1,[&](float Share,int32 Tile,float,float,float,float)
            {
                Result=FString::FromInt(Tile-52)+Result;
                Blue=Share;
            });
            return Result==FString::FromInt(Total) && FMath::RoundToInt(Blue*Total)==Absorbed;
        };
        const bool Digits=CheckDigits(40,10,false) && CheckDigits(80,10,true) &&
            CheckDigits(10,10,true) && CheckDigits(40,0,true);
        // One mark at a time: a kill replaces the knock, and a knock during a kill never shows.
        FShadyportHitFeedback Marks;
        int32 Frame=0;
        Marks.KnockAt=1.;
        bool OneMark=Marks.Badge(1.1,Frame)==&FShadyportHitFeedback::KnockMark && !Marks.Badge(1.5,Frame);
        Marks.Count=1;
        Marks.EliminationAt=1.2;
        OneMark&=Marks.Badge(1.25,Frame)==&FShadyportHitFeedback::KillMark;
        Marks.KnockAt=1.7;
        OneMark&=Marks.Badge(1.8,Frame)==&FShadyportHitFeedback::KillMark && !Marks.Badge(1.95,Frame);
        Marks.KnockAt=2.;
        OneMark&=Marks.Badge(2.1,Frame)==&FShadyportHitFeedback::KnockMark;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_HIT_MARKS %s"),OneMark ? TEXT("PASS") : TEXT("FAIL"));
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VEST_ZONES %s"),BodyOnly && ThroughVest && Digits ? TEXT("PASS") : TEXT("FAIL"));
        Target->Armor=0;
        Target->HP=7;
        Target->ShieldUntil=Target->Clock()+10;
        Source->HitRunner(Target,MakeArrayView(&Centre,1));
        if (Target->HP==7) ++Passed;
        Target->ShieldUntil=0;
        Target->bBotEast=false;
        Source->HitRunner(Target,MakeArrayView(&Centre,1));
        if (Target->HP==7) ++Passed;
        Target->bBotEast=true;
        Source->BotNumber=0;
        Source->HitRunner(Target,MakeArrayView(&Centre,1));
        if (Target->HP==0 && Target->Out() && Source->Feedback.Damage==7 && Source->KOs==1) ++Passed;
        Target->StartLife(Centre,Facing);
        Target->Armor=0; // TestZone spawns wear a vest, these checks measure unarmoured damage.
        Source->HitRunner(Target,MakeArrayView(&Centre,1));
        if (Target->HP<100 && Target->ShieldUntil==0) ++Passed;
        Source->StartLife(Centre+FVector(500,0,0),Facing);
        if (FMath::IsNearlyEqual(Source->ShieldUntil-Source->Clock(),2.5,0.001)) ++Passed;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_DAMAGE %s checks=%d/204"),Passed==204 && Falloff && ShoulderPassed && BodyOnly && ThroughVest && Digits && OneMark && Clearance ? TEXT("PASS") : TEXT("FAIL"),Passed);
        // Drive the same server path as regular play, away from level geometry.
        const FVector Garage=Centre+FVector(2500,0,0);
        auto* Car=World->SpawnActor<AShadyportCar>(Garage,FRotator::ZeroRotator);
        bool Door=false, Through=false, Restored=false;
        if (Car)
        {
            GS->StartSeconds=-1;
            for (int32 Row=AShadyportCar::GarageCount-1;Row>=0;--Row)
            {
                const int32 Model=AShadyportCar::GarageCars[Row];
                if (!Car->SelectFleetCar(Model)) { UE_LOG(LogTemp,Error,TEXT("SHADYPORT_GLASS_MODEL FAIL select=%d"),Model); continue; }
                Target->Ride=Car;
                const FVector Head=Target->SeatedHead();
                const FVector From=Head-FVector(0,400,0);
                FHitResult First,Second;
                uint8 Surface=0;
                uint64 Anchor=0;
                ShadyportShot::Resolve(World,From,Head,FCollisionQueryParams::DefaultQueryParam,First,Surface,Anchor);
                const bool Pane=First.GetActor()==Car && Surface==ShadyportContact::Glass && Car->BreakPane(Anchor);
                Car->UpdateBodyDamage(0.f);
                ShadyportShot::Resolve(World,From,Head,FCollisionQueryParams::DefaultQueryParam,Second,Surface,Anchor);
                const bool Clear=Second.GetActor()==Target && ShadyportShot::IsHead(Second);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GLASS_MODEL %s model=%d bit=%d first=%s second=%s"),
                    Pane && Clear ? TEXT("PASS") : TEXT("FAIL"),Model,int(Car->BrokenPanes),
                    *(First.ImpactPoint-Garage).ToString(),*(Second.ImpactPoint-Garage).ToString());
                Target->Ride=nullptr;
                // Shots across the seats must break both side windows and reach
                // someone standing on the far side. Skip lines that meet a pillar.
                int32 Crossed=0, Lines=0;
                for (double Back=0;Back<=60;Back+=4)
                {
                    const FVector Line=Head-FVector(Back,0,4);
                    Car->BrokenPanes=0;
                    const auto Window=[&](double Side)
                    {
                        FHitResult Contact;
                        return Car->PanelContact(Line+FVector(0,Side-Line.Y+Garage.Y,0),Line,Contact,Anchor,Surface) &&
                            Surface==ShadyportContact::Glass;
                    };
                    if (!Window(-400) || !Window(400)) continue;
                    // Two exterior panes do not guarantee a clear path through the cabin.
                    // Check the solid geometry independently with the glazing removed.
                    Car->BrokenPanes=0xff;
                    FHitResult Interior;
                    // Match the server shot exactly, including its origin relative
                    // to the garage rather than the offset of the seated head.
                    const FVector Origin(Line.X,Garage.Y-400,Line.Z);
                    Source->BotNumber=1;
                    Source->bBotEast=false;
                    Source->PrimaryDesign=0;
                    Source->bCompact=false;
                    Source->AimBot=FVector::RightVector;
                    Source->SetActorLocation(Origin-FVector(0,0,Source->LowEyeHeight()));
                    const FVector Eye=Source->ShotOrigin();
                    const FVector End=Eye+Source->AimBot.Rotation().Vector()*4500.;
                    const bool Solid=Car->PanelContact(Eye,End,Interior,Anchor,Surface);
                    if (Solid)
                        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GLASS_BLOCKER model=%d back=%.0f point=%s distance=%.2f surface=%d"),
                            Model,Back,*(Interior.ImpactPoint-Garage).ToString(),Interior.Distance,int(Surface));
                    Car->BrokenPanes=0;
                    if (!Solid) ++Lines;
                    Target->StartLife(FVector(Line.X,Garage.Y+300,Line.Z),Facing);
                    Target->Armor=0;
                    Target->ShieldUntil=0;
                    Source->Charge=Source->Capacity();
                    Source->ServerReady=Source->EquipUntil=Source->ReloadUntil=0;
                    Source->ServerAttempt_Implementation();
                    if (Solid)
                    {
                        if (Target->HP!=100 || !Car->BrokenPanes)
                            UE_LOG(LogTemp,Error,TEXT("SHADYPORT_GLASS_SOLID FAIL model=%d back=%.0f hp=%d"),Model,Back,int(Target->HP));
                        continue;
                    }
                    const bool Reached=Target->HP<100 && FMath::CountBits64(Car->BrokenPanes)==2;
                    Crossed+=Reached;
                    if (Reached) continue;
                    FHitResult Stop;
                    Car->PanelContact(Eye,End,Stop,Anchor,Surface);
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GLASS_CROSS model=%d back=%.0f hp=%d panes=%d stop=%s"),
                        Model,Back,Target->HP,int(Car->BrokenPanes),*(Stop.ImpactPoint-Garage).ToString());
                }
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GLASS_CROSS %s model=%d shots=%d/%d"),
                    Lines>=3 && Crossed==Lines ? TEXT("PASS") : TEXT("FAIL"),Model,Crossed,Lines);
                Source->SetActorLocation(Centre+FVector(500,0,0));
                Target->SetActorLocation(Centre);
                Car->BrokenPanes=4;
                FHitResult RepairedHit;
                const bool Repaired=Car->RepairInPlace() && !Car->BrokenPanes && Car->Pits.IsEmpty();
                if (!Repaired || !Car->PanelContact(From,Head,RepairedHit,Anchor,Surface) || Surface!=ShadyportContact::Glass)
                    UE_LOG(LogTemp,Error,TEXT("SHADYPORT_GLASS_MODEL FAIL restore=%d"),Model);
            }
            Target->Ride=Car;
            Car->Driver=Target;
            Target->HP=1;
            Target->Armor=0;
            Target->ShieldUntil=0;
            Source->BotNumber=1;
            Source->bBotEast=false;
            Source->PrimaryDesign=0;
            Source->bCompact=false;
            Source->AimBot=FVector::RightVector;
            const auto Fire=[&](double Height)
            {
                Source->SetActorLocation(Garage+FVector(-22,-400,Height-Source->LowEyeHeight()));
                Source->Charge=Source->Capacity();
                Source->ServerReady=Source->EquipUntil=Source->ReloadUntil=0;
                Source->ServerAttempt_Implementation();
            };
            Fire(-8.);
            Door=Target->HP==1 && Car->BrokenPanes==0 && !Car->Pits.IsEmpty();
            const auto* Before=Car->PanelMesh();
            Fire(35.);
            Car->UpdateBodyDamage(0.f);
            if (FApp::CanEverRender())
            {
                const auto* After=Car->PanelMesh();
                const int32 Slot=Before ? Before->GetMaterialIndex(ShadyportFleetMeshes::PaneSlot(4)) : INDEX_NONE;
                const auto* Tint=Slot==INDEX_NONE ? nullptr : Before->GetMaterial(Slot);
                const bool Rendered=Tint && Tint->GetBlendMode()==BLEND_Translucent &&
                    After==Before && Car->Body->GetMaterial(Slot)==ShadyportFleetMeshes::WindowMaterial(true);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GLASS_RENDER %s slot=%d before=%d after=%d"),
                    Rendered ? TEXT("PASS") : TEXT("FAIL"),Slot,Before ? Before->GetNumTriangles(0) : 0,
                    After ? After->GetNumTriangles(0) : 0);
            }
            // Former track checks on the GT's atlas islands, frame and roof.
            const auto CheckSurface=[&](FVector Begin,FVector End,uint8 Expected)
            {
                FHitResult Contact;
                uint8 Surface=0;
                uint64 Anchor=0;
                return Car->PanelContact(Garage+Begin,Garage+End,Contact,Anchor,Surface) && Surface==Expected;
            };
            const bool Intact=CheckSurface({-22,310,37},{-22,0,37},ShadyportContact::Glass) &&
                CheckSurface({65,0,180},{65,0,0},ShadyportContact::Glass) &&
                CheckSurface({-114,0,180},{-114,0,0},ShadyportContact::Glass) &&
                CheckSurface({-38,0,180},{-38,0,0},ShadyportContact::Metal) &&
                CheckSurface({-22,-310,58},{-22,0,58},ShadyportContact::Metal) &&
                !CheckSurface({-22,-310,37},{-22,0,37},ShadyportContact::Glass);
            Through=Intact && Car->BrokenPanes==4 && Target->Out() && !Target->Ride && !Car->Driver;
            FHitResult Face;
            uint8 Kind=0;
            uint64 Address=0;
            Restored=Car->RepairInPlace() && !Car->BrokenPanes &&
                Car->PanelContact(Garage+FVector(-22,-300,35),Garage+FVector(-22,0,35),Face,Address,Kind) &&
                Kind==ShadyportContact::Glass;
            Car->BrokenPanes=1;
            const bool GlassOnly=Car->Integrity==100 && Car->RepairInPlace() && !Car->BrokenPanes;
            Car->Crumple=1;
            const bool BodyRepair=Car->RepairInPlace() && !Car->Crumple;
            Car->Integrity=0;
            Car->TyreHits=3;
            Car->BrokenPanes=1;
            Car->MotorHits=Car->ReserveHits=1;
            const bool Full=Car->RepairInPlace() && Car->Integrity==100 && !Car->TyreHits &&
                !Car->BrokenPanes && !Car->CriticalCount() && !Car->RepairInPlace();
            Car->Integrity=0;
            Car->bBurnt=true;
            const bool Blocked=!Car->RepairInPlace() && Car->bBurnt && !Car->Integrity;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_REPAIR %s glass=%d body=%d full=%d exploded=%d"),
                GlassOnly && BodyRepair && Full && Blocked ? TEXT("PASS") : TEXT("FAIL"),
                int(GlassOnly),int(BodyRepair),int(Full),int(Blocked));
            GS->StartSeconds=SavedStart;
            Car->Destroy();
        }
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GLASS %s door=%d through=%d repair=%d"),
            Door && Through && Restored ? TEXT("PASS") : TEXT("FAIL"),int(Door),int(Through),int(Restored));
        Target->Destroy();
        Source->Destroy();
    }
};
namespace
{
    FAutoConsoleCommandWithWorld BumperPushTest(TEXT("Shadyport.TestBumperPush"),TEXT("Check sustained low-speed bumper contact."),
        FConsoleCommandWithWorldDelegate::CreateStatic(&FShadyportDamageTest::TestBumperPush));
    FAutoConsoleCommandWithWorld PanelContactTest(TEXT("Shadyport.TestPanelContact"),TEXT("Check vehicle contact with complete and missing panel geometry."),
        FConsoleCommandWithWorldDelegate::CreateStatic(&FShadyportDamageTest::TestPanelContact));
    FAutoConsoleCommandWithWorld FleetCollisionTest(TEXT("Shadyport.TestFleetCollisions"),TEXT("Check wall and pair damage for all cars."),
        FConsoleCommandWithWorldDelegate::CreateStatic(&FShadyportDamageTest::TestFleetCollisions));
    FAutoConsoleCommandWithWorld RepairHoodTest(TEXT("Shadyport.TestRepairHood"),TEXT("Check repair from all sides."),
        FConsoleCommandWithWorldDelegate::CreateStatic(&FShadyportDamageTest::TestRepairHood));
    FAutoConsoleCommandWithWorld DamageZoneTest(TEXT("Shadyport.TestDamageZones"),TEXT("Check testzone HP deltas."),
        FConsoleCommandWithWorldDelegate::CreateStatic(&FShadyportDamageTest::TestDamageZones));
}
#include "ShadyportRepairNet.inl"
#include "ShadyportFleetSync.inl"
#endif
