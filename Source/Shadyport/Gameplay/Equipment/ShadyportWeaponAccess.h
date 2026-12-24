#pragma once

#include "ShadyportCharacter.h"
#include "ShadyportCar.h"

namespace ShadyportWeaponAccess
{
    // Selection and reload only. Firing, aiming and throwing still require OnFootNow().
    inline bool CanPrepare(const AShadyportCharacter& Player)
    {
        if (!Player.Ride) return Player.OnFootNow();
        return !Player.Out() && !Player.Downed() && !Player.Tumbling() && !Player.Ride->IsMotorcycle();
    }
}
