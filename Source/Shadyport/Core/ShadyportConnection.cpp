#include "ShadyportConnection.h"
#include "ShadyportSCView.h"
#include "Heists/Missions/HeistMissions.h"
#include "Heists/ShadyportCaseWatch.h"
#include "ShadyportChatComponent.h"
#include "ShadyportVoiceComponent.h"
#include "ShadyportText.h"
#include "ShadyportAdminMenu.h"
#include "ShadyportAlpha.h"
#include "ShadyportAlphaNet.h"
#include "ShadyportBlock.h"
#include "ShadyportCar.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ShadyportFonts.h"
#include "ShadyportSettings.h"
#include "Misc/ConfigCacheIni.h"
#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"

namespace ShadyportConnection
{
    constexpr auto HostLost=TEXT("Connection to the host lost.");
}

void UShadyportConnection::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
#if !UE_BUILD_SHIPPING
    FShadyportAlphaNet::Start(*this);
#endif
    GEngine->OnNetworkFailure().AddWeakLambda(this,[this](UWorld* World,UNetDriver* Driver,
        ENetworkFailure::Type Type,const FString& Error)
    {
        if (World && World->GetGameInstance()!=GetGameInstance()) return;
        if (Driver && Driver->NetDriverName!=NAME_GameNetDriver && Driver->NetDriverName!=NAME_PendingNetDriver) return;
        if (World && World->GetNetMode()==NM_ListenServer) return;
        // AGameSession also checks MaxPlayers between PreLogin and InitNewPlayer.
        const bool bVersion=Type==ENetworkFailure::OutdatedClient || Type==ENetworkFailure::OutdatedServer;
        const bool bFull=Error.Contains(ShadyportConnection::Full) || Error.Contains(TEXT("Server full."));
        if (!bFull && Notice==ShadyportConnection::Full) return;
        if (!bVersion && Notice==ShadyportConnection::Version) return;
        Notice=bFull ? ShadyportConnection::Full : bVersion ? ShadyportConnection::Version :
            Type==ENetworkFailure::PendingConnectionFailure ? TEXT("Could not join the match.") :
            ShadyportConnection::HostLost;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CONNECTION %s %s"),bFull ? TEXT("FULL") : bVersion ? TEXT("VERSION") : TEXT("LOST"),*Notice);
    });
    // Other default maps may have no gameplay HUD. Keep the notice above their UI.
    FCoreUObjectDelegates::PostLoadMapWithWorld.AddWeakLambda(this,[this](UWorld* World)
    {
        if (Notice.IsEmpty() || !World || World->GetGameInstance()!=GetGameInstance() ||
            World->GetNetMode()!=NM_Standalone || World->GetAuthGameMode<AShadyportGameMode>()) return;
#if !UE_BUILD_SHIPPING
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CONNECTION RETURN map=%s"),*World->GetOutermost()->GetName());
#endif
        if (!FApp::CanEverRender()) return;
        auto* Viewport=World->GetGameViewport();
        if (!Viewport) return;
        const auto Banner=SNew(SBorder).Visibility(EVisibility::HitTestInvisible)
            .HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(12)
            .BorderImage(FCoreStyle::Get().GetBrush("NoBorder"))
            [
                SNew(SBorder).Padding(12).BorderBackgroundColor(FLinearColor(.02f,.04f,.08f))
                [
                    SNew(STextBlock).Font(ShadyportType::Font(ShadyportType::EFace::Text,11)).ColorAndOpacity(FLinearColor::White)
                    .Text(FText::FromString(ShadyportText::Show(Notice==ShadyportConnection::Version ? Notice :
                        Notice+TEXT("   Check the address and try again."))))
                ]
            ];
        Viewport->AddViewportWidgetContent(Banner,100);
        const bool bHostLost=Notice==ShadyportConnection::HostLost;
        if (bHostLost) HostNotice=Banner;
        Notice.Reset();
        FTimerHandle Expire;
        World->GetTimerManager().SetTimer(Expire,FTimerDelegate::CreateWeakLambda(Viewport,[Viewport,Banner](){
            Viewport->RemoveViewportWidgetContent(Banner);
        }),bHostLost ? 5.f : 20.f,false);
    });
}

void UShadyportConnection::Deinitialize()
{
    if (GEngine) GEngine->OnNetworkFailure().RemoveAll(this);
    FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
    Super::Deinitialize();
}

void AShadyportPlayerController::PawnLeavingGame()
{
    // The engine destroys the pawn before AController::Destroyed calls Logout.
    if (auto* Mode=GetWorld()->GetAuthGameMode<AShadyportGameMode>()) Mode->LeavePlay(this);
    Super::PawnLeavingGame();
}

bool AShadyportPlayerController::AdminMode() const
{
    return bAdminMode || ShadyportAlpha::Active(GetWorld());
}

FShadyportAdminMenu& AShadyportPlayerController::AdminMenu()
{
    if (!Admin) Admin=MakeShared<FShadyportAdminMenu>();
    return *Admin;
}

void AShadyportPlayerController::ApplyAdminFlight(AShadyportCharacter& Runner,bool bFly)
{
    auto* Move=Runner.GetCharacterMovement();
    if (!Move || bFly==Move->IsFlying()) return;
    const auto* State=GetWorld()->GetGameState<AShadyportGameState>();
    const bool bLab=State && State->Block && State->Block->Shop.bLab;
    Move->StopMovementImmediately();
    if (bFly) FlightWalkAcceleration=Move->MaxAcceleration;
    Move->MaxFlySpeed=bLab ? 5400.f : 1800.f;
    Move->BrakingDecelerationFlying=bLab ? 24000.f : 5000.f;
    if (bLab && bFly) Move->MaxAcceleration=20000.f;
    else if (!bFly && FlightWalkAcceleration>0.f) Move->MaxAcceleration=FlightWalkAcceleration;
    if (!bFly && !Runner.CanExitNoclip())
        Runner.SetActorLocation(Runner.LastClearPosition,false,nullptr,ETeleportType::TeleportPhysics);
    Move->SetMovementMode(bFly ? MOVE_Flying : MOVE_Falling);
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_ADMIN flight=%d server=%d"),int32(bFly),int32(HasAuthority()));
}

bool AShadyportPlayerController::ToggleAdminFlight(AShadyportCharacter& Runner)
{
    if (!AdminMode() || Runner.Ride || Runner.Out() || GetPawn()!=&Runner) return false;
    const bool bFly=!Runner.GetCharacterMovement()->IsFlying();
    ApplyAdminFlight(Runner,bFly);
    if (!HasAuthority()) ServerAdminFlight(bFly);
    return bFly;
}

void AShadyportPlayerController::ServerAdminFlight_Implementation(bool bFly)
{
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    if (!AdminMode() || !Runner || Runner->Ride || Runner->Out()) return;
    ApplyAdminFlight(*Runner,bFly);
}

void AShadyportPlayerController::ServerAdminItem_Implementation(uint8 Kind,int32 Index,const FString& Path,const FString& Name,bool bGround)
{
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    // Only the project's own assets, the same ones the catalogue lists.
    if (!AdminMode() || !Runner || Kind>FShadyportAdminMenu::TestAction ||
        (!Path.IsEmpty() && !Path.StartsWith(TEXT("/Game/Shadyport/")))) return;
    FShadyportAdminMenu::FEntry Entry;
    Entry.Kind=FShadyportAdminMenu::EKind(Kind);
    Entry.Index=Index;
    Entry.AssetPath=Path;
    Entry.Name=Name.Left(80);
    auto& Menu=AdminMenu();
    Menu.Apply(*this,*Runner,Entry,bGround);
    ClientAdminStatus(Menu.Status,Menu.SpawnedCount());
}

void AShadyportPlayerController::ServerAdminClear_Implementation()
{
    if (!AdminMode()) return;
    auto& Menu=AdminMenu();
    Menu.ClearSpawned(*this);
    ClientAdminStatus(Menu.Status,0);
}

void AShadyportPlayerController::ClientAdminStatus_Implementation(const FString& Status,int32 Spawned)
{
    auto& Menu=AdminMenu();
    Menu.Status=Status;
    Menu.RemoteSpawned=Spawned;
}

void AShadyportPlayerController::ServerTestZoneEquip_Implementation(int32 Design,int32 Rarity)
{
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    if (!Runner || !FShadyportBlockShop::Available(*Runner)) return;
    // Only the admin menu chooses a rarity; the server ignores it from anyone else.
    if (!EquipTestZoneItem(*Runner,Design,AdminMode() ? Rarity : INDEX_NONE)) CityNotice(TEXT("No space in backpack"),true);
}

void AShadyportPlayerController::ServerTestZoneAmmo_Implementation(int32 Ammo)
{
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    if (!Runner || !FShadyportBlockShop::Available(*Runner)) return;
    if (!BuyTestZoneAmmo(Ammo)) CityNotice(TEXT("No space in backpack"),true);
}

void AShadyportPlayerController::ServerTestZoneCar_Implementation(int32 Model,int32 Coat)
{
    auto* State=GetWorld()->GetGameState<AShadyportGameState>();
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    if (!AdminMode() || !State || !State->Block || !Runner || !FShadyportBlockShop::Available(*Runner)) return;
    State->Block->Shop.DeliverCar(*this,Model,Coat);
}

void AShadyportPlayerController::ServerTestZonePractice_Implementation(EShadyportTestZonePractice Action)
{
    auto* World=GetWorld();
    auto* State=World->GetGameState<AShadyportGameState>();
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    if (!AdminMode() || !State || !State->Block || !Runner) return;
    const bool Solo=GetNetMode()==NM_Standalone && !ShadyportAlpha::Active(World);
    if (!Solo && !ShadyportAlpha::Active(World)) return;
    auto& TestZone=*State->Block;
    switch (Action)
    {
    case EShadyportTestZonePractice::Restart:
        if (auto* Game=World->GetAuthGameMode<AShadyportGameMode>())
        {
            if (Runner->GetCharacterMovement()->IsFlying()) ApplyAdminFlight(*Runner,false);
            if (Solo) { TestZone.Reset(*Game,false); return; }
            Game->ResetRunner(Runner,true);
            ResetTestZoneInventory(*Runner);
            TestZone.Shop.ClearDeliveredCars(*this);
            CityNotice(TEXT("TestZone   /   Free practice"));
        }
        break;
    case EShadyportTestZonePractice::ClearCars:
        if (Runner->Ride) CityNotice(TEXT("Exit the car before clearing the TestZone"),true);
        else
        {
            int32 Cleared=TestZone.Shop.ClearDeliveredCars(*this);
            if (Admin)
            {
                for (auto& Ref:Admin->Spawned)
                    if (auto* Car=Cast<AShadyportCar>(Ref.Get()); Car && !Car->Driver && !Car->Seats() && Car->Destroy()) ++Cleared;
                Admin->Spawned.RemoveAll([](const auto& Ref){ return !Ref.IsValid(); });
                if (!IsLocalController()) ClientAdminStatus(FString(),Admin->SpawnedCount());
            }
            CityNotice(Cleared ? TEXT("Your empty cars were cleared") : TEXT("No empty cars of yours to clear"));
        }
        break;
    case EShadyportTestZonePractice::Targets:
        TestZone.GoToTargets(*this);
        break;
    }
}

AShadyportPlayerController::AShadyportPlayerController()
{
    CreateDefaultSubobject<UHeistMissions>(TEXT("HeistMissions"));
    CreateDefaultSubobject<UShadyportCaseWatch>(TEXT("CaseWatch"));
    CreateDefaultSubobject<UShadyportVoiceComponent>(TEXT("SquadVoice"));
    Chat=CreateDefaultSubobject<UShadyportChatComponent>(TEXT("MatchChat"));
}

void AShadyportPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    bShowMouseCursor=false;
    SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
#if !UE_BUILD_SHIPPING
    bAdminMode=GetNetMode()==NM_Standalone;
#else
    bAdminMode=GetNetMode()==NM_Standalone && GetWorld() && GetWorld()->URL.HasOption(TEXT("Admin"));
#endif
    if (AdminMode()) AdminMenu();
    ShadyportSCView::BeginTrial(*this);
#if !UE_BUILD_SHIPPING
    extern void RunShadyportSCProbe(APlayerController&);
    RunShadyportSCProbe(*this);
#endif
    if (GetNetMode()!=NM_Standalone)
        GetGameInstance()->GetSubsystem<UShadyportConnection>()->Notice.Reset();
#if !UE_BUILD_SHIPPING
    if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportBayProbe="),ProbePath) && !ProbePath.IsEmpty())
        GetWorldTimerManager().SetTimer(ProbeTimer,this,&AShadyportPlayerController::Probe,.25f,true);
#endif
}
