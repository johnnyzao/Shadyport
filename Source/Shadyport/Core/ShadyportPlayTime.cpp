#include "ShadyportPlayTime.h"
#include "ShadyportGallery.h"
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
        static const FName Twin(TEXT("/Game/Shadyport/Maps/PortoGaia"));
        static const FName Marina(TEXT("/Game/Shadyport/Maps/Marina"));
        static const FName TestZone(TEXT("/Game/Shadyport/Maps/TestZone"));
        const FName Map=World.GetOutermost()->GetFName();
        return Map==Twin || Map==Marina || Map==TestZone;
    }
}

void UShadyportPlayTime::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    if (IsRunningDedicatedServer() || IsRunningCommandlet() || !FApp::CanEverRender()) return;
    FString SaveRoot=FPaths::ProjectSavedDir();
#if !UE_BUILD_SHIPPING
    FString ProbeDir;
    if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportClockProbe")) &&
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
    MutexName=FString::Printf(TEXT("ShadyportPlayTime_%08x"),ProfileHash);
    const FSystemWideCriticalSection Lock(MutexName,FTimespan::FromMilliseconds(25));
    if (Lock.IsValid()) ReadPlayTime(FilePath,SavedMilliseconds);
    FWorldDelegates::OnWorldTickEnd.AddUObject(this,&UShadyportPlayTime::OnWorldTick);
    FWorldDelegates::OnWorldBeginTearDown.AddUObject(this,&UShadyportPlayTime::OnWorldExit);
}

void UShadyportPlayTime::Deinitialize()
{
    FWorldDelegates::OnWorldTickEnd.RemoveAll(this);
    FWorldDelegates::OnWorldBeginTearDown.RemoveAll(this);
    Checkpoint();
    Super::Deinitialize();
}

void UShadyportPlayTime::OnWorldTick(UWorld* World,ELevelTick TickType,float)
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

    if (TickType==LEVELTICK_All && (bIsolatedProbe || FApp::HasFocus()))
        Counter.Accumulate(Now-LastWorldTime);
    LastWorldTime=Now;
    if (Counter.CheckpointDue() && FPlatformTime::Seconds()>=RetryAfter) Checkpoint();
}

void UShadyportPlayTime::OnWorldExit(UWorld* World)
{
    if (PlayedWorld.Get()!=World) return;
    Checkpoint();
    PlayedWorld.Reset();
}

void UShadyportPlayTime::Checkpoint()
{
    const int64 Pending=Counter.Pending();
    if (Pending<=0 || FilePath.IsEmpty()) return;
    // Merge each window's unsaved time into the current profile total.
    RetryAfter=FPlatformTime::Seconds()+5.;
    const FSystemWideCriticalSection Lock(MutexName,FTimespan::FromMilliseconds(25));
    int64 DiskMilliseconds=0;
    if (!Lock.IsValid() || !ReadPlayTime(FilePath,DiskMilliseconds)) return;
    const int64 Total=DiskMilliseconds+FMath::Min(Pending,int64(ShadyportPlayTime::FCounter::MaxMilliseconds)-DiskMilliseconds);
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
    if (bIsolatedProbe) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TIME saved=%lld added=%lld"),Total,Pending);
}

FString UShadyportPlayTime::DisplayTotal() const
{
    const int64 Seconds=(SavedMilliseconds+Counter.Pending())/1000;
    return FString::Printf(TEXT("%lld h %02d min %02d s"),Seconds/3600,int32(Seconds/60%60),int32(Seconds%60));
}
