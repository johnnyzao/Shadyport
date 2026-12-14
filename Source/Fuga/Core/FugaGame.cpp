#include "FugaGame.h"
#include "FugaHomeMode.h"
#include "FugaCity.h"
#include "FugaBahia.h"
#include "FugaScenery.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "FugaBahiaTest.h"
#include "FugaPort.h"
#include "FugaBlock.h"
#include "FugaBlockScene.h"
#include "FugaConnection.h"
#include "FugaCar.h"
#include "FugaSfx.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "FugaShapes.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/CapsuleComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"
#include "Engine/TargetPoint.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace
{
    void FinishShape(UStaticMeshComponent* Shape, const TCHAR* Name)
    {
        Shape->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
        const FString Path = FString::Printf(TEXT("/Game/Fuga/Art/Palette/M_%s.M_%s"),Name,Name);
        if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *Path))
            Shape->SetMaterial(0,Material);
    }

    int32 RunnerId(const APawn* Runner)
    {
        if (const auto* Bot=Cast<AFugaCharacter>(Runner); Bot && Bot->IsBot()) return 10000+Bot->BotNumber;
        const auto* PS = Runner ? Runner->GetPlayerState() : nullptr;
        return PS ? PS->GetPlayerId() : -1;
    }
}

void AFugaPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AFugaPlayerState,Profile);
    DOREPLIFETIME(AFugaPlayerState,MarketPack);
    DOREPLIFETIME(AFugaPlayerState,bWanted);
    DOREPLIFETIME(AFugaPlayerState,bEast);
    DOREPLIFETIME(AFugaPlayerState,Seat);
    DOREPLIFETIME(AFugaPlayerState,Knockouts);
    DOREPLIFETIME(AFugaPlayerState,bReturning);
}

FFugaRoster AFugaGameState::Roster() const
{
    FFugaRoster Result;
    for (const APlayerState* Entry : PlayerArray)
    {
        const auto* PS=Cast<AFugaPlayerState>(Entry);
        if (!IsValid(PS) || PS->Seat<0 || PS->Seat>=FugaTeams::Capacity) continue;
        auto& Occupant=Result.Players[PS->Seat];
        // A replacement may replicate just before the old PlayerState disappears.
        if (!Occupant) ++Result.Humans;
        if (!Occupant || PS->GetPlayerId()>Occupant->GetPlayerId()) Occupant=PS;
        Result.Occupied |= 1u<<PS->Seat;
    }
    return Result;
}

void AFugaGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AFugaGameState,bCity);
    DOREPLIFETIME(AFugaGameState,bSealBroken);
    DOREPLIFETIME(AFugaGameState,Carrier);
    DOREPLIFETIME(AFugaGameState,Revision);
    DOREPLIFETIME(AFugaGameState,Courier);
    DOREPLIFETIME(AFugaGameState,Cargo);
    DOREPLIFETIME(AFugaGameState,bLocked);
    DOREPLIFETIME(AFugaGameState,bFlying);
    DOREPLIFETIME(AFugaGameState,BagYaw);
    DOREPLIFETIME(AFugaGameState,BotCount);
    DOREPLIFETIME(AFugaGameState,Beacon);
    DOREPLIFETIME(AFugaGameState,BeaconTime);
    DOREPLIFETIME(AFugaGameState,Bag);
    DOREPLIFETIME(AFugaGameState,Pier);
    DOREPLIFETIME(AFugaGameState,StartSeconds);
    DOREPLIFETIME(AFugaGameState,HoldStart);
    DOREPLIFETIME(AFugaGameState,Outcome);
}

int32 AFugaGameState::Elapsed() const
{
    return StartSeconds < 0 ? 0 :
        static_cast<int32>((GetServerWorldTimeSeconds()-StartSeconds)*1000.0);
}

UStaticMeshComponent* FugaShapes::BagModel(AActor* Owner,FVector Bag)
{
    auto* CaseVisual = NewObject<UStaticMeshComponent>(Owner);
    CaseVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Fuga/Art/Mare/SM_MareBag.SM_MareBag")))
    {
        CaseVisual->SetStaticMesh(Mesh);
        CaseVisual->SetWorldLocation(Bag);
        CaseVisual->RegisterComponent();
        return CaseVisual;
    }
    FinishShape(CaseVisual,TEXT("bag"));
    CaseVisual->SetWorldScale3D(FVector(.32,.68,.46));
    CaseVisual->SetWorldLocation(Bag);
    CaseVisual->RegisterComponent();
    FugaShapes::Detail(CaseVisual,FVector(0,0,26),FVector(8,24,7),TEXT("slate"));
    for (int32 Side : {-1,1})
        FugaShapes::Detail(CaseVisual,FVector(0,Side*22,0),FVector(34,5,47),TEXT("slate"));
    return CaseVisual;
}

UStaticMeshComponent* FugaShapes::SafeModel(AActor* Owner,FVector Position)
{
    auto* Safe=NewObject<UStaticMeshComponent>(Owner);
    Safe->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FinishShape(Safe,TEXT("steel"));
    if (auto* Rounded=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Fuga/Art/Barro/SM_Bevel.SM_Bevel")))
        Safe->SetStaticMesh(Rounded);
    Safe->SetWorldScale3D(FVector(.88,1.35,1.26));
    Safe->SetWorldLocation(Position);
    Safe->RegisterComponent();
    FugaShapes::Detail(Safe,FVector(-45,0,0),FVector(5,119,108),TEXT("rubber"));
    FugaShapes::Detail(Safe,FVector(-49,0,0),FVector(4,105,95),TEXT("slate"));
    FugaShapes::Detail(Safe,FVector(-53,0,29),FVector(5,91,5),TEXT("bag"));
    FugaShapes::Detail(Safe,FVector(-54,23,-7),FVector(7,28,33),TEXT("steel"));
    for (int32 I=0;I<3;++I)
    {
        FugaShapes::Detail(Safe,FVector(-59,23,-15+I*8),FVector(3,18,3),TEXT("cyan"));
        FugaShapes::Detail(Safe,FVector(-48,-54,-35+I*35),FVector(11,14,15),TEXT("paving"));
    }
    FugaShapes::Detail(Safe,FVector(-59,-18,-8),FVector(10,9,38),TEXT("foam"));
    return Safe;
}

void AFugaGameState::BeginPlay()
{
    Super::BeginPlay();
    if (GetWorld()->GetAuthGameMode<AFugaHomeMode>()) return;
    if (Block) FugaBlockScene::Build(GetWorld(),FFugaBlock::Origin,Block->Shop.bLab);
    else if (bCity)
    {
        FugaPort::Build(GetWorld());
        // The original district's painted horizon overlaps the playable Porto bank.
        // Leave the actual Foz scenery and all collidable geometry intact.
        for (TActorIterator<AFugaScenery> It(GetWorld());It;++It)
        {
            if (!It->ActorHasTag("FugaGenerated") || It->ActorHasTag("FozWorld") || It->GetActorEnableCollision()) continue;
            auto* Instances=It->Pieces.Get();
            TArray<int32> Backdrop;
            for (int32 I=Instances->GetInstanceCount()-1;I>=0;--I)
            {
                FTransform T;
                if (Instances->GetInstanceTransform(I,T,true) && T.GetLocation().Y>19000.) Backdrop.Add(I);
            }
            if (!Backdrop.IsEmpty()) Instances->RemoveInstances(Backdrop,true);
        }
    }
    if (GetNetMode()==NM_DedicatedServer) return;
    SetActorHiddenInGame(false);
    SetNetUpdateFrequency(50);
    if (FApp::CanEverRender()) PrepareEffects();
    if (FugaSfx::CanPlay(GetWorld()))
    {
        for (const TCHAR* Name : {TEXT("Siren"),TEXT("Horn")})
            RoundSounds.Add(FugaSfx::Load(Name));
        for (const TCHAR* Name : {TEXT("SFX_CaseThrow"),TEXT("SFX_CaseCatch"),TEXT("SFX_CaseBounce")})
            CaseSounds.Add(FugaSfx::Load(Name));
        if (auto* Waves=FugaSfx::Load(TEXT("SFX_Harbour")))
        {
            HarbourAudio=UGameplayStatics::SpawnSound2D(this,Waves,.045f);
            if (HarbourAudio)
            {
                GetWorldTimerManager().SetTimer(HarbourTimer,FTimerDelegate::CreateWeakLambda(this,[this](){
                    const auto* PC=GetWorld()->GetFirstPlayerController();
                    if (!HarbourAudio || !PC || !PC->IsLocalController()) return;
                    FVector Listener;
                    FRotator Rotation;
                    PC->GetPlayerViewPoint(Listener,Rotation);
                    const float Near=FMath::Clamp(1.f-float(FVector::Dist2D(Listener,Pier))/12000.f,0.f,1.f);
                    HarbourAudio->SetVolumeMultiplier(FMath::Lerp(.045f,.22f,Near));
                }),.5f,true);
            }
        }
    }
    if (Block && Block->Shop.bLab) return;
    CaseVisual=FugaShapes::BagModel(this,Bag);
    auto* Safe=FugaShapes::SafeModel(this,Block ? FFugaBlock::Vault : FugaCity::Vault);
    UStaticMeshComponent* Seal=nullptr;
    if (bCity)
    {
        Seal=FugaShapes::Detail(Safe,{-67,0,0},{9,147,21},TEXT("coral"));
        FugaShapes::Detail(Seal,{-6,0,0},{5,25,26},TEXT("bag"));
        const auto Station=[this](FVector At,const TCHAR* Color)
        {
            auto* Box=NewObject<UStaticMeshComponent>(this);
            FinishShape(Box,Color);
            Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Box->SetWorldLocation(At-FVector(0,0,42));
            Box->SetWorldScale3D(FVector(.66,.93,1.04));
            Box->RegisterComponent();
            FugaShapes::Detail(Box,{0,0,53},{70,96,7},TEXT("slate"));
            FugaShapes::Detail(Box,{0,0,60},{27,43,6},TEXT("foam"));
            FugaShapes::Detail(Box,{0,0,64},{26,9,3},Color);
        };
        if (Block) Station(FFugaBlock::Card,TEXT("bag"));
        Station(Block ? FFugaBlock::Dispatch : FugaCity::Dispatch,TEXT("mint"));
        Station(Block ? FFugaBlock::Depot : FugaCity::Depot,TEXT("mint"));
    }
    if (bCity && !Block)
    {
        Safe->SetVisibility(false,true);
        CaseVisual->SetVisibility(false,true);
        return;
    }
    GetWorldTimerManager().SetTimer(VisualTimer, FTimerDelegate::CreateWeakLambda(this,[this,Safe,Seal](){
        FVector Location=Bag;
        const bool bHorn=!bCity && Elapsed()>=FugaRules::Round::Limit-10000;
        const int32 Sound=bLastLocked && !bLocked ? 0 : !bLastHorn && bHorn ? 1 : -1;
        bLastLocked=bLocked;
        bLastHorn=bHorn;
        if (RoundSounds.IsValidIndex(Sound) && RoundSounds[Sound])
            UGameplayStatics::PlaySound2D(this,RoundSounds[Sound],.66f);
        bool bShow=true;
        if (Courier)
        {
            Location=Courier->GetActorLocation()+Courier->GetActorRightVector()*50
                +Courier->GetActorForwardVector()*25-FVector(0,0,27);
            bShow=Courier->IsBot() || !Courier->IsLocallyControlled();
        }
        else if (Cargo) Location=Cargo->Boot();
        if (Safe->IsVisible()!=(bLocked && !Outcome)) Safe->SetVisibility(bLocked && !Outcome,true);
        if (Seal && Seal->IsVisible()!=(bLocked && !bSealBroken)) Seal->SetVisibility(bLocked && !bSealBroken,true);
        const bool Visible=bShow && !Cargo && !bLocked && !Outcome;
        if (CaseVisual->IsVisible()!=Visible) CaseVisual->SetVisibility(Visible,true);
        if (!Visible) return;
        CaseVisual->SetWorldLocationAndRotation(Location,FRotator(0,BagYaw,0));
    }),.016f,true);
}

void AFugaGameState::CaseSound_Implementation(uint8 Cue,FVector_NetQuantize At)
{
    if (!CaseSounds.IsValidIndex(Cue) || !CaseSounds[Cue]) return;
    const auto* PC=GetWorld()->GetFirstPlayerController();
    if (!PC || !PC->IsLocalController()) return;
    const auto* Runner=Cast<AFugaCharacter>(PC->GetPawn());
    if (Cue==FugaSfx::Catch && Runner && !Runner->bConfirmSound) return;
    FVector Listener;
    FRotator Rotation;
    PC->GetPlayerViewPoint(Listener,Rotation);
    const float Distance=float(FVector::Dist(Listener,At));
    const float Gain=.75f*FMath::Clamp((4200.f-Distance)/3200.f,0.f,1.f);
    if (Gain>.01f) UGameplayStatics::PlaySoundAtLocation(this,CaseSounds[Cue],At,Gain);
}

AFugaPlate::AFugaPlate()
{
    bReplicates = true;
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Anchor")));
    Board = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plate"));
    Board->SetupAttachment(GetRootComponent());
    Hinge=CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
    Hinge->SetupAttachment(GetRootComponent());
    Hinge->SetRelativeLocation(FVector(0,0,-68));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> RoundMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    Disc=RoundMesh.Object;
}

void AFugaPlate::BeginPlay()
{
    Super::BeginPlay();
    FinishShape(Board,TEXT("slate"));
    Board->SetWorldScale3D(FVector(.14,1.05,1.35));
    Board->SetVisibility(false);
    Board->SetCastShadow(false);
    // Keep the server hit volume independent of the local hinge animation.
    auto Part=[&](USceneComponent* Parent,FVector Loc,FVector Size,const TCHAR* Color,bool Round=false)
    {
        auto* C=NewObject<UStaticMeshComponent>(this);
        C->SetupAttachment(Parent);
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        FinishShape(C,Color);
        if (Round) { C->SetStaticMesh(Disc); C->SetRelativeRotation(FRotator(90,0,0)); }
        C->SetRelativeLocation(Loc);
        C->SetRelativeScale3D(Size/100.);
        C->SetCastShadow(!Round);
        C->RegisterComponent();
        return C;
    };
    Part(Hinge,{0,0,68},{12,105,135},TEXT("rubber"));
    Part(Hinge,{-6.5,0,68},{2,96,124},TEXT("steel"));
    Part(Hinge,{-8,0,68},{2,89,116},TEXT("slate"));
    for (int32 Sign : {-1,1})
    {
        Part(Hinge,{-9,Sign*49.,75},{3,5,96},TEXT("coral"));
        Part(Hinge,{-9,Sign*38.,16},{3,10,5},TEXT("foam"));
        Part(GetRootComponent(),{0,Sign*55.,-68},{18,13,16},TEXT("steel"));
    }
    const TCHAR* Rings[]={TEXT("foam"),TEXT("red"),TEXT("rubber"),TEXT("coral"),TEXT("foam"),TEXT("red"),TEXT("light")};
    const double Sizes[]={86,78,62,54,39,30,13};
    for (int32 I=0;I<7;++I)
        Part(Hinge,{-10.-I*.8,0,77},{Sizes[I],Sizes[I],1.2},Rings[I],true);
    for (int32 I=0;I<3;++I)
        Lamps.Add(Part(Hinge,{-11,(I-1)*21.,18},{3,16,7},TEXT("cyan")));
    Part(GetRootComponent(),{0,0,-72},{21,114,10},TEXT("rubber"));
    Part(GetRootComponent(),{-11,0,-72},{2,89,3},TEXT("amber"));
    LitLamp=Lamps[0]->GetMaterial(0);
    DarkLamp=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Fuga/Art/Palette/M_rubber"));
    Board->SetCollisionResponseToAllChannels(ECR_Ignore);
    Board->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    OnRep_Cleared();
}

void AFugaPlate::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AFugaPlate,Remaining);
}

void AFugaPlate::OnRep_Cleared()
{
    Board->SetCollisionEnabled(Remaining==0 ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
    for (int32 I=0;I<Lamps.Num();++I)
        Lamps[I]->SetMaterial(0,I<Remaining ? LitLamp.Get() : DarkLamp.Get());
    if (Remaining!=3) AngularSpeed=Remaining ? 182.f : 410.f;
    SetActorTickEnabled(true);
}

void AFugaPlate::Tick(float Dt)
{
    Super::Tick(Dt);
    const float Target=Remaining ? 0.f : 88.f;
    float Left=FMath::Min(Dt,.2f);
    while (Left>0)
    {
        const float Step=FMath::Min(Left,.008f);
        Left-=Step;
        AngularSpeed+=((Target-Angle)*(Remaining ? 440 : 220)-AngularSpeed*(Remaining ? 25 : 15))*Step;
        Angle+=AngularSpeed*Step;
        if (Angle>91) {Angle=91; AngularSpeed*=-.23f;}
    }
    if (FMath::Abs(Angle-Target)<.08 && FMath::Abs(AngularSpeed)<1)
    {
        Angle=Target;
        AngularSpeed=0;
        SetActorTickEnabled(false);
    }
    Hinge->SetRelativeRotation(FRotator(-Angle,0,0));
}

bool AFugaPlate::RegisterHit(bool& bCleared)
{
    if (!HasAuthority() || Remaining==0 || !Counter.Hit(FMath::FloorToInt(GetWorld()->GetTimeSeconds()*1000.0)))
        return false;
    Remaining=Counter.Remaining;
    bCleared = Remaining == 0;
    OnRep_Cleared();
    ForceNetUpdate();
    if (bCleared)
    {
        GetWorldTimerManager().SetTimer(ResetTimer,FTimerDelegate::CreateWeakLambda(this,[this](){
            Remaining = 3;
            OnRep_Cleared();
            ForceNetUpdate();
        }),1.6f,false);
    }
    return true;
}

AFugaGameMode::AFugaGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup=TG_PostUpdateWork; // Controllers, then cars, then swept bag.
    DefaultPawnClass = AFugaCharacter::StaticClass();
    PlayerControllerClass = AFugaPlayerController::StaticClass();
    HUDClass = AFugaHUD::StaticClass();
    PlayerStateClass = AFugaPlayerState::StaticClass();
    GameStateClass = AFugaGameState::StaticClass();
}

void AFugaGameMode::InitGameState()
{
    Super::InitGameState();
    const TCHAR* Args=FCommandLine::Get();
    auto* GS=GetGameState<AFugaGameState>();
    FString TeamProbePath;
    GS->bCity=!FParse::Param(Args,TEXT("FugaTraining")) && !FParse::Param(Args,TEXT("FugaVaranda"))
        && !FParse::Param(Args,TEXT("FugaWalkthrough")) && !FParse::Value(Args,TEXT("FugaTeamProbe="),TeamProbePath);
    const bool Patio=GetWorld()->GetMapName().EndsWith(TEXT("Patio"));
    if (GetNetMode()==NM_Standalone && GetWorld()->URL.HasOption(TEXT("Admin")) &&
        ((Patio && GetWorld()->URL.HasOption(TEXT("Parque"))) || (!Patio && GetWorld()->URL.HasOption(TEXT("Simulacao")))))
    {
        GS->bCity=true;
        GS->Block=MakeShared<FFugaBlock>();
        GS->Block->Shop.bLab=Patio;
        GS->Pier=FFugaBlock::Ferry;
        GS->Bag=CaseStart=FFugaBlock::Vault;
    }
    Rules.Continuous=GS->bCity;
}

void AFugaGameMode::BeginPlay()
{
    Super::BeginPlay();
    auto* GS = GetGameState<AFugaGameState>();
    if (GS->Block)
    {
        GS->StartSeconds=GS->GetServerWorldTimeSeconds();
        GS->Block->Begin(*this);
        return;
    }
    for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
    {
        const FVector P = It->GetActorLocation();
        if (!GS->bCity && It->ActorHasTag(TEXT("Practice")))
            GetWorld()->SpawnActor<AFugaPlate>(P, FRotator::ZeroRotator);
        if (It->ActorHasTag(TEXT("CaseStart"))) CaseStart = P;
        if (It->ActorHasTag(TEXT("Ferry"))) GS->Pier = P;
    }
    GS->Bag = CaseStart;
    if (GS->bCity) GS->Pier=FugaPort::Destination();
    if (GS->bCity) SpawnFieldCaches();
    GS->StartSeconds = GS->GetServerWorldTimeSeconds()+(GS->bCity ? 0 : 3);
    UE_LOG(LogTemp,Display,TEXT("FUGA_CITY active=%d"),int32(GS->bCity));
    const auto& URL=GetWorld()->URL;
    const int32 Variant=GetNetMode()==NM_Standalone && GS->bCity && URL.HasOption(TEXT("Garagem"))
        ? AFugaCar::GarageSelection(FCString::Atoi(URL.GetOption(TEXT("Garagem="),TEXT("1")))) : 0;
    if (!GS->bCity)
    {
        for (int32 Side : {-1,1})
        {
            auto* Car=GetWorld()->SpawnActor<AFugaCar>(FVector(-13500,Side*11500+590,73),FRotator::ZeroRotator);
            if (Car) { Car->bEast=Side>0; Car->Park(); }
        }
    }
#if !UE_BUILD_SHIPPING
    const TCHAR* Args=FCommandLine::Get();
    if (GS->bCity) FugaBahiaTest::Run(*GetWorld());
    int32 GarageTest=0;
    if (Variant && FParse::Value(Args,TEXT("FugaGarageTest="),GarageTest))
    {
        struct FGarageRun { int32 Steps=0; FVector Start; bool Mounted=false; };
        const auto Run=MakeShared<FGarageRun>();
        FTimerHandle GarageTestTimer;
        GetWorldTimerManager().SetTimer(GarageTestTimer,FTimerDelegate::CreateWeakLambda(this,[this,Run,GarageTest]()
        {
            auto* PC=GetWorld()->GetFirstPlayerController();
            auto* Player=PC ? Cast<AFugaCharacter>(PC->GetPawn()) : nullptr;
            if (Player && !Run->Mounted)
            {
                Player->ServerUseCar();
                Run->Mounted=Player->Ride && FString(Player->Ride->FleetName())==AFugaCar::FleetName(GarageTest);
                if (Run->Mounted)
                {
                    Run->Start=Player->Ride->GetActorLocation();
                    PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                        EKeys::W,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
                }
                else if (Player->Ride) Player->ServerUseCar();
            }
            double Moved=0;
            if (Run->Mounted && Player && Player->Ride)
            {
                Moved=FVector::Dist2D(Run->Start,Player->Ride->GetActorLocation());
            }
            if (Moved>450 || ++Run->Steps>=70)
            {
                if (Run->Mounted && PC)
                    PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                        EKeys::W,IE_Released,0.f,false,FPlatformTime::Cycles64()));
                UE_LOG(LogTemp,Display,TEXT("FUGA_GARAGE_TEST %s city=%d mounted=%d moved_cm=%.0f"),
                    Moved>450 ? TEXT("PASS") : TEXT("FAIL"),GarageTest,int32(Run->Mounted),Moved);
                FPlatformMisc::RequestExit(false);
            }
        }),.10f,true,1.5f);
    }
    bVaranda=FParse::Param(Args,TEXT("FugaVaranda"));
    bSimulationAllowed=GetNetMode()==NM_Standalone && !bVaranda && !FParse::Param(Args,TEXT("NoBots")) &&
        (FParse::Param(Args,TEXT("FugaTraining")) ||
         (FParse::Param(Args,TEXT("FugaWalkthrough")) && FParse::Param(Args,TEXT("FugaCity"))));
    bBots=bSimulationAllowed;
#endif
}

void AFugaGameMode::PreLogin(const FString& Options,const FString& Address,const FUniqueNetIdRepl& UniqueId,FString& ErrorMessage)
{
    Super::PreLogin(Options,Address,UniqueId,ErrorMessage);
    if (const auto* GS=GetGameState<AFugaGameState>(); GS && !GS->bCity && GS->Roster().Humans>=FugaTeams::Capacity)
        ErrorMessage=FugaConnection::Full;
}

namespace
{
    bool BahiaFloor(UWorld& World,FVector& At,const AActor* Ignore=nullptr)
    {
        FHitResult Hit;
        const FCollisionQueryParams Q(SCENE_QUERY_STAT(BahiaFloor),false,Ignore);
        if (!World.LineTraceSingleByChannel(Hit,At+FVector(0,0,180),At-FVector(0,0,70),ECC_WorldStatic,Q)
            || Hit.ImpactNormal.Z<.9 || FMath::Abs(Hit.ImpactPoint.Z-At.Z)>35.) return false;
        At.Z=Hit.ImpactPoint.Z;
        return true;
    }

    bool BahiaFree(UWorld& World,FVector& At,const APawn* Ignore=nullptr)
    {
        if (!BahiaFloor(World,At,Ignore)) return false;
        At.Z+=105;
        if (World.OverlapBlockingTestByChannel(At,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(44.f,99.f),
            FCollisionQueryParams(SCENE_QUERY_STAT(BahiaSpawn),false,Ignore))) return false;
        const auto* GM=World.GetAuthGameMode<AFugaGameMode>();
        return GM && GM->IsBahiaClear(At,Ignore);
    }

    TArray<int32> BahiaOrder(int32 Preferred=INDEX_NONE)
    {
        TArray<int32> Order;
        for (int32 I=0;I<FugaBahia::Count;++I) Order.Add(I);
        for (int32 I=Order.Num()-1;I>0;--I) Order.Swap(I,FMath::RandHelper(I+1));
#if !UE_BUILD_SHIPPING
        int32 Id=0;
        if (Preferred==INDEX_NONE && FParse::Value(FCommandLine::Get(),TEXT("BahiaEntry="),Id)
            && Id>0)
            for (int32 I=0;I<FugaBahia::Count;++I)
                if (FugaBahia::EntryIds[I]==Id) { Preferred=I; break; }
#endif
        if (Preferred!=INDEX_NONE) Order.Swap(0,Order.IndexOfByKey(Preferred));
        return Order;
    }
}

void AFugaGameMode::NoteBahiaConflict(FVector From,FVector To)
{
    const auto* GS=GetGameState<AFugaGameState>();
    if (!GS || !GS->bCity || GS->Block) return;
    From.Z=To.Z=0.;
    for (int32 Id=0;Id<FugaBahia::Count;++Id)
    {
        FVector Point=FugaBahia::Entries[Id].Floor();
        Point.Z=0.;
        if (FVector::DistSquared2D(Point,FMath::ClosestPointOnSegment(Point,From,To))<=FMath::Square(FugaBahia::ConflictRadius+650.))
            BahiaQuietUntil.Add(Id,GetWorld()->GetTimeSeconds()+FugaBahia::QuietSeconds);
    }
}

bool AFugaGameMode::IsBahiaClear(FVector At,const APawn* Ignore) const
{
    const int32 Id=int32(&FugaBahia::Nearest(At)-FugaBahia::Entries);
    if (BahiaQuietUntil.FindRef(Id)>GetWorld()->GetTimeSeconds()) return false;
    for (const auto& Entry:FugaBahia::LootSites)
        if (FVector::DistSquared2D(Entry.Loot(),At)<FMath::Square(7500.)) return false;
    const auto Scenery=FCollisionObjectQueryParams(ECC_WorldStatic);
    FCollisionQueryParams CoverQuery(SCENE_QUERY_STAT(BahiaCover),false,Ignore);
    for (TActorIterator<AFugaCar> Car(GetWorld());Car;++Car) CoverQuery.AddIgnoredActor(*Car);
    for (TActorIterator<AFugaCharacter> Runner(GetWorld());Runner;++Runner) CoverQuery.AddIgnoredActor(*Runner);
    // A lateral parking bay must preserve the same cover as the centre.
    if (!GetWorld()->LineTraceTestByObjectType(At+FVector(0,0,60),
            FugaBahia::Entries[Id].Loot()+FVector(0,0,145),Scenery,CoverQuery)) return false;
    for (TActorIterator<AFugaCharacter> It(GetWorld());It;++It)
    {
        if (*It==Ignore || It->Out()) continue;
        const FVector Other=It->Ride ? It->Ride->GetActorLocation() : It->GetActorLocation();
        const double Distance2=FVector::DistSquared2D(Other,At);
        if (Distance2<FMath::Square(FugaBahia::Separation)) return false;
        if (Distance2>FMath::Square(FugaBahia::VisibleRange)) continue;
        // Only permanent cover counts. Another pawn or a parked car can move.
        if (!GetWorld()->LineTraceTestByObjectType(At+FVector(0,0,60),Other+FVector(0,0,65),Scenery,CoverQuery)) return false;
    }
    return true;
}

bool AFugaGameMode::AssignGarageVehicle(AFugaPlayerController& PC,int32 Variant,bool bEast)
{
    const FVector Extent=AFugaCar::FleetExtent(Variant);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(GarageParking),false);
    auto* World=GetWorld();
    const auto Order=BahiaOrder();
    for (double Lane : {0.,-650.,650.})
        for (int32 Id:Order)
        {
            const auto& Entry=FugaBahia::Entries[Id];
            FVector Foot=Entry.Floor()+FVector(Lane,0,0);
            FVector Spot=Foot+FVector(0,285,0);
            if (!BahiaFree(*World,Foot) || !BahiaFloor(*World,Spot)) continue;
            Spot.Z+=73.;
            bool Reserved=false;
            for (TActorIterator<AFugaCar> It(World);It;++It)
            {
                const auto Delta=It->Home()-Spot;
                const FVector Width=It->CollisionExtent();
                if (FMath::Abs(Delta.X)<Extent.X+Width.X+55. &&
                    FMath::Abs(Delta.Y)<Extent.Y+Width.Y+40.)
                {
                    Reserved=true;
                    break;
                }
            }
            if (Reserved || AFugaCar::IsParkingBlocked(*World,Variant,Spot,Query)) continue;

            FActorSpawnParameters Spawn;
            Spawn.Owner=&PC;
            Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            auto* Car=World->SpawnActor<AFugaCar>(Spot,FRotator::ZeroRotator,Spawn);
            if (!Car) return false;
            Car->bEast=bEast;
            Car->SetGarageHome(Spot);
            if (!Car->SelectFleetCar(Variant)) { Car->Destroy(); return false; }
            Car->Park();
            PC.GarageVehicle=Car;
            UE_LOG(LogTemp,Display,TEXT("FUGA_GARAGE network=%d car=%s east=%d bay=%s"),
                Variant,Car->FleetName(),int32(bEast),*Spot.ToString());
            return true;
        }
    return false;
}

FString AFugaGameMode::InitNewPlayer(APlayerController* PC,const FUniqueNetIdRepl& UniqueId,const FString& Options,const FString& Portal)
{
    // PreLogin is not a reservation. Claim on the game thread before Super selects a start.
    auto* PS=PC->GetPlayerState<AFugaPlayerState>();
    const auto* GS=GetGameState<AFugaGameState>();
    if (!PS || !GS || UGameplayStatics::GetIntOption(Options,TEXT("SpectatorOnly"),0))
        return TEXT("Esta partida só aceita jogadores.");
    if (GS->bCity)
    {
        const int32 Job=UGameplayStatics::GetIntOption(Options,TEXT("Profile"),0);
        if (Job<0 || Job>FugaCity::Civil) return TEXT("Perfil inválido.");
        PS->Profile=uint8(Job);
        PS->bEast=Job==FugaCity::Police;
        UE_LOG(LogTemp,Display,TEXT("FUGA_CITY profile=%d"),Job);
        if (!GS->Block)
        {
            const FString Garage=UGameplayStatics::ParseOption(Options,TEXT("Garagem"));
            if (!Garage.IsEmpty())
            {
                if (Garage.Len()!=1 || Garage[0]<TEXT('1') || Garage[0]>TEXT('0')+AFugaCar::LastGarageCar)
                    return TEXT("Carro de garagem inválido.");
                auto* DriverPC=Cast<AFugaPlayerController>(PC);
                if (!DriverPC || !AssignGarageVehicle(*DriverPC,AFugaCar::GarageSelection(Garage[0]-TEXT('0')),PS->bEast))
                    return TEXT("Sem entrada segura para ti e o carro. Tenta novamente dentro de instantes.");
            }
            else if (!ChoosePlayerStart_Implementation(PC))
                return TEXT("Todas as entradas da Bahia estão ocupadas ou em conflito. Tenta novamente dentro de instantes.");
        }
    }
    else
    {
        const int32 Seat=FugaTeams::NextSeat(GS->Roster().Occupied);
        if (Seat==INDEX_NONE) return FugaConnection::Full;
        PS->Seat=Seat;
        PS->bEast=Seat>=FugaTeams::SideSize;
    }
    const FString Error=Super::InitNewPlayer(PC,UniqueId,Options,FString());
    if (!Error.IsEmpty())
    {
        if (auto* DriverPC=Cast<AFugaPlayerController>(PC); DriverPC && DriverPC->GarageVehicle.IsValid())
            DriverPC->GarageVehicle->ReleaseGarageOwner();
        PS->Seat=INDEX_NONE;
        return Error;
    }
    FString Alias=UGameplayStatics::ParseOption(Options,TEXT("FugaName")).Left(10);
    for (TCHAR C : Alias)
        if (!FChar::IsAlnum(C) && C!='_' && C!='-') { Alias.Reset(); break; }
    ChangeName(PC,Alias.IsEmpty() ? TEXT("Jogador") : Alias,false);
    PS->ForceNetUpdate();
    return FString();
}

AActor* AFugaGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    auto* PS = Player ? Player->GetPlayerState<AFugaPlayerState>() : nullptr;
    if (!PS) return Super::ChoosePlayerStart_Implementation(Player);
    if (const auto* GS=GetGameState<AFugaGameState>(); GS && GS->bCity && !GS->Block)
    {
        const auto* PC=Cast<AFugaPlayerController>(Player);
        const auto* Car=PC ? PC->GarageVehicle.Get() : nullptr;
        const int32 Preferred=Car && !Player->GetPawn() ? int32(&FugaBahia::Nearest(Car->Home())-FugaBahia::Entries) : INDEX_NONE;
        const auto Order=BahiaOrder(Preferred);
        for (double Lane : {0.,-650.,650.})
            for (int32 Id:Order)
            {
                const auto& Entry=FugaBahia::Entries[Id];
                FVector P=Entry.Floor()+FVector(Lane,0,0);
                if (Car && Id==Preferred && Lane==0.) P.X=Car->Home().X;
                if (!BahiaFree(*GetWorld(),P,Player->GetPawn())) continue;
                const FName Tag(*FString::Printf(TEXT("Bahia_%d_%d"),Id,int32(P.X)));
                for (TActorIterator<APlayerStart> It(GetWorld());It;++It)
                    if (It->PlayerStartTag==Tag) return *It;
                FActorSpawnParameters Params;
                Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                auto* Start=GetWorld()->SpawnActor<APlayerStart>(P,FRotator(0,Entry.Yaw,0),Params);
                if (!Start) continue;
                Start->PlayerStartTag=Tag;
                Start->SetActorEnableCollision(false);
                UE_LOG(LogTemp,Display,TEXT("BAHIA_ENTRY id=%d location=%s"),FugaBahia::EntryIds[Id],*P.ToString());
                return Start;
            }
        return nullptr;
    }
    const FName Side = PS->bEast ? FName(TEXT("Nascente")) : FName(TEXT("Poente"));
    APlayerStart* Best = nullptr;
    const double CenterY = PS->bEast ? 11500.0 : -11500.0;
    // Teammates can pass through each other. ECC_Pawn therefore cannot tell us
    // whether another runner is already at an entrance. Give each seat its lane.
    constexpr double Lanes[]={0.,-300.,300.};
    static_assert(UE_ARRAY_COUNT(Lanes)==FugaTeams::SideSize);
    const auto* DriverPC=Cast<AFugaPlayerController>(Player);
    const auto* GarageCar=DriverPC ? DriverPC->GarageVehicle.Get() : nullptr;
    const double HomeY=GarageCar ? GarageCar->Home().Y : CenterY+Lanes[FMath::Max(PS->Seat,0)%FugaTeams::SideSize];
    double BestScore=TNumericLimits<double>::Max();
    for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
    {
        if (It->PlayerStartTag != Side) continue;
        const FVector P=It->GetActorLocation();
        const bool bBlocked=GetWorld()->OverlapAnyTestByChannel(P,
            FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(40.f,92.f),
            FCollisionQueryParams(SCENE_QUERY_STAT(FreeStart),false,Player->GetPawn()));
        if (bBlocked) continue;
        double Score=FMath::Abs(P.Y-HomeY);
        for (TActorIterator<AFugaCharacter> Other(GetWorld());Other;++Other)
        {
            if (*Other==Player->GetPawn() || Other->Out() || Other->Ride) continue;
            const FVector Offset=Other->GetActorLocation()-P;
            if (Offset.SizeSquared2D()<100.*100. && FMath::Abs(Offset.Z)<180.) { Score+=1000.; break; }
        }
        if (Score<BestScore) { BestScore=Score; Best=*It; }
    }
    if (Best) return Best;
    return Super::ChoosePlayerStart_Implementation(Player);
}

void AFugaGameMode::Publish()
{
    auto* GS = GetGameState<AFugaGameState>();
    GS->Carrier = Rules.Owner;
    GS->Courier=Holder.Get();
    GS->Revision = Rules.Revision;
    GS->HoldStart = Rules.Started;
    GS->Outcome = static_cast<uint8>(Rules.Outcome);
    GS->ForceNetUpdate();
}

void AFugaGameMode::DropCase(bool bRecover)
{
    if (!Rules.Drop(Rules.Owner)) return;
    auto* GS = GetGameState<AFugaGameState>();
    GS->Bag = CaseStart;
    if (Holder.IsValid() && !bRecover)
    {
        FHitResult Floor;
        FVector From = Holder->GetActorLocation();
        FCollisionQueryParams Params(SCENE_QUERY_STAT(BagDrop),false,Holder.Get());
        const FVector Beside=From+Holder->GetActorRightVector()*92;
        if (!GetWorld()->LineTraceTestByChannel(From,Beside,ECC_Visibility,Params) &&
            GetWorld()->LineTraceSingleByChannel(Floor,Beside,Beside-FVector(0,0,158),ECC_Visibility,Params)
            && Floor.ImpactNormal.Z>.8 && Floor.ImpactPoint.Z>=-1)
            From=Beside;
        if (GetWorld()->LineTraceSingleByChannel(Floor,From,From-FVector(0,0,240),ECC_Visibility,Params)
            && Floor.ImpactNormal.Z > .8 && Floor.ImpactPoint.Z >= -1)
            GS->Bag = Floor.ImpactPoint + FVector(0,0,25);
    }
    Holder.Reset();
    Publish();
}

void AFugaGameMode::Interact(AFugaCharacter* Player,int32 ExpectedRevision,bool bDrop)
{
    auto* GS = GetGameState<AFugaGameState>();
    if (!Player || !Player->OnFootNow() || ExpectedRevision != Rules.Revision || Rules.Outcome != FugaRules::Result::Open ||
        GS->Elapsed()<0 || (!GS->bCity && GS->Elapsed()>=FugaRules::Round::Limit)) return;
    if (GS->bCity)
    {
        auto* PS=Player->GetPlayerState<AFugaPlayerState>();
        if (!PS) return;
        if (!GS->Block && TradeAction(Player,bDrop)) return;
        if (!bDrop && (PS->Profile!=FugaCity::Thief || GS->bLocked))
        {
            CityAction(Player,0);
            return;
        }
        if (PS->Profile!=FugaCity::Thief) return;
    }
    if (bDrop)
    {
        if (Holder.Get() == Player) DropCase(false);
        return;
    }
    if (Holder.Get()==Player)
    {
        if (auto* Car=AFugaCar::Near(Player,true); Car && FMath::Abs(Car->Speed)<60) Store(Car);
        return;
    }
    if (Rules.Owner>=0) return;
    if (GS->Cargo)
    {
        if (AFugaCar::Near(Player,true)!=GS->Cargo || FMath::Abs(GS->Cargo->Speed)>=60) return;
    }
    else if (FVector::DistSquared(Player->GetActorLocation(),GS->Bag) > FMath::Square(235.0)) return;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(BagPickup),false,Player);
    if (!GS->Cargo && GetWorld()->LineTraceTestByChannel(Player->GetPawnViewLocation(),GS->Bag,ECC_Visibility,Params))
        return;
    if (GS->bCity && !GS->Block)
        if (auto* PC=Cast<AFugaPlayerController>(Player->GetController()); PC && !PC->FieldFitsCase())
        {
            PC->CityNotice(TEXT("Liberta uma área de dois por dois para a mala"));
            return;
        }
    if (GS->bLocked || GS->Cargo)
    {
        if (!Player->UseStart)
        {
            Player->UseStart=Player->Clock();
            Player->UseLength=GS->bLocked ? 2 : 1;
            Player->UseRevision=ExpectedRevision;
        }
        return;
    }
    if (Rules.Pickup(RunnerId(Player),ExpectedRevision,GS->Elapsed()))
    {
        GS->bFlying=false;
        if (GS->bCity) Player->GetPlayerState<AFugaPlayerState>()->bWanted=true;
        Holder = Player;
        Publish();
    }
}

void AFugaGameMode::ResetRunner(AFugaCharacter* Player)
{
    if (!Player) return;
    if (GetGameState<AFugaGameState>()->bCity) ClearJob(Player);
    if (Player->Ride) Player->Dismount(true);
    if (Holder.Get()==Player) DropCase(true);
    if (auto* GS=GetGameState<AFugaGameState>(); GS->Block)
    {
        Player->StartLife(GS->Block->Spawn(Player->BotNumber),GS->Block->Shop.bLab && Player->IsBot() ? FRotator(0,180,0) : FRotator::ZeroRotator);
        if (auto* PC=Player->GetController()) PC->SetControlRotation(FRotator::ZeroRotator);
        return;
    }
    if (Player->IsBot())
    {
        Player->StartLife(FVector(-10800,(Player->East()?11500:-11500)+180*(Player->BotNumber%3-1),105),FRotator::ZeroRotator);
        return;
    }
    if (AController* PC = Player->GetController())
    {
        if (AActor* Spawn = ChoosePlayerStart(PC))
        {
            Player->StartLife(Spawn->GetActorLocation(),Spawn->GetActorRotation());
            PC->SetControlRotation(Spawn->GetActorRotation());
            if (auto* LocalPC=Cast<APlayerController>(PC))
                LocalPC->ClientSetRotation(Spawn->GetActorRotation(),true);
        }
        else if (GetGameState<AFugaGameState>()->bCity)
        {
            Player->ReturnAt=Player->Clock()+1.;
            Player->ForceNetUpdate();
        }
    }
}

void AFugaGameMode::LeavePlay(AController* Exiting)
{
    if (auto* P=Cast<AFugaCharacter>(Exiting->GetPawn()); P && P->Ride) P->Dismount(true);
    if (Holder.IsValid() && Holder->GetController()==Exiting) DropCase(false);
}

void AFugaGameMode::Logout(AController* Exiting)
{
    LeavePlay(Exiting);
    if (auto* DriverPC=Cast<AFugaPlayerController>(Exiting); DriverPC && DriverPC->GarageVehicle.IsValid())
        DriverPC->GarageVehicle->ReleaseGarageOwner();
    if (auto* PS=Exiting->GetPlayerState<AFugaPlayerState>()) PS->Seat=INDEX_NONE;
    Super::Logout(Exiting);
}

void AFugaGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    auto* GS = GetGameState<AFugaGameState>();
    if (!GS || GS->StartSeconds<0) return;
    if (GS->Block)
    {
        GS->Block->Step(*this);
        if (GS->Block->Shop.bLab) return;
    }
    if (GS->bCity) { CityTick(DeltaSeconds); return; }
    // Distant pawns can leave a client's relevancy range. Keep scoreboard data on PlayerState.
    for (APlayerState* Entry : GS->PlayerArray)
    {
        auto* PS=Cast<AFugaPlayerState>(Entry);
        const auto* Runner=PS ? Cast<AFugaCharacter>(PS->GetPawn()) : nullptr;
        if (Runner && (PS->Knockouts!=Runner->KOs || PS->bReturning!=Runner->Out()))
        {
            PS->Knockouts=Runner->KOs;
            PS->bReturning=Runner->Out();
            PS->ForceNetUpdate();
        }
    }
    if (RestartAt>=0)
    {
        if (GetWorld()->GetTimeSeconds() < RestartAt) return;
        const int32 NextRevision = Rules.Revision+1;
        Rules = {};
        Rules.Revision = NextRevision;
        Holder.Reset();
        GS->Bag = CaseStart;
        GS->StartSeconds = GS->GetServerWorldTimeSeconds()+3;
        GS->bLocked=true;
        GS->bFlying=false;
        GS->Cargo=nullptr;
        GS->Beacon=CaseStart;
        GS->BeaconTime=0;
        SafeBag=CaseStart;
        RestartAt = -1;
#if !UE_BUILD_SHIPPING
        Trial=0;
#endif
        Publish();
        for (TActorIterator<AFugaCharacter> It(GetWorld()); It; ++It) {It->KOs=0; ResetRunner(*It);}
        for (TActorIterator<AFugaCar> It(GetWorld()); It; ++It) It->Park();
        return;
    }
    if (bBots && GetWorld()->GetTimeSeconds()>BalanceAt)
    {
        FillTeams();
        BalanceAt=GetWorld()->GetTimeSeconds()+1;
    }
    if (GS->Elapsed()<0) return;
#if !UE_BUILD_SHIPPING
    if (bVaranda && !Trial) PrepareTrial(1);
#endif
    AdvanceBag(DeltaSeconds);
    if (Rules.Owner>=0 && (!Holder.IsValid() || (!Holder->IsBot() && !Holder->GetController()))) DropCase(true);
    const FVector Offset = Holder.IsValid() ? Holder->GetActorLocation()-GS->Pier : FVector(1e6);
    const bool Inside = Holder.IsValid() && Holder->OnFootNow() && Holder->GetCharacterMovement()->IsMovingOnGround() &&
        FMath::Abs(Offset.X)<340 && FMath::Abs(Offset.Y)<1300 && FMath::Abs(Offset.Z)<65;
    const int32 Previous = Rules.Started;
    Rules.Advance(GS->Elapsed(),Inside,Holder.IsValid() && Holder->East());
    if (Rules.Outcome!=FugaRules::Result::Open) RestartAt=GetWorld()->GetTimeSeconds()+5;
    if (Rules.Started!=Previous || RestartAt>=0) Publish();
}
