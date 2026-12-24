#pragma once

#include "CoreMinimal.h"
#include "ShadyportKeys.h"

enum class EShadyportSetting : uint8
{
    Fov, Sensitivity, Confirmation, Volume, AimBehavior, Shoulder, AutoReload, ScopeSensitivity,
    ConfirmDelete, Resolution, Borderless, Language, DrivingCrosshair, AdsSensitivity, VisualSoundEffects,
    Environment, Weapons, Impacts, Eliminations, Effects, Interface, Music,
    VSync, FrameCap, RenderScale, HudScale, Preset, Texture, Shadow, ViewDistance, Reflection, Shading, VisualEffect, Foliage, PostProcessing, AntiAliasing, Method, Sharpness, Blur, Bloom, Dof, Anisotropy, Statistics,
    // Nametags and the guild emblem (UI/ShadyportNametags.cpp), General page.
    NametagNames, ColorVision, FriendColor, EnemyColor, Guild, GuildShape, GuildSymbol, GuildAccent, GuildColor, Count
};

namespace ShadyportSettings
{
    inline constexpr TCHAR Section[]=TEXT("Shadyport.MatchSettings");
    inline constexpr TCHAR Fov[]=TEXT("FieldOfView");
    // Everyone plays at the same field of view (17 Dec 2026); the old saved value is ignored.
    inline constexpr float FixedFov=94.f;
    inline constexpr TCHAR Sensitivity[]=TEXT("MouseSensitivity");
    inline constexpr TCHAR ConfirmDelete[]=TEXT("ConfirmInventoryDelete");
    inline constexpr TCHAR Confirmation[]=TEXT("ConfirmationSound");
    inline constexpr TCHAR Volume[]=TEXT("MasterVolume");
    inline constexpr TCHAR AimToggle[]=TEXT("ToggleAim");
    inline constexpr TCHAR ShoulderKey[]=TEXT("ShoulderSide");
    inline constexpr TCHAR AutoReload[]=TEXT("AutoReload");
    inline constexpr int32 Count=int32(EShadyportSetting::Count);

    // Third-person camera shoulder. Right is the default; Left fixes the opposite side.
    enum class EShoulderMode : uint8 { Right, Left };
    inline constexpr int32 ShoulderModeCount=2;

    // The same preferences as the match, edited from the main menu.
    struct FValues
    {
        float Fov=94.f;
        float Sensitivity=.12f;
        bool bConfirmDelete=true;
        bool bConfirm=true;
        int32 Volume=100;
        bool bAimToggle=false;
        EShoulderMode ShoulderMode=EShoulderMode::Right;
        bool bAutoReload=true;
        void Load();
        bool Step(EShadyportSetting Setting,int32 Direction,class UWorld* World);
        // Continuous values drawn as a slider. Slide applies the value at once and
        // ShadyportSettings::Save writes it when the drag ends.
        static bool IsRange(EShadyportSetting Setting);
        float Fraction(EShadyportSetting Setting) const;
        bool Slide(EShadyportSetting Setting,float Fraction,class UWorld* World);
        FString Text(EShadyportSetting Setting) const;
        bool Enabled(EShadyportSetting Setting) const;
        bool AtLimit(EShadyportSetting Setting,int32 Direction) const;
        // Position on the list of a setting with separate values, and the last position.
        // INDEX_NONE means none of them. False for switches and continuous values.
        bool Range(EShadyportSetting Setting,int32& Index,int32& Last) const;
        static const TCHAR* Label(EShadyportSetting Setting);
    };

    // Mouse multiplier through the AWX's scope. At 1 the mouse slows down exactly as much as the glass zooms.
    inline constexpr float ScopeLeast=.1f, AdsMost=3.f, ScopeMost=12.5f, ScopeNotch=.05f;
    float AdsSensitivity();
    float ScopeSensitivity();
    bool SetScopeSensitivity(float Value);

    // The player's crosshair at the wheel of a car or motorcycle. On by default.
    bool DrivingCrosshair();
    void SetDrivingCrosshair(bool bShow);

    // Optional directional sound indicators, shared by the menu and match: arcs around the crosshair, boxes under
    // the compass or loose icons with an arrow.
    enum class ESoundStyle : uint8 { Off, Crosshair, Compass, Icons, Count };
    ESoundStyle SoundStyle();
    void SetSoundStyle(ESoundStyle Style);
    inline bool VisualSoundEffects() { return SoundStyle()!=ESoundStyle::Off; }

    void Save();
    // Every window shares one settings file and the engine rewrites all of it on exit.
    // Protect leaves the writing to Commit, which stores only what this window changed.
    void Protect();
    void Commit();
    // False in automated runs that must not read or write the player's file.
    bool UsesFile();


    struct FPerspectiveOptions
    {
        // On foot the camera is always third person (first person retired 18 Dec 2026, Docs/Future/FirstPerson).
        bool bAimToggle=false;
        void Load();
        EShoulderMode ShoulderMode=EShoulderMode::Right;
        // The shoulder key swaps sides for the rest of the match without changing the saved choice.
        bool bShoulderFlipped=false;
        float PreferredSide() const { return (ShoulderMode==EShoulderMode::Left)!=bShoulderFlipped ? -1.f : 1.f; }
    };
}
