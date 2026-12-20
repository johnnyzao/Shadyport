#include "ShadyportShops.h"
#include "ShadyportProfile.h"
#include "ShadyportEstaleiro.h"
#include "ShadyportTradeRules.h"

namespace
{
    using namespace ShadyportFieldGrid;

    // Price of each weapon at the rarities Uncommon, Rare, Epic, Covert and Legendary. Zero is not sold.
    struct FWeaponPrice { const TCHAR* Name; int32 At[5]; };
    const FWeaponPrice Weapons[]={
        {TEXT("Ember"),{1500,3000,6000,12000,24000}},
        {TEXT("Anchor"),{2000,4000,8000,16000,32000}},
        {TEXT("Northwind"),{3500,7000,14000,28000,56000}},
        {TEXT("Riptide"),{3500,7000,14000,28000,56000}},
        {TEXT("Brine"),{4000,8000,16000,32000,64000}},
        {TEXT("Basalt"),{4000,8000,16000,32000,64000}},
        {TEXT("Breaker"),{0,0,18000,36000,72000}},
        {TEXT("Dune"),{0,0,18000,36000,72000}},
        {TEXT("Crag"),{0,0,0,50000,100000}}};
    constexpr int32 AmmoPrice=200,UtilityPrice=1500,PouchPrice=25000,BlackDiscount=30;

    int32 WeaponPrice(int32 Design,uint8 Rarity)
    {
        if (Design<0 || Design>=Estaleiro::Count || Rarity<Uncommon || Rarity>Legendary) return 0;
        for (const auto& Entry : Weapons)
            if (FCString::Strcmp(Entry.Name,Estaleiro::Designs[Design].Name)==0) return Entry.At[Rarity-Uncommon];
        return 0;
    }
}

int32 ShadyportShops::Price(EShop Shop,uint8 Kind,uint8 Rarity)
{
    using namespace ShadyportTrade;
    const bool bLegal=Shop==EShop::Legal;
    if (Kind==100 || Kind==101 || Kind==106)
        return bLegal ? (Kind==100 ? 100 : Kind==101 ? 400 : 3000) : 0;
    const bool bLegalRarity=Rarity<=Rare;
    if (IsWeapon(Kind)) return bLegal==bLegalRarity ? WeaponPrice(Kind-WeaponBase,Rarity) : 0;
    if (IsAmmo(Kind)) return bLegal ? AmmoPrice : 0;
    if (IsUtility(Kind)) return bLegal ? 0 : UtilityPrice;
    if (IsPouch(Kind)) return !bLegal && Kind==PouchBase+2 ? PouchPrice : 0;
    if (!ShadyportTrade::Valid(Kind)) return 0;
    const int32 Normal=ShadyportTrade::Price[Kind];
    if (Wear(Kind)) return bLegal==(Describe(Kind).Rarity<=Rare) ? Normal : 0;
    switch (Kind)
    {
    case Plate: case Posto: case Estiva: case Pills:
        return bLegal ? Normal : Normal*(100-BlackDiscount)/100;
    case Cocaine: case Seringa: case Norteiro:
        return bLegal ? 0 : Normal;
    default:
        return bLegal ? Normal : 0;
    }
}

TArray<ShadyportShops::FOffer> ShadyportShops::Catalogue(EShop Shop)
{
    TArray<FOffer> Offers;
    auto Add=[&](uint8 Kind,uint8 Rarity)
    {
        if (const int32 Cost=Price(Shop,Kind,Rarity)) Offers.Add({Kind,Rarity,IsAmmo(Kind) ? StackLimit(Kind) : 1,Cost});
    };
    for (int32 Design=0;Design<Estaleiro::Count;++Design)
        for (uint8 Rarity=Uncommon;Rarity<=Legendary;++Rarity) Add(uint8(WeaponBase+Design),Rarity);
    for (uint8 Kind=1;Kind<PouchBase+PouchCount;++Kind)
        if (ShadyportFieldGrid::Valid(Kind) && !IsWeapon(Kind)) Add(Kind,Describe(Kind).Rarity);
    for (const uint8 Kind : {uint8(100),uint8(101),uint8(106)}) Add(Kind,Describe(Kind).Rarity);
    return Offers;
}

int32 ShadyportShops::Worth(const FShadyportFieldItem& Item)
{
    if (Item.Kind==Cash) return Item.Count;
    if (IsValuable(Item.Kind)) return Describe(Item.Kind).Value*Item.Count;
    const int32 Legal=Price(EShop::Legal,Item.Kind,Item.Rarity);
    const int32 Unit=Legal ? Legal : Price(EShop::BlackMarket,Item.Kind,Item.Rarity);
    return IsAmmo(Item.Kind) ? Unit*Item.Count/StackLimit(Item.Kind) : Unit*Item.Count;
}

ShadyportShops::EResult ShadyportShops::Buy(FShadyportProfile& Profile,EShop Shop,const FOffer& Offer,bool bStash)
{
    if (Shop!=EShop::BlackMarket || !Profile.bHouse || !IsUtility(Offer.Kind)) return EResult::NotSold;
    const int32 Cost=Price(Shop,Offer.Kind,Offer.Rarity);
    if (Cost<=0 || Offer.Price!=Cost || Offer.Units!=1 || Offer.Rarity!=Describe(Offer.Kind).Rarity)
        return EResult::NotSold;
    if (Profile.Credits<Cost) return EResult::NoCredits;

    auto& Items=bStash ? Profile.Stash : Profile.Pack;
    if (const int32 Stack=FindStack(Items,{0,Offer.Kind}); Stack!=INDEX_NONE)
        ++Items[Stack].Count;
    else
    {
        // Grenades occupy one cell. The house has two contiguous pages of 30 cells.
        int32 Id=1;
        for (const auto* Grid : {&Profile.Pack,&Profile.Equipment,&Profile.Pouch,&Profile.Stash})
            for (const auto& Entry:*Grid)
            {
                if (Entry.Id==MAX_int32) return EResult::NoSpace;
                Id=FMath::Max(Id,Entry.Id+1);
            }
        FShadyportFieldItem Item{Id,Offer.Kind};
        Item.Rarity=Offer.Rarity;
        for (int32 Page=0;Page<(bStash ? 2 : 1);++Page)
        {
            const int32 Offset=Page*Capacity;
            TArray<FShadyportFieldItem> Grid;
            for (const auto& Entry:Items)
                if (Entry.Cell>=Offset && Entry.Cell<Offset+Capacity)
                    Grid.Add_GetRef(Entry).Cell-=Offset;
            const int32 Cell=FirstFit(Grid,Item);
            if (Cell==INDEX_NONE) continue;
            Item.Cell=uint8(Offset+Cell);
            Items.Add(Item);
            Profile.Credits-=Cost;
            return EResult::Ok;
        }
        return EResult::NoSpace;
    }
    Profile.Credits-=Cost;
    return EResult::Ok;
}
