#pragma once

#include "CoreMinimal.h"
#include "ShadyportAmmoCard.h"

class UTexture2D;
namespace ShadyportHUDCanvas { struct FClay; }

struct FShadyportBlockShop;
class AShadyportPlayerController;
namespace ShadyportFieldInventoryUI
{
    // Field-only loot and visit tools. ID 109 is a dispatch code, not an inventory item.
    inline bool HasLootIcon(int32 Id)
    {
        return (Id>=64 && Id<=66) || (Id>=100 && Id<=108) || (Id>=110 && Id<=137);
    }

    inline FString FieldIconPath(int32 Id)
    {
        return FString::Printf(TEXT("/Game/Shadyport/Art/Clay/HUD/Inventory/T_Field_%d.T_Field_%d"),Id,Id);
    }

    enum class EMode : uint8 { Closed, Player, Loot, Vehicle };
    enum class EZone : uint8 { None, Pack, External, Equipment, Hotbar, Action, Pouch, Ground };

    // Loot card of a weapon design at a rarity (ShadyportFieldGrid::ERarity), loaded by the design's English
    // name: /Game/Shadyport/Art/Clay/HUD/Inventory/Weapons/V3Adaptive/T_Weapon_<Id>_<Rarity>. A design added to
    // Shipyard::Designs (Desert Hawk, VX-9) shows its card as soon as its textures are imported; until then the
    // inventory draws the plain fallback. Generator: Assets/Interface/Inventory/V3/build.cjs.
    class UTexture2D* WeaponCard(int32 Design,uint8 Rarity);
    // Transparent cutout of a weapon design for the closed hotbar: /Game/Shadyport/Art/HUD/Hotbar/V3Adaptive/T_Hotbar_<Id>,
    // imported by Tools/import_hotbar_icons.py from Assets/Interface/HUD/Hotbar.
    class UTexture2D* HotbarCutout(int32 Design);

    // Picture of a cash stack by its value: /Game/Shadyport/Art/Clay/HUD/Inventory/Cash/T_Cash_5k, 10k, 25k or 50k,
    // imported by Tools/import_cash_pictures.py from Assets/Interface/Inventory/Cash.
    class UTexture2D* CashPicture(int32 Count);

    // Picture of a calibre (ShadyportFieldGrid::EAmmo): /Game/Shadyport/Equipment/Ammo/Icons2D/T_Ammo_<Name>, a
    // cutout for the tiles, or T_Ammo_<Name>_Card, the neutral card of the administrator menu. Both imported by
    // Tools/import_ammo_pictures.py from Assets/Equipment/Ammo/Icons2D.
    FString GrenadePicturePath(int32 Kind,bool bCard);
    class UTexture2D* GrenadePicture(int32 Kind);
    class UTexture2D* AmmoPicture(int32 Ammo,bool bCard=false);

    // The pouch: /Game/Shadyport/Art/Clay/HUD/Inventory/Pouch/T_Pouch, a cutout for the tiles, or T_Pouch_<Rarity>, its
    // card for the administrator menu. Imported by Tools/import_pouch_pictures.py from Assets/Equipment/Pouch/Icons2D.
    class UTexture2D* PouchPicture(int32 CardRarity=INDEX_NONE);

    struct FItem
    {
        int32 Id=0;
        FString Name, Detail;
        int32 Value=0;
        uint8 Rarity=0, Width=1, Height=1;
        int32 Cell=0;
        UTexture2D* Icon=nullptr;
        bool bMissionCase=false;
        // Weapons only: the transparent cutout drawn in the closed hotbar instead of the loot card.
        UTexture2D* Cutout=nullptr;
        // Pistols only: their cutout is drawn smaller in the tiles and the hotbar, so they never look bigger than a rifle.
        bool bPistol=false;
        FShadyportAmmoCard Ammo{};
        int32 UtilityIndex=INDEX_NONE;
        // Seconds until the next dose of this item. Zero hides the countdown.
        float Wait=0, WaitDuration=0;
        // Active consumption progress on this hotbar slot: [0, 1] (-1 when idle) and remaining seconds.
        float UseProgress=-1.f, UseRemaining=0.f;
        // Vests only: protection left, 0 to 100. -1 for anything else.
        int32 Armor=-1;
        // Units in the stack.
        int32 Count=1;
        // Cash shows its value in the corner instead of a number of units.
        bool bCash=false;
        // Seconds since its reel stopped, or -1 when it was already there.
        float Arrival=-1;
        // What the dock pays for it, shown as the reel stops. Zero shows nothing.
        int32 Price=0;
        float IconAxis=0.f; // Degrees above horizontal in the source illustration.
    };

    // An item still closed in an open drawer, drawn as a spinning reel.
    struct FReel
    {
        int32 Cell=0;
        uint8 Width=1, Height=1;
        // Seconds since it dropped. Below zero it is still in the drawer.
        float Fall=10;
        // How far the reel has turned, in pictures.
        float Turn=0;
        // Rarity the count is showing, or INDEX_NONE while it waits, and how far this step has settled.
        int32 Step=INDEX_NONE;
        float Ease=0;
        int32 Price=0;
    };
    inline constexpr int32 ReelPictures=10;

    // Colour of a rarity (ShadyportFieldGrid::ERarity), the same in the tiles and in the glow of an open drawer.
    FLinearColor RarityColour(int32 Rarity);

    struct FView
    {
        EMode Mode=EMode::Closed;
        float ReturnProgress=-1.f;
        FItem ReturnedItem;
        TArray<FItem> Pack, External, Equipment, Hotbar, Pouch;
        // Spaces of the pouch worn, 0 without one.
        int32 PouchSpaces=0;
        FString SourceName, SourceDetail;
        // Signed remaining strength: positive for arrivals, negative for refusals.
        TMap<int32,float> Pulses;
        uint32 ExternalMask=0x3fffffffU;
        // Owner of the open container (a garage car): guild tag and player name.
        FString SourceOwnerTag, SourceOwner;
        // The backpack worn, shown in the equipment panel, and its name in the backpack footer.
        FItem PackItem;
        FString PackName;
        FItem Unbound;
        // Consumable being used directly from the backpack or pouch without a hotbar shortcut.
        FItem UnboundUse;
        int32 SlotCount=2, UsedCells=0, UtilityCount=0, UtilityCapacity=0;
        int32 PendingDelete=0;
        int32 Selected=0, Dragged=0, ActiveSlot=INDEX_NONE;
        // Objects waiting their turn in a sweep or in "Take all".
        TArray<int32> Queued;
        TArray<FReel> Reels;
        // The same pictures on every reel, whatever the item is.
        UTexture2D* ReelArt[ReelPictures]={};
        bool bTakingAll=false;
        FIntPoint GrabOffset=FIntPoint::ZeroValue;
        FVector2D Cursor=FVector2D::ZeroVector;
        bool bCanDrop=false;
        bool bSelectedEquippable=false, bSelectedBound=false;
        FString PrimaryAction, SecondaryAction;
    };

    struct FHit
    {
        EZone Zone=EZone::None;
        // Grid cell under the pointer, even inside a multi-cell object. Slots are zero-based.
        int32 Cell=INDEX_NONE;
        int32 Id=0;
    };

    // Positions and dimensions are in the same reference units as FClay.
    FHit Hit(const FView& View,float Width,float Height,FVector2D Position);
    void Draw(const ShadyportHUDCanvas::FClay& Board,const FView& View,float Width,float Height);
    FItem KitCard(uint8 Kind,int32 Count);
    void DrawCarDraw(const ShadyportHUDCanvas::FClay& Board,float Width,float Height,const FShadyportBlockShop& Shop);
    void DrawCombatKits(const ShadyportHUDCanvas::FClay& Board,float Width,float Height,int32 Row);
    // Team list of a room, with the names of who is in each team.
    void DrawRoomTeams(const ShadyportHUDCanvas::FClay& Board,float Width,float Height,int32 Row,const AShadyportPlayerController& PC);

    // Seat picker of a car (ShadyportSeats), drawn with the same veil, tiles and key caps as the inventory.
    struct FSeat
    {
        FString Key, Place, Rider;
        bool bMine=false, bFree=false;
    };
    void DrawSeats(const ShadyportHUDCanvas::FClay& Board,const TArray<FSeat>& Seats,float X,float Y);
}
