#pragma once

#include "FugaKeys.h"

// Contextual cycling only owns an unassigned wheel direction. Fast move
// is contextual too and is already consumed by the open inventory.
inline bool FugaCanCycleWithWheel(const FKey& Key)
{
    for (int32 I=0;I<FugaKeys::Count;++I)
    {
        const auto Action=EFugaAction(I);
        if (Action!=EFugaAction::FastMove && Action!=EFugaAction::NextItem && Action!=EFugaAction::PreviousItem && FugaKeys::Is(Action,Key)) return false;
    }
    return true;
}
