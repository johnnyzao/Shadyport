#pragma once

#include "CoreMinimal.h"
#include "ShadyportRecordRules.h"

// The police file saved on this computer, in its own file: the vault and its format do not change.
// The server decides what is proven (Gameplay/Heists/ShadyportCaseWatch) and tells only its owner. Nothing in the city
// depends on it; if that changes, the server must keep it, because this file belongs to the player.
namespace ShadyportRecord
{
    // As last read. The menu reads the file again when it opens.
    const FFile& Current();
    void Reload();
    bool Change(TFunctionRef<bool(FFile&)> Apply);
}
