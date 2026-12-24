#pragma once
#include "CoreMinimal.h"
#include "ShadyportGuildEmblem.h"
#include "ShadyportSettings.h"

class APlayerController;
class AShadyportCharacter;
class AShadyportPlayerState;
namespace ShadyportHUDCanvas { struct FHaze; }

// Street stencil nametags over the other players (approved study: .runtime/previews/shadyport-nametags-02).
// Without aim each visible player shows a dot: green for a friend, red for any enemy, in the Bay too.
// The crosshair on a player stamps its guild emblem, tag and name ("Carimbo"), one name at a time.
namespace ShadyportNametags
{
    enum EVision : int32 { Normal, Protanopia, Deuteranopia, Tritanopia, VisionCount };

    struct FPrefs
    {
        int32 Vision=Normal;
        FColor Friend=FColor(0xB8,0xF2,0x5A), Enemy=FColor(0xFF,0x3D,0x4D);
        bool bNames=true;
        // The player's own guild until the guild service carries the emblem (Docs/Guilds.md).
        bool bGuild=true;
        ShadyportGuildEmblem::FDesign Guild;
    };

    const FPrefs& Prefs();
    void Save(const FPrefs& Next);
    // Friend and enemy colours of a colour vision preset.
    void Preset(int32 Vision,FColor& Friend,FColor& Enemy);
    const TCHAR* VisionName(int32 Vision);
    extern const FColor FriendSwatches[4], EnemySwatches[4];

    void Draw(const ShadyportHUDCanvas::FHaze& B,APlayerController& PC,AShadyportCharacter& Self);
    // Player names: 3 to 14 letters, numbers, _ or - (the same rule as Services/Guilds validAlias).
    enum : int32 { MinName=3, MaxName=14 };
    FString CleanName(const FString& Wanted,int32 PlayerId);
    // TestZone bots: a random street name and, five times in six, a random guild (server only).
    void DressBot(AShadyportPlayerState& Bot);
    // Network check driven by -ShadyportNametagTest (Tests/ShadyportNametagTest.cpp).
    void TestTick(APlayerController& PC,AShadyportCharacter& Self);
    // What the last frame drew, read by the tests: dots per player and the stamped name.
    struct FFrame { TMap<const AShadyportCharacter*,float> Dots; const AShadyportCharacter* Named=nullptr; };
    extern FFrame LastFrame;

    // Rows of Settings → General → Nametags and Guild emblem (ShadyportSettingsPanel).
    inline bool Owns(EShadyportSetting S) { return S>=EShadyportSetting::NametagNames && S<EShadyportSetting::Count; }
    const TCHAR* Label(EShadyportSetting S);
    bool Enabled(EShadyportSetting S);
    FString Text(EShadyportSetting S);
    bool AtLimit(EShadyportSetting S,int32 Direction);
    // Position of the value on its list and the last position. INDEX_NONE for a colour outside the list.
    bool Range(EShadyportSetting S,int32& Index,int32& Last);
    // Direction 0 on the Guild row pastes a CLA1 code from the clipboard.
    bool Step(EShadyportSetting S,int32 Direction);
    // Colour of the Friend and Enemy rows.
    FLinearColor Swatch(EShadyportSetting S);
}
