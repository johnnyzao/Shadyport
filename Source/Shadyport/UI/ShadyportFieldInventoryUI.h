#pragma once

#include "CoreMinimal.h"
#include "ShadyportAmmoCard.h"

class UTexture2D;
namespace ShadyportHUDCanvas { struct FClay; }

namespace ShadyportFieldInventoryUI
{
    enum class EMode : uint8 { Closed, Player, Loot, Vehicle };
    enum class EZone : uint8 { None, Pack, External, Equipment, Hotbar, Action };

    struct FItem
    {
        int32 Id=0;
        FString Name, Detail;
        int32 Value=0;
        uint8 Rarity=0, Width=1, Height=1;
        int32 Cell=0;
        UTexture2D* Icon=nullptr;
        bool bMissionCase=false;
        FShadyportAmmoCard Ammo{};
        int32 UtilityIndex=INDEX_NONE;
        // Seconds until this item can be used again (cocaine doses). Zero hides the countdown.
        float Wait=0;
    };

    struct FView
    {
        EMode Mode=EMode::Closed;
        TArray<FItem> Pack, External, Equipment, Hotbar;
        FString SourceName, SourceDetail, Notice;
        FItem Unbound;
        int32 SlotCount=2, UsedCells=0, UtilityCount=0, UtilityCapacity=0;
        int32 Selected=0, Dragged=0, ActiveSlot=INDEX_NONE;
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
}
