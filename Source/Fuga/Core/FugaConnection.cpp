#include "FugaConnection.h"
#include "FugaAdminMenu.h"
#include "FugaSettings.h"
#include "Misc/ConfigCacheIni.h"
#include "FugaGame.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/NetDriver.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"

void UFugaConnection::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    GEngine->OnNetworkFailure().AddWeakLambda(this,[this](UWorld* World,UNetDriver* Driver,
        ENetworkFailure::Type Type,const FString& Error)
    {
        if (World && World->GetGameInstance()!=GetGameInstance()) return;
        if (Driver && Driver->NetDriverName!=NAME_GameNetDriver && Driver->NetDriverName!=NAME_PendingNetDriver) return;
        if (World && World->GetNetMode()==NM_ListenServer) return;
        // AGameSession also checks MaxPlayers between PreLogin and InitNewPlayer.
        const bool bFull=Error.Contains(FugaConnection::Full) || Error.Contains(TEXT("Server full."));
        if (!bFull && Notice==FugaConnection::Full) return;
        Notice=bFull ? FugaConnection::Full :
            Type==ENetworkFailure::PendingConnectionFailure ? TEXT("Não foi possível entrar na partida.") :
            TEXT("Ligação ao anfitrião perdida.");
        UE_LOG(LogTemp,Display,TEXT("FUGA_CONNECTION %s %s"),bFull ? TEXT("FULL") : TEXT("LOST"),*Notice);
    });
    // Other default maps may have no gameplay HUD. Keep the notice above their UI.
    FCoreUObjectDelegates::PostLoadMapWithWorld.AddWeakLambda(this,[this](UWorld* World)
    {
        if (Notice.IsEmpty() || !World || World->GetGameInstance()!=GetGameInstance() ||
            World->GetNetMode()!=NM_Standalone || World->GetAuthGameMode<AFugaGameMode>()) return;
#if !UE_BUILD_SHIPPING
        UE_LOG(LogTemp,Display,TEXT("FUGA_CONNECTION RETURN map=%s"),*World->GetOutermost()->GetName());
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
                    SNew(STextBlock).ColorAndOpacity(FLinearColor::White)
                    .Text(FText::FromString(Notice+TEXT("   Confirma o endereço na base e tenta de novo.")))
                ]
            ];
        Viewport->AddViewportWidgetContent(Banner,100);
        Notice.Reset();
        FTimerHandle Expire;
        World->GetTimerManager().SetTimer(Expire,FTimerDelegate::CreateWeakLambda(Viewport,[Viewport,Banner](){
            Viewport->RemoveViewportWidgetContent(Banner);
        }),20.f,false);
    });
}

void UFugaConnection::Deinitialize()
{
    if (GEngine) GEngine->OnNetworkFailure().RemoveAll(this);
    FCoreUObjectDelegates::PostLoadMapWithWorld.RemoveAll(this);
    Super::Deinitialize();
}

void AFugaPlayerController::PawnLeavingGame()
{
    // The engine destroys the pawn before AController::Destroyed calls Logout.
    if (auto* Mode=GetWorld()->GetAuthGameMode<AFugaGameMode>()) Mode->LeavePlay(this);
    Super::PawnLeavingGame();
}

void AFugaPlayerController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController()) return;
    if (GConfig && !GGameUserSettingsIni.IsEmpty())
        GConfig->GetInt(FugaSettings::Section,TEXT("PingMouseButton"),PingChoice,GGameUserSettingsIni);
    PingChoice=FMath::Clamp(PingChoice,0,2);
    bShowMouseCursor=false;
    SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
#if !UE_BUILD_SHIPPING
    bAdminMode=GetNetMode()==NM_Standalone;
#else
    bAdminMode=GetNetMode()==NM_Standalone && GetWorld() && GetWorld()->URL.HasOption(TEXT("Admin"));
#endif
    if (bAdminMode) Admin=MakeShared<FFugaAdminMenu>();
    if (GetNetMode()!=NM_Standalone)
        GetGameInstance()->GetSubsystem<UFugaConnection>()->Notice.Reset();
#if !UE_BUILD_SHIPPING
    if ((FParse::Value(FCommandLine::Get(),TEXT("FugaTeamProbe="),ProbePath) ||
        FParse::Value(FCommandLine::Get(),TEXT("FugaBayProbe="),ProbePath)) && !ProbePath.IsEmpty())
        GetWorldTimerManager().SetTimer(ProbeTimer,this,&AFugaPlayerController::Probe,.25f,true);
#endif
}
