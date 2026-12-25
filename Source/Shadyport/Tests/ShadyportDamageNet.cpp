#include "ShadyportDamageNet.h"
#include "Engine/NetConnection.h"
#include "ShadyportShipyard.h"
#include "ShadyportBlock.h"
#include "ShadyportConnection.h"
#include "ShadyportCaldera.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"

#if !UE_BUILD_SHIPPING
#include "Engine/World.h"
#include "ShadyportCar.h"
#include "ShadyportContact.h"
#include "ShadyportShot.h"
#include "ShadyportRewind.h"
#include "ShadyportBodyMesh.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/HUD.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "ShadyportFleetMeshes.h"
#include "UnrealClient.h"
#include "EngineUtils.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/WorldSettings.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "ShadyportDropNet.inl"
#include "ShadyportFieldInventoryUI.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"

namespace
{
    struct FDamageCase
    {
        int Model,Zone,Loss;
        int Life=100;
        bool Close=false;
        bool Shield=false;
        int Range=0;
        int Lateral=0;
        int Pitch=0;
        bool Wall=false;
    };
    bool VestCases()
    {
        static const bool Active=FParse::Param(FCommandLine::Get(),TEXT("ShadyportVestNet"));
        return Active;
    }
    TArray<FDamageCase> DamageCases()
    {
        // Confirm the server hit directly, independently of camera/trace geometry.
        if (VestCases()) return {{0,0,35},{0,1,30},{0,0,35},{0,1,30},{0,0,35}};
        TArray<FDamageCase> Out;
        // Independent expected losses for the 17 m fixture. The torso surface
        // is at 16.6 m, the sides at ~16.75 m and the head near 17 m.
        // Shotgun pellets are random at that range, so both only appear up close, where all eight land.
        // Include both the camera ray and the sight line from the eyes.
        constexpr int Values[][5]={{35,30,30,30,22},{28,20,20,20,15},{},
            {100,95,95,95,62},{40,33,33,33,25},{28,20,20,20,15},{},{23,16,16,16,12},{71,38,38,38,27}};
        for (int Model=0;Model<9;++Model)
            if (Model!=2 && Model!=6)
            for (int Zone=0;Zone<5;++Zone) Out.Add(FDamageCase{Model,Zone,Values[Model][Zone]});
        Out.Add(FDamageCase{2,1,144,200,true});
        Out.Add(FDamageCase{6,1,80,200,true});
        Out.Add(FDamageCase{0,1,0,100,false,true});
        Out.Add(FDamageCase{0,1,7,7});
        Out.Add(FDamageCase{6,1,31,31,true});
        struct FRangeLoss { int Cm,Loss; };
        constexpr FRangeLoss Ranges[]={{500,35},{4400,34},{4600,33},{8000,28},{12000,25}};
        for (const auto& Range : Ranges)
            Out.Add(FDamageCase{0,0,Range.Loss,100,false,false,Range.Cm});
        for (int Pitch : {-12,12})
            Out.Add(FDamageCase{0,0,33,100,false,false,4600,0,Pitch});
        for (int Side : {-32,32})
            Out.Add(FDamageCase{0,0,0,100,false,false,4600,Side});
        // Beside someone the shot still leaves and hits the torso.
        Out.Add(FDamageCase{0,1,30,100,false,false,82,0,-20});
        Out.Add(FDamageCase{0,0,35,100,false,false,115});
        Out.Add(FDamageCase{0,1,0,100,false,false,0,0,0,true});
        Out.Add(FDamageCase{0,1,30});
        // Test the full sniper damage with extra fixture HP, including beyond the old falloff.
        for (int Cm : {500,8000,12000,16000})
            Out.Add(FDamageCase{3,0,150,200,false,false,Cm});
        Out.Add(FDamageCase{0,0,35,100,false,false,2000});
        Out.Add(FDamageCase{0,0,31,100,false,false,6000});
        return Out;
    }

    uint64 DigitFrame=0;
    double DrawnHit=-10;
    int Displayed=0,Place=1,DisplayedArmor=0;
}

bool FShadyportDamageNet::Enabled()
{
    static const bool Active=FParse::Param(FCommandLine::Get(),TEXT("ShadyportDamageNet"));
    return Active;
}

// Capture the digit tiles submitted by the real HUD, units first. Ignore icons.
void FShadyportDamageNet::ObserveTile(float Share,int Tile,double HitAt)
{
    const int Digit=Tile-52;
    if (Digit<0 || Digit>9) return;
    if (DigitFrame!=GFrameCounter) { DigitFrame=GFrameCounter; Displayed=DisplayedArmor=0; Place=1; }
    DrawnHit=HitAt;
    Displayed+=Digit*Place;
    Place*=10;
    DisplayedArmor=FMath::RoundToInt(Displayed*Share);
}

void FShadyportDamageNet::Tick(AShadyportCharacter& Runner)
{
    if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportDropNet"))) return TickDropNet(Runner);
    if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportTyreNet"))) return TickTyres(Runner);
    if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportRespawnNet"))) return TickRespawn(Runner);
    UWorld* World=Runner.GetWorld();
    const bool Server=World->GetNetMode()==NM_DedicatedServer || (World->GetNetMode()==NM_ListenServer && FParse::Param(FCommandLine::Get(),TEXT("ShadyportKillNet")));
    if (!Server && (World->GetNetMode()!=NM_Client || !Runner.IsLocallyControlled())) return;
    const auto* PS=Runner.GetPlayerState<AShadyportPlayerState>();
    const auto* GS=World->GetGameState<AShadyportGameState>();
    if (!PS || !GS || GS->Elapsed()<0 || !Runner.GetController()) return;
    if (Server && GS->Block && !GS->Block->bReady) return;
    if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportFeedRadius")))
    {
        static bool Done=false;
        if (Done) return;
        if (!Server)
        {
            // Ordered reliable calls: the distant assist is the final marker for every peer.
            if (GS->Kills.IsEmpty() || GS->Kills.Last().WeaponId!=4) return;
            FString Sequence;
            for (const auto& Row:GS->Kills) Sequence+=FString::FromInt(Row.WeaponId);
            UE_LOG(LogTemp,Display,TEXT("FEED_RADIUS sequence=%s assist=%d"),*Sequence,int32(!GS->Kills.Last().Assist.IsEmpty()));
            Done=true;
            return;
        }
        TArray<AShadyportCharacter*> Players;
        for (auto It=World->GetPlayerControllerIterator();It;++It)
        {
            auto* PC=Cast<AShadyportPlayerController>(It->Get());
            auto* Player=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
            if (Player && Player->GetPlayerState()) Players.Add(Player);
        }
        if (Players.Num()!=3) return;
        static const double Start=World->GetTimeSeconds();
        if (World->GetTimeSeconds()<Start+5.) return;
        Done=true;
        const FVector Origin=Players[1]->GetActorLocation();
        const auto Move=[&](int32 Index,FVector Offset)
        {
            Players[Index]->SetActorLocation(Origin+Offset,false,nullptr,ETeleportType::TeleportPhysics);
        };
        Move(0,FVector(30000,0,0));
        FShadyportKillCredit Credit;
        Credit.Killer=Players[0];
        const FVector Offsets[]={ {14999,0,0},{9000,12000,30000},{15001,0,0},{0,-15000,0},{30000,1000,0} };
        for (uint8 Id=0;Id<UE_ARRAY_COUNT(Offsets);++Id)
        {
            Move(2,Offsets[Id]);
            Credit.WeaponId=Id;
            if (Id==4) Credit.Helper=Players[2];
            AShadyportCharacter::RecordKill(*Players[1],Credit);
        }
        return;
    }
    const bool Victim=PS->bEast;
    if (Server && Victim) return;
    if (ShadyportRewind::Testing())
    {
        if (Victim || Runner.IsBot()) return;
        AShadyportCharacter* Moving=nullptr;
        for (TActorIterator<AShadyportCharacter> It(World);It;++It)
            if (!It->IsBot() && It->East() && It->GetPlayerState()) { Moving=*It; break; }
        if (!Moving) return;
        const FVector Station(-12000,-11500,5000);
        const FVector Lane=Station+FVector(0,4000,0);
        const double Time=World->GetTimeSeconds();
        if (Server)
        {
            static double Begin=-1.;
            static TWeakObjectPtr<AShadyportCar> Car;
            if (Begin<0.)
            {
                if (!Moving->GetController()) return;
                auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
                if (!PC || !PC->EquipTestZoneItem(Runner,0)) return;
                Begin=Time;
                for (auto* P : {&Runner,Moving})
                {
                    P->GetCharacterMovement()->StopMovementImmediately();
                    P->GetCharacterMovement()->DisableMovement();
                    P->ShieldUntil=0;
                    P->Armor=0;
                    P->ForceNetUpdate();
                }
                Runner.SetActorLocation(Station);
                Runner.Charge=Runner.Capacity();
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_REWIND_TEST clamp=%d"),
                    int32(ShadyportRewind::FromPing(0)==0 && ShadyportRewind::FromPing(900)==.225 &&
                          ShadyportRewind::FromPing(125)>.125 && ShadyportRewind::FromPing(125)<.225 &&
                          ShadyportRewind::ValidatedAge(.2,66.,ShadyportRewind::Stamp(65.7))==.2 &&
                          ShadyportRewind::ValidatedAge(.2,66.,ShadyportRewind::Stamp(66.1))==.2 &&
                          FMath::IsNearlyEqual(ShadyportRewind::ValidatedAge(.2,65.6,ShadyportRewind::Stamp(65.42)),.18)));
            }
            const double T=Time-Begin;
            const double X=600.*(FMath::Abs(FMath::Fmod(T,4.)-2.)-1.);
            const FVector At=Lane+FVector(X,0,0);
            // A slow client may finish loading after the first crossing.
            if (Runner.Ammo()==Runner.Capacity() && !Car.IsValid())
            {
                Moving->SetActorLocation(At);
                Moving->ForceNetUpdate();
            }
            else
            {
                if (!Car.IsValid())
                {
                    Car=World->SpawnActor<AShadyportCar>(At,FRotator::ZeroRotator);
                    if (!Car.IsValid()) return;
                    Car->SetActorTickEnabled(false);
                    Moving->Ride=Car.Get();
                    Moving->RideSeat=0;
                    Car->Driver=Moving;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_REWIND_TEST phase=car"));
                    Moving->ForceNetUpdate();
                }
                Car->SetActorLocation(At);
                Car->ForceNetUpdate();
            }
            return;
        }
        static double Ready=-1.,Next=0.;
        static bool Foot=false,Seat=false;
        Runner.ReleaseFire();
        if (!Runner.GetActorLocation().Equals(Station,3.) || Runner.DesignIndex()!=0) return;
        // Let the four one-second UE ping buckets roll past map loading.
        if (Ready<0.) Ready=Time+6.;
        const bool Riding=Moving->Ride!=nullptr;
        if (Riding && !Seat && Foot && Next<Time && Next>0.)
        {
            Ready=Time+1.;
            Next=0.;
        }
        if (Time<Ready || Time<Next || (Riding ? Seat : Foot)) return;
        // Aim at the rendered mesh. The replicated capsule and chassis lead it during smoothing.
        const FVector Mark=Moving->GetMesh()->GetComponentTransform().TransformPosition(
            FVector(0,0,Riding ? AShadyportCharacter::SeatMeshHeight-3. : 92.));
        if (FMath::Abs(Mark.X-Lane.X)>180. || FMath::Abs(Mark.Y-Lane.Y)>200.) return;
        const FVector Eye=Runner.ShotOrigin();
        const float Height=Runner.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+Runner.LowEyeHeight();
        const float Offset=CastChecked<UShadyportBodyMesh>(Runner.GetMesh())->ShoulderHeight()-Height;
        FRotator Look=(Mark-Eye).Rotation(),Unused;
        for (int I=0;I<4;++I)
        {
            const FVector Lens=ShadyportPerspective::Place(*World,&Runner,Eye,Look,Runner.Aim,Unused,Offset,
                Runner.Shoulder.Side(),ShadyportPerspective::Scoped(Runner.DesignIndex(),Runner.Aim));
            Look=(Mark-Lens).Rotation();
        }
        Runner.GetController()->SetControlRotation(Look);
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_REWIND_TEST aim=%s seated=%d"),*Mark.ToString(),int32(Riding));
        Runner.StartFire();
        if (Runner.bPressPending) (Riding ? Seat : Foot)=true;
        Next=Time+.5;
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportKillNet")))
    {
        if (!Server) return;
        static bool Fired=false;
        static double ReadyAt=0;
        static TWeakObjectPtr<AShadyportCharacter> Knocked;
        static double KnockedAt=0;
        if (auto* Down=Knocked.Get(); Down && World->GetTimeSeconds()>=KnockedAt+1.5)
        {
            Knocked.Reset();
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_KILLDOWN knocked=%d"),int32(Down->Downed()));
            Down->DownHP=1;
            // Left alone, one point bleeds out on its own.
            if (!FParse::Param(FCommandLine::Get(),TEXT("ShadyportKillBleed")))
            {
                const FVector Finish[]={Down->GetActorLocation()+FVector(0,0,40)};
                Runner.HitRunner(Down,MakeArrayView(Finish),1);
            }
        }
        if (Fired) return;
        for (TActorIterator<AShadyportCharacter> It(World);It;++It)
        {
            auto* Other=*It;
            if (Other==&Runner || !Other->GetController() || Other->IsBot() || !Other->East() || Other->Out()) continue;
            if (!ReadyAt) ReadyAt=World->GetTimeSeconds()+5;
            if (World->GetTimeSeconds()<ReadyAt) return;
            static bool Prepared=false;
            const FVector Base(-12000,-11500,5000);
            if (!Prepared)
            {
                Prepared=true;
                for (auto* Player:{&Runner,Other})
                {
                    Player->GetCharacterMovement()->DisableMovement();
                    Player->SetActorLocation(Base+FVector(Player==Other?1700:0,0,0),false,nullptr,ETeleportType::TeleportPhysics);
                    Player->ShieldUntil=0;
                }
                FActorSpawnParameters Params;
                Params.Instigator=&Runner;
                int32 Type=0;
                if (FParse::Value(FCommandLine::Get(),TEXT("TestUtility="),Type) &&
                    (Type==Caldera::Shock || Type==Caldera::Fire || Type==Caldera::Gas))
                {
                    Fired=true;
                    Other->Armor=0;
                    Other->HP=Type==Caldera::Shock ? 100 : Type==Caldera::Fire ? 18 : 8;
                    Other->ForceNetUpdate();
                    auto* Grenade=World->SpawnActor<AShadyportCloud>(Base+FVector(1590,0,-30),FRotator::ZeroRotator,Params);
                    Grenade->Launch(Runner,uint8(Type),FVector(0,0,-World->GetGravityZ()*.78));
                    UE_LOG(LogTemp,Display,TEXT("UTILITY_LAUNCH type=%d hp=%d"),Type,Other->HP);
                    return;
                }
                auto* Mist=World->SpawnActor<AShadyportCloud>(Base+FVector(850,0,-40),FRotator::ZeroRotator,Params);
                Mist->Launch(Runner,Caldera::Mist,FVector::ZeroVector);
                Mist->Origin=Mist->GetActorLocation();
                Mist->ActiveAt=Mist->Clock();
                auto* Flash=World->SpawnActor<AShadyportCloud>(Base+FVector(130,0,40),FRotator::ZeroRotator,Params);
                Flash->Launch(Runner,Caldera::Light,FVector(0,0,-World->GetGravityZ()*.78));
                ReadyAt=World->GetTimeSeconds()+2.1;
                return;
            }
            Fired=true;
            Other->HP=1;
            Other->Armor=0;
            Other->ShieldUntil=0;
            const FVector Points[]={Other->GetActorLocation()+FVector(0,0,70)};
            int32 TestWeapon=0;
            FParse::Value(FCommandLine::Get(),TEXT("KillWeapon="),TestWeapon);
            TestWeapon=FMath::Clamp(TestWeapon,0,Shipyard::Count-1);
            const auto OldPrimary=Runner.PrimaryDesign;
            const bool OldCompact=Runner.bCompact;
            Runner.bCompact=Shipyard::IsPistol(TestWeapon);
            Runner.PrimaryDesign=Runner.bCompact ? 0 : TestWeapon;
            if (Runner.bCompact) Runner.SidearmDesign=TestWeapon;
            Runner.HitRunner(Other,MakeArrayView(Points),1);
            if (Other->Downed()) { Knocked=Other; KnockedAt=World->GetTimeSeconds(); }
            // A swap after the hit must not change the icon already sent to clients.
            Runner.PrimaryDesign=OldPrimary;
            Runner.bCompact=OldCompact;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_KILLNET hp=%d"),int32(Other->HP));
            return;
        }
        return;
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportGlassNet")))
    {
        static const bool AllPanes=FParse::Param(FCommandLine::Get(),TEXT("ShadyportAllPanes"));
        static const bool Front=FParse::Param(FCommandLine::Get(),TEXT("ShadyportWindshield"));
        const FVector Offset=Front ? FVector(600,0,0) : FVector(0,-600,0);
        static int32 Model=AShadyportCar::FirstGarageCar, Stage=0, Triangles=0;
        static double Ready=0;
        static TWeakObjectPtr<ACameraActor> Camera;
        if (Model>AShadyportCar::LastGarageCar) return;
        // Independent expected inventory. The van has no rear window, the Auroch has two quarter panes.
        constexpr uint8 Inventory[]={0,0,0,0,0,0,0,15,0,0,255,63,63,63,63,63,63,13,63};
        static_assert(UE_ARRAY_COUNT(Inventory)==AShadyportCar::LastGarageCar+1);
        const uint8 TargetMask=AllPanes ? Inventory[Model] : (Front ? 1 : 4);
        uint8 Masks[10]={};
        int32 Last=0;
        for (int32 Bit=1;Bit<=128;Bit<<=1)
            if (TargetMask&Bit)
            {
                Masks[Last+1]=uint8(Masks[Last]|Bit);
                ++Last;
            }
        const int32 RepairStage=Last+1;
        const bool Capture=!AllPanes || Stage==0 || Stage==Last;
        FString Log;
        FParse::Value(FCommandLine::Get(),TEXT("abslog="),Log);
        FPaths::NormalizeFilename(Log);
        const FString Folder=FPaths::GetPath(Log);
        if (!FPaths::GetCleanFilename(Folder).StartsWith(TEXT("glass-net-"))) return;
        const FVector At(-12000+Model*900,-11500,5000);
        const auto File=[&](int32 Side){return Folder/FString::Printf(TEXT("car%d-%d-%d"),Model,Stage,Side);};
        AShadyportCar* Car=nullptr;
        for (TActorIterator<AShadyportCar> It(World);It;++It)
            if (It->GetActorLocation().Equals(At,2.)) { Car=*It; break; }
        if (Server)
        {
            AShadyportCharacter* Driver=nullptr;
            for (TActorIterator<AShadyportCharacter> It(World);It;++It)
                if (It->GetController() && !It->IsBot() && It->East()) { Driver=*It; break; }
            if (!Driver) return;
            if (!Car)
            {
                Car=World->SpawnActor<AShadyportCar>(At,FRotator::ZeroRotator);
                if (!Car || !Car->SelectFleetCar(Model)) return;
                Driver->Ride=Car;
                Car->Driver=Driver;
                Driver->ShieldUntil=Driver->Clock()+120;
                Driver->ForceNetUpdate();
                Runner.GetCharacterMovement()->DisableMovement();
                Runner.SetActorLocation(Driver->SeatedHead()+Offset-FVector(0,0,Runner.LowEyeHeight()));
                Runner.ForceNetUpdate();
                Car->ForceNetUpdate();
                return;
            }
            if (!FPaths::FileExists(File(0)) || !FPaths::FileExists(File(1))) return;
            if (AllPanes && Stage<Last)
            {
                uint64 Anchor=0;
                const uint8 NextBit=Masks[Stage+1]^Masks[Stage];
                if (!Stage)
                {
                    uint8 Found=0;
                    for (int32 Bit=1;Bit<=128;Bit<<=1)
                        if (Car->TestPaneAnchor(uint8(Bit),Anchor)) Found|=uint8(Bit);
                    if (Found!=TargetMask)
                    {
                        UE_LOG(LogTemp,Error,TEXT("GLASS_SERVER FAIL inventory model=%d found=%d expected=%d"),Model,int(Found),int(TargetMask));
                        return;
                    }
                }
                if (!Car->TestPaneAnchor(NextBit,Anchor) || !Car->BreakPane(Anchor) ||
                    Car->BrokenPanes!=Masks[Stage+1] || Car->BreakPane(Anchor) || Car->TestPaneAnchor(NextBit,Anchor))
                {
                    UE_LOG(LogTemp,Error,TEXT("GLASS_SERVER FAIL model=%d step=%d bit=%d mask=%d"),Model,Stage,int(NextBit),int(Car->BrokenPanes));
                    return;
                }
            }
            else if (!Stage)
            {
                Runner.Utility=0;
                Runner.PrimaryDesign=0;
                Runner.bCompact=false;
                Runner.Charge=Runner.Capacity();
                Runner.ReloadUntil=Runner.EquipUntil=Runner.ServerReady=0;
                Runner.ResolveAttempt((-Offset).Rotation(),0,0,false);
            }
            else if (Stage==Last && (!Car->RepairInPlace() || Car->BrokenPanes))
            {
                UE_LOG(LogTemp,Error,TEXT("GLASS_SERVER FAIL repair model=%d"),Model);
                return;
            }
            UE_LOG(LogTemp,Display,TEXT("GLASS_SERVER model=%d step=%d mask=%d"),Model,Stage,int(Car->BrokenPanes));
            if (++Stage>RepairStage)
            {
                Driver->Ride=nullptr;
                Car->Destroy();
                do { ++Model; } while (Model<=AShadyportCar::LastGarageCar && !AShadyportCar::IsFourWheeled(Model));
                Stage=0;
                if (Model>AShadyportCar::LastGarageCar) UE_LOG(LogTemp,Display,TEXT("GLASS_NET PASS"));
            }
            return;
        }
        if (!Car || Car->FleetIndex()!=Model || !Car->Driver || Car->Driver->Ride!=Car ||
            Car->BrokenPanes!=Masks[Stage] || !Car->PanelMesh()) return;
        auto* PC=Cast<APlayerController>(Runner.GetController());
        if (!PC) return;
        if (!Camera.IsValid()) Camera=World->SpawnActor<ACameraActor>();
        if (!Camera.IsValid()) return;
        if (auto* HUD=PC->GetHUD()) HUD->bShowHUD=false;
        const FVector Head=Car->Driver->SeatedHead();
        const FVector Aim=Head+FVector(0,20,-7);
        const FVector Eye=Aim+(Victim ? (AllPanes ? FVector(445,20,36) : FVector(405,-115,40)) : Front ? FVector(445,20,36) : FVector(37,-330,20))*(Model==AShadyportCar::IronhornVariant ? 1.4 : 1.);
        Camera->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
        Camera->GetCameraComponent()->FieldOfView=Victim ? 34 : 37;
        Camera->GetCameraComponent()->bConstrainAspectRatio=false;
        if (PC->GetViewTarget()!=Camera.Get()) PC->SetViewTarget(Camera.Get());
        if (!Ready) Ready=World->GetTimeSeconds()+(Capture ? 1.3 : .20);
        if (World->GetTimeSeconds()<Ready) return;
        FHitResult Contact;
        uint8 Surface=0;
        uint64 Anchor=0;
        const bool Hit=Car->PanelContact(Head+Offset*.7,Head,Contact,Anchor,Surface);
        const int32 Count=Car->PanelMesh()->GetNumTriangles(0);
        static TWeakObjectPtr<const UStaticMesh> Intact;
        if (!Stage) { Triangles=Count; Intact=Car->PanelMesh(); }
        uint8 Found=0;
        bool MaterialsOk=true;
        TInlineComponentArray<UStaticMeshComponent*> Parts(Car);
        for (auto* Part:Parts)
        {
            const UStaticMesh* Mesh=Part->GetStaticMesh();
            if (!Mesh || !Part->IsVisible()) continue;
            for (int32 Bit=1;Bit<=128;Bit<<=1)
            {
                const int32 Slot=Mesh->GetMaterialIndex(ShadyportFleetMeshes::PaneSlot(Bit));
                if (Slot==INDEX_NONE) continue;
                Found|=Bit;
                MaterialsOk&=Part->GetMaterial(Slot)==ShadyportFleetMeshes::WindowMaterial((Masks[Stage]&Bit)!=0);
            }
        }
        FHitResult PathHit;
        uint8 PathKind=0;
        uint64 PathAddress=0;
        ShadyportShot::Resolve(World,Head+Offset*.7,Head,FCollisionQueryParams::DefaultQueryParam,PathHit,PathKind,PathAddress);
        const bool ReachesDriver=PathHit.GetActor()==Car->Driver && ShadyportShot::IsHead(PathHit);
        const bool Open=(Masks[Stage]&(Front ? 1 : 4))!=0;
        const bool PathOk=Open ? !Hit && ReachesDriver : Hit && PathHit.GetActor()==Car && Surface==ShadyportContact::Glass;
        const bool Ok=PathOk && Count>0 && Count==Triangles && Intact.Get()==Car->PanelMesh() &&
            MaterialsOk && Found==Inventory[Model];
        const FString Image=File(int(Victim))+TEXT(".png");
        if (Capture && !FPaths::FileExists(Image))
        {
            if (!FScreenshotRequest::IsScreenshotRequested()) FScreenshotRequest::RequestScreenshot(Image,false,false);
            return;
        }
        UE_LOG(LogTemp,Display,TEXT("GLASS_CLIENT %s model=%d step=%d mask=%d triangles=%d hit=%d"),
            Ok ? TEXT("OK") : TEXT("FAIL"),Model,Stage,int(Car->BrokenPanes),Count,int(Hit));
        if (!Ok) return;
        FFileHelper::SaveStringToFile(TEXT("ok"),*File(int(Victim)));
        Ready=0;
        if (++Stage>RepairStage) { do { ++Model; } while (Model<=AShadyportCar::LastGarageCar && !AShadyportCar::IsFourWheeled(Model)); Stage=0; }
        if (Model>AShadyportCar::LastGarageCar) UE_LOG(LogTemp,Display,TEXT("GLASS_NET PASS"));
        return;
    }
    static const auto Cases=DamageCases();
    // -ShadyportNetFrom=N starts at a later case, the same one on every peer.
    static int Index=[]{ int32 From=0; FParse::Value(FCommandLine::Get(),TEXT("ShadyportNetFrom="),From); return From; }();
    static int Phase=0,Before=0;
    static double Since=0,PreviousHit=0;
    static uint64 StartFrame=0;
    if (!Cases.IsValidIndex(Index)) return;
    const auto& C=Cases[Index];
    constexpr int VestAmounts[]={50,30,10,10,0};
    const int Vest=VestCases() ? VestAmounts[Index] : 0;
    const double Now=World->GetTimeSeconds();
    static const FString Dir=[]()
    {
        FString Log;
        FParse::Value(FCommandLine::Get(),TEXT("abslog="),Log);
        FPaths::NormalizeFilename(Log);
        return FPaths::GetPath(Log);
    }();
    if (!FPaths::GetCleanFilename(Dir).StartsWith(TEXT("damage-net-"))) return;
    // Files carry only synchronization signals. HP, confirmations and input use Unreal networking.
    const auto Path=[&](const TCHAR* Name){ return Dir/FString::Printf(TEXT("%02d-%s"),Index,Name); };
    const auto Has=[&](const TCHAR* Name){ return FPaths::FileExists(Path(Name)); };
    const auto Signal=[&](const TCHAR* Name){ FFileHelper::SaveStringToFile(TEXT("1"),*Path(Name)); };
    const auto* Role=Server ? TEXT("server") : Victim ? TEXT("victim") : TEXT("attacker");
    if (FParse::Param(FCommandLine::Get(),TEXT("ReloadSwapNet")))
    {
        if (Runner.IsBot() || Phase==5) return;
        auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
        if (!PC) return;
        auto* Gunner=&Runner;
        if (Victim)
        {
            Gunner=nullptr;
            for (TActorIterator<AShadyportCharacter> It(World);It;++It)
                if (!It->IsBot() && It->GetPlayerState() && !It->East()) { Gunner=*It; break; }
            if (!Gunner) return;
            if (!Phase) { Signal(TEXT("observer")); Phase=1; }
        }
        static double End=0;
        static int32 Stock=0;
        const double Time=Gunner->Clock();
        static const bool Manual=FParse::Param(FCommandLine::Get(),TEXT("ManualReloadSwap"));
        static bool ReleaseR=false;
        const auto ReloadKey=[&](EInputEvent Event)
        {
            PC->InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                EKeys::R,Event,Event==IE_Pressed ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
            ReleaseR=Event==IE_Pressed;
        };
        if (ReleaseR) ReloadKey(IE_Released);
        if (FParse::Param(FCommandLine::Get(),TEXT("AllReloadSwaps")))
        {
            // Both directions for every legal primary/sidearm pairing, SMGs first.
            static const auto Pairs=[]()
            {
                TArray<FIntPoint> Result;
                for (int32 Primary:{5,7,0,4,6,3,2})
                    for (int32 Pistol:{1,8})
                    {
                        Result.Emplace(Pistol,Primary);
                        Result.Emplace(Primary,Pistol);
                    }
                return Result;
            }();
            const int32 From=Pairs[Index].X,To=Pairs[Index].Y;
            const bool Local=!Server && !Victim;
            const bool FromPistol=Shipyard::IsPistol(From);
            const int32 TargetRounds=ShadyportFps::Magazine(To);
            static const int32 LagMs=[]{
                int32 Delay=0;
                FParse::Value(FCommandLine::Get(),TEXT("PktLag="),Delay);
                return Delay;
            }();
            static double RequestedAt=0.;
            static int32 TargetStock=0;
            // Measure actual packet gaps over the cases, excluding connection setup.
            const UNetConnection* Link=PC->GetNetConnection();
            if (!Link) return;
            static const int32 ReceivedAtStart=Link->InTotalPackets;
            static const int32 LostAtStart=Link->InTotalPacketsLost;
            const auto StockMarker=[&]()
            {
                return FString::Printf(TEXT("stock-%d-%d"),PC->FieldReserve(From),PC->FieldReserve(To));
            };
            static const bool Partial=FParse::Param(FCommandLine::Get(),TEXT("PartialReloadSwap"));
            const bool LossCheck=!Partial && FParse::Param(FCommandLine::Get(),TEXT("SwapLossCheck"));
            const bool Delayed=LossCheck && FParse::Param(FCommandLine::Get(),TEXT("DelayReloadSwaps"));
            const bool ByShell=ShadyportFps::LoadsByShell(From);
            static int32 PendingItem=0;
            static int32 KeptAtSwitch=0;
            constexpr bool EmptyOnly=false; // All weapons now support partial reloads, including the AWX.
            const int32 Retained=Partial ? ShadyportFps::Magazine(From)/2 : 0;
            const int32 Initial=Partial ? Retained : 1;
            const auto Fail=[&](const TCHAR* Why)
            {
                UE_LOG(LogTemp,Error,TEXT("SWAP_NET FAIL case=%d role=%s phase=%d reason=%s model=%d ammo=%d"),
                    Index,Role,Phase,Why,Gunner->DesignIndex(),Gunner->Ammo());
                Phase=5;
            };
            if (!Phase)
            {
                if (Server)
                {
                    if (!Has(TEXT("observer"))) return;
                    if (!PC->EquipTestZoneItem(Runner,To) || !PC->EquipTestZoneItem(Runner,From))
                        return Fail(TEXT("loadout"));
                    PC->RestockFieldAmmo();
                    Stock=Runner.Reserve();
                    TargetStock=PC->FieldReserve(To);
                    if (Stock<=0) return Fail(TEXT("reserve"));
                    Runner.Charge=FromPistol ? TargetRounds : Initial;
                    Runner.SpareCharge=FromPistol ? Initial : TargetRounds;
                    Runner.ForceNetUpdate();
                }
                Phase=1;
            }
            // After a hitch the client's estimate of server time can lead the actual draw clock.
            if (Phase==1 && Server && !Has(TEXT("equipped")))
            {
                if (Time<Runner.EquipUntil+.1 || Time<Runner.ServerReady || Runner.ReloadUntil) return;
                Signal(*StockMarker());
                Signal(TEXT("equipped"));
            }
            if (Phase==1 && Local)
            {
                if (!Has(TEXT("equipped")) || !Has(*StockMarker()) || Runner.DesignIndex()!=From || Runner.Ammo()!=Initial ||
                    !PC->FieldOwnsDesign(To) || Time<Runner.EquipUntil+.35 ||
                    Time<Runner.NextAttempt+.2 || Runner.ReloadUntil) return;
                Runner.bAutoReload=!Manual;
                Stock=PC->FieldReserve(From);
                TargetStock=PC->FieldReserve(To);
                if (Partial)
                {
                    Signal(TEXT("pressed-r"));
                    ReloadKey(IE_Pressed);
                    UE_LOG(LogTemp,Display,TEXT("SWAP_NET partial_key case=%d key=R loaded=%d"),Index,Runner.Ammo());
                }
                else Runner.StartFire();
                Since=Time;
                Phase=2;
                return;
            }
            if (EmptyOnly && Phase<=2)
            {
                if (!Has(TEXT("pressed-r"))) return;
                if (Gunner->ReloadUntil) return Fail(TEXT("unexpected partial AWX reload"));
                if (Local && Time-Since<1.5) return;
                Phase=8;
            }
            if (Manual && Local && Phase==2 && !Has(TEXT("pressed-r")))
            {
                Runner.StopFire();
                if (Runner.bAutoReload || Runner.ReloadUntil) return Fail(TEXT("unexpected auto reload"));
                if (Time-Since>5.) return Fail(TEXT("last shot"));
                if (Runner.Ammo()!=0 || Time-Since<.6) return;
                Signal(TEXT("pressed-r"));
                ReloadKey(IE_Pressed);
                UE_LOG(LogTemp,Display,TEXT("SWAP_NET manual case=%d auto=0 empty=1 key=R"),Index);
                return;
            }
            // A simulated proxy can miss the short-lived reload state under loss.
            if (LossCheck && Victim && Phase==1 && Gunner->DesignIndex()==To && Has(TEXT("requested")))
            {
                UE_LOG(LogTemp,Display,TEXT("SWAP_NET observer_missed_reload case=%d"),Index);
                End=Time;
                Phase=3;
            }
            if (Phase<=2)
            {
                if (Local && Time-Since>5.) return Fail(TEXT("no reload"));
                if (Gunner->DesignIndex()!=From || !Gunner->ReloadUntil) return;
                if ((Manual || Partial) && !Has(TEXT("pressed-r"))) return Fail(TEXT("reload before R"));
                End=Gunner->ReloadUntil;
                Since=Time;
                Phase=8;
            }
            if (Phase==8)
            {
                if (Local)
                {
                    // Allow for replication and the return trip of the shortcut request.
                    const double Duration=ShadyportFps::ReloadSeconds(From);
                    const double RoundTrip=FMath::Max(.002*LagMs,.001*PS->GetPingInMilliseconds());
                    const double Pause=LagMs>0 ? FMath::Max(0.,.5*Duration-RoundTrip-.06) : .4*Duration;
                    if ((Manual || Partial) && !EmptyOnly && Time-Since<Pause) return;
                    Runner.StopFire();
                    RequestedAt=FPlatformTime::Seconds();
                    if (LossCheck) Signal(TEXT("requested"));
                    const auto View=PC->FieldView();
                    for (const auto& Item:View.Hotbar)
                        if (Item.Cell==(FromPistol ? 0 : 1))
                        {
                            if (Delayed)
                            {
                                PendingItem=Item.Id;
                                Phase=17;
                                return;
                            }
                            else PC->SelectFieldItem(Item.Id);
                            break;
                        }
                }
                Phase=3;
                return;
            }
            // Hold the original shortcut until the server transfers the magazine or first shell.
            if (Phase==17)
            {
                if (!Has(TEXT("debited"))) return;
                PC->ServerFieldUse(PendingItem,End);
                Phase=3;
                return;
            }
            if (Phase==3)
            {
                if (Gunner->DesignIndex()!=To)
                {
                    if (Server && Delayed && Gunner->Ammo()>0 && !Has(TEXT("debited")))
                    {
                        if (Time<End || Gunner->Ammo()!=(ByShell ? 1 : ShadyportFps::Magazine(From)) ||
                            Gunner->Ammo()+PC->FieldReserve(From)!=Stock) return Fail(TEXT("unexpected debit"));
                        UE_LOG(LogTemp,Display,TEXT("SWAP_NET debited case=%d loaded=%d reserve=%d"),Index,Gunner->Ammo(),PC->FieldReserve(From));
                        Signal(TEXT("debited"));
                    }
                    if (EmptyOnly && Gunner->ReloadUntil) return Fail(TEXT("partial AWX reload"));
                    if (Server && !EmptyOnly && !LossCheck && Time>=End) Fail(TEXT("missed reload"));
                    if (Server && LossCheck && Time>End+6.) Fail(TEXT("switch not delivered"));
                    return;
                }
                // A replicated deadline can outlive the cycle under packet loss. Record the
                // first frame separately and require both clients to converge before proceeding.
                if (Delayed && !Server)
                {
                    static double PendingClear=-1.;
                    if (Gunner->ReloadUntil || Gunner->bReloadChain)
                    {
                        if (PendingClear<0.)
                        {
                            PendingClear=Time;
                            UE_LOG(LogTemp,Display,TEXT("SWAP_NET pending case=%d role=%s remaining=%.3f chain=%d"),Index,Role,Gunner->ReloadUntil-Time,int(Gunner->bReloadChain));
                        }
                        if (Time-PendingClear>1.) return Fail(TEXT("client reload persisted"));
                        return;
                    }
                    if (PendingClear>=0.)
                        UE_LOG(LogTemp,Display,TEXT("SWAP_NET cleared case=%d role=%s seconds=%.3f"),Index,Role,Time-PendingClear);
                    PendingClear=-1.;
                }
                if (Gunner->ReloadUntil || Gunner->bReloadChain || (Server && !LossCheck && ((!EmptyOnly && Time>=End) ||
                    PC->FieldReserve(From)!=Stock || Time>=Runner.EquipUntil))) return Fail(TEXT("cancel"));
                if (Server && LossCheck)
                {
                    KeptAtSwitch=FromPistol ? Runner.SpareCharge : Runner.Charge;
                    if (Delayed && (!Has(TEXT("debited")) || Time<=End || (ByShell ? KeptAtSwitch<1 : KeptAtSwitch!=0)))
                        return Fail(TEXT("delayed interruption"));
                    if (KeptAtSwitch+PC->FieldReserve(From)!=Stock) return Fail(TEXT("switch balance"));
                    const bool Late=KeptAtSwitch==ShadyportFps::Magazine(From);
                    UE_LOG(LogTemp,Display,TEXT("SWAP_NET delivery case=%d late=%d retained=%d first_cycle_left=%.3f"),
                        Index,int(Late),KeptAtSwitch,End-Time);
                }
                const double Progress=EmptyOnly ? 0. : 1.-(End-Time)/ShadyportFps::ReloadSeconds(From);
                if (!Server && LagMs>0)
                    UE_LOG(LogTemp,Display,TEXT("SWAP_NET latency case=%d role=%s ping_ms=%.1f switch_ms=%.1f"),
                        Index,Role,PS->GetPingInMilliseconds(),Local ? 1000.*(FPlatformTime::Seconds()-RequestedAt) : -1.);
                // The unloaded baseline targets the middle. Under lag the server must still
                // accept the request strictly inside the original reload interval.
                if (!LossCheck && !EmptyOnly && Server && !(Progress>0. && Progress<1.)) return Fail(TEXT("outside reload"));
                if (!LagMs && (Manual || Partial) && !EmptyOnly && Server && (Progress<.35 || Progress>.75)) return Fail(TEXT("outside mid-reload"));
                UE_LOG(LogTemp,Display,TEXT("SWAP_NET switch case=%d role=%s from=%s to=%s remaining=%.3f progress=%.3f"),
                    Index,Role,Shipyard::Designs[From].Name,Shipyard::Designs[To].Name,EmptyOnly ? 0. : End-Time,Progress);
                Phase=4;
            }
            if (Phase==4)
            {
                if (Server)
                {
                    if (Time<Runner.EquipUntil+.05 || Time<Runner.ServerReady) return;
                    Signal(TEXT("drawn-target"));
                }
                if (Local)
                {
                    if (!Has(TEXT("drawn-target")) || Time<Runner.EquipUntil+.15 || Time<Runner.NextAttempt+.15) return;
                    Runner.StartFire();
                    Since=Time;
                }
                Phase=6;
                return;
            }
            if (Phase==6)
            {
                if (Local)
                {
                    Runner.StopFire();
                    if (Time-Since>5.) return Fail(TEXT("no shot"));
                }
                if (!Victim && Gunner->Ammo()==TargetRounds) return;
                if (LossCheck)
                {
                    // Allow independent weapon and inventory updates to settle past the old deadline.
                    Since=Time;
                    Phase=16;
                    return;
                }
                if (Gunner->DesignIndex()!=To || (!Victim && (Gunner->Ammo()!=TargetRounds-1 ||
                    (FromPistol ? Gunner->SpareCharge : Gunner->Charge)!=Retained)) ||
                    (!Victim && (PC->FieldReserve(From)!=Stock || PC->FieldReserve(To)!=TargetStock))) return Fail(TEXT("ammo"));
                Signal(Role);
                Phase=7;
            }
            if (Phase==16)
            {
                if (Time-Since<2.5) return;
                if (Gunner->DesignIndex()!=To || Gunner->ReloadUntil) return Fail(TEXT("unstable switch"));
                if (!Victim)
                {
                    const int32 Kept=FromPistol ? Gunner->SpareCharge : Gunner->Charge;
                    const int32 Spare=PC->FieldReserve(From);
                    const int32 OtherSpare=PC->FieldReserve(To);
                    const int32 TotalBefore=Stock+Initial+TargetStock+TargetRounds;
                    const int32 TotalAfter=Spare+Kept+OtherSpare+Gunner->Ammo();
                    UE_LOG(LogTemp,Display,TEXT("SWAP_NET balance case=%d role=%s before=%d after=%d shots=2 kept=%d reserve=%d other=%d other_reserve=%d"),
                        Index,Role,TotalBefore,TotalAfter,Kept,Spare,Gunner->Ammo(),OtherSpare);
                    if (TotalBefore-TotalAfter!=2 || (Server && Kept!=KeptAtSwitch) || Kept+Spare!=Stock ||
                        Gunner->Ammo()!=TargetRounds-1 || OtherSpare!=TargetStock) return Fail(TEXT("loss balance"));
                }
                Signal(Server ? TEXT("server-full") : Victim ? TEXT("observer-full") : TEXT("owner-full"));
                Phase=11;
            }
            if (Phase==7)
            {
                if (!Has(TEXT("server")) || !Has(TEXT("attacker")) || !Has(TEXT("victim"))) return;
                if (Local)
                {
                    if (Time<Runner.NextAttempt+.2) return;
                    const auto View=PC->FieldView();
                    for (const auto& Item:View.Hotbar)
                        if (Item.Cell==(FromPistol ? 1 : 0)) { PC->SelectFieldItem(Item.Id); break; }
                }
                Since=Time;
                Phase=Partial ? 12 : 9;
            }
            if (Phase==12)
            {
                if (Time-Since>12.) return Fail(TEXT("partial return timeout"));
                if (Gunner->DesignIndex()!=From) return;
                if (Gunner->ReloadUntil || Gunner->bReloadChain || (Local && Runner.bAutoReload==Manual) ||
                    (!Victim && Gunner->Ammo()!=Retained) || (Server && PC->FieldReserve(From)!=Stock))
                    return Fail(TEXT("partial magazine changed"));
                if (Time-Gunner->EquipUntil<3.5) return;
                UE_LOG(LogTemp,Display,TEXT("SWAP_NET retained case=%d role=%s empty_only=%d before=%d after=%d stock=%d left=%d wait=%.3f"),
                    Index,Role,int(EmptyOnly),Retained,Victim ? -1 : Gunner->Ammo(),Server ? Stock : -1,
                    Server ? PC->FieldReserve(From) : -1,Time-Gunner->EquipUntil);
                if (Manual)
                {
                    if (Server || Victim) Signal(Server ? TEXT("server-retained") : TEXT("observer-retained"));
                    Phase=13;
                }
                else
                {
                    Signal(Server ? TEXT("server-full") : Victim ? TEXT("observer-full") : TEXT("owner-full"));
                    Phase=11;
                }
            }
            if (Phase==13)
            {
                if (!Has(TEXT("return-r")))
                {
                    if (Gunner->ReloadUntil || (!Victim && Gunner->Ammo()!=Retained) ||
                        (Server && PC->FieldReserve(From)!=Stock)) return Fail(TEXT("changed before second R"));
                    if (!Local || !Has(TEXT("server-retained")) || !Has(TEXT("observer-retained"))) return;
                    Signal(TEXT("return-r"));
                    ReloadKey(IE_Pressed);
                    UE_LOG(LogTemp,Display,TEXT("SWAP_NET partial_return_key case=%d key=R"),Index);
                }
                Since=Time;
                Phase=14;
            }
            if (Phase==14 || Phase==15)
            {
                if (Gunner->DesignIndex()!=From || (Local && Runner.bAutoReload)) return Fail(TEXT("return state"));
                if (Time-Since>7.) return Fail(TEXT("second R timeout"));
                if (EmptyOnly)
                {
                    // The AWX refuses both presses while it has rounds left.
                    if (Gunner->ReloadUntil) return Fail(TEXT("AWX accepted partial reload"));
                    if (Time-Since<3.5) return;
                }
                else if (Phase==14)
                {
                    if (!Gunner->ReloadUntil) return;
                    if (Gunner->ReloadUntil<=End || (!Victim && Gunner->Ammo()!=Retained))
                        return Fail(TEXT("invalid second reload"));
                    Phase=15;
                    return;
                }
                if (Gunner->ReloadUntil) return;
                const int32 Added=EmptyOnly ? 0 : ShadyportFps::LoadsByShell(From) ? 1 :
                    ShadyportFps::Magazine(From)-Retained;
                if ((!Victim && Gunner->Ammo()!=Retained+Added) || (Server && PC->FieldReserve(From)!=Stock-Added))
                    return Fail(TEXT("second R ammunition"));
                UE_LOG(LogTemp,Display,TEXT("SWAP_NET second_r case=%d role=%s model=%s empty_only=%d before=%d after=%d stock=%d left=%d"),
                    Index,Role,Shipyard::Designs[From].Name,int(EmptyOnly),Retained,Victim ? -1 : Gunner->Ammo(),
                    Server ? Stock : -1,Server ? PC->FieldReserve(From) : -1);
                Signal(Server ? TEXT("server-full") : Victim ? TEXT("observer-full") : TEXT("owner-full"));
                Phase=11;
            }
            if (Phase==9)
            {
                if (Time-Since>12.) return Fail(TEXT("return timeout"));
                if (Gunner->DesignIndex()!=From) return;
                if (Local && Runner.bAutoReload==Manual) return Fail(TEXT("settings changed"));
                if ((!Victim && Gunner->Ammo()!=0) || (Server && PC->FieldReserve(From)!=Stock))
                    return Fail(TEXT("ammo before restart"));
                // Wait longer than even the full six-shell chain, then inject R on the owner only.
                const double DrawAge=Time-Gunner->EquipUntil;
                if (Manual && !Has(TEXT("return-r")))
                {
                    if (Gunner->ReloadUntil) return Fail(TEXT("unrequested reload on return"));
                    if (DrawAge<3.5) return;
                    if (Server || Victim)
                    {
                        const TCHAR* Ready=Server ? TEXT("server-empty") : TEXT("observer-empty");
                        if (!Has(Ready)) Signal(Ready);
                        return;
                    }
                    if (!Has(TEXT("server-empty")) || !Has(TEXT("observer-empty"))) return;
                    Signal(TEXT("return-r"));
                    ReloadKey(IE_Pressed);
                    UE_LOG(LogTemp,Display,TEXT("SWAP_NET return_key case=%d key=R wait=%.3f"),Index,DrawAge);
                    return;
                }
                if (!Gunner->ReloadUntil) return;
                if (Gunner->ReloadUntil<=End || (Server && DrawAge<(Manual ? 3.5 : 0.)))
                    return Fail(TEXT("invalid reload timing"));
                UE_LOG(LogTemp,Display,TEXT("SWAP_NET restart case=%d role=%s auto=%d model=%s after_draw=%.3f"),
                    Index,Role,int(!Manual),Shipyard::Designs[From].Name,DrawAge);
                Since=Time;
                Phase=10;
            }
            if (Phase==10)
            {
                if (Time-Since>8.) return Fail(TEXT("reload completion timeout"));
                if (Gunner->ReloadUntil) return;
                const int32 Full=ShadyportFps::Magazine(From);
                // Owner-only inventory and magazine updates travel on different actor channels.
                if (Local && PC->FieldReserve(From)!=Stock-Full) return;
                if (Gunner->DesignIndex()!=From || (!Victim && Gunner->Ammo()!=Full) ||
                    (Server && PC->FieldReserve(From)!=Stock-Full)) return Fail(TEXT("return ammo"));
                if (!Victim)
                {
                    const int32 Other=FromPistol ? Gunner->Charge : Gunner->SpareCharge;
                    const int32 BeforeTotal=Stock+Initial+TargetStock+TargetRounds;
                    const int32 AfterTotal=PC->FieldReserve(From)+Gunner->Ammo()+PC->FieldReserve(To)+Other;
                    if (Other!=TargetRounds-1 || PC->FieldReserve(To)!=TargetStock || BeforeTotal-AfterTotal!=2)
                        return Fail(TEXT("two-shot balance"));
                    UE_LOG(LogTemp,Display,TEXT("SWAP_NET balance case=%d role=%s before=%d after=%d shots=2"),
                        Index,Role,BeforeTotal,AfterTotal);
                }
                UE_LOG(LogTemp,Display,TEXT("SWAP_NET full case=%d role=%s loaded=%d stock=%d left=%d"),
                    Index,Role,Victim ? -1 : Gunner->Ammo(),Server ? Stock : -1,Server ? PC->FieldReserve(From) : -1);
                Signal(Server ? TEXT("server-full") : Victim ? TEXT("observer-full") : TEXT("owner-full"));
                Phase=11;
            }
            if (!Has(TEXT("server-full")) || !Has(TEXT("observer-full")) || !Has(TEXT("owner-full"))) return;
            if (++Index==Pairs.Num())
            {
                UE_LOG(LogTemp,Display,TEXT("SWAP_NET packets role=%s received=%d lost=%d"),Role,
                    Link->InTotalPackets-ReceivedAtStart,Link->InTotalPacketsLost-LostAtStart);
                UE_LOG(LogTemp,Display,TEXT("SWAP_NET PASS role=%s pairs=%d"),Role,Index);
                Phase=5;
            }
            else
            {
                Phase=0;
                if (Victim) { Signal(TEXT("observer")); Phase=1; }
            }
            return;
        }
        static bool FirstPress=false;
        if (!Phase && Server)
        {
            if (!Has(TEXT("observer")) || !PC->EquipTestZoneItem(Runner,5)) return;
            PC->RestockFieldAmmo();
            Stock=Runner.Reserve();
            Runner.Charge=3;
            Runner.SpareCharge=8;
            Runner.ForceNetUpdate();
            UE_LOG(LogTemp,Display,TEXT("SWAP_NET setup reserve=%d"),Stock);
            Phase=1;
        }
        if (!Phase)
        {
            if (Runner.DesignIndex()!=5 || Runner.Charge!=3 || !PC->FieldReady() || Time<Runner.EquipUntil+.25) return;
            Runner.bAutoReload=!Manual;
            Runner.StartFire();
            Phase=1;
        }
        if (Phase==1)
        {
            if (Manual && !Server && !Victim && !FirstPress && Runner.Charge==0)
            {
                Runner.StopFire();
                FirstPress=true;
                ReloadKey(IE_Pressed);
            }
            if (Gunner->DesignIndex()!=5 || Gunner->ReloadUntil<=Time) return;
            End=Gunner->ReloadUntil;
            UE_LOG(LogTemp,Display,TEXT("SWAP_NET reload role=%s remaining=%.3f"),Role,End-Time);
            if (!Server && !Victim) Runner.StopFire();
            Since=Time;
            Phase=2;
        }
        if (Phase==2 && !Server && !Victim && Time-Since>.25)
        {
            const auto View=PC->FieldView();
            for (const auto& Item:View.Hotbar)
                if (Item.Cell==1) { PC->SelectFieldItem(Item.Id); break; }
            Phase=3;
        }
        if (Phase<=3 && Gunner->DesignIndex()==1 && !Gunner->ReloadUntil)
        {
            const bool Valid=Time<End && Gunner->EquipUntil>Time && (Victim || Gunner->Charge==0);
            UE_LOG(LogTemp,Display,TEXT("SWAP_NET %s role=%s remaining=%.3f draw=%.3f"),
                Valid ? TEXT("switch") : TEXT("FAIL"),Role,End-Time,Gunner->EquipUntil-Time);
            Phase=Valid ? 4 : 5;
            return;
        }
        if (Phase==6)
        {
            if (!Server && !Victim)
            {
                if (!Has(TEXT("server-ready")) || !Has(TEXT("observer-ready"))) return;
                // Return with the primary shortcut, without requesting a reload.
                const auto View=PC->FieldView();
                for (const auto& Item:View.Hotbar)
                    if (Item.Cell==0) { PC->SelectFieldItem(Item.Id); break; }
            }
            Phase=Manual ? 9 : 7;
        }
        if (Phase==9)
        {
            if (Gunner->DesignIndex()!=5) return;
            if (Gunner->ReloadUntil || (!Victim && Gunner->Charge!=0) ||
                (Server && PC->FieldReserve(5)!=Stock) || (!Server && !Victim && Runner.bAutoReload))
            {
                UE_LOG(LogTemp,Error,TEXT("SWAP_NET FAIL unexpected reload role=%s"),Role);
                Phase=5;
                return;
            }
            if (Time-Gunner->EquipUntil<2.) return;
            if (Server || Victim) Signal(Server ? TEXT("server-empty") : TEXT("observer-empty"));
            else
            {
                if (!Has(TEXT("server-empty")) || !Has(TEXT("observer-empty"))) return;
                Signal(TEXT("pressed-r"));
                ReloadKey(IE_Pressed);
            }
            UE_LOG(LogTemp,Display,TEXT("SWAP_NET empty role=%s wait=%.3f pressed_r=%d"),Role,
                Time-Gunner->EquipUntil,int(!Server && !Victim));
            Phase=7;
            return;
        }
        if (Phase==7)
        {
            if (Gunner->DesignIndex()!=5 || !Gunner->ReloadUntil) return;
            const bool Fresh=(!Manual || Has(TEXT("pressed-r"))) && Gunner->ReloadUntil>End && (Victim || Gunner->Charge==0) &&
                (!Server || (Time>=Gunner->EquipUntil && PC->FieldReserve(5)==Stock));
            UE_LOG(LogTemp,Display,TEXT("SWAP_NET %s role=%s after_draw=%.3f remaining=%.3f"),
                Fresh ? (Manual ? TEXT("manual_restart") : TEXT("auto_restart")) : TEXT("FAIL"),Role,Time-Gunner->EquipUntil,Gunner->ReloadUntil-Time);
            Phase=Fresh ? 8 : 5;
            return;
        }
        if (Phase==8)
        {
            if (Gunner->ReloadUntil) return;
            const int32 Rounds=Gunner->Capacity();
            const bool Full=Gunner->DesignIndex()==5 && (Victim || (Gunner->Charge==Rounds && Gunner->SpareCharge==7)) &&
                (!Server || PC->FieldReserve(5)==Stock-Rounds);
            UE_LOG(LogTemp,Display,TEXT("SWAP_NET %s role=%s primary=%d pistol=%d reserve=%d"),
                Full ? TEXT("PASS") : TEXT("FAIL"),Role,Victim ? -1 : Gunner->Charge,
                Victim ? -1 : Gunner->SpareCharge,Server ? PC->FieldReserve(5) : -1);
            Phase=5;
            return;
        }
        if (Phase!=4 || Time<Gunner->EquipUntil+.08) return;
        if (!Server && !Victim && Runner.SpareCharge==8 && !Has(TEXT("trigger")))
        {
            Runner.StartFire();
            Signal(TEXT("trigger"));
        }
        if (Time<End+.3 || (!Victim && Gunner->SpareCharge!=7)) return;
        if (!Server && !Victim) Runner.StopFire();
        const bool Ok=Gunner->DesignIndex()==1 && !Gunner->ReloadUntil && (Victim || !Gunner->Charge) &&
            (!Server || (Stock>0 && PC->FieldReserve(5)==Stock));
        UE_LOG(LogTemp,Display,TEXT("SWAP_NET %s role=%s primary=%d pistol=%d"),Ok ? TEXT("pistol") : TEXT("FAIL"),
            Role,Victim ? -1 : Gunner->Charge,Victim ? -1 : Gunner->SpareCharge);
        if (Ok && (Server || Victim)) Signal(Server ? TEXT("server-ready") : TEXT("observer-ready"));
        Phase=Ok ? 6 : 5;
        return;
    }
    if (Phase && Now-Since>12.)
    {
        if (Server) UE_LOG(LogTemp,Error,TEXT("SHADYPORT_NET timeout ammo=%d ready=%.3f shield=%.3f"),
            Runner.Ammo(),Runner.ServerReady,Runner.ShieldUntil);
        UE_LOG(LogTemp,Error,TEXT("SHADYPORT_NET FAIL role=%s case=%d phase=%d hp=%d model=%d display=%d pos=%s"),
            Role,Index,Phase,Runner.HP,Runner.DesignIndex(),Displayed,*Runner.GetActorLocation().ToString());
        Index=-1;
        return;
    }
    const FVector Origin(-12000,-11500,5000);
    const bool Blocked=C.Wall || C.Range==82;
    static TWeakObjectPtr<UBoxComponent> Wall;
    if (C.Wall && !Wall.IsValid())
    {
        auto* Box=NewObject<UBoxComponent>(World->GetWorldSettings());
        Box->InitBoxExtent(FVector(3,120,160));
        Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        Box->SetCollisionResponseToAllChannels(ECR_Block);
        Box->SetWorldLocation(Origin+FVector(49,0,0));
        Box->RegisterComponent();
        Wall=Box;
    }
    if (!C.Wall && Wall.IsValid()) Wall->DestroyComponent();
    const double Side[]={0,0,-15,15,0}, Height[]={74,0,0,0,-45};
    const FRotator Look(C.Pitch,0,0);
    // Player RPCs always use the standing right shoulder. Keep the 82 cm
    // obstruction on the chest axis, not on the offset camera ray.
    const FVector Lens=Origin+FVector(0,0,68)+Look.RotateVector(FVector(-195,62,12));
    const FVector End=C.Range==82 ? Origin+FVector(82,0,-6) :
        C.Range ? Lens+Look.Vector()*(C.Range+195)+FVector(0,C.Lateral,-74) :
        Lens+FVector((C.Close ? 100 : 1700)+195,Side[C.Zone],-Height[C.Zone]);
    if (Server)
    {
        AShadyportCharacter* Target=nullptr;
        for (TActorIterator<AShadyportCharacter> It(World);It;++It)
            if (It->GetController() && !It->IsBot() && It->East()) { Target=*It; break; }
        if (!Target) return;
        if (!Phase)
        {
            if (Target->Out() || Target->Downed())
            {
                Target->StartLife(End,FRotator::ZeroRotator);
                // Movement is disabled between cases, so the crawling capsule has to be stood up directly.
                Target->GetCharacterMovement()->UnCrouch(false);
                return;
            }
            if (Target->bRagdoll) return;
            for (auto* P : {&Runner,Target})
            {
                P->GetCharacterMovement()->StopMovementImmediately();
                P->GetCharacterMovement()->DisableMovement();
                P->GetController()->SetControlRotation(FRotator::ZeroRotator);
                P->SetActorLocationAndRotation(P==Target ? End : Origin,FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
                P->ShieldUntil=0;
                P->ForceNetUpdate();
            }
            auto* Controller=Cast<AShadyportPlayerController>(Runner.GetController());
            if (!Controller || !Controller->EquipTestZoneItem(Runner,C.Model))
            {
                UE_LOG(LogTemp,Error,TEXT("SHADYPORT_NET FAIL inventory case=%d"),Index);
                return;
            }
            Target->Armor=Vest;
            Runner.bCompact=Shipyard::IsPistol(C.Model);
            Runner.PrimaryDesign=Runner.bCompact ? 0 : C.Model;
            if (Runner.bCompact) Runner.SidearmDesign=C.Model;
            Runner.Charge=Runner.SpareCharge=Runner.Capacity();
            Runner.ReloadUntil=Runner.EquipUntil=Runner.ServerReady=0;
            Target->HP=C.Life;
            if (C.Shield) Target->ShieldUntil=Target->Clock()+15;
            Before=Target->HP+Target->Armor;
            Since=Now;
            Phase=1;
            return;
        }
        if (!Has(TEXT("setup")))
        {
            // The server refuses a shot until the new weapon has been drawn.
            if (Runner.DrawClock.Remaining(C.Model)>0. || Runner.Clock()<Runner.EquipUntil) return;
            // The hit volumes follow the body, so a revived victim has to finish getting up.
            if (CastChecked<UShadyportBodyMesh>(Target->GetMesh())->IsRising(Target->Clock())) return;
            Signal(TEXT("setup"));
        }
        if (VestCases() && Phase==1 && Has(TEXT("sent")))
        {
            const FVector Contact=Target->GetActorLocation();
            Runner.HitRunner(Target,MakeArrayView(&Contact,1),C.Zone==0 ? 1 : 0);
            Phase=2;
        }
        if (!Has(TEXT("seen")) || !Has(TEXT("drawn"))) return;
        const int Loss=Before-Target->HP-Target->Armor;
        if (Blocked && Runner.Ammo()!=Runner.Capacity()-1)
            UE_LOG(LogTemp,Error,TEXT("SHADYPORT_NET FAIL server clearance case=%d"),Index);
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_NET %s role=server case=%d value=%d model=%d zone=%d"),
            Loss==C.Loss ? TEXT("OK") : TEXT("FAIL"),Index,Loss,C.Model,C.Zone);
        Signal(TEXT("next"));
    }
    else
    {
        Runner.GetController()->SetControlRotation(FRotator::ZeroRotator);
        if (!Phase)
        {
            if (!Has(TEXT("setup"))) return;
            Since=Now;
            Phase=1;
        }
        if (Phase==1)
        {
            if (!Runner.OnFootNow() || !Runner.GetActorLocation().Equals(Victim ? End : Origin,2.)) return;
            // After teleport, allow the skeletal pose and both clients to settle.
            if (Now-Since<.35) return;
            if (Victim)
            {
                if (Runner.HP!=C.Life || Runner.Armor!=Vest) return;
                Before=Runner.HP+Runner.Armor;
                Signal(TEXT("ready"));
            }
            else
            {
                if (Runner.DesignIndex()!=C.Model || !Has(TEXT("ready"))) return;
                PreviousHit=Runner.Feedback.HitAt;
                StartFrame=GFrameCounter;
                if (!VestCases()) Runner.ServerViewAttempt(Look,0,127);
                Signal(TEXT("sent"));
            }
            Since=Now;
            Phase=2;
            return;
        }
        if (Phase==2)
        {
            if (!Has(TEXT("sent"))) { Since=Now; return; }
            // Beside an obstacle, wait for the shot hold to end: the weapon must rest up, never folded down.
            if ((!C.Loss || Blocked) && Now-Since<1.3) return;
            if (C.Loss && (Victim ? Runner.HP+Runner.Armor==Before : Runner.Feedback.HitAt==PreviousHit || DigitFrame<=StartFrame || DrawnHit!=Runner.Feedback.HitAt)) return;
            const int Value=Victim ? Before-Runner.HP-Runner.Armor : Runner.Feedback.HitAt==PreviousHit ? 0 : Displayed;
            if (Blocked)
            {
                static int StableFrames=0;
                bool Upright=false;
                for (TActorIterator<AShadyportCharacter> It(World);It;++It)
                {
                    if (It->East() || It->IsBot()) continue;
                    const double Up=It->OuterProp->GetForwardVector().Z;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_REST role=%s up=%.2f mesh=%s socket=%s grip=%s local=%s world=%s sim=%d foot=%d"),
                        Role,Up,*It->GetMesh()->GetComponentRotation().ToString(),
                        *It->OuterProp->GetAttachSocketName().ToString(),
                        *It->GetMesh()->GetSocketRotation(TEXT("HandGrip_R")).ToString(),
                        *It->OuterProp->GetRelativeRotation().ToString(),*It->OuterProp->GetComponentRotation().ToString(),
                        int(It->GetMesh()->IsSimulatingPhysics()),int(It->OnFootNow()));
                    Upright=Up>-.45;
                }
                // Keep the original deadline and require the next two frames to agree.
                if (Upright && (Victim || Runner.Ammo()==Runner.Capacity()-1) && ++StableFrames<3) return;
                StableFrames=0;
                if (!Upright || (!Victim && Runner.Ammo()!=Runner.Capacity()-1))
                    UE_LOG(LogTemp,Error,TEXT("SHADYPORT_NET FAIL client clearance case=%d role=%s"),Index,Role);
            }
            const int Absorbed=FMath::Min(Vest,C.Loss);
            const bool VestOK=!VestCases() || (Victim ? Runner.Armor==Vest-Absorbed :
                DisplayedArmor==Absorbed && Runner.Feedback.ArmorDamage==Absorbed && Runner.bHeadMarker==(C.Zone==0));
            const bool Ok=VestOK && Value==C.Loss && (Victim || !C.Loss || Runner.Feedback.Damage==Value);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_NET %s role=%s case=%d value=%d before=%d hp=%d"),
                Ok ? TEXT("OK") : TEXT("FAIL"),Role,Index,Value,Before,Runner.HP);
            Signal(Victim ? TEXT("seen") : TEXT("drawn"));
            Phase=3;
        }
        if (!Has(TEXT("next"))) return;
    }
    Phase=0;
    if (++Index==Cases.Num()) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_NET DONE role=%s count=%d"),Role,Index);
}
#endif
