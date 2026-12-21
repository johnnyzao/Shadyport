#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "ShadyportStudio.h"
#include "ShadyportDrumMenu.h"

class AShadyportPlayerController;

// One inventory page for every shop and for the administrator, in the language of the menu. The owner of the
// page keeps its own rules and selection. This file only knows how to show it and what lies under the pointer.
namespace ShadyportStore
{
    constexpr int32 Columns=4;

    struct FCard
    {
        ShadyportStudio::FSubject Photo;
        FString Name,Detail,Price;
        FString Mark;          // short state on the card, such as Equipped
        FString Corner;        // shortcut key
        bool bEmpty=false;
        FString Body;          // what the item does, wrapped under the price
        FLinearColor Tint=FLinearColor::Transparent; // rarity
    };

    // Space on the player, shown under the grid by the shops that depend on it.
    struct FLoad
    {
        int32 Cells=0,Own=0,Used=0;
        FString Name,Goods,Value,Note;
    };

    struct FHint { FString Key,Action; };

    struct FPage
    {
        FString Title,Corner,Empty,Note,Status;
        TArray<FString> Tabs;
        int32 Tab=0,Row=0;
        TArray<FCard> Cards;
        // What confirming does to each card, and the smaller button below it.
        TFunction<FString(int32)> Action;
        FString Second;
        bool bSecondLive=false;
        bool bSearch=false,bTyping=false;
        FString Query;
        TArray<FHint> Hints;
        FLoad Load;
    };

    enum class EZone : uint8 { None, Back, Tab, Search, Card, Action, Second };
    struct FHit
    {
        EZone Zone=EZone::None;
        int32 Index=INDEX_NONE;
        bool Is(EZone Z,int32 I=INDEX_NONE) const { return Zone==Z && (I==INDEX_NONE || I==Index); }
    };

    // Springs of the page that is on screen. One player, one page at a time.
    struct FMotion
    {
        ShadyportDrumMenu::FClock Clock;
        ShadyportDrumMenu::FSpring Scroll,TabX,Spin,FocusX,FocusY;
        ShadyportDrumMenu::FShot Shot;
        float Entered=0,Moved=10;
        int32 Tab=INDEX_NONE,Row=INDEX_NONE;
        FString Title;
    };
    FMotion& Motion();

    // Pointer in the 1280 by 720 frame of the menus.
    FVector2D Pointer(const AShadyportPlayerController& PC);
    // Middle of a card with the grid at the top.
    FVector2D CardCentre(int32 Card);
    FHit Under(const FPage& Page,FVector2D Pt);
    // Arrow keys, wheel and page keys inside the grid. False when the key is something else.
    bool Move(const FKey& Key,int32& Row,int32 Count);
    // The round of the confirm button leaves the cylinder.
    void Fire();
    void Paint(const FPage& Page,FVector2D Pt,const ShadyportDrumMenu::FPen& Pen);

    // Called by the HUD on the frames a page is open.
    void Show(AShadyportPlayerController& PC);
}
