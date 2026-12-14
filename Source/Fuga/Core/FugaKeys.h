#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

// Player-editable key map shared by the match, the vehicles, the Doca 07,
// the test track and the Definições screens of the main menu and the match.
enum class EFugaAction : uint8
{
    Forward, Backward, Left, Right, Jump, Run, Crouch, Slow, Fire, Aim, Reload, Swap, Perspective, Shoulder,
    Use, Inventory, Car, Hatch, Drop, Pass, Caldeira, Practice, Garage, Guide, Sound, Flight,
    Count
};

namespace FugaKeys
{
    inline constexpr int32 Count=int32(EFugaAction::Count);
    // First action of the second column ("Mala, carro e partida").
    inline constexpr int32 SecondGroup=int32(EFugaAction::Use);

    enum class EResult : uint8 { Same, Bound, Swapped, Reserved };

    const TCHAR* Label(EFugaAction Action);
    FKey Default(EFugaAction Action);
    FKey Get(EFugaAction Action);
    // Assigns Key to Action. A key already used by another action swaps with it.
    // Reserved keys (menus, map, ping, admin, digits, function keys) are refused.
    EResult Set(EFugaAction Action,const FKey& Key,EFugaAction* Swapped=nullptr);
    void Reset();
    bool IsDefault();
    bool Reserved(const FKey& Key);
    // Short Portuguese name for the interface.
    FString Name(const FKey& Key);
    inline FString Name(EFugaAction Action) { return Name(Get(Action)); }
    // Bumped on every change so live pawns can rebuild their mappings.
    uint32 Revision();
    // Re-reads the saved map (used by tests and after Reset).
    void Load();

    // Shared selection and capture state of the key lists in the main menu
    // and in the match. Rows 0..Count-1 are actions, then Extras buttons.
    struct FEditor
    {
        int32 Row=0;
        bool bCapture=false;
        bool bWarning=false;
        FString Notice;

        bool IsAction() const { return Row>=0 && Row<Count; }
        EFugaAction Action() const { return EFugaAction(FMath::Clamp(Row,0,Count-1)); }
        void Open() { Row=0; bCapture=false; bWarning=false; Notice.Reset(); }
        // Arrow navigation between the two columns and the buttons below them.
        void Move(const FKey& Key,int32 Extras);
        void Begin();
        // Handles the key pressed while capturing. Returns false when not capturing.
        bool Capture(const FKey& Key);
        void ResetRow();
        void ResetAll();
    };
}
