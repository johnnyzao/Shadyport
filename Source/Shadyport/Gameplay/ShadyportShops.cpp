#include "ShadyportShops.h"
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

// Contract only. C2 writes the purchase.
ShadyportShops::EResult ShadyportShops::Buy(FShadyportProfile&,EShop,const FOffer&,bool) { return EResult::NotSold; }
