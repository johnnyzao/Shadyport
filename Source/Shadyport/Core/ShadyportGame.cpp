#include "ShadyportGame.h"
#include "ShadyportMaps.h"
#include "ShadyportNametags.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportDownTest.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "UnrealClient.h"
#endif
#include "ShadyportGuildTicket.h"
#include "ShadyportChatComponent.h"
#include "ShadyportGuild.h"
#include "ShadyportGuildEmblem.h"
#include "ShadyportDownRules.h"
#include "ShadyportAlpha.h"
#include "ShadyportHomeMode.h"
#include "ShadyportCity.h"
#include "ShadyportBahia.h"
#include "ShadyportScenery.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "ShadyportBahiaTest.h"
#include "ShadyportPort.h"
#include "ShadyportBlock.h"
#include "ShadyportBlockScene.h"
#include "ShadyportConnection.h"
#include "ShadyportCar.h"
#include "ShadyportSfx.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "ShadyportShapes.h"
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
        const FString Path = FString::Printf(TEXT("/Game/Shadyport/Art/Palette/M_%s.M_%s"),Name,Name);
        if (UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, *Path))
            Shape->SetMaterial(0,Material);
    }

    int32 RunnerId(const APawn* Runner)
    {
        if (const auto* Bot=Cast<AShadyportCharacter>(Runner); Bot && Bot->IsBot()) return 10000+Bot->BotNumber;
        const auto* PS = Runner ? Runner->GetPlayerState() : nullptr;
        return PS ? PS->GetPlayerId() : -1;
    }
}

void AShadyportPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AShadyportPlayerState,Profile);
    DOREPLIFETIME(AShadyportPlayerState,MarketPack);
    DOREPLIFETIME(AShadyportPlayerState,Street);
    DOREPLIFETIME(AShadyportPlayerState,bWanted);
    DOREPLIFETIME(AShadyportPlayerState,bEast);
    DOREPLIFETIME(AShadyportPlayerState,Squad);
    DOREPLIFETIME(AShadyportPlayerState,SquadInviteFrom);
    DOREPLIFETIME(AShadyportPlayerState,Knockouts);
    DOREPLIFETIME(AShadyportPlayerState,bReturning);
    DOREPLIFETIME(AShadyportPlayerState,SocialPlayerId);
    DOREPLIFETIME(AShadyportPlayerState,SocialName);
    DOREPLIFETIME_CONDITION(AShadyportPlayerState,SocialChallenge,COND_OwnerOnly);
    DOREPLIFETIME(AShadyportPlayerState,GuildTag);
    DOREPLIFETIME(AShadyportPlayerState,GuildLook);
}

void AShadyportGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AShadyportGameState,bCity);
    DOREPLIFETIME(AShadyportGameState,bAlpha);
    DOREPLIFETIME(AShadyportGameState,bSealBroken);
    DOREPLIFETIME(AShadyportGameState,Carrier);
    DOREPLIFETIME(AShadyportGameState,Revision);
    DOREPLIFETIME(AShadyportGameState,Courier);
    DOREPLIFETIME(AShadyportGameState,Cargo);
    DOREPLIFETIME(AShadyportGameState,bLocked);
    DOREPLIFETIME(AShadyportGameState,bFlying);
    DOREPLIFETIME(AShadyportGameState,BagYaw);
    DOREPLIFETIME(AShadyportGameState,BotCount);
    DOREPLIFETIME(AShadyportGameState,Beacon);
    DOREPLIFETIME(AShadyportGameState,BeaconTime);
    DOREPLIFETIME(AShadyportGameState,Bag);
    DOREPLIFETIME(AShadyportGameState,Pier);
    DOREPLIFETIME(AShadyportGameState,StartSeconds);
    DOREPLIFETIME(AShadyportGameState,HoldStart);
}

int32 AShadyportGameState::Elapsed() const
{
    return StartSeconds < 0 ? 0 :
        static_cast<int32>((GetServerWorldTimeSeconds()-StartSeconds)*1000.0);
}

UStaticMeshComponent* ShadyportShapes::BagModel(AActor* Owner,FVector Bag)
{
    auto* CaseVisual = NewObject<UStaticMeshComponent>(Owner);
    CaseVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    if (auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Art/Mare/SM_MareBag.SM_MareBag")))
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
    ShadyportShapes::Detail(CaseVisual,FVector(0,0,26),FVector(8,24,7),TEXT("slate"));
    for (int32 Side : {-1,1})
        ShadyportShapes::Detail(CaseVisual,FVector(0,Side*22,0),FVector(34,5,47),TEXT("slate"));
    return CaseVisual;
}

UStaticMeshComponent* ShadyportShapes::SafeModel(AActor* Owner,FVector Position)
{
    auto* Safe=NewObject<UStaticMeshComponent>(Owner);
    Safe->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    FinishShape(Safe,TEXT("steel"));
    if (auto* Rounded=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Art/Barro/SM_Bevel.SM_Bevel")))
        Safe->SetStaticMesh(Rounded);
    Safe->SetWorldScale3D(FVector(.88,1.35,1.26));
    Safe->SetWorldLocation(Position);
    Safe->RegisterComponent();
    ShadyportShapes::Detail(Safe,FVector(-45,0,0),FVector(5,119,108),TEXT("rubber"));
    ShadyportShapes::Detail(Safe,FVector(-49,0,0),FVector(4,105,95),TEXT("slate"));
    ShadyportShapes::Detail(Safe,FVector(-53,0,29),FVector(5,91,5),TEXT("bag"));
    ShadyportShapes::Detail(Safe,FVector(-54,23,-7),FVector(7,28,33),TEXT("steel"));
    for (int32 I=0;I<3;++I)
    {
        ShadyportShapes::Detail(Safe,FVector(-59,23,-15+I*8),FVector(3,18,3),TEXT("cyan"));
        ShadyportShapes::Detail(Safe,FVector(-48,-54,-35+I*35),FVector(11,14,15),TEXT("paving"));
    }
    ShadyportShapes::Detail(Safe,FVector(-59,-18,-8),FVector(10,9,38),TEXT("foam"));
    return Safe;
}

void AShadyportGameState::BeginPlay()
{
    Super::BeginPlay();
    if (GetWorld()->GetAuthGameMode<AShadyportHomeMode>()) return;
    if (!HasAuthority() && GetWorld()->GetMapName().EndsWith(TEXT("TestZone")))
    {
        Block=MakeShared<FShadyportBlock>();
        Block->Shop.bLab=true;
    }
    if (Block) ShadyportBlockScene::Build(GetWorld(),FShadyportBlock::Origin,Block->Shop.bLab);
    else if (bCity)
    {
        ShadyportPort::Build(GetWorld());
        // The original district's painted horizon overlaps the playable Porto bank.
        // Leave the actual Foz scenery and all collidable geometry intact.
        for (TActorIterator<AShadyportScenery> It(GetWorld());It;++It)
        {
            if (!It->ActorHasTag("ShadyportGenerated") || It->ActorHasTag("FozWorld") || It->GetActorEnableCollision()) continue;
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
    if (ShadyportSfx::CanPlay(GetWorld()))
    {
        for (const TCHAR* Name : {TEXT("Siren"),TEXT("Horn")})
            RoundSounds.Add(ShadyportSfx::Load(Name));
        for (const TCHAR* Name : {TEXT("SFX_CaseThrow"),TEXT("SFX_CaseCatch"),TEXT("SFX_CaseBounce")})
            CaseSounds.Add(ShadyportSfx::Load(Name));
        if (auto* Waves=ShadyportSfx::Load(TEXT("SFX_Harbour")))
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
                    const float Near=FMath::Clamp(1.f-float(FVector::Dist2D(Listener,bCity && !Block ? ShadyportPort::Destination(GetWorld(),Listener) : Pier))/12000.f,0.f,1.f);
                    HarbourAudio->SetVolumeMultiplier(FMath::Lerp(.045f,.22f,Near));
                }),.5f,true);
            }
        }
    }
    if (Block && Block->Shop.bLab) return;
    CaseVisual=ShadyportShapes::BagModel(this,Bag);
    auto* Safe=ShadyportShapes::SafeModel(this,Block ? FShadyportBlock::Vault : ShadyportMaps::Vault(GetWorld()));
    UStaticMeshComponent* Seal=nullptr;
    if (bCity)
    {
        Seal=ShadyportShapes::Detail(Safe,{-67,0,0},{9,147,21},TEXT("coral"));
        ShadyportShapes::Detail(Seal,{-6,0,0},{5,25,26},TEXT("bag"));
        const auto Station=[this](FVector At,const TCHAR* Color)
        {
            auto* Box=NewObject<UStaticMeshComponent>(this);
            FinishShape(Box,Color);
            Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Box->SetWorldLocation(At-FVector(0,0,42));
            Box->SetWorldScale3D(FVector(.66,.93,1.04));
            Box->RegisterComponent();
            ShadyportShapes::Detail(Box,{0,0,53},{70,96,7},TEXT("slate"));
            ShadyportShapes::Detail(Box,{0,0,60},{27,43,6},TEXT("foam"));
            ShadyportShapes::Detail(Box,{0,0,64},{26,9,3},Color);
        };
        if (Block) Station(FShadyportBlock::Card,TEXT("bag"));
        Station(Block ? FShadyportBlock::Dispatch : ShadyportMaps::Dispatch(GetWorld()),TEXT("mint"));
        if (Block) Station(FShadyportBlock::Depot,TEXT("mint"));
        else for (int32 I=0;I<ShadyportMaps::Counters(GetWorld());++I)
            Station(ShadyportMaps::Quay(GetWorld(),I).TransformPosition(ShadyportCity::Depot),TEXT("mint"));
    }
    if (bCity && !Block)
    {
        Safe->SetVisibility(false,true);
        CaseVisual->SetVisibility(false,true);
        return;
    }
    GetWorldTimerManager().SetTimer(VisualTimer, FTimerDelegate::CreateWeakLambda(this,[this,Safe,Seal](){
        FVector Location=Bag;
        const int32 Sound=bLastLocked && !bLocked ? 0 : -1;
        bLastLocked=bLocked;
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
        if (Safe->IsVisible()!=(bLocked)) Safe->SetVisibility(bLocked,true);
        if (Seal && Seal->IsVisible()!=(bLocked && !bSealBroken)) Seal->SetVisibility(bLocked && !bSealBroken,true);
        const bool Visible=bShow && !Cargo && !bLocked;
        if (CaseVisual->IsVisible()!=Visible) CaseVisual->SetVisibility(Visible,true);
        if (!Visible) return;
        CaseVisual->SetWorldLocationAndRotation(Location,FRotator(0,BagYaw,0));
    }),.016f,true);
}

void AShadyportGameState::CaseSound_Implementation(uint8 Cue,FVector_NetQuantize At)
{
    if (!CaseSounds.IsValidIndex(Cue) || !CaseSounds[Cue]) return;
    const auto* PC=GetWorld()->GetFirstPlayerController();
    if (!PC || !PC->IsLocalController()) return;
    const auto* Runner=Cast<AShadyportCharacter>(PC->GetPawn());
    if (Cue==ShadyportSfx::Catch && Runner && !Runner->bConfirmSound) return;
    FVector Listener;
    FRotator Rotation;
    PC->GetPlayerViewPoint(Listener,Rotation);
    const float Distance=float(FVector::Dist(Listener,At));
    const float Gain=.75f*FMath::Clamp((4200.f-Distance)/3200.f,0.f,1.f);
    if (Gain>.01f) UGameplayStatics::PlaySoundAtLocation(this,CaseSounds[Cue],At,Gain);
}

AShadyportPlate::AShadyportPlate()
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

void AShadyportPlate::BeginPlay()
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
    DarkLamp=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_rubber"));
    Board->SetCollisionResponseToAllChannels(ECR_Ignore);
    Board->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);
    OnRep_Cleared();
}

void AShadyportPlate::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AShadyportPlate,Remaining);
}

void AShadyportPlate::OnRep_Cleared()
{
    Board->SetCollisionEnabled(Remaining==0 ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryOnly);
    for (int32 I=0;I<Lamps.Num();++I)
        Lamps[I]->SetMaterial(0,I<Remaining ? LitLamp.Get() : DarkLamp.Get());
    if (Remaining!=3) AngularSpeed=Remaining ? 182.f : 410.f;
    SetActorTickEnabled(true);
}

void AShadyportPlate::Tick(float Dt)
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

bool AShadyportPlate::RegisterHit(bool& bCleared)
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

AShadyportGameMode::AShadyportGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup=TG_PostUpdateWork; // Controllers, then cars, then swept bag.
    DefaultPawnClass = AShadyportCharacter::StaticClass();
    PlayerControllerClass = AShadyportPlayerController::StaticClass();
    HUDClass = AShadyportHUD::StaticClass();
    PlayerStateClass = AShadyportPlayerState::StaticClass();
    GameStateClass = AShadyportGameState::StaticClass();
}

void AShadyportGameMode::InitGameState()
{
    Super::InitGameState();
    auto* GS=GetGameState<AShadyportGameState>();
    GS->bCity=true;
    if (GetWorld()->GetMapName().EndsWith(TEXT("TestZone")))
    {
        GS->Block=MakeShared<FShadyportBlock>();
        GS->bAlpha=UGameplayStatics::HasOption(OptionsString,TEXT("Alpha"));
        // Opt into the original solo vault drill without changing the normal TestZone or Alpha.
        GS->Block->Shop.bLab=GS->bAlpha || GetNetMode()!=NM_Standalone ||
            !UGameplayStatics::HasOption(OptionsString,TEXT("VaultPractice"));
        GS->Pier=FShadyportBlock::Ferry;
        GS->Bag=CaseStart=FShadyportBlock::Vault;
    }
}

void AShadyportGameMode::BeginPlay()
{
    Super::BeginPlay();
    auto* GS = GetGameState<AShadyportGameState>();
    if (GS->Block)
    {
        GS->StartSeconds=GS->GetServerWorldTimeSeconds();
        GS->Block->Begin(*this);
#if !UE_BUILD_SHIPPING
        const bool DeliverUrus=FParse::Param(FCommandLine::Get(),TEXT("TestUrus"));
        if (GetNetMode()==NM_Standalone && (DeliverUrus || FParse::Param(FCommandLine::Get(),TEXT("TestLambo"))))
        {
            FTimerHandle Delivery;
            GetWorldTimerManager().SetTimer(Delivery,FTimerDelegate::CreateWeakLambda(this,[this,DeliverUrus]()
            {
                auto* PC=Cast<AShadyportPlayerController>(GetWorld()->GetFirstPlayerController());
                if (!PC) return;
                auto& Shop=GetGameState<AShadyportGameState>()->Block->Shop;
                Shop.DeliverCar(*PC,DeliverUrus ? AShadyportCar::UrusVariant : 7);
                if (Shop.Fleet.IsEmpty() || !Shop.Fleet.Last().IsValid() || !PC->GetPawn()) return;
                const auto* Car=Shop.Fleet.Last().Get();
                PC->GetPawn()->TeleportTo(Car->GetActorLocation()+FVector(-95,-204,30),FRotator(0,70,0));
                PC->SetControlRotation(FRotator(-12,70,0));
            }),2.f,false);
        }
        const TCHAR* Args=FCommandLine::Get();
        if (FParse::Param(Args,TEXT("ShadyportWalkthrough")))
        {
            bVaranda=FParse::Param(Args,TEXT("ShadyportVaranda")) || FParse::Param(Args,TEXT("ShadyportPass")) ||
                FParse::Param(Args,TEXT("ShadyportDuel"));
            if (FParse::Param(Args,TEXT("ShadyportVaranda")))
                for (int32 Side : {-1,1})
                    if (auto* Car=GetWorld()->SpawnActor<AShadyportCar>(FVector(-3500,44175+Side*450,73),FRotator::ZeroRotator))
                    {
                        Car->bEast=Side>0;
                        Car->SetGarageHome(Car->GetActorLocation());
                        Car->Park();
                    }
        }
#endif
        return;
    }
    for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
    {
        const FVector P = It->GetActorLocation();
        if (It->ActorHasTag(TEXT("CaseStart"))) CaseStart = P;
        if (It->ActorHasTag(TEXT("Ferry"))) GS->Pier = P;
    }
    GS->Bag = CaseStart;
    GS->Pier=ShadyportPort::Destination(GetWorld(),FVector::ZeroVector);
    SpawnFieldCaches();
    GS->StartSeconds=GS->GetServerWorldTimeSeconds();
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CITY active=%d"),int32(GS->bCity));
    const auto& URL=GetWorld()->URL;
    const int32 Variant=GetNetMode()==NM_Standalone && GS->bCity && URL.HasOption(TEXT("Garagem"))
        ? AShadyportCar::GarageSelection(FCString::Atoi(URL.GetOption(TEXT("Garagem="),TEXT("1")))) : 0;
#if !UE_BUILD_SHIPPING
    const TCHAR* Args=FCommandLine::Get();
    if (GS->bCity) ShadyportBahiaTest::Run(*GetWorld());
    int32 GarageTest=0;
    if (Variant && FParse::Value(Args,TEXT("ShadyportGarageTest="),GarageTest))
    {
        struct FGarageRun { int32 PhotoTick=0; TWeakObjectPtr<ACameraActor> Camera; int32 Steps=0; FVector Start; bool Mounted=false; };
        const auto Run=MakeShared<FGarageRun>();
        FTimerHandle GarageTestTimer;
        GetWorldTimerManager().SetTimer(GarageTestTimer,FTimerDelegate::CreateWeakLambda(this,[this,Run,GarageTest]()
        {
            auto* PC=GetWorld()->GetFirstPlayerController();
            auto* Player=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
            if (Player && !Run->Mounted)
            {
                Player->UseCar();
                Run->Mounted=Player->Ride && Player->Ride->FleetIndex()==GarageTest &&
                    FString(Player->Ride->FleetName())==AShadyportCar::FleetName(GarageTest);
                if (Run->Mounted)
                {
                    Run->Start=Player->Ride->GetActorLocation();
                    if (Player->Ride->IsMotorcycle() && FParse::Param(FCommandLine::Get(),TEXT("BikeContactTest")))
                    {
                        Run->Camera=GetWorld()->SpawnActor<ACameraActor>();
                        if (Run->Camera.IsValid())
                        {
                            Run->Camera->GetCameraComponent()->bConstrainAspectRatio=false;
                            Run->Camera->GetCameraComponent()->SetFieldOfView(46.f);
                            PC->SetViewTarget(Run->Camera.Get());
                            return;
                        }
                    }
                    PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                        EKeys::W,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
                }
                else if (Player->Ride) Player->UseCar();
            }
            double Moved=0;
            if (Run->Mounted && Player && Player->Ride)
            {
                if (Run->Camera.IsValid() && ++Run->PhotoTick<=28)
                {
                    const auto T=Player->Ride->GetActorTransform();
                    const FVector Eye=T.TransformPosition(Run->PhotoTick<=14 ? FVector(0,395,14) : FVector(320,-270,62));
                    const FVector Target=T.TransformPosition(FVector(0,0,20));
                    Run->Camera->SetActorLocationAndRotation(Eye,(Target-Eye).Rotation());
                    if (Run->PhotoTick==12 || Run->PhotoTick==25)
                    {
                        const FString File=FString::Printf(TEXT("bike%d-%d.png"),GarageTest,Run->PhotoTick);
                        FScreenshotRequest::RequestScreenshot(FPaths::ProjectDir()/TEXT("output/bike-ground")/File,false,false);
                    }
                    if (Run->PhotoTick==28)
                    {
                        PC->SetViewTarget(Player);
                        PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                            EKeys::W,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
                    }
                    return;
                }
                Moved=FVector::Dist2D(Run->Start,Player->Ride->GetActorLocation());
            }
            if (Moved>450 || ++Run->Steps>=70)
            {
                if (Run->Mounted && PC)
                    PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                        EKeys::W,IE_Released,0.f,false,FPlatformTime::Cycles64()));
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GARAGE_TEST %s city=%d mounted=%d moved_cm=%.0f"),
                    Moved>450 ? TEXT("PASS") : TEXT("FAIL"),GarageTest,int32(Run->Mounted),Moved);
                FPlatformMisc::RequestExit(false);
            }
        }),.10f,true,1.5f);
    }
#endif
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
        const auto* GM=World.GetAuthGameMode<AShadyportGameMode>();
        return GM && GM->IsBahiaClear(At,Ignore);
    }

    TArray<int32> BahiaOrder(const UWorld* World,int32 Preferred=INDEX_NONE)
    {
        TArray<int32> Order;
        for (int32 I=0;I<ShadyportBahia::Count;++I) Order.Add(I);
        for (int32 I=Order.Num()-1;I>0;--I) Order.Swap(I,FMath::RandHelper(I+1));
#if !UE_BUILD_SHIPPING
        int32 Id=0;
        if (Preferred==INDEX_NONE && FParse::Value(FCommandLine::Get(),TEXT("BahiaEntry="),Id)
            && Id>0)
            for (int32 I=0;I<ShadyportBahia::Count;++I)
                if (ShadyportMaps::Entries(World).Ids[I]==Id) { Preferred=I; break; }
#endif
        if (Preferred!=INDEX_NONE) Order.Swap(0,Order.IndexOfByKey(Preferred));
        return Order;
    }
}

void AShadyportGameMode::NoteBahiaConflict(FVector From,FVector To)
{
    const auto* GS=GetGameState<AShadyportGameState>();
    if (!GS || !GS->bCity || GS->Block) return;
    From.Z=To.Z=0.;
    for (int32 Id=0;Id<ShadyportBahia::Count;++Id)
    {
        FVector Point=ShadyportMaps::Entries(GetWorld()).Entries[Id].Floor();
        Point.Z=0.;
        if (FVector::DistSquared2D(Point,FMath::ClosestPointOnSegment(Point,From,To))<=FMath::Square(ShadyportBahia::ConflictRadius+650.))
            BahiaQuietUntil.Add(Id,GetWorld()->GetTimeSeconds()+ShadyportBahia::QuietSeconds);
    }
}

bool AShadyportGameMode::IsBahiaClear(FVector At,const APawn* Ignore) const
{
    const auto& Map=ShadyportMaps::Entries(GetWorld());
    const int32 Id=Map.Nearest(At);
    if (BahiaQuietUntil.FindRef(Id)>GetWorld()->GetTimeSeconds()) return false;
    for (const auto& Entry:Map.LootSites)
        if (FVector::DistSquared2D(Entry.Loot(),At)<FMath::Square(7500.)) return false;
    const auto Scenery=FCollisionObjectQueryParams(ECC_WorldStatic);
    FCollisionQueryParams CoverQuery(SCENE_QUERY_STAT(BahiaCover),false,Ignore);
    for (TActorIterator<AShadyportCar> Car(GetWorld());Car;++Car) CoverQuery.AddIgnoredActor(*Car);
    for (TActorIterator<AShadyportCharacter> Runner(GetWorld());Runner;++Runner) CoverQuery.AddIgnoredActor(*Runner);
    // A lateral parking bay must preserve the same cover as the centre.
    if (!GetWorld()->LineTraceTestByObjectType(At+FVector(0,0,60),
            Map.Entries[Id].Loot()+FVector(0,0,145),Scenery,CoverQuery)) return false;
    for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
    {
        if (*It==Ignore || It->Out()) continue;
        const FVector Other=It->Ride ? It->Ride->GetActorLocation() : It->GetActorLocation();
        const double Distance2=FVector::DistSquared2D(Other,At);
        if (Distance2<FMath::Square(ShadyportBahia::Separation)) return false;
        if (Distance2>FMath::Square(ShadyportBahia::VisibleRange)) continue;
        // Only permanent cover counts. Another pawn or a parked car can move.
        if (!GetWorld()->LineTraceTestByObjectType(At+FVector(0,0,60),Other+FVector(0,0,65),Scenery,CoverQuery)) return false;
    }
    return true;
}

bool AShadyportGameMode::AssignGarageVehicle(AShadyportPlayerController& PC,int32 Variant,bool bEast)
{
    const FVector Extent=AShadyportCar::FleetExtent(Variant);
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(GarageParking),false);
    auto* World=GetWorld();
    const auto Order=BahiaOrder(World);
    for (double Lane : {0.,-650.,650.})
        for (int32 Id:Order)
        {
            const auto& Entry=ShadyportMaps::Entries(GetWorld()).Entries[Id];
            FVector Foot=Entry.Floor()+FVector(Lane,0,0);
            FVector Spot=Foot+FVector(0,285,0);
            if (!BahiaFree(*World,Foot) || !BahiaFloor(*World,Spot)) continue;
            Spot.Z+=73.;
            bool Reserved=false;
            for (TActorIterator<AShadyportCar> It(World);It;++It)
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
            if (Reserved || AShadyportCar::IsParkingBlocked(*World,Variant,Spot,Query)) continue;

            FActorSpawnParameters Spawn;
            Spawn.Owner=&PC;
            Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            auto* Car=World->SpawnActor<AShadyportCar>(Spot,FRotator::ZeroRotator,Spawn);
            if (!Car) return false;
            Car->bEast=bEast;
            Car->SetGarageHome(Spot);
            if (!Car->SelectFleetCar(Variant)) { Car->Destroy(); return false; }
            Car->Park();
            PC.GarageVehicle=Car;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GARAGE network=%d car=%s east=%d bay=%s"),
                Variant,Car->FleetName(),int32(bEast),*Spot.ToString());
            return true;
        }
    return false;
}

FString AShadyportGameMode::InitNewPlayer(APlayerController* PC,const FUniqueNetIdRepl& UniqueId,const FString& Options,const FString& Portal)
{
    // PreLogin is not a reservation. Claim on the game thread before Super selects a start.
    auto* PS=PC->GetPlayerState<AShadyportPlayerState>();
    const auto* GS=GetGameState<AShadyportGameState>();
    ShadyportGuildTicket::FSquad TicketSquad;
    if (!PS || !GS || UGameplayStatics::GetIntOption(Options,TEXT("SpectatorOnly"),0))
        return TEXT("This match only accepts players.");
    if (UGameplayStatics::HasOption(Options,TEXT("Alpha")) && !GS->bAlpha) return ShadyportAlpha::WrongRoom;
    if (GS->bAlpha) ShadyportAlpha::AssignSide(*GetWorld(),*PS);
    else if (GS->bCity)
    {
        const int32 Job=UGameplayStatics::GetIntOption(Options,TEXT("Profile"),0);
        if (Job<0 || Job>ShadyportCity::Civil) return TEXT("Invalid role.");
        PS->Profile=uint8(Job);
        PS->bEast=Job==ShadyportCity::Police;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CITY profile=%d"),Job);
        // Guild squad ticket: checked offline before anything is reserved for this player.
        if (const FString Ticket=UGameplayStatics::ParseOption(Options,TEXT("Squad")); !Ticket.IsEmpty())
        {
            const FString Refusal=ShadyportGuildTicket::Verify(Ticket,UGameplayStatics::ParseOption(Options,TEXT("Player")),
                Job,ShadyportGuildTicket::TrustedKey(),FDateTime::UtcNow().ToUnixTimestamp(),TicketSquad);
            if (!Refusal.IsEmpty()) return Refusal;
            PS->ExpectedPlayer=UGameplayStatics::ParseOption(Options,TEXT("Player"));
            PS->PendingSquad=TicketSquad.Squad;
            PS->PendingGuild=TicketSquad.Guild;
            PS->ReservationUntil=FPlatformTime::Seconds()+45;
            PS->SquadProfile=Job;
            const int32 Room=GuildSquads.FindRef(TicketSquad.Squad);
            int32 Count=0;
            for (const APlayerState* Entry:GS->PlayerArray)
                if (const auto* Other=Cast<AShadyportPlayerState>(Entry); Other && Other!=PS)
                {
                    if (Other->ExpectedPlayer==PS->ExpectedPlayer || Other->SocialPlayerId==PS->ExpectedPlayer)
                        return TEXT("This player is already connected.");
                    if ((Room && Other->Squad==Room) || Other->PendingSquad==PS->PendingSquad) ++Count;
                }
            if (Count>=ShadyportDown::SquadSize) return TEXT("Your squad is full");
        }
        if (!GS->Block)
        {
            const FString Garage=UGameplayStatics::ParseOption(Options,TEXT("Garagem"));
            if (!Garage.IsEmpty())
            {
                if (Garage!=FString::FromInt(FCString::Atoi(*Garage)) || !AShadyportCar::IsGarageCar(FCString::Atoi(*Garage)))
                    return TEXT("Invalid garage car.");
                auto* DriverPC=Cast<AShadyportPlayerController>(PC);
                if (!DriverPC || !AssignGarageVehicle(*DriverPC,FCString::Atoi(*Garage),PS->bEast))
                    return TEXT("No safe entry for you and your car. Try again in a moment.");
            }
            else if (!ChoosePlayerStart_Implementation(PC))
                return TEXT("All entries to the city are occupied or contested. Try again in a moment.");
        }
    }
    const FString Error=Super::InitNewPlayer(PC,UniqueId,Options,FString());
    if (!Error.IsEmpty())
    {
        if (auto* DriverPC=Cast<AShadyportPlayerController>(PC); DriverPC && DriverPC->GarageVehicle.IsValid())
            DriverPC->GarageVehicle->ReleaseGarageOwner();
        return Error;
    }
    // 3 to 10 characters, or a unique PlayerNNNN: nobody joins without a name.
    // The host and solo player also get the name signed at the opening when the map opened without one.
    FString Wanted=UGameplayStatics::ParseOption(Options,TEXT("ShadyportName"));
    if (Wanted.IsEmpty() && PC->IsLocalController())
        if (const auto* Guild=GetGameInstance() ? GetGameInstance()->GetSubsystem<UShadyportGuild>() : nullptr) Wanted=Guild->TravelName();
    ChangeName(PC,ShadyportNametags::CleanName(Wanted,PS->GetPlayerId()),false);
    PS->SocialChallenge=FGuid::NewGuid().ToString(EGuidFormats::Digits);
    PS->ChallengeAt=FPlatformTime::Seconds();
    // Credentials expire independently of gameplay. Leaving a social guild must not break a rescue.
    FTimerHandle SocialLease;
    GetWorldTimerManager().SetTimer(SocialLease,FTimerDelegate::CreateWeakLambda(PS,[PS]()
    {
        const double Now=FPlatformTime::Seconds();
        auto* Mode=PS->GetWorld()->GetAuthGameMode<AShadyportGameMode>();
        if (Mode && PS->Squad && PS->SquadProfile!=INDEX_NONE && PS->Profile!=PS->SquadProfile)
            Mode->LeaveSquad(PS);
        if (!PS->PendingSquad.IsEmpty() && Now>=PS->ReservationUntil)
        {
            PS->PendingSquad.Reset(); PS->PendingGuild.Reset(); PS->ExpectedPlayer.Reset();
            if (auto* Player=Cast<AShadyportPlayerController>(PS->GetOwner()))
                Player->CityNotice(TEXT("Squad verification timed out. You are playing solo."));
        }
        if (PS->SocialPlayerId.IsEmpty() || Now<PS->ProofUntil) return;
        PS->SocialPlayerId.Reset(); PS->SocialName.Reset(); PS->GuildTag.Reset(); PS->GuildLook=-1;
        if (AActor* Controller=PS->GetOwner())
            if (auto* Chat=Controller->FindComponentByClass<UShadyportChatComponent>()) Chat->SetVerifiedGuild(FString());
        PS->ForceNetUpdate();
    }),2.f,true);
    PS->ForceNetUpdate();
    return FString();
}

void AShadyportGameMode::ChangeName(AController* Controller,const FString& NewName,bool bNameChange)
{
    const auto* PS=Controller ? Controller->GetPlayerState<APlayerState>() : nullptr;
    Super::ChangeName(Controller,ShadyportNametags::CleanName(NewName,PS ? PS->GetPlayerId() : 0),bNameChange);
}

void AShadyportGameMode::JoinGuildSquad(AShadyportPlayerState& PS,const FString& GuildSquad,const FString& Tag,const FString& Emblem)
{
    // The nametag shows what the service signed, not what the client claims.
    ShadyportGuildEmblem::FDesign Design;
    if (ShadyportGuildEmblem::ValidTag(Tag) && ShadyportGuildEmblem::Decode(Emblem,Design))
    {
        PS.GuildTag=Tag;
        PS.GuildLook=int32(ShadyportGuildEmblem::PackLook(Design));
        PS.bGuildSigned=true;
    }
    // The service id maps to one room squad id; the room still enforces three per squad.
    int32& Squad=GuildSquads.FindOrAdd(GuildSquad);
    if (!Squad) Squad=NextSquad++;
    int32 Members=0;
    for (const APlayerState* Other : GetGameState<AShadyportGameState>()->PlayerArray)
        if (const auto* Mine=Cast<AShadyportPlayerState>(Other); Mine && Mine!=&PS && Mine->Squad==Squad) ++Members;
    if (Members>=ShadyportDown::SquadSize) return;
    PS.Squad=Squad;
    PS.SquadProfile=PS.Profile;
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SQUAD guild=%s room=%d members=%d"),*GuildSquad,Squad,Members+1);
}

AActor* AShadyportGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
    auto* PS = Player ? Player->GetPlayerState<AShadyportPlayerState>() : nullptr;
    if (!PS) return Super::ChoosePlayerStart_Implementation(Player);
    if (const auto* GS=GetGameState<AShadyportGameState>(); GS && GS->bCity && !GS->Block)
    {
        const auto* PC=Cast<AShadyportPlayerController>(Player);
        const auto* Car=PC ? PC->GarageVehicle.Get() : nullptr;
        const int32 Preferred=Car && !Player->GetPawn() ? ShadyportMaps::Entries(GetWorld()).Nearest(Car->Home()) : INDEX_NONE;
        const auto Order=BahiaOrder(GetWorld(),Preferred);
#if !UE_BUILD_SHIPPING
        if (!Car && GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("FleetLineup")))
        {
            const FName RowTag(TEXT("BahiaFleetLineup"));
            for (TActorIterator<APlayerStart> It(GetWorld());It;++It)
                if (It->PlayerStartTag==RowTag) return *It;
            const auto& Models=AShadyportCar::GarageCars;
            const FCollisionQueryParams Query(SCENE_QUERY_STAT(FleetLineup),false);
            for (int32 Id:Order)
            for (double Offset:{-850.,850.})
            {
                const FVector Origin=ShadyportMaps::Entries(GetWorld()).Entries[Id].Floor();
                FVector Foot=Origin;
                if (!BahiaFree(*GetWorld(),Foot,Player->GetPawn())) continue;
                TArray<FVector> Spots;
                for (int32 Model:Models)
                {
                    FVector Spot=Origin+FVector(Offset,(Spots.Num()-(AShadyportCar::GarageCount-1)*.5)*500.,0);
                    if (!BahiaFloor(*GetWorld(),Spot)) break;
                    Spot.Z+=73.;
                    if (AShadyportCar::IsParkingBlocked(*GetWorld(),Model,Spot,Query)) break;
                    Spots.Add(Spot);
                }
                if (Spots.Num()!=AShadyportCar::GarageCount) continue;
                FActorSpawnParameters Spawn;
                Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                auto* Start=GetWorld()->SpawnActor<APlayerStart>(Foot,FRotator(0,Offset>0 ? 0. : 180.,0),Spawn);
                if (!Start) continue;
                Start->PlayerStartTag=RowTag;
                Start->SetActorEnableCollision(false);
                for (int32 I=0;I<Spots.Num();++I)
                {
                    auto* Vehicle=GetWorld()->SpawnActor<AShadyportCar>(Spots[I],FRotator::ZeroRotator,Spawn);
                    if (!Vehicle) continue;
                    Vehicle->bEast=PS->bEast;
                    Vehicle->SetGarageHome(Spots[I]);
                    if (!Vehicle->SelectFleetCar(Models[I])) { Vehicle->Destroy(); continue; }
                    Vehicle->Park();
                    UE_LOG(LogTemp,Display,TEXT("FLEET_ROW %d %s %s"),Models[I],Vehicle->FleetName(),*Spots[I].ToString());
                }
                return Start;
            }
            UE_LOG(LogTemp,Warning,TEXT("FLEET_ROW no space"));
        }
#endif
        for (double Lane : {0.,-650.,650.})
            for (int32 Id:Order)
            {
                const auto& Entry=ShadyportMaps::Entries(GetWorld()).Entries[Id];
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
                UE_LOG(LogTemp,Display,TEXT("BAHIA_ENTRY id=%d location=%s"),ShadyportMaps::Entries(GetWorld()).Ids[Id],*P.ToString());
                return Start;
            }
        return nullptr;
    }
    // Every tester starts beside the counters. A parked car also takes a position.
    if (ShadyportAlpha::Active(GetWorld()))
    {
        const int32 First=FMath::RandHelper(ShadyportAlpha::EntryCount);
        for (int32 I=0;I<ShadyportAlpha::EntryCount;++I)
        {
            const int32 Index=(I+First)%ShadyportAlpha::EntryCount;
            const FTransform Entry=ShadyportAlpha::Entry(Index);
            bool Taken=GetWorld()->OverlapBlockingTestByChannel(Entry.GetLocation(),FQuat::Identity,ECC_Pawn,
                FCollisionShape::MakeCapsule(44.f,90.f),FCollisionQueryParams(SCENE_QUERY_STAT(AlphaSpawn),false,Player->GetPawn()));
            for (TActorIterator<AShadyportCharacter> It(GetWorld());It && !Taken;++It)
                Taken=*It!=Player->GetPawn() && !It->Out() &&
                    FVector::DistSquared2D(It->GetActorLocation(),Entry.GetLocation())<14400.;
            if (Taken) continue;
            const FName Tag(*FString::Printf(TEXT("Alpha_%d"),Index));
            for (TActorIterator<APlayerStart> It(GetWorld());It;++It)
                if (It->PlayerStartTag==Tag) return *It;
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            auto* Start=GetWorld()->SpawnActor<APlayerStart>(Entry.GetLocation(),Entry.Rotator(),Params);
            if (!Start) continue;
            Start->PlayerStartTag=Tag;
            Start->SetActorEnableCollision(false);
            return Start;
        }
    }
    // TestZone has one entrance. Reserve a free position for each live visitor.
    if (const auto* GS=GetGameState<AShadyportGameState>(); GS && GS->Block)
    {
        const FVector Origin=GS->Block->Spawn(0);
        for (int32 I=0;I<32;++I)
        {
            const FVector P=Origin+FVector(-180*(I/8),180*((I%8+1)/2)*(I%2 ? 1 : -1),0);
            bool Taken=false;
            for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
                if (*It!=Player->GetPawn() && !It->Out() && FVector::DistSquared2D(It->GetActorLocation(),P)<14400.)
                { Taken=true; break; }
            if (Taken) continue;
            const FName Tag(*FString::Printf(TEXT("TestZone_%d"),I));
            for (TActorIterator<APlayerStart> It(GetWorld());It;++It)
                if (It->PlayerStartTag==Tag) return *It;
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            auto* Start=GetWorld()->SpawnActor<APlayerStart>(P,FRotator::ZeroRotator,Params);
            if (!Start) continue;
            Start->PlayerStartTag=Tag;
            Start->SetActorEnableCollision(false);
            return Start;
        }
    }
    return Super::ChoosePlayerStart_Implementation(Player);
}

void AShadyportGameMode::Publish()
{
    auto* GS = GetGameState<AShadyportGameState>();
    GS->Carrier = Rules.Owner;
    GS->Courier=Holder.Get();
    GS->Revision = Rules.Revision;
    GS->HoldStart = Rules.Started;
    GS->ForceNetUpdate();
}

void AShadyportGameMode::DropCase(bool bRecover)
{
    if (!Rules.Drop(Rules.Owner)) return;
    auto* GS = GetGameState<AShadyportGameState>();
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

void AShadyportGameMode::Interact(AShadyportCharacter* Player,int32 ExpectedRevision,bool bDrop)
{
    auto* GS = GetGameState<AShadyportGameState>();
    if (!bDrop && GS->Elapsed()>=0 && SquadInteract(Player)) return;
    if (!Player || !Player->OnFootNow() || ExpectedRevision != Rules.Revision ||
        GS->Elapsed()<0) return;
    if (GS->bCity)
    {
        auto* PS=Player->GetPlayerState<AShadyportPlayerState>();
        if (!PS) return;
        if (!GS->Block && TradeAction(Player,bDrop)) return;
        if (!bDrop && (PS->Profile!=ShadyportCity::Thief || GS->bLocked))
        {
            CityAction(Player,0);
            return;
        }
        if (PS->Profile!=ShadyportCity::Thief) return;
    }
    if (bDrop)
    {
        if (Holder.Get() == Player) DropCase(false);
        return;
    }
    if (Holder.Get()==Player)
    {
        if (auto* Car=AShadyportCar::Near(Player,true); Car && FMath::Abs(Car->Speed)<60) Store(Car);
        return;
    }
    if (Rules.Owner>=0) return;
    if (GS->Cargo)
    {
        if (AShadyportCar::Near(Player,true)!=GS->Cargo || FMath::Abs(GS->Cargo->Speed)>=60) return;
    }
    else if (FVector::DistSquared(Player->GetActorLocation(),GS->Bag) > FMath::Square(235.0)) return;
    FCollisionQueryParams Params(SCENE_QUERY_STAT(BagPickup),false,Player);
    if (!GS->Cargo && GetWorld()->LineTraceTestByChannel(Player->GetPawnViewLocation(),GS->Bag,ECC_Visibility,Params))
        return;
    if (GS->bCity && !GS->Block)
        if (auto* PC=Cast<AShadyportPlayerController>(Player->GetController()); PC && !PC->FieldFitsCase())
        {
            PC->CityNotice(TEXT("Free a two-by-two area for the bag"));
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
    if (Rules.Pickup(RunnerId(Player),ExpectedRevision))
    {
        GS->bFlying=false;
        if (GS->bCity) Player->GetPlayerState<AShadyportPlayerState>()->bWanted=true;
        Holder = Player;
        Publish();
    }
}

void AShadyportGameMode::ResetRunner(AShadyportCharacter* Player,bool bNewLife)
{
    if (!Player) return;
    const bool bKeep=!bNewLife && !Player->Out() && (Player->HP>0 || Player->bKnocked);
    const int32 HP=Player->HP,Armor=Player->Armor,DownHP=Player->DownHP,Charge=Player->Charge,SpareCharge=Player->SpareCharge;
    const bool bKnocked=Player->bKnocked;
    if (bKeep) Player->StopRescue(false);
    const auto Begin=[&](const FVector& Where,const FRotator& Facing)
    {
        Player->StartLife(Where,Facing);
        auto* Tester=Cast<AShadyportPlayerController>(Player->GetController());
        if (Tester && (!bKeep || !Tester->FieldReady())) Tester->EquipAlpha(*Player);
        if (Tester && !bKeep) Tester->RestockFieldAmmo();
        // Moving a living runner without a new life keeps the short protection.
        if (Tester && !bKeep && ShadyportAlpha::Active(GetWorld()))
            Player->ShieldUntil=Player->Clock()+ShadyportAlpha::EntryProtection;
        if (!bKeep) return;
        Player->HP=HP;
        Player->Charge=Charge;
        Player->SpareCharge=SpareCharge;
        Player->Armor=Armor;
        Player->bKnocked=bKnocked;
        Player->DownHP=DownHP;
        Player->ForceNetUpdate();
    };
    if (GetGameState<AShadyportGameState>()->bCity) ClearJob(Player);
    if (Player->Ride) Player->Dismount(true);
    if (Holder.Get()==Player) DropCase(true);
    if (auto* GS=GetGameState<AShadyportGameState>(); GS->Block && (Player->IsBot() || GetNetMode()==NM_Standalone))
    {
        Begin(GS->Block->Spawn(Player->BotNumber),GS->Block->Shop.bLab && Player->IsBot() ? FRotator(0,180,0) : FRotator::ZeroRotator);
        if (auto* PC=Player->GetController()) PC->SetControlRotation(FRotator::ZeroRotator);
        return;
    }
    if (AController* PC = Player->GetController())
    {
        AActor* Spawn = ChoosePlayerStart(PC);
        // Waiting out of play for a free entrance would turn a living runner's move into a new life.
        if (!Spawn && bKeep) Spawn = Super::ChoosePlayerStart_Implementation(PC);
        if (Spawn)
        {
            Begin(Spawn->GetActorLocation(),Spawn->GetActorRotation());
            PC->SetControlRotation(Spawn->GetActorRotation());
            if (auto* LocalPC=Cast<APlayerController>(PC))
                LocalPC->ClientSetRotation(Spawn->GetActorRotation(),true);
        }
        else if (!bKeep && GetGameState<AShadyportGameState>()->bCity)
        {
            Player->ReturnAt=Player->Clock()+1.;
            Player->ForceNetUpdate();
        }
    }
}

void AShadyportGameMode::LeavePlay(AController* Exiting)
{
    if (auto* P=Cast<AShadyportCharacter>(Exiting->GetPawn()); P && P->Ride) P->Dismount(true);
    if (Holder.IsValid() && Holder->GetController()==Exiting) DropCase(false);
    // Leaving the room leaves the squad; a knocked runner without a syringe is eliminated.
    LeaveSquad(Exiting->GetPlayerState<AShadyportPlayerState>());
}

void AShadyportGameMode::Logout(AController* Exiting)
{
    LeavePlay(Exiting);
    if (auto* DriverPC=Cast<AShadyportPlayerController>(Exiting); DriverPC && DriverPC->GarageVehicle.IsValid())
        DriverPC->GarageVehicle->ReleaseGarageOwner();
    Super::Logout(Exiting);
}

void AShadyportGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
#if !UE_BUILD_SHIPPING
    if (FShadyportDownTest::Enabled()) FShadyportDownTest::Tick(*this);
#endif
    auto* GS = GetGameState<AShadyportGameState>();
    if (!GS || GS->StartSeconds<0) return;
    if (GS->Block)
    {
        GS->Block->Step(*this);
        if (GS->Block->Shop.bLab)
        {
#if !UE_BUILD_SHIPPING
            if (bVaranda) AdvanceBag(DeltaSeconds);
#endif
            return;
        }
    }
    CityTick(DeltaSeconds);
}
