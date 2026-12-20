#pragma once

#include "CoreMinimal.h"
#include "ShadyportFieldGrid.h"

struct FShadyportProfile;

// Catalogue, prices and purchase of the two shops. Owner: C2. Lobby and house are local, so the purchase
// works on the profile and needs no server.
namespace ShadyportShops
{
    enum class EShop : uint8 { Legal, BlackMarket };
    enum class EResult : uint8 { Ok, NotSold, NoCredits, NoSpace };

    struct FOffer
    {
        // Item kind and rarity as in FShadyportFieldItem.
        uint8 Kind=0,Rarity=0;
        // Units per purchase: a full stack of ammunition, otherwise one.
        int32 Units=1;
        int32 Price=0;
    };

    TArray<FOffer> Catalogue(EShop Shop);
    // Credits for one purchase, or 0 when that shop does not sell it.
    int32 Price(EShop Shop,uint8 Kind,uint8 Rarity);
    // Value of an item for an arrest: sale value of loot, face value of cash, normal shop price of the rest.
    int32 Worth(const FShadyportFieldItem& Item);
    // Charges only when the item fits. bStash sends it to the house.
    EResult Buy(FShadyportProfile& Profile,EShop Shop,const FOffer& Offer,bool bStash=false);
}
