#pragma once

#include "CoreMinimal.h"
#include "ShadyportCaldera.h"
#include "ShadyportFieldGrid.generated.h"

USTRUCT()
struct FShadyportFieldItem
{
    GENERATED_BODY()

    UPROPERTY() int32 Id=0;
    UPROPERTY() uint8 Kind=0;
    UPROPERTY() uint8 Cell=0;
    UPROPERTY() bool bPersonal=false;
    // While equipped, the character owns the current protection.
    UPROPERTY() int32 StoredArmor=0;
    // Per-instance rarity of a weapon (ShadyportFieldGrid::ERarity). Other items take the rarity of their kind.
    UPROPERTY() uint8 Rarity=0;
    // Units in this stack, up to ShadyportFieldGrid::StackLimit.
    UPROPERTY() int32 Count=1;
    // Rounds inside this weapon. INDEX_NONE is a full magazine. The character owns the number while it is equipped.
    UPROPERTY() int32 Loaded=INDEX_NONE;
    UPROPERTY() uint8 DrillUses=0;

    bool operator==(const FShadyportFieldItem& Other) const
    {
        return Id==Other.Id && Kind==Other.Kind && Cell==Other.Cell && bPersonal==Other.bPersonal &&
            StoredArmor==Other.StoredArmor && Rarity==Other.Rarity && Count==Other.Count && Loaded==Other.Loaded && DrillUses==Other.DrillUses;
    }
};

// What a player knows of an item still closed in an open drawer: where it lies and how much room it takes.
// Rarity and price come only when its count starts, and what it is only when its reel stops.
USTRUCT()
struct FShadyportClosedItem
{
    GENERATED_BODY()

    UPROPERTY() int32 Id=0;
    UPROPERTY() uint8 Cell=0;
    UPROPERTY() uint8 Width=1;
    UPROPERTY() uint8 Height=1;
    // Its drawer is still coming out.
    UPROPERTY() bool bFalling=false;
    // Rarity plus one while it counts, otherwise zero.
    UPROPERTY() uint8 Lit=0;
    // What the dock pays for it. Zero for whatever is not sold there.
    UPROPERTY() int32 Price=0;

    bool operator==(const FShadyportClosedItem& Other) const
    {
        return Id==Other.Id && Cell==Other.Cell && Width==Other.Width && Height==Other.Height &&
            bFalling==Other.bFalling && Lit==Other.Lit && Price==Other.Price;
    }
};

namespace ShadyportFieldGrid
{
    inline constexpr uint8 WeaponBase=32, Silk=64, Watch=65, Case=66, Cash=67;
    // Most cash in one cell. Anything above it opens another stack.
    inline constexpr int32 CashStack=50000;
    // A carried stack assigned to a key has no backpack coordinates.
    inline constexpr uint8 HotbarCell=255;
    inline constexpr int32 Columns=6, Rows=5, Capacity=Columns*Rows;

    inline constexpr uint8 UtilityBase=70;
    // Ammunition, one kind per calibre. A reload takes the rounds from these stacks.
    inline constexpr uint8 AmmoBase=80;
    enum EAmmo : uint8 { PistolAmmo, SMGAmmo, RifleAmmo, SniperAmmo, ShotgunShells, AmmoCount };
    inline bool IsAmmo(uint8 K) { return K>=AmmoBase && K<AmmoBase+AmmoCount; }
    // Item kind of the ammunition a weapon design fires.
    uint8 AmmoOf(int32 Design);
    // The pouch, one kind per rarity: Epic, Covert and Legendary. 80 to 84 are kept for ammunition.
    inline constexpr uint8 PouchBase=85, PouchCount=3;
    inline bool IsPouch(uint8 K) { return K>=PouchBase && K<PouchBase+PouchCount; }
    // Spaces of a worn pouch, one object each: 2, 4 and 6. What is inside, and the pouch worn, survive a knockout.
    inline constexpr int32 PouchCapacity=2*PouchCount;
    inline int32 PouchSpaces(uint8 K) { return IsPouch(K) ? 2*(K-PouchBase+1) : 0; }
    // The mount of the pouch in the equipment, after the two weapons and the vest.
    inline constexpr int32 PouchMount=3;
    // Only consumables go inside: ammunition and the supplies that are used up.
    bool FitsPouch(uint8 Kind);
    int32 PouchSize(uint8 Kind);
    void CompactPouch(TArray<FShadyportFieldItem>& Pouch);
    bool PlaceInPouch(TArray<FShadyportFieldItem>& Pouch,int32 Spaces,FShadyportFieldItem Item,int32 Cell);
    // Ignore positions here: equipping a smaller pouch compacts the remaining stacks.
    bool FitsPouchLimits(const TArray<FShadyportFieldItem>& Pouch,int32 Spaces);
    int32 HotbarSize(int32 Pack);
    bool AcceptsShortcut(int32 Cell,uint8 Kind);
    int32 FreeShortcut(const TArray<int32>& Keys,uint8 Kind);
    bool CanBindShortcut(const TArray<int32>& Keys,const TArray<FShadyportFieldItem>& Pack,
        const TArray<FShadyportFieldItem>& Equipment,const FShadyportFieldItem& Item,int32 Cell);
    // An item still inside an open container: it goes to the backpack first, then takes the key. Weapons must be equipped.
    bool CanTakeToShortcut(const TArray<int32>& Keys,const TArray<FShadyportFieldItem>& Pack,
        const FShadyportFieldItem& Item,int32 Cell);
    inline bool IsUtility(uint8 K) { return Caldera::IsActive(int32(K)-UtilityBase); }

    // Worst to best. Weapons can drop in several rarities; the rarity changes the damage, not the model.
    enum ERarity : uint8 { Common, Uncommon, Rare, Epic, Covert, Legendary, RarityCount };
    // Lowest rarity a weapon design can have: the sniper (AWX) starts at Covert, the rifles (KA-47, MK4-A)
    // at Epic and every other weapon at Common. All reach Legendary.
    uint8 LowestRarity(int32 Design);
    bool AllowsRarity(int32 Design,uint8 Rarity);
    uint8 ClampRarity(int32 Design,uint8 Rarity);

    struct FDefinition
    {
        FString Name;
        FString Detail;
        int32 Value=0;
        uint8 Rarity=0;
        uint8 Width=1;
        uint8 Height=1;
    };

    FDefinition Describe(uint8 Kind);
    inline bool FitsUnderSeat(uint8 Kind,int32 Cell)
    {
        return Cell>=0 && Cell<Columns && Kind!=Case && Describe(Kind).Height==1;
    }
    bool Valid(uint8 Kind);
    bool IsWeapon(uint8 Kind);
    // Pistols (PX9-S, Desert Hawk) go to the secondary mount and hotbar slot 2; every other weapon to slot 1.
    bool IsPistol(uint8 Kind);
    bool IsVest(uint8 Kind);
    // Loot the thief sells at the dock for credits.
    inline bool IsValuable(uint8 Kind) { return Kind==Silk || Kind==Watch || Kind==Cash || (Kind>=110 && Kind<=137); }
    // What the dock pays for the whole stack, without the event bonus. Zero for weapons and supplies.
    inline int32 SaleValue(const FShadyportFieldItem& Item) { return IsValuable(Item.Kind) ? Describe(Item.Kind).Value*Item.Count : 0; }
    // Picture of a cash stack: 0 below 10,000, 1 from 10,000, 2 from 25,000 and 3 for a full stack.
    constexpr int32 CashTier(int32 Count) { return Count>=CashStack ? 3 : Count>=25000 ? 2 : Count>=10000 ? 1 : 0; }
    // The item keeps its footprint. Internal moves can ignore only the departing item.
    bool CanPlace(const TArray<FShadyportFieldItem>& Items,const FShadyportFieldItem& Item,int32 Cell,int32 IgnoreId=0);
    int32 FirstFit(const TArray<FShadyportFieldItem>& Items,const FShadyportFieldItem& Item,int32 IgnoreId=0);
    bool Insert(TArray<FShadyportFieldItem>& Items,FShadyportFieldItem Item,int32 Cell=INDEX_NONE);
    int32 Used(const TArray<FShadyportFieldItem>& Items);
    // Equal supplies with the same owner share a cell up to this many units.
    int32 StackLimit(uint8 Kind);
    // The stack with room for this item: the one under its footprint at Cell, or the first one without a cell.
    int32 FindStack(const TArray<FShadyportFieldItem>& Items,const FShadyportFieldItem& Item,int32 Cell=INDEX_NONE);
    // The stack of the pouch with room for this item, at that space or the first one without a space.
    int32 FindPouchStack(const TArray<FShadyportFieldItem>& Pouch,const FShadyportFieldItem& Item,int32 Cell=INDEX_NONE);
    // Whether the pouch takes this object at this space: an empty one, a stack with room or, inside the pouch, a swap.
    bool CanPouch(const TArray<FShadyportFieldItem>& Pouch,int32 Spaces,const FShadyportFieldItem& Item,int32 Cell);
    // Adds units to the open stacks first and then to new ones. Nothing changes when they do not all fit.
    bool AddUnits(TArray<FShadyportFieldItem>& Items,uint8 Kind,int32 Units,bool bPersonal,TFunctionRef<int32()> NextId);
    int32 Units(const TArray<FShadyportFieldItem>& Items,uint8 Kind);
    // Takes up to this many units, smallest stack first so cells free up. Returns how many there were.
    int32 TakeUnits(TArray<FShadyportFieldItem>& Items,uint8 Kind,int32 Wanted);
}
