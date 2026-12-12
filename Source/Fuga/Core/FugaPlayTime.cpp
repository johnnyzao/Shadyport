#include "FugaPlayTime.h"
#include "FugaGallery.h"
#include "FugaRange.h"
#include "FugaTrack.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "HAL/CriticalSection.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "UObject/Package.h"
#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#else
#include <cstdio>
#endif

namespace
{
    bool ReplacePlayTime(const FString& Path,const FString& Temporary)
    {
#if PLATFORM_WINDOWS
        return ::MoveFileExW(*Temporary,*Path,MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)!=0;
#else
        return std::rename(TCHAR_TO_UTF8(*Temporary),TCHAR_TO_UTF8(*Path))==0;
#endif
    }

    bool ReadPlayTime(const FString& Path,int64& Result)
    {
        auto& Files=IFileManager::Get();
        if (!Files.FileExists(*Path)) { Result=0; return true; }
        FString Data;
        if (!FFileHelper::LoadFileToString(Data,*Path) || Data.IsEmpty() || Data.Len()>15) return false;
        for (const TCHAR C : Data) if (C<'0' || C>'9') return false;
        Result=FCString::Atoi64(*Data);
        return true;
    }

    bool IsPlayableMap(const UWorld& World)
    {
        static const FName City(TEXT("/Game/Fuga/Maps/Baia"));
        static const FName Training(TEXT("/Game/Fuga/Maps/Treino"));
        static const FName Foz(TEXT("/Game/Fuga/Maps/Foz"));
        const FName Map=World.GetOutermost()->GetFName();
        return Map==City || Map==Training || Map==Foz;
    }
}

void UFugaPlayTime::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (IsRunningDedicatedServer() || IsRunningCommandlet() || !FApp::CanEverRender()) return;
    FString SaveRoot=FPaths::ProjectSavedDir();
#if !UE_BUILD_SHIPPING
    FString ProbeDir;
    if (FParse::Param(FCommandLine::Get(),TEXT("FugaClockProbe")) &&
        FParse::Value(FCommandLine::Get(),TEXT("UserDir="),ProbeDir) && !ProbeDir.IsEmpty() &&
        FPaths::IsUnderDirectory(FPaths::ConvertRelativePathToFull(ProbeDir),
            FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("output"))))
    {
        bIsolatedProbe=true;
        SaveRoot=ProbeDir;
    }
#endif
    if (!bIsolatedProbe && (FApp::IsUnattended() || FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")))) return;
    FilePath=FPaths::ConvertRelativePathToFull(SaveRoot/TEXT("SaveGames/PlayTime-v1.txt"));
    FPaths::NormalizeFilename(FilePath);
    const uint32 ProfileHash=FCrc::StrCrc32(*FilePath.ToLower());
    MutexName=FString::Printf(TEXT("FugaPlayTime_%08x"),ProfileHash);
    const FSystemWideCriticalSection Lock(MutexName,FTimespan::FromMilliseconds(25));
    if (Lock.IsValid()) ReadPlayTime(FilePath,SavedMilliseconds);
    FWorldDelegates::OnWorldTickEnd.AddUObject(this,&UFugaPlayTime::OnWorldTick);
    FWorldDelegates::OnWorldBeginTearDown.AddUObject(this,&UFugaPlayTime::OnWorldExit);
}

void UFugaPlayTime::Deinitialize()
{
    FWorldDelegates::OnWorldTickEnd.RemoveAll(this);
    FWorldDelegates::OnWorldBeginTearDown.RemoveAll(this);
    Checkpoint();
    Super::Deinitialize();
}

void UFugaPlayTime::OnWorldTick(UWorld* World,ELevelTick TickType,float)
{
    if (World->WorldType!=EWorldType::Game || World->GetGameInstance()!=GetGameInstance() ||
        World->GetNetMode()==NM_DedicatedServer || !World->HasBegunPlay()) return;

    const double Now=World->GetAudioTimeSeconds();
    if (PlayedWorld.Get()!=World)
    {
        if (!IsPlayableMap(*World) || !GetGameInstance()->GetFirstLocalPlayerController(World)) return;
        PlayedWorld=World;
        LastWorldTime=Now;
        return;
    }

    const auto* Gallery=Cast<AFugaGallery>(GetGameInstance()->GetFirstLocalPlayerController(World));
    const bool InPause=Gallery && ((Gallery->Range && Gallery->Range->Paused) || (Gallery->Track && Gallery->Track->Paused));
    if (TickType==LEVELTICK_All && !InPause && (bIsolatedProbe || FApp::HasFocus()))
        Counter.Accumulate(Now-LastWorldTime);
    LastWorldTime=Now;
    if (Counter.CheckpointDue() && FPlatformTime::Seconds()>=RetryAfter) Checkpoint();
}

void UFugaPlayTime::OnWorldExit(UWorld* World)
{
    if (PlayedWorld.Get()!=World) return;
    Checkpoint();
    PlayedWorld.Reset();
}

void UFugaPlayTime::Checkpoint()
{
    const int64 Pending=Counter.Pending();
    if (Pending<=0 || FilePath.IsEmpty()) return;
    // Merge each window's unsaved time into the current profile total.
    RetryAfter=FPlatformTime::Seconds()+5.;
    const FSystemWideCriticalSection Lock(MutexName,FTimespan::FromMilliseconds(25));
    int64 DiskMilliseconds=0;
    if (!Lock.IsValid() || !ReadPlayTime(FilePath,DiskMilliseconds)) return;
    const int64 Total=DiskMilliseconds+FMath::Min(Pending,int64(FugaPlayTime::FCounter::MaxMilliseconds)-DiskMilliseconds);
    auto& Files=IFileManager::Get();
    const FString Temporary=FilePath+TEXT(".tmp");
    const FString Data=FString::Printf(TEXT("%lld"),Total);
    Files.MakeDirectory(*FPaths::GetPath(FilePath),true);
    if (!FFileHelper::SaveStringToFile(Data,*Temporary) || !ReplacePlayTime(FilePath,Temporary))
    {
        Files.Delete(*Temporary,false,true);
        return;
    }
    SavedMilliseconds=Total;
    Counter.Commit(Pending);
    if (bIsolatedProbe) UE_LOG(LogTemp,Display,TEXT("FUGA_TIME saved=%lld added=%lld"),Total,Pending);
}

FString UFugaPlayTime::DisplayTotal() const
{
    const int64 Seconds=(SavedMilliseconds+Counter.Pending())/1000;
    return FString::Printf(TEXT("%lld h %02d min %02d s"),Seconds/3600,int32(Seconds/60%60),int32(Seconds%60));
}
