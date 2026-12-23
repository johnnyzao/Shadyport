#include "ShadyportWalkthrough.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "GameFramework/PlayerState.h"
#include "ShadyportCar.h"
#include "ShadyportBlock.h"
#include "ShadyportInteraction.h"
#include "Components/BoxComponent.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

namespace ShadyportWalkthrough
{
static const FVector BalconyRoad=FShadyportBlock::Origin+FVector(0,8175,0);

void BuildBalconyPlatform(UWorld& World)
{
    // Match the case flight height while using the TestZone track as the road.
    auto* Fixture=World.SpawnActor<AActor>();
    auto* Box=NewObject<UBoxComponent>(Fixture);
    Fixture->SetRootComponent(Box);
    Box->SetBoxExtent(FVector(300,1200,100));
    Box->SetCollisionProfileName(TEXT("BlockAll"));
    Box->RegisterComponent();
    Box->SetWorldLocation(BalconyRoad+FVector(1100,0,100));
}

void TickBalcony(AShadyportCharacter& Runner)
{
    auto* W=Runner.GetWorld();
    auto* PC=CastChecked<APlayerController>(Runner.GetController());
    const auto* GS=W->GetGameState<AShadyportGameState>();
    const double Now=W->GetTimeSeconds();
    static int32 Step=0, Revision=0;
    static double Since=Now;
    static bool Done=false;
    if (Done) return;
    static bool PlatformBuilt=false;
    if (!PlatformBuilt)
    {
        BuildBalconyPlatform(*W);
        PlatformBuilt=true;
    }
    auto Finish=[&](bool Ok)
    {
        Done=true;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s Balcony step=%d rev=%d pos=%s bag=%s owner=%d flying=%d car=%d RTT=%.1fms"),
            Ok ? TEXT("PASS") : TEXT("FAIL"),Step,GS->Revision,*Runner.GetActorLocation().ToString(),
            *GS->Bag.ToString(),GS->Carrier,int32(GS->bFlying),GS->Cargo ? int32(GS->Cargo->bEast) : -1,
            Runner.GetPlayerState()->GetPingInMilliseconds());
    };
    auto Next=[&]()
    {
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CHECK step=%d dt=%.3fs rev=%d owner=%d flying=%d car=%d open=%d speed=%.1f bag=%s"),
            Step,Now-Since,GS->Revision,GS->Carrier,int32(GS->bFlying),GS->Cargo ? int32(GS->Cargo->bEast) : -1,
            GS->Cargo ? int32(GS->Cargo->bOpen) : -1,GS->Cargo ? GS->Cargo->Speed : 0.f,*GS->Bag.ToString());
        ++Step;
        Since=Now;
    };
    auto Key=[&](FKey K,bool Down)
    {
        if (PC->IsInputKeyDown(K)!=Down)
            PC->InputKey(FInputKeyEventArgs(W->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                K,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    };
    auto Photo=[](const TCHAR* Name)
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportCapture")))
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/Name,false,false);
    };
    const double Wait=Now-Since;
    const bool Air=GS->bFlying && !GS->Cargo && !GS->Courier && GS->Carrier<0;
    const bool Ground=!GS->bLocked && !GS->bFlying && !GS->Cargo && !GS->Courier && GS->Carrier<0;
    const bool Caught=GS->Cargo && !GS->bFlying && !GS->Courier && GS->Carrier<0 &&
        !GS->Cargo->bOpen && GS->Cargo->OpenAngle<1 && GS->Cargo->Speed>500;
    // Match Walkthrough.ps1's startup allowance only while waiting for the peer.
    const bool WaitingForPeer=Step==0 && W->GetNetMode()==NM_ListenServer;
    if (Wait>(WaitingForPeer ? 180. : 25.)) { Finish(false); return; }
    if (W->GetNetMode()==NM_Client)
    {
        // Verify both vehicles by their fixture identity, independently of player profile.
        if (Step==0 && Air) { Revision=GS->Revision; Next(); }
        if (Step==1 && Caught && GS->Revision==Revision+1 && !GS->Cargo->bEast) Next();
        if (Step==2 && Air && GS->Revision==Revision+3) Next();
        if (Step==3 && Caught && GS->Revision==Revision+4 && GS->Cargo->bEast) Next();
        if (Step==4 && Air && GS->Revision==Revision+6) Next();
        if (Step==5 && Ground && GS->Revision==Revision+7) Next();
        if (Step==6 && GS->Courier && !Runner.HasCase() && GS->Revision==Revision+8) Next();
        if (Step==7 && Runner.HasCase() && GS->Revision==Revision+10 && !GS->bFlying && !GS->Cargo &&
            GS->Carrier==Runner.GetPlayerState()->GetPlayerId())
        {
            Next();
            Finish(true);
            PC->ConsoleCommand(TEXT("disconnect"));
        }
        return;
    }
    auto* GM=W->GetAuthGameMode<AShadyportGameMode>();
    AShadyportCharacter* Other=nullptr;
    for (TActorIterator<AShadyportCharacter> It(W);It;++It)
        if (*It!=&Runner && !It->IsBot() && It->GetController()) Other=*It;
    const bool Pair=W->GetNetMode()==NM_ListenServer;
    if (Step==0)
    {
        if (Pair)
        {
            // The server can spawn the pawn while the client is still loading.
            // Wait for possession so the client observes the first throw too.
            const auto* Remote=Other ? Cast<APlayerController>(Other->GetController()) : nullptr;
            if (!Remote || Remote->AcknowledgedPawn.Get()!=Other) return;
        }
        if (!GM->Trial) GM->PrepareTrial(1);
        if (!Runner.HasCase()) return;
        if (Other) Other->StartLife(BalconyRoad+FVector(1310,-220,294),FRotator::ZeroRotator);
        Next();
    }
    else if (Step==1 || Step==4 || Step==7)
    {
        if (Step!=1 && Wait>1.95) { Finish(false); return; }
        if (!Runner.HasCase() || GM->Trial!=(Step+2)/3 || Wait<(Step==1 ? 2. : .45)) return;
        Revision=GS->Revision;
        GM->Throw(&Runner,Revision-1);
        if (!Runner.HasCase()) { Finish(false); return; }
        Key(ShadyportKeys::Get(EShadyportAction::Pass),true);
        Next();
    }
    else if ((Step==2 || Step==5 || Step==8) && Air && GS->Revision==Revision+1)
    {
        Key(ShadyportKeys::Get(EShadyportAction::Pass),false);
        Next();
    }
    else if (Step==3 || Step==6)
    {
        static int32 Captured=0;
        if (Step==3 && Air && Wait>.68 && !Captured) { Photo(TEXT("BalconyFlight.png")); Captured=1; }
        if (Step==3 && Caught && Captured==1) { Photo(TEXT("BalconyCatch.png")); Captured=2; }
        if (!Caught && !Air && !GS->Cargo) { Finish(false); return; }
        if (!Caught || Wait<2.1) return;
        if (GS->Revision!=Revision+2 || GM->MetalHits || GS->Cargo->bEast!=(Step==6))
        { Finish(false); return; }
        GM->PrepareTrial(Step==3 ? 2 : 3);
        Next();
    }
    else if (Step==9 && Ground)
    {
        if (!GM->MetalHits || GS->Revision!=Revision+2 || GS->Bag.X<2000 || GS->Bag.Z>60) { Finish(false); return; }
        Next();
    }
    else if (Step==10)
    {
        const FVector Delta=GS->Bag-Runner.GetActorLocation();
        // The bag on the ground needs the crosshair on it, as for a player.
        PC->SetControlRotation((GS->Bag-FShadyportInteractionRay(Runner).Origin).Rotation());
        Key(EKeys::W,Delta.Size2D()>147);
        if (Delta.Size2D()<160) { Key(EKeys::W,false); Key(EKeys::E,true); Next(); }
    }
    else if (Step==11 && Runner.HasCase() && GS->Revision==Revision+3)
    {
        Key(EKeys::E,false);
        Next();
        if (!Pair) Finish(true);
    }
    else if (Step==12 && Other && Wait>1)
    {
        // New fixture after the real walk and pickup. Submit both requests on one server tick.
        Runner.StartLife(BalconyRoad+FVector(1100,0,295),FRotator::ZeroRotator);
        Other->StartLife(BalconyRoad+FVector(1100,185,295),FRotator::ZeroRotator);
        GM->Interact(&Runner,GS->Revision,true);
        if (GS->Courier || GS->Carrier>=0 || GS->bFlying || GS->Cargo) { Finish(false); return; }
        const int32 Race=GS->Revision;
        GM->Interact(Other,Race,false,W->GetGameState());
        GM->Interact(&Runner,Race,false,W->GetGameState());
        GM->Interact(Other,Race,true);
        if (GS->Courier!=Other || GS->Revision!=Race+1) { Finish(false); return; }
        Next();
    }
    // Only humans: the TestZone practice rig adds bots that BotCount does not include.
    else if (Step==13 && !Other && Ground && GS->PlayerArray.FilterByPredicate([](const APlayerState* S){ return S && !S->IsABot(); }).Num()==1 && GS->Revision==Revision+6)
    {
        // The controller drops the case while the departing pawn still has a position.
        if (FVector::Dist2D(GS->Bag,BalconyRoad+FVector(1100,185,295))>100) { Finish(false); return; }
        Next();
    }
    else if (Step==14)
    {
        const FVector Delta=GS->Bag-Runner.GetActorLocation();
        // The bag on the ground needs the crosshair on it, as for a player.
        PC->SetControlRotation((GS->Bag-FShadyportInteractionRay(Runner).Origin).Rotation());
        Key(EKeys::W,Delta.Size2D()>147);
        if (Delta.Size2D()<160) { Key(EKeys::W,false); Key(EKeys::E,true); Next(); }
    }
    else if (Step==15 && Runner.HasCase())
    {
        Key(EKeys::E,false);
        Finish(!GS->Cargo && !GS->bFlying && GS->Revision==Revision+7);
    }
}
}
#endif
