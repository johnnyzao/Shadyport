#pragma once

#include "CoreMinimal.h"
#include "ShadyportTrustRules.h"

// Trust saved on this computer, in its own file: the vault and its format do not change.
// The server decides how a job ended and tells only its owner. Nothing in the city depends on trust yet; when it does,
// the server must check it, because this file belongs to the player.
namespace ShadyportTrust
{
    // Ksum as last read. The menu reads the file again when it opens.
    const FContact& Ksum();
    void Reload();
    // Reads the file, applies the change and saves, so two open games do not undo each other.
    bool Change(TFunctionRef<bool(FContact&)> Apply);
}
