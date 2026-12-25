#include "ShadyportDamageNet.h"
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
