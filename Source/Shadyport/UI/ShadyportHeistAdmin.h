#pragma once

#include "ShadyportAdminMenu.h"

namespace ShadyportHeistAdmin
{
    // Local subpage, independent of the six main store tabs. Keep the existing RPC kind.
    enum ESection : int32 { Loot = FShadyportAdminMenu::CategoryCount, Pieces, Sites, Missions, Events };
    inline constexpr const TCHAR* Labels[] = {
        TEXT("Loot"), TEXT("Interiors"), TEXT("Sites"), TEXT("Missions"), TEXT("Events")
    };
    inline constexpr int32 TabCount = UE_ARRAY_COUNT(Labels);
    static_assert(Events - Loot + 1 == TabCount);

    inline constexpr int32 Open = 710000, Item = 711000, Piece = 712000, Site = 713000,
        Mission = 714000, Event = 715000;

    void Append(TArray<FShadyportAdminMenu::FEntry>& Items);
    const TCHAR* Verb(int32 Index);
    void Apply(FShadyportAdminMenu& Menu, AShadyportPlayerController& PC, AShadyportCharacter& Runner,
        int32 Index, FVector (*SpawnPoint)(const AShadyportCharacter&, float, float));
}
