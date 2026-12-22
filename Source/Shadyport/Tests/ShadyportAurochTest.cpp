#if !UE_BUILD_SHIPPING
#include "ShadyportAdminMenu.h"
#include "ShadyportBlock.h"
#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportCity.h"
#include "ShadyportGameMode.h"
#include "ShadyportGameState.h"
#include "ShadyportPlayerState.h"
#include "ShadyportFieldGrid.h"
#include "ShadyportFieldInventoryUI.h"
#include "ShadyportTrade.h"
#include "ShadyportFleetMeshes.h"
#include "ShadyportHomeMode.h"
#include "ShadyportKeys.h"
#include "ShadyportPassengerPose.h"
#if WITH_EDITOR
#include "ShadyportSkinSample.h"
#endif
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace ShadyportAurochTest
{
    constexpr int32 Auroch=AShadyportCar::AurochVariant, Lambo=AShadyportCar::LamboVariant, Tartan=AShadyportCar::TartanVariant;
    // -AurochCar= picks any car with door parts. Captures keep the slug in their name.
    int32 Tested=Auroch;
    const TCHAR* Slug()
    {
        static const TCHAR* Names[]={TEXT("auroch"),TEXT("tartan"),TEXT("stern"),TEXT("nightline"),TEXT("kouki"),TEXT("sopra"),TEXT("rennard"),TEXT("proxity"),TEXT("ironhorn")}; // from AurochVariant on
        static_assert(UE_ARRAY_COUNT(Names)==AShadyportCar::LastGarageCar-Auroch+1);
        return Names[Tested-Auroch];
    }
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
    bool HeadHit=false;

    bool TwoPlayers() { return Mode==TEXT("network") || Mode==TEXT("sides") || Mode==TEXT("cargo"); }

    void Next(double Now) { ++Step; Changed=Now; }

    void Finish(bool bPass,const TCHAR* Detail)
    {
        if (Done) return;
        UE_LOG(LogTemp,Display,TEXT("AUROCH_TEST %s mode=%s step=%d %s"),bPass ? TEXT("PASS") : TEXT("FAIL"),*Mode,Step,Detail);
        Done=true;
        if (!TwoPlayers()) FPlatformMisc::RequestExit(false);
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
            FPaths::GetCleanFilename(Folder)/(Mode+TEXT("-")+Name+TEXT(".png")),Name.EndsWith(TEXT("-entry")),false);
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

    // Which lid covers what depends on the end that holds the engine.
    FName LuggageLid(const AShadyportCar& Subject) { return Subject.EngineEnd()<0. ? TEXT("Hood") : TEXT("Boot"); }
    FName EngineLid(const AShadyportCar& Subject) { return Subject.EngineEnd()<0. ? TEXT("Boot") : TEXT("Hood"); }
    // Two sliding doors and two rear leaves move as one. Read on the drawn parts and checked against the closed places in the file
    // and the travel in motion.py. In the degrees of a lid, 0 to 55, or -1 when one of the four is out of step.
    double CargoOpen(AShadyportCar& Subject,FString* Trace=nullptr)
    {
        const double Leaf[]={Part(Subject,TEXT("Porta_TE"))->GetRelativeRotation().Yaw,-Part(Subject,TEXT("Porta_TD"))->GetRelativeRotation().Yaw};
        const FVector Slide[]={Part(Subject,TEXT("Rear-1"))->GetRelativeLocation()-FVector(-50,-86,91),Part(Subject,TEXT("Rear1"))->GetRelativeLocation()-FVector(-50,86,91)};
        const double Travel=Leaf[0]/112.;
        const auto Ease=[](double A,double B,double X) { const double U=FMath::Clamp((X-A)/(B-A),0.,1.); return U*U*(3.-2.*U); };
        const FVector Want(-84.*Ease(.132,1.,Travel),9.*Ease(0.,.22,Travel),0);
        if (Trace) *Trace=FString::Printf(TEXT("leaves=%.2f,%.2f slides=%s,%s"),Leaf[0],Leaf[1],*Slide[0].ToCompactString(),*Slide[1].ToCompactString());
        const bool Together=Travel>-1.e-4 && Travel<1.0001 && FMath::Abs(Leaf[0]-Leaf[1])<.1 &&
            Slide[0].Equals(FVector(Want.X,-Want.Y,0),.2) && Slide[1].Equals(Want,.2);
        return Together ? 55.*Travel : -1.;
    }
    // A tailgate drops 89.4 degrees where the other lids rise 55. Same scale for both, negative if it goes the wrong way.
    constexpr double GateDrop=89.4;
    // Degrees open, positive outwards.
    double LuggageOpen(AShadyportCar& Subject)
    {
        if (AShadyportCar::HasTailgate(Tested)) return Part(Subject,LuggageLid(Subject))->GetRelativeRotation().Pitch*55./GateDrop;
        return AShadyportCar::HasCargoDoors(Tested) ? CargoOpen(Subject) : -Subject.EngineEnd()*Part(Subject,LuggageLid(Subject))->GetRelativeRotation().Pitch;
    }
    double EngineOpen(AShadyportCar& Subject) { return Subject.EngineEnd()*Part(Subject,EngineLid(Subject))->GetRelativeRotation().Pitch; }
    void SetLuggage(AShadyportCar& Subject,double Degrees)
    {
        // The van moves its own cargo doors, on the next tick.
        if (AShadyportCar::HasCargoDoors(Tested)) { Subject.bOpen=Degrees>0.; Subject.OpenAngle=float(Degrees/55.*68.); return; }
        Part(Subject,LuggageLid(Subject))->SetRelativeRotation(FRotator(AShadyportCar::HasTailgate(Tested) ? Degrees*GateDrop/55. : -Degrees*Subject.EngineEnd(),0,0));
    }
    // The cabins of the van and the pickup sit further forward and higher than the ones the cameras were placed for.
    FVector Cab() { return Tested==AShadyportCar::IronhornVariant ? FVector(54,0,25) : Tested==AShadyportCar::ProxityVariant ? FVector(32,0,16) : FVector::ZeroVector; }

    bool RigReady(AShadyportCar& Subject)
    {
        TInlineComponentArray<UStaticMeshComponent*> Pieces(&Subject);
        // The comparison switch and the lab stop before the far level.
        const int32 Levels=FParse::Param(FCommandLine::Get(),TEXT("FleetClassic")) || FParse::Param(FCommandLine::Get(),TEXT("UrusLab")) ? 3 : 4;
        int32 Tagged=0;
        for (auto* Mesh:Pieces)
        {
            if (Mesh->ComponentTags.IsEmpty()) continue;
            if (!Mesh->GetStaticMesh() || Mesh->GetStaticMesh()->GetNumLODs()!=Levels) return false;
            ++Tagged;
        }
        // The parts of the car and the five of the bay.
        if (Tagged!=5+AShadyportCar::PartCount(Tested)) return false;
        for (FName Name:WheelNames) if (!Part(Subject,Name)) return false;
        for (int32 D=0;D<AShadyportCar::DoorLeaves(Tested);++D) if (!Part(Subject,DoorNames[D])) return false;
        if (AShadyportCar::HasCargoDoors(Tested))
        {
            for (const TCHAR* Name:{TEXT("Hood"),TEXT("Rear-1"),TEXT("Rear1"),TEXT("Porta_TE"),TEXT("Porta_TD")}) if (!Part(Subject,Name)) return false;
            return true;
        }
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
            for (const FKey& Button:{EKeys::F}) Tap(PC,Button);
            for (const TCHAR* C=AShadyportCar::FleetName(Tested);*C && *C!=TEXT(' ');++C) Tap(PC,FKey(*FString::Chr(FChar::ToUpper(*C))));
            Tap(PC,EKeys::Enter);
            Next(Now);
        }
        else if (Step==1 && Age>.5)
        {
            Photo(FString::Printf(TEXT("k-%s-entry"),Slug()));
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
                if (It->FleetIndex()==Tested && RigReady(*It.operator->()))
                {
                    Tap(PC,EKeys::Escape);
                    Photo(FString::Printf(TEXT("k-%s-spawn"),Slug()));
                    Next(Now);
                    return;
                }
            return Finish(false,TEXT("search and spawn produced no Auroch"));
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
        const bool bCompare=Mode==TEXT("compare"), bBay=Mode==TEXT("bay") || Mode==TEXT("marina");
        const int32 Models[]={Tested,Tested==Auroch ? Lambo : Auroch,Tested==Auroch ? Tartan : Lambo};
        const TCHAR* Names[]={Slug(),Tested==Auroch ? TEXT("lambo") : TEXT("auroch"),Tested==Auroch ? TEXT("tartan") : TEXT("lambo")};
        const int32 Model=bCompare ? Step/UE_ARRAY_COUNT(Comparison) : 0;
        const int32 V=bCompare ? Step%UE_ARRAY_COUNT(Comparison) : Step;
        const int32 Views=bCompare || bBay ? UE_ARRAY_COUNT(Comparison) :
            Mode==TEXT("details") ? UE_ARRAY_COUNT(Details) :
            Mode==TEXT("panels") ? UE_ARRAY_COUNT(Cabin) :
            Mode==TEXT("colours") ? 9 : Mode==TEXT("far") || Mode==TEXT("hatch") ? 4 : 8;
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
                FCollisionQueryParams Query(SCENE_QUERY_STAT(AurochBayFloor),false,&Runner);
                if (!World.LineTraceSingleByChannel(Floor,Nearby+FVector(0,0,90),Nearby-FVector(0,0,400),ECC_WorldStatic,Query)
                    || Floor.ImpactNormal.Z<.85)
                    return Finish(false,TEXT("missing city ground at capture point"));
                Location=Floor.ImpactPoint+FVector(0,0,73);
            }
            Car=Spawn(World,Location,Models[Model]);
            ComparedModel=Model;
            FramesAfterSpawn=0;
            Changed=Now;
            Age=0;
            if (!Car.IsValid()) return Finish(false,TEXT("spawn capture subject"));
            if (Models[Model]==Tested && !RigReady(*Car)) return Finish(false,TEXT("missing Auroch render parts"));
        }

        FView View=Comparison[V%UE_ARRAY_COUNT(Comparison)];
        if (Mode==TEXT("details")) View=Details[V];
        if (Mode==TEXT("panels"))
        {
            Car->SetActorTickEnabled(AShadyportCar::HasCargoDoors(Tested));
            for (int32 D=0;D<AShadyportCar::DoorLeaves(Tested);++D) Part(*Car,DoorNames[D])->SetRelativeRotation(FRotator(0,D%2 ? -60 : 60,0));
            SetLuggage(*Car,55);
            Car->UpdateHood(0,false,1.f);
            View=Cabin[V];
            if (V<2 || (V<4 && AShadyportCar::DoorLeaves(Tested)==4)) { View.From+=Cab(); View.At+=Cab(); }
            if (V>=4 && Tested==AShadyportCar::IronhornVariant) { View.From*=1.3; View.At.X*=1.3; }
            // The back of a coupe is seen through its open front doors.
            if (AShadyportCar::HasCargoDoors(Tested) && (V==2 || V==3)) { View.From=FVector(-60,V==2 ? -330 : 330,70); View.At=FVector(-85,0,15); }
            else if (AShadyportCar::DoorLeaves(Tested)==2 && (V==2 || V==3)) { View.From=FVector(46,V==2 ? -170 : 170,62); View.At=FVector(-78,V==2 ? 12 : -12,8); }
        }
        FString Shot=FString::Printf(TEXT("%s-%s"),Names[Model],View.Name);
        if (Mode==TEXT("hatch"))
        {
            // The rear window whole and broken, with the tailgate closed and open. It has to stay on the panel that carries it.
            const bool bOpen=V==1 || V==2;
            Car->SetActorTickEnabled(false);
            if (Car->EngineEnd()<0.) Car->UpdateHood(0,false,bOpen ? 1.f : 0.f);
            else SetLuggage(*Car,bOpen ? 55 : 0);
            uint64 Anchor=0;
            if (V<2 && !Car->TestPaneAnchor(2,Anchor)) return Finish(false,TEXT("rear window missing from the tailgate"));
            if (V==2 && !Broken)
            {
                if (!Car->TestPaneAnchor(2,Anchor) || !Car->BreakPane(Anchor)) return Finish(false,TEXT("open rear window did not break"));
                Broken=2;
            }
            if (V>=2 && (Car->BrokenPanes!=2 || Car->TestPaneAnchor(2,Anchor))) return Finish(false,TEXT("rear window broke another pane or came back"));
            static const TCHAR* States[]={TEXT("closed-whole"),TEXT("open-whole"),TEXT("open-broken"),TEXT("closed-broken")};
            View={States[V],{-430,-230,150},{-140,0,55}};
            Shot=FString::Printf(TEXT("%s-%s"),Names[Model],View.Name);
        }
        if (Mode==TEXT("far"))
        {
            View=Comparison[V];
            View.From*=V<2 ? 3. : 7.;
        }
        if (Mode==TEXT("colours"))
        {
            // Three contrasting paints, each from the front, the rear and the side.
            static const TCHAR* Paints[]={TEXT("sea"),TEXT("amber"),TEXT("slate")};
            const TCHAR* Paint=Paints[V/3];
            View=Comparison[V%3==0 ? 0 : V%3==1 ? 2 : 1];
            auto* Coat=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Art/Palette/M_%s.M_%s"),Paint,Paint));
            if (!Coat) return ShadyportAurochTest::Finish(false,TEXT("missing test paint"));
            TInlineComponentArray<UStaticMeshComponent*> Pieces(Car.Get());
            for (auto* Mesh:Pieces) if (Mesh->GetMaterialIndex(TEXT("paint"))!=INDEX_NONE) Mesh->SetMaterialByName(TEXT("paint"),Coat);
            Shot=FString::Printf(TEXT("%s-%s-%s"),Names[Model],Paint,View.Name);
        }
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
                    if (It->FleetIndex()==Tested && It->Driver && It->Driver!=&Runner)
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
                if (Car->SeatCount()>2) ChangeSeat(PC,EShadyportAction::Slot3);
                else { Key(PC,Use,true); ++Step; }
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
            Car=Spawn(World,TestZoneSpot,Tested);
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
            if (Car->SeatCount()<3) ++Step;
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

    // Room around the head of whoever sits in the car, on the skin that is drawn. Rays go from the middle of the
    // head to each of its points: one that meets the roof, a pillar or a pane before the point has gone through it.
    bool Headroom(AShadyportCharacter& Runner)
    {
#if WITH_EDITOR
        const auto* Worn=Runner.GetMesh();
        for (const USceneComponent* Child:Runner.GetMesh()->GetAttachChildren())
            if (const auto* Skin=Cast<USkeletalMeshComponent>(Child); Skin && Skin->ComponentHasTag(TEXT("ShadyportStreet"))) Worn=Skin;
        TArray<FVector3f> Rest,Points;
        TArray<ShadyportFleetMeshes::FPart> Parts;
        if (!Car.IsValid() || !ShadyportSkinSample::Bind(*Worn,Rest) || !ShadyportFleetMeshes::LoadRaised(Tested,Slug(),TEXT("foam"),Parts))
        {
            UE_LOG(LogTemp,Error,TEXT("HEADROOM FAIL no skin or car"));
            return false;
        }
        ShadyportSkinSample::Skin(*Worn,Rest,Points,1);
        // Centimetres above the road, as in the FVC.
        const auto ToCabin=Worn->GetComponentTransform().GetRelativeTransform(Car->CabinFrame()->GetComponentTransform());
        FVector Crown(0,0,-1.e6),Middle=FVector::ZeroVector;
        TArray<FVector> Head;
        for (const auto& P:Points)
        {
            const FVector V=ToCabin.TransformPosition(FVector(P))+FVector(0,0,14);
            Head.Add(V);
            if (V.Z>Crown.Z) Crown=V;
        }
        const auto Fit=ShadyportPassengerPose::Fit(Tested,Runner.RideSeat);
        const double Top=Runner.RideSeat==2 ? ShadyportPassengerPose::RearTop(Tested) : Fit.Z-ShadyportDrivingPose::Cushion(Tested);
        double Pan=1.e6;
        for (const FVector& V:Head)
            if (FMath::Abs(V.X-Fit.X-7.)<10. && FMath::Abs(V.Y-Fit.Y)<14.) Pan=FMath::Min(Pan,V.Z-Top);
        Head.RemoveAll([&](const FVector& V){ return V.Z<Crown.Z-24. || FVector::Dist2D(V,Crown)>18.; });
        for (const FVector& V:Head) Middle+=V/Head.Num();
        double Nearest=1.e6;
        int32 Through=0;
        FName Where;
        FVector Spot=FVector::ZeroVector;
        // Hair is a mesh of its own on the head bone, and a tall cut reaches the roof well before the skin does.
        double Hair=0.;
        for (const USceneComponent* Child:Runner.GetMesh()->GetAttachChildren())
            if (const auto* Cut=Cast<USkeletalMeshComponent>(Child); Cut && Cut->ComponentHasTag(TEXT("StreetCut")) && Cut->GetSkeletalMeshAsset())
            {
                TArray<FVector3f> Loose,Set;
                if (!ShadyportSkinSample::Bind(*Cut,Loose)) continue;
                ShadyportSkinSample::Skin(*Cut,Loose,Set,1);
                const auto CutToCabin=Cut->GetComponentTransform().GetRelativeTransform(Car->CabinFrame()->GetComponentTransform());
                for (const auto& P:Set)
                {
                    const FVector V=CutToCabin.TransformPosition(FVector(P))+FVector(0,0,14);
                    if (V.Z<Crown.Z-24.) continue;
                    Head.Add(V);
                    Hair=FMath::Max(Hair,V.Z-Crown.Z);
                }
            }
        const FBox Around=FBox(TArray<FVector>(Head)).ExpandBy(25.);
        for (const auto& Part:Parts)
        {
            const auto& G=*Part.Geometry;
            int32 Face=0;
            for (const auto& Section:G.Sections)
                for (;Face<Section.End/3;++Face)
                {
                    // Seats may touch a head. The outer shell, its lining and the glass may not.
                    if (Section.Slot!="paint" && Section.Slot!="window" && Section.Slot!="Bay242932" && Section.Slot!="onyx") continue;
                    const FVector A=Part.Offset+FVector(G.Points[G.Faces[Face].X]),B=Part.Offset+FVector(G.Points[G.Faces[Face].Y]),C=Part.Offset+FVector(G.Points[G.Faces[Face].Z]);
                    if (!Around.Intersect(FBox({A,B,C}))) continue;
                    const FVector N=(B-A)^(C-A);
                    if (N.IsNearlyZero()) continue;
                    for (const FVector& V:Head)
                    {
                        const FVector Way=V-Middle;
                        const double Facing=N|Way;
                        if (FMath::Abs(Facing)<1.e-9) continue;
                        const double T=(N|(A-Middle))/Facing;
                        if (T<=0. || (T-1.)*Way.Size()>=Nearest) continue;
                        const FVector P=Middle+Way*T;
                        if ((((B-A)^(P-A))|N)<0. || (((C-B)^(P-B))|N)<0. || (((A-C)^(P-C))|N)<0.) continue;
                        Through+=T<1.;
                        Nearest=(T-1.)*Way.Size();
                        Where=Section.Slot;
                        Spot=P;
                    }
                }
        }
        const bool Ok=Nearest>0.;
        UE_LOG(LogTemp,Display,TEXT("HEADROOM %s model=%d seat=%d gap=%.1f at=%s x=%.0f y=%.0f z=%.0f crown=%.1f,%.1f,%.1f hair=%.1f pan=%.2f points=%d"),
            Ok ? TEXT("PASS") : TEXT("FAIL"),Tested,int32(Runner.RideSeat),Nearest,*Where.ToString(),Spot.X,Spot.Y,Spot.Z,Crown.X,Crown.Y,Crown.Z,Hair,Pan,Head.Num());
        return Ok;
#else
        return true;
#endif
    }

    void OpenDent(UWorld& World,AShadyportPlayerController& PC,AShadyportCharacter& Runner,double Now,double Age);

    void Drive(UWorld& World,AShadyportPlayerController& PC,AShadyportCharacter& Runner,double Now,double Age)
    {
        const auto Use=ShadyportKeys::Get(EShadyportAction::Car);
        if (Step==0)
        {
            Car=Spawn(World,TestZoneSpot,Tested);
            if (!Car.IsValid() || !RigReady(*Car) || Car->SeatCount()!=(ShadyportPassengerPose::HasSeat(Tested,2) ? 3 : 2))
                return Finish(false,TEXT("missing Auroch rig or wrong seat count"));
            HeadHit=false;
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
            if (LuggageOpen(*Car)<30. || EngineOpen(*Car)<20.)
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
            Frame(PC,{TEXT("driver"),FVector(62,-205,88)+Cab(),FVector(0,-35,31)+Cab()});
            if (Age<1.1) return;
            HeadHit|=!Headroom(Runner);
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
            Frame(PC,{TEXT("passenger"),FVector(62,205,88)+Cab(),FVector(0,35,31)+Cab()});
            if (Age<1.1) return;
            HeadHit|=!Headroom(Runner);
            Photo(TEXT("solo-passenger"));
            if (Car->SeatCount()>2) ChangeSeat(PC,EShadyportAction::Slot3);
            else { Key(PC,Use,true); ++Step; }
            Next(Now);
        }
        else if (Step==9 && Riding(Runner,2))
        {
            Frame(PC,{TEXT("rear"),FVector(-32,214,89)+Cab(),FVector(-100,10,31)+Cab()});
            if (Age<1.1) return;
            HeadHit|=!Headroom(Runner);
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
            // The van only has the windscreen and the two front doors.
            if (Broken!=(Tested==Auroch ? 255 : Tested==AShadyportCar::ProxityVariant ? 13 : 63) || Car->BrokenPanes!=Broken) return Finish(false,TEXT("missing independent glass pane"));
            FRadialDamageEvent Impact;
            Impact.Origin=Car->GetActorLocation()+Car->GetActorForwardVector()*300.;
            Impact.Params=FRadialDamageParams(25.f,0.f,150.f,300.f,1.f);
            FHitResult& Contact=Impact.ComponentHits.AddDefaulted_GetRef();
            Contact.ImpactPoint=Car->GetActorLocation()+Car->GetActorForwardVector()*(Tested==AShadyportCar::IronhornVariant ? 293. : 245.);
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
        else if (Step==12 && Age>.4 && HeadHit && AShadyportCar::DoorLeaves(Tested)==2) Finish(false,TEXT("somebody goes through the roof or the glass"));
        else if (Step>=12 && Age>.4 && AShadyportCar::HasCargoDoors(Tested)) OpenDent(World,PC,Runner,Now,Age);
        else if (Step==12 && Age>.4) Finish(true,TEXT("drive, both steering directions, every seat, eight panes, deformation"));
    }

    // The same blow on the side of two vans, one with the cargo open and one shut, has to fold the sliding door alike.
    void OpenDent(UWorld& World,AShadyportPlayerController& PC,AShadyportCharacter& Runner,double Now,double Age)
    {
        static TWeakObjectPtr<AShadyportCar> Twin;
        static TArray<FVector3f> Rest;
        const auto Points=[&](AShadyportCar& Subject)
        {
            TArray<FVector3f> Out;
            const auto& Buffer=Part(Subject,TEXT("Rear-1"))->GetStaticMesh()->GetRenderData()->LODResources[0].VertexBuffers.PositionVertexBuffer;
            if (Buffer.GetAllowCPUAccess()) for (uint32 I=0;I<Buffer.GetNumVertices();++I) Out.Add(Buffer.VertexPosition(I));
            return Out;
        };
        if (Step==12)
        {
            Twin=Spawn(World,TestZoneSpot+FVector(-1200,0,0),Tested);
            Car->Destroy();
            Car=Spawn(World,TestZoneSpot,Tested);
            if (!Twin.IsValid() || !Car.IsValid() || !RigReady(*Car)) return Finish(false,TEXT("spawn the two vans"));
            SetLuggage(*Car,55);
            Next(Now);
        }
        else if (Step==13 && Age>1.)
        {
            Rest=Points(*Twin);
            for (AShadyportCar* Each:{Car.Get(),Twin.Get()})
            {
                FRadialDamageEvent Impact;
                Impact.Origin=Each->GetActorTransform().TransformPosition(FVector(-50,-300,0));
                Impact.Params=FRadialDamageParams(60.f,0.f,150.f,300.f,1.f);
                Impact.ComponentHits.AddDefaulted_GetRef().ImpactPoint=Each->GetActorTransform().TransformPosition(FVector(-50,-92,0));
                Each->TakeDamage(60.f,Impact,&PC,&Runner);
            }
            Next(Now);
        }
        else if (Step==14)
        {
            Frame(PC,{TEXT("dent"),{-330,-420,150},{-60,0,5}});
            if (Age<1.5) return;
            const auto Open=Points(*Car),Shut=Points(*Twin);
            double Deep=0.,Apart=0.;
            const bool Same=Open.Num()==Shut.Num() && Shut.Num()==Rest.Num() && Rest.Num()>0;
            if (Same) for (int32 I=0;I<Rest.Num();++I)
            {
                Deep=FMath::Max(Deep,double(FVector3f::Dist(Shut[I],Rest[I])));
                Apart=FMath::Max(Apart,double(FVector3f::Dist(Shut[I],Open[I])));
            }
            const bool Ok=Same && LuggageOpen(*Car)>54. && Car->SideFolds==Twin->SideFolds && Deep>1. && Apart<.01;
            UE_LOG(LogTemp,Display,TEXT("OPEN_DENT %s deep=%.2f apart=%.4f open=%.1f points=%d"),Ok ? TEXT("ok") : TEXT("FAIL"),Deep,Apart,LuggageOpen(*Car),Rest.Num());
            Photo(TEXT("dented-open"));
            if (!Ok) return Finish(false,TEXT("the open sliding door folds differently"));
            Next(Now);
        }
        else if (Step==15 && Age>.4) Finish(true,TEXT("drive, both steering directions, both seats, three panes, deformation, dent with the cargo open"));
    }

    // A second player boards and leaves the last seat, once from each side. Both machines watch every leaf.
    void Sides(UWorld& World,AShadyportPlayerController& PC,AShadyportCharacter& Runner,double Now,double Age)
    {
        static double Widest[4]={};
        static int32 Shot=INDEX_NONE;
        static double Ready=0.;
        const auto Use=ShadyportKeys::Get(EShadyportAction::Car);
        const int32 Leaves=AShadyportCar::DoorLeaves(Tested),Seat=ShadyportPassengerPose::HasSeat(Tested,2) ? 2 : 1;
        const auto Expected=[&](bool Left) { return Seat==1 ? 1 : (Leaves==4 ? 2 : 0)+(Left ? 0 : 1); };
        if (Car.IsValid())
            for (int32 D=0;D<Leaves;++D)
                if (const auto* Leaf=Part(*Car,DoorNames[D])) Widest[D]=FMath::Max(Widest[D],FMath::Abs(Leaf->GetRelativeRotation().Yaw));
        const auto Clear=[&]{ for (double& W:Widest) W=0.; };
        const auto Only=[&](bool Left,const TCHAR* Phase)
        {
            bool Ok=true;
            for (int32 D=0;D<Leaves;++D) Ok&=D==Expected(Left) ? Widest[D]>50. : Widest[D]<.1;
            for (int32 D=0;D<Leaves;++D) Ok&=FMath::Abs(Part(*Car,DoorNames[D])->GetRelativeRotation().Yaw)<.1;
            UE_LOG(LogTemp,Display,TEXT("DOOR_SIDES %s net=%d seat=%d %s left=%d widest=%.1f,%.1f,%.1f,%.1f"),Ok ? TEXT("ok") : TEXT("FAIL"),
                int32(World.GetNetMode()),Seat,Phase,int32(Left),Widest[0],Widest[1],Widest[2],Widest[3]);
            Clear();
            return Ok;
        };
        const auto Side=[&](const AShadyportCharacter& Who) { return Car->GetActorTransform().InverseTransformPosition(Who.GetActorLocation()).Y; };
        if (World.GetNetMode()==NM_Client)
        {
            const bool Left=Step>4;
            if (Step==0)
            {
                if (!Car.IsValid())
                    for (TActorIterator<AShadyportCar> It(&World);It;++It)
                        if (It->FleetIndex()==Tested && It->Driver && It->Driver!=&Runner && (Seat==1 || It->Occupant(1))) Car=*It;
                if (!Car.IsValid() || Side(Runner)<50. || FVector::Dist2D(Runner.GetActorLocation(),Car->GetActorLocation())>280.) return;
                if (!Ready) Ready=Now;
                if (Now-Ready<3.) return;
                if (!RigReady(*Car)) return Finish(false,TEXT("client rig missing"));
                Clear();
                Tap(PC,Use);
                Next(Now);
            }
            else if ((Step==1 || Step==6) && Riding(Runner,Seat) && Age>1.8)
            {
                if (!Only(Left,TEXT("in"))) return Finish(false,TEXT("client saw the wrong door on entry"));
                Photo(Left ? TEXT("client-left") : TEXT("client-right"));
                Next(Now);
            }
            else if ((Step==2 || Step==7) && Age>1.5) { Key(PC,Use,true); Next(Now); }
            else if ((Step==3 || Step==8) && !Runner.Ride) { Key(PC,Use,false); Next(Now); }
            else if ((Step==4 || Step==9) && Age>1.8)
            {
                if (!Only(Left,TEXT("out"))) return Finish(false,TEXT("client saw the wrong door on exit"));
                if (Step==9) return Finish(true,TEXT("client in and out on both sides"));
                Next(Now);
            }
            else if (Step==5 && Age>1. && Side(Runner)<-50. && FVector::Dist2D(Runner.GetActorLocation(),Car->GetActorLocation())<280.)
            {
                Clear();
                Tap(PC,Use);
                Next(Now);
            }
            return;
        }
        if (World.GetNetMode()!=NM_ListenServer) return Finish(false,TEXT("listen server required"));
        static TWeakObjectPtr<AShadyportCharacter> Mate;
        AShadyportCharacter* Guest=nullptr;
        for (TActorIterator<AShadyportCharacter> It(&World);It;++It)
            if (*It!=&Runner && !It->IsBot() && Cast<APlayerController>(It->GetController())) { Guest=*It; break; }
        if (!Guest) return;
        if (Step==0)
        {
            Car=Spawn(World,TestZoneSpot,Tested);
            if (!Car.IsValid()) return Finish(false,TEXT("network spawn"));
            Car->bEast=Runner.East();
            Runner.StartLife(TestZoneSpot+FVector(0,-195,28),FRotator(0,90,0));
            Guest->StartLife(TestZoneSpot+FVector(0,195,28),FRotator(0,-90,0));
            if (Seat==2)
            {
                // Somebody already in the front, so that the guest takes the back.
                FActorSpawnParameters Always;
                Always.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                Mate=World.SpawnActor<AShadyportCharacter>(TestZoneSpot+FVector(0,600,28),FRotator::ZeroRotator,Always);
                if (!Mate.IsValid()) return Finish(false,TEXT("front passenger"));
                Mate->BotNumber=1;
                Mate->GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Mate->RideSeat=1;
                Mate->Ride=Car.Get();
                Mate->ForceNetUpdate();
            }
            Next(Now);
        }
        else if (Step==1 && Age>.5) { Tap(PC,Use); Next(Now); }
        else if (Step==2 && Riding(Runner,0) && Age>1.5)
        {
            Camera=World.SpawnActor<ACameraActor>();
            if (!Camera.IsValid()) return Finish(false,TEXT("door camera"));
            Camera->GetCameraComponent()->SetFieldOfView(60.f);
            if (auto* HUD=PC.GetHUD()) HUD->bShowHUD=false;
            Clear();
            Next(Now);
        }
        else if (Step>2)
        {
            // Four phases of two steps: wait for the guest, then watch the door until it has closed.
            const int32 Phase=(Step-3)/2;
            const bool In=Phase%2==0,Left=Phase>1;
            const TCHAR* Names[]={TEXT("host-in-right"),TEXT("host-out-right"),TEXT("host-in-left"),TEXT("host-out-left")};
            Frame(PC,{TEXT("door"),{95,Left ? -400. : 400.,120},{-25,0,5}});
            if ((Step-3)%2==0)
            {
                if (In ? !Riding(*Guest,Seat) : Guest->Ride!=nullptr) return;
                if (!In && (Side(*Guest)<0.)!=Left) return Finish(false,TEXT("guest left on the wrong side"));
                return Next(Now);
            }
            if (Shot!=Step && Widest[Expected(Left)]>50.) { Shot=Step; Photo(Names[Phase]); }
            if (Age<1.6) return;
            if (!Only(Left,In ? TEXT("in") : TEXT("out"))) return Finish(false,TEXT("host saw the wrong door"));
            if (Phase==1) Guest->StartLife(TestZoneSpot+FVector(0,-195,28),FRotator(0,90,0));
            if (Phase==2)
            {
                // A wall on their own side sends the guest out across the car.
                auto* Wall=World.SpawnActor<AStaticMeshActor>(Car->GetActorLocation()+FVector(0,Car->CollisionExtent().Y+35.,30),FRotator::ZeroRotator);
                if (!Wall) return Finish(false,TEXT("wall"));
                Wall->SetMobility(EComponentMobility::Movable);
                Wall->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
                Wall->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAll"));
                Wall->SetActorScale3D(FVector(9,.2,3));
            }
            if (Phase==3) return Finish(true,TEXT("guest in and out on both sides, each through its own door"));
            Next(Now);
        }
    }

    // The second player stores and takes cargo at the luggage end, then the host repairs the car at the engine end.
    // Both machines watch both lids: each one opens alone, upwards, and closes again.
    void Cargo(UWorld& World,AShadyportPlayerController& PC,AShadyportCharacter& Runner,double Now,double Age)
    {
        using namespace ShadyportFieldInventoryUI;
        constexpr uint8 Kind=ShadyportFieldGrid::UtilityBase;
        constexpr int32 Item=900001,Request=777;
        static double Rest[2]={},Ready=0.;
        static int32 Carried=0;
        const auto* GS=World.GetGameState<AShadyportGameState>();
        const bool Host=World.GetNetMode()==NM_ListenServer;
        // The cargo doors of the van do not rise. How far back the side ones slid counts instead. A tailgate has to go down.
        const auto Height=[&](FName Lid) { return Lid==TEXT("Boot") && AShadyportCar::HasTailgate(Tested) ? -Part(*Car,Lid)->Bounds.Origin.Z : Lid==TEXT("Boot") && AShadyportCar::HasCargoDoors(Tested) ? -Part(*Car,TEXT("Rear-1"))->GetRelativeLocation().X : Part(*Car,Lid)->Bounds.Origin.Z; };
        static int32 Between=0,Astray=0;
        const bool Watched=AShadyportCar::HasCargoDoors(Tested) || AShadyportCar::HasTailgate(Tested);
        if (Watched && Car.IsValid() && RigReady(*Car))
        {
            const double Now55=LuggageOpen(*Car);
            Astray+=Now55<-.01 || Now55>55.01;
            Between+=Now55>1. && Now55<54.;
        }
        // All four doors in step, or the tailgate inside its travel, in every frame of the test on this machine.
        const auto Together=[&]
        {
            if (!Watched) return true;
            const bool Ok=!Astray && Between>=10;
            UE_LOG(LogTemp,Display,TEXT("CARGO_DOORS %s net=%d moving_frames=%d out_of_step=%d"),Ok ? TEXT("ok") : TEXT("FAIL"),int32(World.GetNetMode()),Between,Astray);
            return Ok;
        };
        const auto Closed=[&]{ return FMath::Abs(LuggageOpen(*Car))<.1 && FMath::Abs(EngineOpen(*Car))<.1; };
        const auto Measure=[&]{ Rest[0]=Height(LuggageLid(*Car)); Rest[1]=Height(EngineLid(*Car)); };
        const auto Units=[&](const TArray<FShadyportFieldItem>& Stock) { return ShadyportFieldGrid::Units(Stock,Kind); };
        // One lid open and raised, the other shut.
        const auto Only=[&](bool Luggage)
        {
            const bool Ok=(Luggage ? LuggageOpen(*Car)>50. && FMath::Abs(EngineOpen(*Car))<.1 : EngineOpen(*Car)>45. && FMath::Abs(LuggageOpen(*Car))<.1) &&
                Height(Luggage ? LuggageLid(*Car) : EngineLid(*Car))>Rest[Luggage ? 0 : 1]+10.;
            UE_LOG(LogTemp,Display,TEXT("CARGO_LIDS %s net=%d %s luggage=%.1f engine=%.1f raised=%.1f,%.1f"),Ok ? TEXT("ok") : TEXT("FAIL"),int32(World.GetNetMode()),
                Luggage ? TEXT("luggage") : TEXT("engine"),LuggageOpen(*Car),EngineOpen(*Car),Height(LuggageLid(*Car))-Rest[0],Height(EngineLid(*Car))-Rest[1]);
            if (FString Trace; AShadyportCar::HasCargoDoors(Tested))
            {
                CargoOpen(*Car,&Trace);
                UE_LOG(LogTemp,Display,TEXT("CARGO_PARTS net=%d %s"),int32(World.GetNetMode()),*Trace);
            }
            return Ok;
        };
        const auto Look=[&](bool Luggage)
        {
            if (!Camera.IsValid())
            {
                Camera=World.SpawnActor<ACameraActor>();
                if (!Camera.IsValid()) return;
                Camera->GetCameraComponent()->SetFieldOfView(60.f);
                if (auto* HUD=PC.GetHUD()) HUD->bShowHUD=false;
            }
            const double End=(Luggage ? -1. : 1.)*Car->EngineEnd();
            Frame(PC,{TEXT("lid"),{End*330.,End*-300.,150},{End*130.,0,5}});
        };
        if (!Host)
        {
            if (World.GetNetMode()!=NM_Client) return Finish(false,TEXT("two players required"));
            if (Step==0)
            {
                if (!Car.IsValid())
                    for (TActorIterator<AShadyportCar> It(&World);It;++It)
                        if (It->FleetIndex()==Tested && FVector::Dist2D(Runner.GetActorLocation(),It->GetActorLocation())<400.) Car=*It;
                if (!Car.IsValid() || !PC.FieldReady() || !RigReady(*Car)) return;
                if (!Ready) Ready=Now;
                if (Now-Ready<5.) return;
                Measure();
                Carried=Units(PC.SeizablePack());
                if (!Closed() || AShadyportPlayerController::FieldNearbyBoot(Runner)!=Car.Get()) return Finish(false,TEXT("client does not reach the luggage"));
                Tap(PC,ShadyportKeys::Get(EShadyportAction::Use));
                Next(Now);
            }
            else if (Step==1)
            {
                Look(true);
                if (Age<2.) return;
                const auto View=PC.FieldView();
                if (!PC.FieldOpen() || View.Mode!=EMode::Vehicle || View.External.Num()!=1) return Finish(false,TEXT("use key did not open the luggage"));
                if (!Only(true)) return Finish(false,TEXT("client saw the wrong lid for the luggage"));
                Photo(TEXT("client-luggage"));
                Next(Now);
            }
            else if (Step==2 && Age>.4) { PC.CloseFieldInventory(); Next(Now); }
            else if (Step==3 && Age>1.8)
            {
                if (!Closed()) return Finish(false,TEXT("client saw a lid stay open"));
                PC.ServerFieldAccess(Request,uint8(EMode::Vehicle),Car.Get());
                PC.ServerFieldMove(Request,Item,uint8(EZone::Pack),INDEX_NONE);
                Next(Now);
            }
            else if (Step==4 && Age>1.5)
            {
                const auto* Taken=PC.SeizablePack().FindByPredicate([](const FShadyportFieldItem& Entry){ return Entry.Kind==ShadyportFieldGrid::UtilityBase; });
                if (!Taken || Units(PC.SeizablePack())!=Carried+1) return Finish(false,TEXT("client did not take the cargo"));
                PC.ServerFieldMove(Request,Taken->Id,uint8(EZone::External),INDEX_NONE);
                Next(Now);
            }
            else if (Step==5 && Age>1.5)
            {
                if (Units(PC.SeizablePack())>Carried) return Finish(false,TEXT("client did not store the cargo"));
                PC.ServerFieldAccess(Request+1,0,nullptr);
                Next(Now);
            }
            else if (Step==6)
            {
                // The host hands over the case and steps this player back for the throw.
                PC.SetControlRotation(FRotator(-25,Car->EngineEnd()<0. ? 180 : 0,0));
                if (!Runner.HasCase() || LuggageOpen(*Car)<54. || FMath::Abs(Runner.GetActorLocation().X-Car->GetActorLocation().X)<400.) Changed=Now;
                else if (Age>1.) { Runner.Pass(); Next(Now); }
            }
            else if (Step==7)
            {
                if (GS->Cargo!=Car.Get() || !Closed() || FVector::Dist2D(Runner.GetActorLocation(),Car->GetActorLocation())>FMath::Max(340.,Car->CollisionExtent().X+90.)) Changed=Now;
                else Next(Now); // the host starts taking it out in the name of this player
            }
            else if (Step==8 && Runner.HasCase()) { Look(false); Next(Now); }
            else if (Step==9 && Car->bRepairHood && EngineOpen(*Car)>47.5)
            {
                if (!Only(false)) return Finish(false,TEXT("client saw the wrong lid for the engine"));
                Photo(TEXT("client-engine"));
                Next(Now);
            }
            else if (Step==10 && Closed()) { const bool Ok=Together(); Finish(Ok,Ok ? TEXT("client stored and took cargo, both lids alone") : TEXT("cargo doors out of step")); }
            return;
        }
        AShadyportCharacter* Guest=nullptr;
        for (TActorIterator<AShadyportCharacter> It(&World);It;++It)
            if (*It!=&Runner && !It->IsBot() && Cast<APlayerController>(It->GetController())) { Guest=*It; break; }
        if (!Guest) return;
        auto* GuestPC=Cast<AShadyportPlayerController>(Guest->GetController());
        auto* GM=World.GetAuthGameMode<AShadyportGameMode>();
        if (!GuestPC || !GM) return;
        // Only the city moves the mission case. Here the same server step runs from the test.
        if (Step>=5 && Step<=7) GM->AdvanceBag(World.GetDeltaSeconds());
        const auto Place=[&](double Along)
        {
            // Along the car, from its middle towards the luggage.
            Guest->SetActorLocation(TestZoneSpot+FVector(-Car->EngineEnd()*Along,0,28),false,nullptr,ETeleportType::TeleportPhysics);
        };
        if (Step==0)
        {
            if (!GuestPC->FieldReady() || !PC.FieldReady()) return;
            Car=Spawn(World,TestZoneSpot,Tested);
            if (!Car.IsValid()) return Finish(false,TEXT("network spawn"));
            Car->bEast=Runner.East();
            Car->FieldStock.Reset();
            Car->FieldStock.Add(FShadyportFieldItem{Item,Kind,0,false});
            const double End=Car->EngineEnd(),Reach=Car->CollisionExtent().X+75.;
            Runner.StartLife(TestZoneSpot+FVector(End*Reach,0,28),FRotator(0,End<0. ? 0 : 180,0));
            Guest->StartLife(TestZoneSpot+FVector(-End*Reach,0,28),FRotator(0,End<0. ? 180 : 0,0));
            Next(Now);
        }
        else if (Step==1 && Age>2.)
        {
            Measure();
            Carried=Units(GuestPC->SeizablePack());
            if (!RigReady(*Car) || !Closed()) return Finish(false,TEXT("host rig missing"));
            PC.ServerFieldAccess(Request,uint8(EMode::Vehicle),Car.Get());
            const bool Tail=Car->bOpen || AShadyportPlayerController::FieldNearbyBoot(Runner)==Car.Get();
            PC.ServerFieldAccess(Request+1,0,nullptr);
            const bool Nose=AShadyportPlayerController::FieldNearbyBoot(*Guest)==Car.Get();
            UE_LOG(LogTemp,Display,TEXT("CARGO_REACH %s luggage_end=%d engine_end=%d"),Nose && !Tail ? TEXT("ok") : TEXT("FAIL"),int32(Nose),int32(Tail));
            if (!Nose || Tail) return Finish(false,TEXT("cargo is reached from the wrong end"));
            Next(Now);
        }
        else if (Step==2)
        {
            Look(true);
            if (LuggageOpen(*Car)<54.) return;
            if (!Only(true)) return Finish(false,TEXT("host saw the wrong lid for the luggage"));
            Photo(TEXT("host-luggage"));
            Next(Now);
        }
        else if (Step==3 && !Units(Car->FieldStock) && Units(GuestPC->SeizablePack())==Carried+1) Next(Now);
        else if (Step==4 && Units(Car->FieldStock)==1 && Units(GuestPC->SeizablePack())==Carried && !Car->bOpen && Closed())
        {
            UE_LOG(LogTemp,Display,TEXT("CARGO_ITEM ok taken and stored by the guest"));
            Guest->UseRevision=GS->Revision;
            GM->AssignCargo(Guest);
            if (!Guest->HasCase()) return Finish(false,TEXT("no case for the guest"));
            Place(FVector::Dist2D(Car->Boot(),Car->GetActorLocation())+222.);
            Car->bOpen=true;
            Car->ForceNetUpdate();
            Next(Now);
        }
        else if (Step==5 && GS->Cargo==Car.Get())
        {
            const double Along=Car->GetActorTransform().InverseTransformPosition(GS->Bag).X*-Car->EngineEnd();
            UE_LOG(LogTemp,Display,TEXT("CARGO_CASE thrown in along=%.0f"),Along);
            if (Along<100.) return Finish(false,TEXT("case kept at the wrong end"));
            Photo(TEXT("host-case"));
            Place(Car->CollisionExtent().X+75.);
            Next(Now);
        }
        else if (Step==6 && Age>1.)
        {
            // Same call as the use key of the guest, with the reach and the holding time checked by the game.
            // Only a thief may touch the mission case, and the Alpha room gives other roles.
            Guest->GetPlayerState<AShadyportPlayerState>()->Profile=ShadyportCity::Thief;
            GM->Interact(Guest,GS->Revision,false);
            if (!Guest->UseStart) return Finish(false,TEXT("guest does not reach the case in the car"));
            Next(Now);
        }
        else if (Step==7 && Guest->HasCase() && !GS->Cargo)
        {
            UE_LOG(LogTemp,Display,TEXT("CARGO_CASE ok taken out by the guest"));
            Next(Now);
        }
        else if (Step==8 && Age>1.)
        {
            Look(false);
            if (!Closed()) return Finish(false,TEXT("a lid stayed open before the repair"));
            Car->BrokenPanes=1;
            PC.StartUse(Runner,ShadyportTrade::RepairKit);
            if (PC.RepairTarget.Get()!=Car.Get()) return Finish(false,TEXT("repair did not start"));
            Next(Now);
        }
        else if (Step==9 && EngineOpen(*Car)>47.5)
        {
            if (!Only(false)) return Finish(false,TEXT("host saw the wrong lid for the engine"));
            Photo(TEXT("host-engine"));
            Next(Now);
        }
        else if (Step==10 && !Car->bRepairHood && Closed()) { const bool Ok=Together(); Finish(Ok,Ok ? TEXT("guest stored and took cargo, both lids alone") : TEXT("cargo doors out of step")); }
    }

    // Hands on the rim at both ends of the steering. The STEERING lines carry the measured gaps.
    void Steer(UWorld& World,AShadyportPlayerController& PC,AShadyportCharacter& Runner,double Now,double Age)
    {
        static int32 Asked=INDEX_NONE;
        static bool bShot=false;
        if (Step<2) return Drive(World,PC,Runner,Now,Age);
        if (Step==2)
        {
            if (Riding(Runner,0) && Age>1.5) Next(Now);
            return;
        }
        if (Step==6) return Finish(true,TEXT("left, centre and right"));
        if (!Camera.IsValid())
        {
            Camera=World.SpawnActor<ACameraActor>();
            if (!Camera.IsValid()) return Finish(false,TEXT("steering camera"));
            Camera->GetCameraComponent()->SetFieldOfView(75.f);
        }
        // Under the roofs of the Kouki, the Sopra and the Rennard, which are lower than this camera.
        Frame(PC,{TEXT("steering"),Cab()+FVector(-6,42,Tested==AShadyportCar::KoukiVariant || Tested==AShadyportCar::SopraVariant || Tested==AShadyportCar::RennardVariant ? 46. : 62.),Cab()+FVector(22,-36,28)});
        if (Asked!=Step)
        {
            Asked=Step;
            GEngine->Exec(&World,*FString::Printf(TEXT("Shadyport.TestSteering %d"),Step-4));
            bShot=false;
        }
        if (Age>.9 && !bShot)
        {
            bShot=true;
            Photo(Step==3 ? TEXT("left") : Step==4 ? TEXT("centre") : TEXT("right"));
        }
        if (Age>2.4) Next(Now);
    }

    void Tick(UWorld* World,ELevelTick,float)
    {
        if (Done || !World || !World->IsGameWorld() || !World->GetGameViewport() ||
            !World->GetGameState<AShadyportGameState>() || World->GetTimeSeconds()<3.) return;
        const bool bHome=Mode==TEXT("admin");
        if (!World->GetMapName().EndsWith(bHome ? TEXT("Menu") : Mode==TEXT("bay") ? TEXT("PortoGaia") : Mode==TEXT("marina") ? TEXT("Marina") : TEXT("TestZone"))) return;
        auto* PC=Cast<AShadyportPlayerController>(World->GetFirstPlayerController());
        auto* Runner=PC && PC->IsLocalController() ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
        if (!Runner) return;
        const double Now=World->GetTimeSeconds();
        if (!Started) Changed=Started=Now;
        const double Age=Now-Changed;
        if (Age>(TwoPlayers() ? 90. : 15.))
        {
            UE_LOG(LogTemp,Error,TEXT("AUROCH timeout net=%d riding=%d seat=%d speed=%.1f east=%d"),int32(World->GetNetMode()),
                int32(Runner->Ride!=nullptr),int32(Runner->RideSeat),Car.IsValid() ? Car->Speed : 0.f,int32(Runner->East()));
            if (const auto* GS=World->GetGameState<AShadyportGameState>(); GS && Car.IsValid() && Mode==TEXT("cargo"))
                UE_LOG(LogTemp,Display,TEXT("CARGO_STATE net=%d step=%d mine=%d stored=%d flying=%d open=%d luggage=%.1f bag=%s runner=%s car=%s view=%s"),int32(World->GetNetMode()),Step,
                    int32(Runner->HasCase()),int32(GS->Cargo==Car.Get()),int32(GS->bFlying),int32(Car->bOpen),LuggageOpen(*Car),*GS->Bag.ToCompactString(),
                    *Runner->GetActorLocation().ToCompactString(),*Car->GetActorLocation().ToCompactString(),*Runner->GetBaseAimRotation().ToCompactString());
            return Finish(false,TEXT("state timeout"));
        }
        if (Mode==TEXT("cargo")) return Cargo(*World,*PC,*Runner,Now,Age);
        if (Mode==TEXT("sides")) return Sides(*World,*PC,*Runner,Now,Age);
        if (Mode==TEXT("network")) return Network(*World,*PC,*Runner,Now,Age);
        if (bHome) return Admin(*World,*PC,Now,Age);
        if (Mode==TEXT("steer")) return Steer(*World,*PC,*Runner,Now,Age);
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
    static FDelayedAutoRegisterHelper GAurochTestStart(EDelayedRegisterRunPhase::EndOfEngineInit,[]()
    {
        FParse::Value(FCommandLine::Get(),TEXT("AurochCar="),Tested);
        if (AShadyportCar::HasDoorParts(Tested) && FParse::Value(FCommandLine::Get(),TEXT("AurochTest="),Mode) &&
            FParse::Value(FCommandLine::Get(),TEXT("AurochShots="),Folder))
            FWorldDelegates::OnWorldTickEnd.AddStatic(&Tick);
    });
}
#endif
