#pragma once

#include "CoreMinimal.h"
#include "ShadyportFarmApi.h"

namespace ShadyportFarm
{
    // One local player per process. Game thread only. Keep the wallet alive across map changes.
    Wallet& LocalWallet();
    Store& GetStore(Wallet& Account);

    // Empty unless storage needs attention. Pass the result through ShadyportText::Show.
    const TCHAR* StoreWarning();

    // Bounds only. The server must also try placement in a copy of the actual field inventory.
    bool ValidCargo(const Stock& Items);

    // Wrap the entire external vault compare-and-save, not just its final write.
    bool WithVaultWrite(TFunctionRef<bool()> Write);
}
