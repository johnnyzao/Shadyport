#include "ShadyportTrust.h"
#include "HAL/CriticalSection.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

namespace
{
    ShadyportTrust::FContact Current;

    const FString& File()
    {
        static const FString Path=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("SaveGames/Trust-v1.txt"));
        return Path;
    }
    // Automatic runs keep their trust in memory and never touch the player's.
    bool OnDisk()
    {
        static const bool bDisk=!FApp::IsUnattended() && !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
        return bDisk;
    }
    // False when there is a file and it cannot be used.
    bool Read(ShadyportTrust::FContact& Out)
    {
        FString Data;
        if (!IFileManager::Get().FileExists(*File())) { Out={}; return true; }
        return FFileHelper::LoadFileToString(Data,*File()) && Out.Decode(std::string(TCHAR_TO_UTF8(*Data.TrimStartAndEnd())));
    }
}

const ShadyportTrust::FContact& ShadyportTrust::Ksum() { return Current; }

void ShadyportTrust::Reload()
{
    if (OnDisk() && !Read(Current)) UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_TRUST unreadable"));
}

bool ShadyportTrust::Change(TFunctionRef<bool(FContact&)> Apply)
{
    if (!OnDisk()) return Apply(Current);
    const FSystemWideCriticalSection Lock(FString::Printf(TEXT("ShadyportTrust_%08x"),FCrc::StrCrc32(*File().ToLower())),FTimespan::FromMilliseconds(250));
    FContact Next;
    if (!Lock.IsValid()) return false;
    if (!Read(Next))
    {
        // Keep the damaged file for whoever wants to look at it, and start again.
        if (!IFileManager::Get().Move(*(File()+TEXT(".bad")),*File())) return false;
        Next={};
    }
    if (!Apply(Next)) { Current=Next; return false; }
    const FString Temporary=File()+TEXT(".tmp");
    if (!FFileHelper::SaveStringToFile(FString(UTF8_TO_TCHAR(Next.Encode().c_str())),*Temporary) ||
        !IFileManager::Get().Move(*File(),*Temporary))
    {
        UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_TRUST not saved"));
        return false;
    }
    Current=Next;
    return true;
}
