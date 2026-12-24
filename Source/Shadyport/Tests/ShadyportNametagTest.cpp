// Nametag check over the network: -ShadyportNametagTest=<output folder> on a TestZone host and one client.
// The host places both players 8 m apart, aims at the other one, looks away and writes three frames.
// Every window logs SHADYPORT_NAMETAG with the replicated guild of each player.
#include "ShadyportNametags.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportBlock.h"
#include "ShadyportCaldera.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Framework/Commands/InputChord.h"
#include "EngineUtils.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformTime.h"
#include "Containers/Ticker.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "GameFramework/PlayerController.h"

namespace ShadyportNametags
{
void TestTick(APlayerController& PC,AShadyportCharacter& Self)
{
    static FString Folder;
    static bool bRead=false,bOn=false;
    if (!bRead)
    {
        bRead=true;
        bOn=FParse::Value(FCommandLine::Get(),TEXT("ShadyportNametagTest="),Folder) && !Folder.IsEmpty();
    }
    if (!bOn) return;
    UWorld* World=Self.GetWorld();
    const double Now=World->GetTimeSeconds();
    const bool bHost=World->GetNetMode()==NM_ListenServer;
    const TCHAR* Who=bHost ? TEXT("host") : TEXT("client");

    // -NametagOcclusion: alone in the TestZone, aim at a bot 8 m away, then put a wall and then a smoke
    // cloud between both. The dot and the name must only show while the bot is in sight.
    if (FParse::Param(FCommandLine::Get(),TEXT("NametagOcclusion")))
    {
        static double Begin=0;
        static int32 Stage=0,Fails=0;
        static TWeakObjectPtr<AActor> Wall,Mist;
        static TWeakObjectPtr<AShadyportCharacter> Target;
        if (!Begin) Begin=Now+5;
        if (Now<Begin) return;
        const double T=Now-Begin;
        if (!Target.IsValid())
        {
            if (auto* GS=World->GetGameState<AShadyportGameState>(); GS && GS->Block) GS->Block->bPaused=true;
            for (TActorIterator<AShadyportCharacter> It(World);It;++It)
                if (It->IsBot() && !It->Out() && !It->Ride) { Target=*It; break; }
            if (!Target.IsValid()) { UE_LOG(LogTemp,Error,TEXT("SHADYPORT_NAMETAG_OCCLUSION no bot")); FPlatformMisc::RequestExit(false); return; }
            for (TActorIterator<AShadyportCharacter> It(World);It;++It)
                if (*It!=&Self && *It!=Target.Get() && FVector::Dist2D(It->GetActorLocation(),Self.GetActorLocation())<2500)
                    It->StartLife(Self.GetActorLocation()+FVector(-3000,700*It->BotNumber,0),FRotator::ZeroRotator);
            Target->StartLife(Self.GetActorLocation()+FVector(800,0,0),FRotator(0,180,0));
        }
        AShadyportCharacter* Bot=Target.Get();
        FVector Eye; FRotator Look;
        PC.GetPlayerViewPoint(Eye,Look);
        PC.SetControlRotation((Bot->GetActorLocation()+FVector(0,0,40)-Eye).Rotation());
        const FVector Mid=(Self.GetActorLocation()+Bot->GetActorLocation())*.5;

        // Each check reads the frame drawn just before, so it waits for the reveal and the hide to settle.
        const auto Check=[&](const TCHAR* Name,bool bWantShown)
        {
            const bool bDot=LastFrame.Dots.Contains(Bot), bName=LastFrame.Named==Bot;
            const bool bOk=bWantShown ? (bDot || bName) : (!bDot && !bName);
            Fails+=bOk ? 0 : 1;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_NAMETAG_OCCLUSION %s want=%s dot=%d name=%d %s"),Name,
                bWantShown ? TEXT("shown") : TEXT("hidden"),int32(bDot),int32(bName),bOk ? TEXT("PASS") : TEXT("FAIL"));
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder,FString::Printf(TEXT("occlusion-%s.png"),Name)),true,false);
        };
        if (Stage==0 && T>=2) { Check(TEXT("1-open"),true); Stage=1; }
        if (Stage==1 && T>=2.5)
        {
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            auto* Block=World->SpawnActor<AStaticMeshActor>(Mid+FVector(0,0,60),FRotator::ZeroRotator,Params);
            Block->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);
            Block->GetStaticMeshComponent()->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
            Block->GetStaticMeshComponent()->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
            Block->SetActorScale3D(FVector(.3,6,5));
            Wall=Block;
            Stage=2;
        }
        if (Stage==2 && T>=4.5)
        {
            Check(TEXT("2-wall"),false);
            // Low cover: only the top 4 cm of the movement capsule clear it, never the body.
            if (Wall.IsValid())
            {
                const FVector Top=Bot->GetActorLocation()+FVector(0,0,Bot->GetSimpleCollisionHalfHeight()-4);
                const FVector Edge=FMath::Lerp(Eye,Top,1-60/FMath::Max(61.,FVector::Dist2D(Eye,Top)));
                Wall->SetActorLocation(FVector(Edge.X,Edge.Y,Edge.Z-250));
            }
            Stage=8;
        }
        if (Stage==8 && T>=6) { Check(TEXT("2-low-cover"),false); Stage=3; }
        if (Stage==3 && T>=6.5)
        {
            if (Wall.IsValid()) Wall->Destroy();
            FActorSpawnParameters Params;
            Params.Owner=&Self; Params.Instigator=&Self;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            auto* Cloud=World->SpawnActor<AShadyportCloud>(Mid-FVector(0,0,40),FRotator::ZeroRotator,Params);
            Cloud->Launch(Self,Caldera::Mist,FVector::ZeroVector);
            Cloud->Origin=Cloud->GetActorLocation();
            Cloud->ActiveAt=Cloud->Clock();
            Mist=Cloud;
            Stage=4;
        }
        if (Stage==4 && T>=10.5) { Check(TEXT("3-smoke"),false); Stage=5; }
        if (Stage==5 && T>=10.7) { if (Mist.IsValid()) Mist->Destroy(); Stage=6; }
        if (Stage==6 && T>=12.5) { Check(TEXT("4-clear"),true); Stage=7; }
        if (Stage==7 && T>=13)
        {
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_NAMETAG_OCCLUSION result=%s fails=%d"),Fails ? TEXT("FAIL") : TEXT("PASS"),Fails);
            FPlatformMisc::RequestExit(false);
            Stage=9;
        }
        return;
    }

    // -NametagBots: alone in the TestZone, list every bot and photograph four of them under the aim.
    if (FParse::Param(FCommandLine::Get(),TEXT("NametagBots")))
    {
        static double Begin=0;
        static int32 Done=-1;
        if (!Begin) Begin=Now+5;
        if (Now<Begin) return;
        TArray<AShadyportCharacter*> Bots;
        for (TActorIterator<AShadyportCharacter> It(World);It;++It)
            if (It->IsBot() && !It->Out()) Bots.Add(*It);
        Bots.Sort([](const AShadyportCharacter& A,const AShadyportCharacter& B){return A.BotNumber<B.BotNumber;});
        if (Done<0)
        {
            if (auto* GS=World->GetGameState<AShadyportGameState>(); GS && GS->Block) GS->Block->bPaused=true;
            for (auto* B:Bots)
                if (const auto* PS=B->GetPlayerState<AShadyportPlayerState>())
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_NAMETAG bot=%d name=%s guild=%s look=%d"),B->BotNumber,*PS->GetPlayerName(),*PS->GuildTag,PS->GuildLook);
            Done=0;
        }
        const int32 Index=int32((Now-Begin)/2.0);
        if (Index>=FMath::Min(4,Bots.Num())) { FPlatformMisc::RequestExit(false); return; }
        AShadyportCharacter* Bot=Bots[Index];
        const FVector Front=Self.GetActorLocation()+FVector(800,0,0);
        if (FVector::Dist2D(Bot->GetActorLocation(),Front)>50)
        {
            for (auto* B:Bots) if (B!=Bot && FVector::Dist2D(B->GetActorLocation(),Front)<300)
                B->StartLife(Self.GetActorLocation()+FVector(-2500,600*B->BotNumber,0),FRotator::ZeroRotator);
            Bot->StartLife(Front,FRotator(0,180,0));
        }
        FVector Eye; FRotator Look;
        PC.GetPlayerViewPoint(Eye,Look);
        PC.SetControlRotation((Bot->GetActorLocation()-Eye).Rotation());
        if (Done==Index && Now-Begin-Index*2.0>1.4)
        {
            const FString Path=FPaths::Combine(Folder,FString::Printf(TEXT("bot-%d.png"),Index+1));
            FScreenshotRequest::RequestScreenshot(Path,true,false);
            ++Done;
        }
        return;
    }

    AShadyportCharacter* Other=nullptr;
    for (TActorIterator<AShadyportCharacter> It(World);It;++It)
        if (*It!=&Self && !It->IsBot() && It->GetPlayerState<AShadyportPlayerState>()) Other=*It;

    static double NextLog=0;
    if (Now>=NextLog)
    {
        NextLog=Now+1;
        FString Line;
        for (TActorIterator<AShadyportCharacter> It(World);It;++It)
            if (const auto* PS=It->GetPlayerState<AShadyportPlayerState>())
                Line+=FString::Printf(TEXT(" %s=%s/%d"),*PS->GetPlayerName(),*PS->GuildTag,PS->GuildLook);
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_NAMETAG %s players%s other=%s dist=%.0f"),Who,*Line,
            Other ? *GetNameSafe(Other) : TEXT("none"),Other ? FVector::Dist(Other->GetActorLocation(),Self.GetActorLocation()) : -1.f);
    }
    static double Start=0;
    static int32 Step=0;
    // The client leaves once the host has gone.
    if (!Other) { if (Step>=4 || (Start && Now>Start+30)) FPlatformMisc::RequestExit(false); return; }

    // Both windows start the same clock once the other player is in the world.
    if (!Start) Start=Now+4;
    const double T=Now-Start;
    if (T<0) return;
    if (bHost && Step==0)
    {
        const FVector Base=Self.GetActorLocation();
        Other->StartLife(Base+FVector(800,0,0),FRotator(0,180,0));
        Self.StartLife(Base,FRotator::ZeroRotator);
        Step=1;
        return;
    }
    const auto Aim=[&](float Yaw)
    {
        FVector Eye; FRotator Look;
        PC.GetPlayerViewPoint(Eye,Look);
        FRotator To=(Other->GetActorLocation()-Eye).Rotation();
        To.Yaw+=Yaw;
        PC.SetControlRotation(To);
    };
    const auto Shot=[&](const TCHAR* Name)
    {
        const FString Path=FPaths::Combine(Folder,FString::Printf(TEXT("%s-%s.png"),Who,Name));
        FScreenshotRequest::RequestScreenshot(Path,true,false);
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_NAMETAG %s shot %s"),Who,*Path);
    };
    // 2 s aiming (stamp in), then 0.15 s off (still held), then 1.5 s off (dot again).
    if (T<5) Aim(T<3 ? 0.f : 14.f);
    if (Step<=1 && T>=2.8) { Shot(TEXT("aim")); Step=2; }
    if (Step==2 && T>=3.15) { Shot(TEXT("linger")); Step=3; }
    if (Step==3 && T>=4.6) { Shot(TEXT("dot")); Step=4; }
    if (Step==4 && T>=6) { UE_LOG(LogTemp,Display,TEXT("SHADYPORT_NAMETAG %s done"),Who); Step=5; }
    // The host also opens Settings → General on the two new groups. The HUD stops drawing the
    // nametags behind the panel, so a core ticker takes the last frames.
    auto* Ctrl=Cast<AShadyportPlayerController>(&PC);
    if (bHost && Ctrl && Step==5 && T>=6.2)
    {
        Step=8;
        PC.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape,IE_Pressed,1.f));
        PC.InputKey(FInputKeyEventArgs::CreateSimulated(EKeys::Escape,IE_Released,0.f));
        TWeakObjectPtr<AShadyportPlayerController> Weak(Ctrl);
        const FString Out=Folder;
        const double Began=FPlatformTime::Seconds();
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Weak,Out,Began,Phase=0](float) mutable
        {
            const double Age=FPlatformTime::Seconds()-Began;
            auto* C=Weak.Get();
            if (!C || Age>6) { FPlatformMisc::RequestExit(false); return false; }
            auto& Panel=const_cast<ShadyportSettingsPanel::FPanel&>(C->Settings());
            if (Phase<2 && Age>=.8+Phase*1.2)
            {
                if (Panel.Page!=ShadyportSettingsPanel::EPage::General) Panel.Select(ShadyportSettingsPanel::EPage::General);
                Panel.VideoGroup=uint8(Phase+1);
                Panel.Row=0;
                ++Phase;
                return true;
            }
            if (Phase>=1 && Phase<=2 && Age>=.8+Phase*1.2-.6 && Age<.8+Phase*1.2-.5)
            {
                const FString Path=FPaths::Combine(Out,Phase==1 ? TEXT("host-settings-nametags.png") : TEXT("host-settings-emblem.png"));
                FScreenshotRequest::RequestScreenshot(Path,true,false);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_NAMETAG host shot %s"),*Path);
            }
            if (Phase==2 && Age>=4) { FPlatformMisc::RequestExit(false); return false; }
            return true;
        }));
    }
    if (Step==5 && !bHost && T>=7) FPlatformMisc::RequestExit(false);
}
}
