#pragma once

#include "ShadyportKeys.h"

// Contextual cycling only owns an unassigned wheel direction. Fast move
// is contextual too and is already consumed by the open inventory.
inline bool ShadyportCanCycleWithWheel(const FKey& Key)
{
    for (int32 I=0;I<ShadyportKeys::Count;++I)
    {
        const auto Action=EShadyportAction(I);
        if (Action!=EShadyportAction::FastMove && Action!=EShadyportAction::NextItem && Action!=EShadyportAction::PreviousItem && ShadyportKeys::Is(Action,Key)) return false;
    }
    return true;
}
