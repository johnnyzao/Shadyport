#pragma once

#include "CoreMinimal.h"

// Every change of place of the main game goes through here. Owner: C2.
namespace ShadyportTravel
{
    enum class EPlace : uint8 { Lobby, Bay, House };

    // Whether this profile can go there now. Reason is the English text shown to the player.
    bool Allowed(EPlace Place,FString* Reason=nullptr);
    // Saves the profile and opens the level. False when it is not allowed and nothing happens.
    bool Go(UObject* Context,EPlace Place);
    // Where the game starts and where a defeat sends the player: the house, or the lobby without one.
    EPlace Start();
    // Buys the house once. False without enough credits or when it is already owned.
    bool BuyHouse();
    inline constexpr int32 HousePrice=100000;
}
