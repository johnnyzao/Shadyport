#include "ShadyportHomeMode.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportHUD.h"
#include "ShadyportConnection.h"
#include "ShadyportAdminMenu.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

AShadyportHomeMode::AShadyportHomeMode()
{
    PrimaryActorTick.bCanEverTick=true;
    DefaultPawnClass=AShadyportCharacter::StaticClass();
    PlayerControllerClass=AShadyportPlayerController::StaticClass();
    HUDClass=AShadyportHUD::StaticClass();
    PlayerStateClass=AShadyportPlayerState::StaticClass();
    GameStateClass=AShadyportGameState::StaticClass();
}

void AShadyportHomeMode::Travel(UObject* Context)
{
    // Reuse the empty, lit level with a playable controller instead of the gallery.
    UGameplayStatics::OpenLevel(Context,TEXT("/Game/Shadyport/Maps/Menu"),true,TEXT("game=/Script/Shadyport.ShadyportHomeMode"));
}

void AShadyportHomeMode::InitGameState()
{
    Super::InitGameState();
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto Slab=[&](FVector Point,FVector Size,const TCHAR* Material)
    {
        auto* Actor=GetWorld()->SpawnActor<AStaticMeshActor>(Point,FRotator::ZeroRotator);
        auto* Mesh=Actor->GetStaticMeshComponent();
        Mesh->SetMobility(EComponentMobility::Movable);
        Mesh->SetStaticMesh(Cube);
        Mesh->SetWorldScale3D(Size/100.);
        Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,Material));
        Mesh->SetCollisionProfileName(TEXT("BlockAll"));
    };
    Slab({0,0,-162},{90000,90000,300},TEXT("/Game/Shadyport/Art/Barro/M_hill.M_hill"));
    Slab({0,0,-10},{12000,9000,20},TEXT("/Game/Shadyport/Art/Barro/M_sand.M_sand"));
    // Flush surveying marks along the edge of the empty lot.
    for (int Side : {-1,1})
    {
        for (int I=-5;I<=5;++I)
            Slab({I*1000.,Side*4450.,.5},{90,14,1},TEXT("/Game/Shadyport/Art/Barro/M_ivory.M_ivory"));
        for (int I=-4;I<=4;++I)
            Slab({Side*5950.,I*1000.,.5},{14,90,1},TEXT("/Game/Shadyport/Art/Barro/M_ivory.M_ivory"));
    }
}

void AShadyportHomeMode::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* Player=UGameplayStatics::GetPlayerCharacter(this,0);
    if (Player && Player->GetActorLocation().Z < -350)
    {
        Player->GetCharacterMovement()->StopMovementImmediately();
        Player->TeleportTo(FVector(-800,0,130),FRotator::ZeroRotator);
    }
}

void AShadyportHomeMode::BeginPlay()
{
    Super::BeginPlay();
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_HOME ready"));
#if !UE_BUILD_SHIPPING
    if (!FParse::Param(FCommandLine::Get(),TEXT("GalleryTest"))) return;
    FTimerHandle Timer;
    GetWorldTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(this,[this]()
    {
        auto* PC=Cast<AShadyportPlayerController>(GetWorld()->GetFirstPlayerController());
        auto* Player=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
        bool Ok=Player && Player->GetCharacterMovement()->IsMovingOnGround() && PC->AdminMode() && PC->Admin;
        auto Press=[&](FKey Key)
        {
            for (bool Down : {true,false})
                PC->InputKey(FInputKeyEventArgs(GetWorld()->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                    Key,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
        };
        if (Ok)
        {
            Press(EKeys::K);
            Ok=PC->Admin->bOpen;
            Press(EKeys::Escape);
            Press(ShadyportKeys::Get(EShadyportAction::Flight));
            Ok=Ok && Player->GetCharacterMovement()->IsFlying();
            Press(ShadyportKeys::Get(EShadyportAction::Flight));
            Ok=Ok && !Player->GetCharacterMovement()->IsFlying();
        }
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_HOME %s"),Ok ? TEXT("PASS") : TEXT("FAIL"));
        if (!Ok) { FPlatformMisc::RequestExit(false); return; }
        FString Dir;
        if (FParse::Value(FCommandLine::Get(),TEXT("GalleryShots="),Dir))
            FScreenshotRequest::RequestScreenshot(Dir/TEXT("base.png"),true,false);
        Press(EKeys::Escape);
    }),2.f,false);
#endif
}
