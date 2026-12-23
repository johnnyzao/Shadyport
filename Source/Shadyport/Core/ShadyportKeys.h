#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class APlayerController;

// Player-editable key map shared by the match, the vehicles, the Doca 07,
// the test track and the Settings screens of the main menu and the match.
// Every key the match listens to lives here. Only the navigation inside an open
// menu (arrows, Enter, Esc, Tab, mouse) is fixed, and it never blocks a binding.
// The final column of the keys page may be shorter.
enum class EShadyportAction : uint8
{
    Forward, Backward, Left, Right, Jump, Run, Crouch, Slow, Fire, Aim, Reload, Swap, Shoulder, Pendant,
    Use, Inventory, Car, LookBack, Drop, Pass, Caldera, Ping, PingSecond, Map, Scores, Report, Guide, Menu, FastMove, PushToTalk,
    Slot1, Slot2, Slot3, Slot4, Slot5, Slot6, Slot7, Slot8, Slot9, Slot10, NextItem, PreviousItem, CipherLeft, CipherUp, CipherRight,
    Sound, SensitivityDown, SensitivityUp, Practice, Garage, Flight, Admin, TestZoneCars, TestZoneShop, TestZoneRoom, Trial1, Trial2, Trial3, Trial4, Leave,
    Count
};

namespace ShadyportKeys
{
    inline constexpr int32 Count=int32(EShadyportAction::Count);
    inline constexpr int32 Rows=15,Columns=4;
    // Navigation clamps horizontal moves to the last available action.
    static_assert(Count>Rows*(Columns-1) && Count<=Rows*Columns);
    inline constexpr int32 SlotCount=10;
    inline EShadyportAction Slot(int32 Index) { return EShadyportAction(int32(EShadyportAction::Slot1)+Index); }

    enum class EResult : uint8 { Same, Bound, Swapped, Reserved };

    const TCHAR* Label(EShadyportAction Action);
    FKey Default(EShadyportAction Action);
    FKey Get(EShadyportAction Action,bool Alt=false);
    bool Down(const APlayerController* PC,EShadyportAction Action);
    bool Pressed(const APlayerController* PC,EShadyportAction Action);
    // Assigns Key to Action. A key already used by another action swaps with it.
    // The quick
    // sensitivity keys and the TestZone shops may share keys. The shops take priority.
    // Interact and the car may share a key too: AShadyportCharacter::PressUse picks by context.
    // When the pair still needs the old key, the displaced action is left without one.
    // Only gamepad, touch and analog inputs are refused.
    EResult Set(EShadyportAction Action,const FKey& Key,EShadyportAction* Swapped=nullptr);
    void Reset();
    bool IsDefault();
    bool Reserved(const FKey& Key);
    // True when Key triggers Action. Esc still opens the menu if that action lost its key.
    bool Is(EShadyportAction Action,const FKey& Key);
    // True when one key both interacts and enters the car.
    bool CarSharesUse();
    // Hotbar position of Key, or INDEX_NONE.
    int32 SlotOf(const FKey& Key);
    // Short Portuguese name for the interface.
    FString Name(const FKey& Key);
    inline FString Name(EShadyportAction Action,bool Alt=false) { return Name(Get(Action,Alt)); }
    // Bumped on every change so live pawns can rebuild their mappings.
    uint32 Revision();
    // Re-reads the saved map (used by tests and after Reset).
    void Load();

    // Shared selection and capture state of the key lists in the main menu
    // and in the match. Rows 0..Count-1 are actions, then Extras buttons.
    struct FEditor
    {
        int32 Row=0;
        bool bAlt=false,bConfirm=false;
        FKey Pending;
        void Clear();
        bool bCapture=false;
        bool bWarning=false;
        FString Notice;

        bool IsAction() const { return Row>=0 && Row<Count; }
        EShadyportAction Action() const { return EShadyportAction(FMath::Clamp(Row,0,Count-1)); }
        void Open() { Row=0; bAlt=bConfirm=false; bCapture=false; bWarning=false; Notice.Reset(); }
        // Arrow navigation between the columns and the buttons below them.
        void Move(const FKey& Key,int32 Extras);
        void Begin();
        // Handles the key pressed while capturing. Returns false when not capturing.
        bool Capture(const FKey& Key);
        void ResetRow();
        void ResetAll();
    };
}
