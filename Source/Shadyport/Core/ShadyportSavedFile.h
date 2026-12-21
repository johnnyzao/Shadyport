#pragma once

#include "HAL/FileManager.h"
#include "Misc/Paths.h"

namespace ShadyportSavedFile
{
    // Settings saved before the files had English names move to the new name on first use.
    inline FString Find(const FString& Folder,const TCHAR* Name,const TCHAR* Previous)
    {
        const FString Path=Folder/Name;
        IFileManager& Files=IFileManager::Get();
        const FString Old=Folder/Previous;
        if (!Files.FileExists(*Path) && Files.FileExists(*Old) && !Files.Move(*Path,*Old)) return Old;
        return Path;
    }
}
