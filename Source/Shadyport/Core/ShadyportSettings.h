#pragma once

#include "CoreMinimal.h"
#include "ShadyportKeys.h"

enum class EShadyportSetting : uint8
{
    Fov, Sensitivity, Confirmation, Volume, Perspective, AimBehavior, Shoulder, AutoReload,
    Resolution, Borderless, Language,
    Environment, Weapons, Impacts, Eliminations, Effects, Interface,
    VSync, FrameCap, RenderScale, HudScale, Preset, Texture, Shadow, ViewDistance, Reflection, Shading, VisualEffect, Foliage, PostProcessing, AntiAliasing, Method, Sharpness, Blur, Bloom, Dof, Anisotropy,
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
    inline constexpr TCHAR Confirmation[]=TEXT("ConfirmationSound");
    inline constexpr TCHAR Volume[]=TEXT("MasterVolume");
    inline constexpr TCHAR PerspectiveKey[]=TEXT("PerspectiveMode");
    inline constexpr TCHAR AimToggle[]=TEXT("ToggleAim");
    inline constexpr TCHAR ShoulderKey[]=TEXT("ShoulderSide");
    inline constexpr TCHAR AutoReload[]=TEXT("AutoReload");
    inline constexpr int32 Count=int32(EShadyportSetting::Count);

    enum class EPerspectiveMode : uint8 { Automatic, First, Third };
    inline constexpr int32 PerspectiveModeCount=3;
    // Third-person camera shoulder. Right is the default; Left fixes the opposite side.
    enum class EShoulderMode : uint8 { Right, Left };
    inline constexpr int32 ShoulderModeCount=2;

    // The same preferences as the match, edited from the main menu.
    struct FValues
    {
        float Fov=94.f;
        float Sensitivity=.12f;
        bool bConfirm=true;
        int32 Volume=100;
        EPerspectiveMode PerspectiveMode=EPerspectiveMode::Automatic;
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
        static const TCHAR* Label(EShadyportSetting Setting);
    };

    void Save();
    // Every window shares one settings file and the engine rewrites all of it on exit.
    // Protect leaves the writing to Commit, which stores only what this window changed.
    void Protect();
    void Commit();
    // False in automated runs that must not read or write the player's file.
    bool UsesFile();


    struct FPerspectiveOptions
    {
        EPerspectiveMode Mode=EPerspectiveMode::Automatic;
        bool bAimToggle=false;
        void Load();
        bool WantsFirstPerson(bool bAiming);
        // Temporary camera choice, never written to the settings file.
        bool bViewFlipped=false;
        bool bAimingAtFlip=false;
        void ToggleView(bool bAiming);
        EShoulderMode ShoulderMode=EShoulderMode::Right;
        // The shoulder key swaps sides for the rest of the match without changing the saved choice.
        bool bShoulderFlipped=false;
        float PreferredSide() const { return (ShoulderMode==EShoulderMode::Left)!=bShoulderFlipped ? -1.f : 1.f; }
    };
}
