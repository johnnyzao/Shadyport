#if !UE_BUILD_SHIPPING
#include "ShadyportAdminMenu.h"
#include "ShadyportBlock.h"
#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportGameState.h"
#include "ShadyportHomeMode.h"
#include "ShadyportKeys.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace ShadyportUrusTest
{
    constexpr int32 Urus=AShadyportCar::UrusVariant, Apex=4, Tidal=6, Lambo=7;
    const FVector TestZoneSpot=FShadyportBlock::Origin+FVector(2094,8175,73);
    const FName WheelNames[]={TEXT("Roda_DE"),TEXT("Roda_DD"),TEXT("Roda_TE"),TEXT("Roda_TD")};
    const FName DoorNames[]={TEXT("Front-1"),TEXT("Front1"),TEXT("Rear-1"),TEXT("Rear1")};
    TWeakObjectPtr<AShadyportCar> Car;
    TWeakObjectPtr<ACameraActor> Camera;
    double Changed=0, Started=0;
    int32 Step=0, ComparedModel=INDEX_NONE, FramesAfterSpawn=0;
    uint8 Rolling=0;
    bool Done=false, LeftSteer=false, RightSteer=false, DriverDoor=false;
    FString Mode, Folder;
    FVector StartOnRoad;
    uint8 Broken=0;

    void Next(double Now) { ++Step; Changed=Now; }

    void Finish(bool bPass,const TCHAR* Detail)
    {
        if (Done) return;
        UE_LOG(LogTemp,Display,TEXT("URUS_TEST %s mode=%s step=%d %s"),bPass ? TEXT("PASS") : TEXT("FAIL"),*Mode,Step,Detail);
        Done=true;
        if (Mode!=TEXT("network")) FPlatformMisc::RequestExit(false);
    }

    void Key(AShadyportPlayerController& PC,FKey Button,bool Down)
    {
        PC.InputKey(FInputKeyEventArgs(PC.GetWorld()->GetGameViewport()->Viewport,
            FInputDeviceId::CreateFromInternalId(0),Button,Down ? IE_Pressed : IE_Released,
            Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    }

    void Tap(AShadyportPlayerController& PC,FKey Button)
    {
        Key(PC,Button,true);
        Key(PC,Button,false);
    }

    void Photo(const FString& Name)
    {
        FScreenshotRequest::RequestScreenshot(FPaths::ProjectDir()/TEXT("output")/
            FPaths::GetCleanFilename(Folder)/(Mode+TEXT("-")+Name+TEXT(".png")),Name==TEXT("k-urus-entry"),false);
    }

    AShadyportCar* Spawn(UWorld& World,const FVector& Location,int32 Variant)
    {
        auto* Subject=World.SpawnActor<AShadyportCar>(Location,FRotator::ZeroRotator);
        if (!Subject) return nullptr;
        Subject->SetGarageHome(Location);
        Subject->Park();
        Subject->bEast=false;
        if (Subject->SelectFleetCar(Variant)) return Subject;
        Subject->Destroy();
        return nullptr;
    }

    UStaticMeshComponent* Part(AShadyportCar& Subject,FName Name)
    {
        TInlineComponentArray<UStaticMeshComponent*> Pieces(&Subject);
        for (auto* Mesh:Pieces)
            if (Mesh->ComponentHasTag(Name) && Mesh->GetStaticMesh() && Mesh->IsVisible()) return Mesh;
        return nullptr;
    }

    bool RigReady(AShadyportCar& Subject)
    {
        TInlineComponentArray<UStaticMeshComponent*> Pieces(&Subject);
        int32 Tagged=0;
        for (auto* Mesh:Pieces)
        {
            if (Mesh->ComponentTags.IsEmpty()) continue;
            if (!Mesh->GetStaticMesh() || Mesh->GetStaticMesh()->GetNumLODs()!=3) return false;
            ++Tagged;
        }
        if (Tagged!=16) return false;
        for (FName Name:WheelNames) if (!Part(Subject,Name)) return false;
        for (FName Name:DoorNames) if (!Part(Subject,Name)) return false;
        return Part(Subject,TEXT("Hood")) && Part(Subject,TEXT("Boot"));
    }

    void Admin(UWorld& World,AShadyportPlayerController& PC,double Now,double Age)
    {
        if (!World.GetAuthGameMode<AShadyportHomeMode>() || !PC.AdminMode() || !PC.Admin)
            return Finish(false,TEXT("private base or admin unavailable"));
        if (Step==0)
        {
            Tap(PC,ShadyportKeys::Get(EShadyportAction::Admin));
            if (!PC.Admin->bOpen) return Finish(false,TEXT("K did not open the menu"));
            for (const FKey& Button:{EKeys::F,EKeys::U,EKeys::R,EKeys::U,EKeys::S,EKeys::Enter}) Tap(PC,Button);
            Next(Now);
        }
        else if (Step==1 && Age>.5)
        {
            Photo(TEXT("k-urus-entry"));
            Next(Now);
        }
        else if (Step==2 && Age>.35)
        {
            Tap(PC,EKeys::SpaceBar);
            Next(Now);
        }
        else if (Step==3 && Age>.8)
        {
            for (TActorIterator<AShadyportCar> It(&World);It;++It)
                if (It->FleetIndex()==Urus && RigReady(*It.operator->()))
                {
                    Tap(PC,EKeys::Escape);
                    Photo(TEXT("k-urus-spawn"));
                    Next(Now);
                    return;
                }
            return Finish(false,TEXT("search and spawn produced no Urus"));
        }
        else if (Step==4 && Age>.4) Finish(true,TEXT("K search and spawn"));
    }

    struct FView
    {
        const TCHAR* Name;
        FVector From;
        FVector At;
    };

    const FView Comparison[]={
        {TEXT("front-left"),{540,-500,210},{0,0,-12}},
        {TEXT("side"),{0,-715,95},{0,0,-12}},
        {TEXT("rear-right"),{-540,500,210},{0,0,-12}},
        {TEXT("front"),{630,0,85},{0,0,-12}}
    };

    const FView Details[]={
        {TEXT("bonnet"),{247,-104,143},{126,0,9}},
        {TEXT("front-light-left"),{375,-125,66},{224,-73,-6}},
        {TEXT("front-light-right"),{375,125,66},{224,73,-6}},
        {TEXT("left-windows"),{26,-241,113},{-26,-75,41}},
        {TEXT("right-windows"),{26,241,113},{-26,75,41}},
        {TEXT("rear-light-left"),{-355,-149,83},{-220,-75,10}},
        {TEXT("rear-light-right"),{-355,149,83},{-220,75,10}},
        {TEXT("front-left-arch"),{214,-220,23},{155,-85,-19}},
        {TEXT("rear-right-arch"),{-211,220,23},{-148,85,-19}},
        {TEXT("rear-hatch"),{-371,-48,131},{-179,0,37}}
    };

    const FView Cabin[]={
        {TEXT("driver"),{28,-142,35},{34,-31,17}},
        {TEXT("passenger"),{-6,151,35},{33,26,17}},
        {TEXT("rear-left"),{-139,-148,43},{-87,-18,16}},
        {TEXT("rear-right"),{-139,148,43},{-87,18,16}},
        {TEXT("boot-open"),{-421,96,116},{-182,0,7}},
        {TEXT("hood-open"),{421,-96,116},{173,0,5}}
    };

    void Frame(AShadyportPlayerController& PC,const FView& View)
    {
        const FVector Origin=Car->GetActorLocation();
        const FVector From=Car->GetActorRotation().RotateVector(View.From);
        const FVector At=Car->GetActorRotation().RotateVector(View.At);
        Camera->SetActorLocationAndRotation(Origin+From,(At-From).Rotation());
        if (PC.GetViewTarget()!=Camera.Get()) PC.SetViewTarget(Camera.Get());
    }

    void Inspect(UWorld& World,AShadyportPlayerController& PC,AShadyportCharacter& Runner,double Now,double Age)
    {
        const bool bCompare=Mode==TEXT("compare"), bBay=Mode==TEXT("bay");
        const int32 Models[]={Urus,Lambo,Tidal,Apex};
        const TCHAR* Names[]={TEXT("urus"),TEXT("lambo"),TEXT("tide"),TEXT("apex")};
        const int32 Model=bCompare ? Step/UE_ARRAY_COUNT(Comparison) : 0;
        const int32 V=bCompare ? Step%UE_ARRAY_COUNT(Comparison) : Step;
        const int32 Views=bCompare || bBay ? UE_ARRAY_COUNT(Comparison) :
            Mode==TEXT("details") ? UE_ARRAY_COUNT(Details) :
            Mode==TEXT("panels") ? UE_ARRAY_COUNT(Cabin) : 8;
        if (Model>=int32(UE_ARRAY_COUNT(Models)) || V>=Views)
            return Finish(true,TEXT("capture sequence complete"));
        if (!Camera.IsValid())
        {
            Camera=World.SpawnActor<ACameraActor>();
            if (!Camera.IsValid()) return Finish(false,TEXT("spawn camera"));
            Camera->GetCameraComponent()->bConstrainAspectRatio=false;
            Camera->GetCameraComponent()->SetFieldOfView(49.f);
            if (auto* HUD=PC.GetHUD()) HUD->bShowHUD=false;
        }
        if (!Car.IsValid())
        {
            FVector Location=TestZoneSpot;
            if (bBay)
            {
                const FVector Nearby=Runner.GetActorLocation()+Runner.GetActorForwardVector()*500.;
                FHitResult Floor;
                FCollisionQueryParams Query(SCENE_QUERY_STAT(UrusBayFloor),false,&Runner);
                if (!World.LineTraceSingleByChannel(Floor,Nearby+FVector(0,0,90),Nearby-FVector(0,0,400),ECC_WorldStatic,Query)
                    || Floor.ImpactNormal.Z<.85)
                    return Finish(false,TEXT("missing Baia ground at capture point"));
                Location=Floor.ImpactPoint+FVector(0,0,73);
            }
            Car=Spawn(World,Location,Models[Model]);
            ComparedModel=Model;
            FramesAfterSpawn=0;
            Changed=Now;
            Age=0;
            if (!Car.IsValid()) return Finish(false,TEXT("spawn capture subject"));
            if (Models[Model]==Urus && !RigReady(*Car)) return Finish(false,TEXT("missing Urus render parts"));
        }

        FView View=Comparison[V%UE_ARRAY_COUNT(Comparison)];
        if (Mode==TEXT("details")) View=Details[V];
        if (Mode==TEXT("panels"))
        {
            Car->SetActorTickEnabled(false);
            for (int32 D=0;D<4;++D) Part(*Car,DoorNames[D])->SetRelativeRotation(FRotator(0,D%2 ? -60 : 60,0));
            Part(*Car,TEXT("Boot"))->SetRelativeRotation(FRotator(-55,0,0));
            Car->UpdateHood(0,false,1.f);
            View=Cabin[V];
        }
        FString Shot=FString::Printf(TEXT("%s-%s"),Names[Model],View.Name);
        if (Mode==TEXT("tyres"))
        {
            Car->SetActorTickEnabled(false);
            const int32 I=V%4;
            const double Turn=V<4 ? -32 : 32;
            for (int32 Front=0;Front<2;++Front) Part(*Car,WheelNames[Front])->SetRelativeRotation(FRotator(0,Turn,0));
            const FVector Hub=Car->GetActorTransform().InverseTransformPosition(Part(*Car,WheelNames[I])->GetComponentLocation());
            View={TEXT("tyre"),Hub+FVector(I<2 ? 110 : -110,I%2 ? 147 : -147,47),Hub};
            Shot=FString::Printf(TEXT("wheel-%d-%s"),I,V<4 ? TEXT("left") : TEXT("right"));
        }
        Frame(PC,View);
        if (++FramesAfterSpawn>=12 && Age>(V==0 ? 2. : .65))
        {
            Photo(Shot);
            Next(Now);
        }
    }

    bool Riding(const AShadyportCharacter& Runner,int32 Seat)
    {
        return Car.IsValid() && Runner.Ride==Car.Get() && Runner.RideSeat==Seat &&
            Car->Occupant(Seat)==&Runner && (Seat!=0 || Car->Driver==&Runner);
    }

    void ChangeSeat(AShadyportPlayerController& PC,EShadyportAction Slot)
    {
        Tap(PC,ShadyportKeys::Get(EShadyportAction::Swap));
        Tap(PC,ShadyportKeys::Get(Slot));
    }

    void Network(UWorld& World,AShadyportPlayerController& PC,AShadyportCharacter& Runner,double Now,double Age)
    {
        const auto Use=ShadyportKeys::Get(EShadyportAction::Car);
        if (World.GetNetMode()==NM_Client)
        {
            if (Step==0)
            {
                for (TActorIterator<AShadyportCar> It(&World);It;++It)
                    if (It->FleetIndex()==Urus && It->Driver && It->Driver!=&Runner)
                    {
                        Car=*It;
                        if (FVector::Dist2D(Runner.GetActorLocation(),Car->GetActorLocation())>280.) return;
                        Tap(PC,Use);
                        Next(Now);
                        return;
                    }
            }
            else if (Step==1 && Riding(Runner,1) && Age>1.)
            {
                if (!RigReady(*Car)) return Finish(false,TEXT("client rig missing"));
                Photo(TEXT("client-passenger"));
                ChangeSeat(PC,EShadyportAction::Slot3);
                Next(Now);
            }
            else if (Step==2 && Riding(Runner,2) && Age>1.5)
            {
                Photo(TEXT("client-rear"));
                Key(PC,Use,true);
                Next(Now);
            }
            else if (Step==3 && !Runner.Ride && Age>1.)
            {
                Key(PC,Use,false);
                Finish(true,TEXT("passenger entry, change to rear and exit replicated"));
            }
            return;
        }
        if (World.GetNetMode()!=NM_ListenServer) return Finish(false,TEXT("listen server required"));

        AShadyportCharacter* Guest=nullptr;
        for (TActorIterator<AShadyportCharacter> It(&World);It;++It)
            if (*It!=&Runner && !It->IsBot() && Cast<APlayerController>(It->GetController())) { Guest=*It; break; }
        if (!Guest) return;
        if (Step==0)
        {
            Car=Spawn(World,TestZoneSpot,Urus);
            if (!Car.IsValid()) return Finish(false,TEXT("network spawn"));
            Car->bEast=Runner.East();
            Runner.StartLife(TestZoneSpot+FVector(0,-195,28),FRotator(0,90,0));
            Guest->StartLife(TestZoneSpot+FVector(0,195,28),FRotator(0,-90,0));
            Next(Now);
        }
        else if (Step==1 && Age>.5)
        {
            Tap(PC,Use);
            Next(Now);
        }
        else if (Step==2 && Riding(Runner,0) && Riding(*Guest,1))
        {
            Photo(TEXT("host-passenger"));
            Next(Now);
        }
        else if (Step==3 && Riding(Runner,0) && Riding(*Guest,2))
        {
            Photo(TEXT("host-rear"));
            Next(Now);
        }
        else if (Step==4 && Riding(Runner,0) && !Guest->Ride)
        {
            Key(PC,Use,true);
            Next(Now);
        }
        else if (Step==5 && !Runner.Ride && !Car->Driver)
        {
            Key(PC,Use,false);
            Finish(true,TEXT("server saw both enter, passenger swap, both exit"));
        }
    }

    void Drive(UWorld& World,AShadyportPlayerController& PC,AShadyportCharacter& Runner,double Now,double Age)
    {
        const auto Use=ShadyportKeys::Get(EShadyportAction::Car);
        if (Step==0)
        {
            Car=Spawn(World,TestZoneSpot,Urus);
            if (!Car.IsValid() || !RigReady(*Car) || Car->SeatCount()!=3)
                return Finish(false,TEXT("missing Urus rig or wrong seat count"));
            StartOnRoad=Car->GetActorLocation();
            Car->bEast=Runner.East();
            Runner.StartLife(TestZoneSpot+FVector(0,-195,28),FRotator(0,90,0));
            PC.SetControlRotation(FRotator(-10,90,0));
            Next(Now);
        }
        else if (Step==1 && Age>.5)
        {
            Tap(PC,Use);
            Next(Now);
        }
        else if (Step==2 && Riding(Runner,0))
        {
            Runner.ServerHatch();
            Car->UpdateHood(0,true);
            Next(Now);
        }
        else if (Step==3)
        {
            DriverDoor|=Part(*Car,DoorNames[0])->GetRelativeRotation().Yaw>20.;
            if (Age<1.8) return;
            if (!DriverDoor) return Finish(false,TEXT("driver door did not swing"));
            if (FMath::Abs(Part(*Car,TEXT("Boot"))->GetRelativeRotation().Pitch)<30. ||
                FMath::Abs(Part(*Car,TEXT("Hood"))->GetRelativeRotation().Pitch)<20.)
                return Finish(false,TEXT("hood or hatch did not move"));
            Photo(TEXT("live-open"));
            Runner.ServerHatch();
            Car->UpdateHood(0,true);
            Next(Now);
        }
        else if (Step==4)
        {
            if (!Camera.IsValid())
            {
                Camera=World.SpawnActor<ACameraActor>();
                if (!Camera.IsValid()) return Finish(false,TEXT("occupant camera"));
                Camera->GetCameraComponent()->SetFieldOfView(53.f);
            }
            Frame(PC,{TEXT("driver"),{62,-205,88},{0,-35,31}});
            if (Age<1.1) return;
            Photo(TEXT("solo-driver"));
            Key(PC,ShadyportKeys::Get(EShadyportAction::Forward),true);
            Key(PC,ShadyportKeys::Get(EShadyportAction::Left),true);
            Next(Now);
        }
        else if (Step==5 || Step==6)
        {
            for (int32 I=0;I<4;++I)
            {
                const auto Rotation=Part(*Car,WheelNames[I])->GetRelativeRotation();
                if (FMath::Abs(Rotation.Pitch)>10.) Rolling|=1<<I;
                if (I<2)
                {
                    LeftSteer|=Rotation.Yaw<-3.;
                    RightSteer|=Rotation.Yaw>3.;
                }
            }
            if (Step==5 && Age>.65)
            {
                Key(PC,ShadyportKeys::Get(EShadyportAction::Left),false);
                Key(PC,ShadyportKeys::Get(EShadyportAction::Right),true);
                Next(Now);
            }
            else if (Step==6 && Age>1.)
            {
                Key(PC,ShadyportKeys::Get(EShadyportAction::Forward),false);
                Key(PC,ShadyportKeys::Get(EShadyportAction::Right),false);
                if (Rolling!=15 || !LeftSteer || !RightSteer || FVector::Dist2D(StartOnRoad,Car->GetActorLocation())<250.)
                    return Finish(false,TEXT("all-wheel roll, bidirectional steer or travel missing"));
                Key(PC,ShadyportKeys::Get(EShadyportAction::Jump),true);
                Next(Now);
            }
        }
        else if (Step==7 && Car->ExitSpeedCmSec()<40.)
        {
            Key(PC,ShadyportKeys::Get(EShadyportAction::Jump),false);
            ChangeSeat(PC,EShadyportAction::Slot2);
            Next(Now);
        }
        else if (Step==8 && Riding(Runner,1))
        {
            Frame(PC,{TEXT("passenger"),{62,205,88},{0,35,31}});
            if (Age<1.1) return;
            Photo(TEXT("solo-passenger"));
            ChangeSeat(PC,EShadyportAction::Slot3);
            Next(Now);
        }
        else if (Step==9 && Riding(Runner,2))
        {
            Frame(PC,{TEXT("rear"),{-32,214,89},{-100,10,31}});
            if (Age<1.1) return;
            Photo(TEXT("solo-rear"));
            Key(PC,Use,true);
            Next(Now);
        }
        else if (Step==10 && !Runner.Ride)
        {
            Key(PC,Use,false);
            for (int32 Mask=1;Mask<=128;Mask<<=1)
            {
                const uint8 Bit=uint8(Mask);
                uint64 Anchor=0;
                if (!Car->TestPaneAnchor(Bit,Anchor)) continue;
                if (!Car->BreakPane(Anchor) || Car->BreakPane(Anchor) || Car->TestPaneAnchor(Bit,Anchor))
                    return Finish(false,TEXT("glass not idempotent"));
                Broken|=Bit;
            }
            if (Broken!=255 || Car->BrokenPanes!=Broken) return Finish(false,TEXT("missing independent glass pane"));
            FRadialDamageEvent Impact;
            Impact.Origin=Car->GetActorLocation()+Car->GetActorForwardVector()*300.;
            Impact.Params=FRadialDamageParams(25.f,0.f,150.f,300.f,1.f);
            FHitResult& Contact=Impact.ComponentHits.AddDefaulted_GetRef();
            Contact.ImpactPoint=Car->GetActorLocation()+Car->GetActorForwardVector()*245.;
            Car->TakeDamage(25.f,Impact,&PC,&Runner);
            Next(Now);
        }
        else if (Step==11)
        {
            Frame(PC,Comparison[0]);
            if (Age<1.) return;
            if (Car->Integrity>=100 || !Car->Crumple || !Car->FleetBodyDented())
                return Finish(false,TEXT("damage did not reach rendered body"));
            Photo(TEXT("dented-and-broken"));
            Next(Now);
        }
        else if (Step==12 && Age>.4) Finish(true,TEXT("drive, both steering directions, three seats, eight panes, deformation"));
    }

    void Tick(UWorld* World,ELevelTick,float)
    {
        if (Done || !World || !World->IsGameWorld() || !World->GetGameViewport() ||
            !World->GetGameState<AShadyportGameState>() || World->GetTimeSeconds()<3.) return;
        const bool bHome=Mode==TEXT("admin"), bBay=Mode==TEXT("bay");
        if (!World->GetMapName().EndsWith(bHome ? TEXT("Menu") : bBay ? TEXT("Bay") : TEXT("TestZone"))) return;
        auto* PC=Cast<AShadyportPlayerController>(World->GetFirstPlayerController());
        auto* Runner=PC && PC->IsLocalController() ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
        if (!Runner) return;
        const double Now=World->GetTimeSeconds();
        if (!Started) Changed=Started=Now;
        const double Age=Now-Changed;
        if (Age>(Mode==TEXT("network") ? 90. : 15.))
        {
            UE_LOG(LogTemp,Error,TEXT("URUS timeout net=%d riding=%d seat=%d speed=%.1f east=%d"),int32(World->GetNetMode()),
                int32(Runner->Ride!=nullptr),int32(Runner->RideSeat),Car.IsValid() ? Car->Speed : 0.f,int32(Runner->East()));
            return Finish(false,TEXT("state timeout"));
        }
        if (Mode==TEXT("network")) return Network(*World,*PC,*Runner,Now,Age);
        if (bHome) return Admin(*World,*PC,Now,Age);
        if (Mode==TEXT("drive")) return Drive(*World,*PC,*Runner,Now,Age);
        if (Mode==TEXT("compare") && ComparedModel!=Step/int32(UE_ARRAY_COUNT(Comparison)) && Car.IsValid())
        {
            if (Age<.25) return;
            Car->Destroy();
            Car.Reset();
        }
        Inspect(*World,*PC,*Runner,Now,Age);
    }

    // Packaged builds run static constructors before the command line is available.
    static FDelayedAutoRegisterHelper GUrusTestStart(EDelayedRegisterRunPhase::EndOfEngineInit,[]()
    {
        if (FParse::Value(FCommandLine::Get(),TEXT("UrusTest="),Mode) &&
            FParse::Value(FCommandLine::Get(),TEXT("UrusShots="),Folder))
            FWorldDelegates::OnWorldTickEnd.AddStatic(&Tick);
    });
}
#endif
