#include "CoreMinimal.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportPlayerState.h"
#include "EngineUtils.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Paths.h"
#include "TimerManager.h"
#include "UnrealClient.h"

// Shadyport.TestHitBadges <folder>: break a vest and then eliminate through the regular
// damage path, with captures of both HUD animations at a tenth of the speed.
namespace
{
    void CaptureHitBadge(UWorld* World,const FString& Folder,const TCHAR* Name,float Age)
    {
        FTimerHandle Timer;
        World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(World,[Folder,Name,Age]()
        {
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder,FString::Printf(TEXT("%s-%03d.png"),Name,FMath::RoundToInt(Age*1000))),true,false);
        }),Age,false);
    }

    void HitBadgeStep(UWorld* World,const FString& Folder,bool bKill)
    {
        auto* Player=Cast<AShadyportCharacter>(UGameplayStatics::GetPlayerPawn(World,0));
        const FVector Point=Player ? Player->GetActorLocation()+Player->GetActorForwardVector()*600. : FVector::ZeroVector;
        // City rules only count damage between runners with a player state, so use a TestZone bot.
        AShadyportCharacter* Target=nullptr;
        for (TActorIterator<AShadyportCharacter> It(World);Player && It;++It)
            if (It->IsBot() && !It->Out() && !It->Ride && It->GetPlayerState<AShadyportPlayerState>()) { Target=*It; break; }
        auto* PC=Player ? Cast<AShadyportPlayerController>(Player->GetController()) : nullptr;
        if (!Target || !PC || !PC->EquipTestZoneItem(*Player,1)) { UE_LOG(LogTemp,Error,TEXT("SHADYPORT_HIT_BADGE FAIL setup")); return; }
        Target->SetActorLocation(Point,false,nullptr,ETeleportType::TeleportPhysics);
        Target->bBotEast=!Player->East();
        Target->ShieldUntil=0;
        Target->HP=bKill ? 1 : 100;
        Target->Armor=bKill ? 0 : 5;
        Player->HitRunner(Target,MakeArrayView(&Point,1),0);
        if (bKill && Target->Downed()) Player->HitRunner(Target,MakeArrayView(&Point,1),0);
        const double Now=Player->Clock();
        const bool Ok=bKill ? Target->Out() && Player->Feedback.Count>0 && Player->Feedback.Sheet() && FMath::Abs(Now-Player->Feedback.EliminationAt)<.1 :
            Target->HP>0 && Target->Armor==0 && FMath::Abs(Now-Player->Feedback.ArmorBreakAt)<.1;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_HIT_BADGE %s %s hp=%d armor=%d sheet=%s"),bKill ? TEXT("kill") : TEXT("break"),Ok ? TEXT("PASS") : TEXT("FAIL"),Target->HP,Target->Armor,
            Player->Feedback.Sheet() ? *Player->Feedback.Sheet()->GetName() : TEXT("none"));
        for (const float Age : {.055f,.10f,.20f,.30f,.45f,.65f}) CaptureHitBadge(World,Folder,bKill ? TEXT("kill") : TEXT("break"),Age);
    }

    FAutoConsoleCommandWithWorldAndArgs HitBadgeTest(TEXT("Shadyport.TestHitBadges"),TEXT("Capture the vest break and the elimination on the HUD."),
        FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args,UWorld* World)
        {
            if (!World || World->GetNetMode()!=NM_Standalone || Args.IsEmpty()) return;
            const FString Folder=Args[0];
            // Leave time for the map and the first shaders to settle.
            FTimerHandle Slow,Break,Kill,End;
            auto& Timers=World->GetTimerManager();
            Timers.SetTimer(Slow,FTimerDelegate::CreateWeakLambda(World,[World]{ UGameplayStatics::SetGlobalTimeDilation(World,.1f); }),12.f,false);
            Timers.SetTimer(Break,FTimerDelegate::CreateWeakLambda(World,[World,Folder]{ HitBadgeStep(World,Folder,false); }),12.1f,false);
            Timers.SetTimer(Kill,FTimerDelegate::CreateWeakLambda(World,[World,Folder]{ HitBadgeStep(World,Folder,true); }),13.1f,false);
            Timers.SetTimer(End,FTimerDelegate::CreateWeakLambda(World,[World]
            {
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_HIT_BADGE DONE"));
                FPlatformMisc::RequestExit(false);
            }),14.2f,false);
        }));
}
#endif
