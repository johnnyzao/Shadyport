#include "ShadyportHomeMode.h"
#include "Farm/ShadyportFarmStore.h"
#include "Misc/FileHelper.h"
#include "HAL/PlatformProcess.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportHUD.h"
#include "ShadyportConnection.h"
#include "ShadyportAdminMenu.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/GameViewportClient.h"
#include "UnrealClient.h"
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
#if !UE_BUILD_SHIPPING
    FString FarmPath, FarmPhase;
    if (FParse::Param(FCommandLine::Get(),TEXT("FarmCapture")) &&
        FParse::Param(FCommandLine::Get(),TEXT("FarmFull")) &&
        FParse::Value(FCommandLine::Get(),TEXT("ShadyportBayProbe="),FarmPath) && !FarmPath.IsEmpty())
    {
        using namespace ShadyportFarm;
        auto& Account=LocalWallet();
        auto& Farm=GetStore(Account);
        const auto Now=FDateTime::UtcNow().ToUnixTimestamp();
        Report Summary{};
        Receipt Supplies{"10000000-0000-4000-8000-000000000003",{}};
        Supplies.Items.Cuttings=11;
        Supplies.Items.Cards[0]=1;
        bool Ok=Farm.Open(Now,Summary) && Farm.Receive(Supplies);
        for (int I : {0,0,1,2,3,4,5}) Ok=Ok && Farm.Execute(Now,{Action::Upgrade,I},Account);
        for (int I=0;I<12;++I) Ok=Ok && Farm.Execute(Now,{Action::Plant,I},Account);
        Ok=Ok && Farm.Execute(Now,{Action::Learn,0},Account);
        for (int I=0;I<3;++I) Ok=Ok && Farm.Execute(Now,{Action::Craft,0},Account);
        Ok=Ok && Farm.Open(Now+363*60,Summary) && Farm.Open(Now,Summary);
        UE_LOG(LogTemp,Display,TEXT("FARM_FULL ok=%d bags=%d parts=%d"),int32(Ok),Farm.View().Bags,Farm.View().Locker[0]);
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("FarmTest")) &&
        FParse::Value(FCommandLine::Get(),TEXT("ShadyportBayProbe="),FarmPath) && !FarmPath.IsEmpty() &&
        FParse::Value(FCommandLine::Get(),TEXT("FarmPhase="),FarmPhase))
    {
        const bool Ok=[&]() -> bool
        {
            using namespace ShadyportFarm;
            if (FarmPhase==TEXT("before") || FarmPhase==TEXT("after") ||
                FarmPhase==TEXT("recover") || FarmPhase==TEXT("verify"))
            {
                struct FProbeWallet final : Wallet
                {
                    FString File,Phase;
                    bool Read(int& Amount) override
                    {
                        FString Value;
                        if (!FFileHelper::LoadFileToString(Value,*File)) return false;
                        Amount=FCString::Atoi(*Value);
                        return true;
                    }
                    bool Write(int Amount)
                    {
                        return FFileHelper::SaveStringToFile(FString::FromInt(Amount),*File,
                            FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
                    }
                    bool Debit(int Before,int After) override
                    {
                        if (Before!=10000 || After!=5000 || (Phase==TEXT("after") && !Write(After))) return false;
                        UE_LOG(LogTemp,Display,TEXT("FARM_PAUSED %s"),*Phase);
                        FPlatformProcess::Sleep(30.f);
                        return Phase==TEXT("after");
                    }
                };
                static FProbeWallet ProbeWallet;
                ProbeWallet.File=FarmPath+TEXT(".balance");
                ProbeWallet.Phase=FarmPhase;
                const bool Buying=FarmPhase==TEXT("before") || FarmPhase==TEXT("after");
                if (Buying && !ProbeWallet.Write(10000)) return false;
                auto& TestStore=GetStore(ProbeWallet);
                Report Changes{};
                if (!TestStore.Open(1800000000,Changes)) return false;
                if (!Buying) return true;
                TestStore.Execute(1800000000,{Action::Upgrade,0},ProbeWallet);
                return false;
            }
            auto& Account=LocalWallet();
            auto& Farm=GetStore(Account);
            Report R{};
            constexpr Time StartUtc=1800000000;
            if (FarmPhase==TEXT("pairbag"))
            {
                const Time Stamp=FDateTime::UtcNow().ToUnixTimestamp();
                Receipt Supply{"10000000-0000-4000-8000-000000000009",{}};
                Supply.Items.Bags=1;
                return Farm.Open(Stamp,R) && Farm.Receive(Supply) &&
                    Farm.Execute(Stamp,{Action::Pack,0},Account) && Farm.View().Cargo.Bags==1;
            }

            const bool Seed=FarmPhase==TEXT("seed");
            const Time T=Seed ? StartUtc : StartUtc+36000;
            if (!Farm.Open(T,R)) return false;
            if (Seed)
                return Farm.View().Depot.Cuttings==1 && Farm.Execute(T,{Action::Plant,0},Account)
                    && Farm.View().Depot.Cuttings==0 && Farm.View().Pots[0].Ready==T+3600;
            const State& S=Farm.View();
            if (S.Bags!=8 || S.Leaves!=8 || S.Pots[0].Harvests!=8) return false;
            Receipt First{"10000000-0000-4000-8000-000000000001",{}};
            First.Items.Cuttings=1;
            if (FarmPhase==TEXT("resume"))
            {
                if (S.Depot.Cuttings || !Farm.Receive(First)) return false;
                Receipt Next{"10000000-0000-4000-8000-000000000002",{}};
                Next.Items.Plans[0]=1;
                if (!Farm.Receive(Next)) return false;
            }
            else if (S.Depot.Cuttings!=1) return false;
            if (!Farm.Receive(First) || Farm.View().Depot.Cuttings!=1) return false;
            if (FarmPhase==TEXT("restore")) return Farm.View().Depot.Plans[0]==1;
            if (FarmPhase==TEXT("replay"))
            {
                if (!Farm.Execute(T,{Action::CollectBag},Account) ||
                    !Farm.Execute(T,{Action::Pack,0},Account)) return false;
                Receipt Trip{};
                if (!Farm.Depart(Trip) || Trip.Items.Bags!=1 || !Farm.Resolve(Trip.Id,false)) return false;
                Farm.Resolve(Trip.Id,false);
                return Farm.View().Depot.Bags==1 && !Farm.View().Cargo.Bags;
            }
            return FarmPhase==TEXT("resume");
        }();
        UE_LOG(LogTemp,Display,TEXT("%s %s"),Ok ? TEXT("FARM_PASS") : TEXT("FARM_FAIL"),*FarmPhase);
        FPlatformMisc::RequestExit(false);
        return;
    }
#endif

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
    if (auto* PC=Cast<AShadyportPlayerController>(GetWorld()->GetFirstPlayerController()))
        Bunker.Tick(*PC,Dt);
    auto* Player=UGameplayStatics::GetPlayerCharacter(this,0);
    if (Player && Player->GetActorLocation().Z < -350 && !Bunker.Contains(Player->GetActorLocation()))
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
    FString CaptureProbe;
    if (FParse::Param(FCommandLine::Get(),TEXT("FarmCapture")) &&
        FParse::Value(FCommandLine::Get(),TEXT("ShadyportBayProbe="),CaptureProbe) && !CaptureProbe.IsEmpty())
    {
        FTimerHandle CaptureTimer;
        GetWorldTimerManager().SetTimer(CaptureTimer,FTimerDelegate::CreateWeakLambda(this,[this,CaptureProbe]()
        {
            auto* Player=UGameplayStatics::GetPlayerCharacter(this,0);
            if (!Player) return;
            Player->TeleportTo(ShadyportFarm::FStations::Hatch()+FVector(-145,0,96),FRotator::ZeroRotator);
            FTimerHandle EnterTimer;
            GetWorldTimerManager().SetTimer(EnterTimer,FTimerDelegate::CreateWeakLambda(this,[this]()
            {
                Bunker.Use();
            }),1.f,false);
            FTimerHandle PhotoTimer;
            GetWorldTimerManager().SetTimer(PhotoTimer,FTimerDelegate::CreateWeakLambda(this,[this,CaptureProbe]()
            {
                const auto* Pawn=UGameplayStatics::GetPlayerCharacter(this,0);
                const bool Inside=Pawn && Bunker.Contains(Pawn->GetActorLocation());
                UE_LOG(LogTemp,Display,TEXT("FARM_CAPTURE inside=%d"),int32(Inside));
                FScreenshotRequest::RequestScreenshot(CaptureProbe+TEXT(".png"),false,false);
            }),8.f,false);
        }),3.f,false);
        return;
    }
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
