#pragma once

#include <string>
#include "CoreMinimal.h"
#include "HAL/CriticalSection.h"
#include "HAL/FileManager.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

// One line of text in Saved/SaveGames that knows its own rules: T has Encode and Decode. Used by the trust of the
// contacts and by the police file. Automatic runs keep it in memory and never touch the player's.
template<class T>
class TShadyportSavedLine
{
public:
    // Tag names the lock and the warnings of the log.
    TShadyportSavedLine(const TCHAR* InName,const TCHAR* InTag):Name(InName),Tag(InTag) {}

    const T& Get() const { return Current; }
    void Reload()
    {
        if (OnDisk() && !Read(Current)) UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_%s unreadable"),*FString(Tag).ToUpper());
    }
    // Reads the file, applies the change and saves, so two open games do not undo each other.
    bool Change(TFunctionRef<bool(T&)> Apply)
    {
        if (!OnDisk()) return Apply(Current);
        const FSystemWideCriticalSection Lock(FString::Printf(TEXT("Shadyport%s_%08x"),Tag,FCrc::StrCrc32(*File().ToLower())),FTimespan::FromMilliseconds(250));
        T Next;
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
            UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_%s not saved"),*FString(Tag).ToUpper());
            return false;
        }
        Current=Next;
        return true;
    }

private:
    FString File() const { return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("SaveGames")/Name); }
    static bool OnDisk()
    {
        static const bool bDisk=!FApp::IsUnattended() && !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen"));
        return bDisk;
    }
    // False when there is a file and it cannot be used.
    bool Read(T& Out) const
    {
        FString Data;
        const FString Path=File();
        if (!IFileManager::Get().FileExists(*Path)) { Out={}; return true; }
        return FFileHelper::LoadFileToString(Data,*Path) && Out.Decode(std::string(TCHAR_TO_UTF8(*Data.TrimStartAndEnd())));
    }

    const TCHAR* Name;
    const TCHAR* Tag;
    T Current;
};
