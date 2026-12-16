#pragma once

#include "CoreMinimal.h"
#include "FugaKeys.h"

enum class EFugaSetting : uint8
{
    Fov, Sensitivity, Confirmation, Volume, Perspective, AimBehavior, Shoulder, AutoReload,
    Resolution, Borderless,
    Environment, Weapons, Impacts, Eliminations, Effects, Interface,
    VSync, FrameCap, RenderScale, HudScale, Preset, Texture, Shadow, ViewDistance, Reflection, Shading, VisualEffect, Foliage, PostProcessing, AntiAliasing, Method, Sharpness, Blur, Bloom, Dof, Anisotropy, Count
};

namespace FugaSettings
{
    inline constexpr TCHAR Section[]=TEXT("Fuga.MatchSettings");
    inline constexpr TCHAR Fov[]=TEXT("FieldOfView");
    inline constexpr TCHAR Sensitivity[]=TEXT("MouseSensitivity");
    inline constexpr TCHAR Confirmation[]=TEXT("ConfirmationSound");
    inline constexpr TCHAR Volume[]=TEXT("MasterVolume");
    inline constexpr TCHAR PerspectiveKey[]=TEXT("PerspectiveMode");
    inline constexpr TCHAR AimToggle[]=TEXT("ToggleAim");
    inline constexpr TCHAR ShoulderKey[]=TEXT("ShoulderMode");
    inline constexpr TCHAR AutoReload[]=TEXT("AutoReload");
    inline constexpr int32 Count=int32(EFugaSetting::Count);

    enum class EPerspectiveMode : uint8 { Automatic, First, Third };
    inline constexpr int32 PerspectiveModeCount=3;
    // Automatic starts on the right shoulder and moves the lens away from walls and corners.
    enum class EShoulderMode : uint8 { Automatic, Right, Left };
    inline constexpr int32 ShoulderModeCount=3;

    // The same preferences as the match, edited from the main menu.
    struct FValues
    {
        float Fov=94.f;
        float Sensitivity=.12f;
        bool bConfirm=true;
        int32 Volume=100;
        EPerspectiveMode PerspectiveMode=EPerspectiveMode::Automatic;
        bool bAimToggle=false;
        EShoulderMode ShoulderMode=EShoulderMode::Automatic;
        bool bAutoReload=true;
        void Load();
        bool Step(EFugaSetting Setting,int32 Direction,class UWorld* World);
        // Continuous values drawn as a slider. Slide applies the value at once and
        // FugaSettings::Save writes it when the drag ends.
        static bool IsRange(EFugaSetting Setting);
        float Fraction(EFugaSetting Setting) const;
        bool Slide(EFugaSetting Setting,float Fraction,class UWorld* World);
        FString Text(EFugaSetting Setting) const;
        bool Enabled(EFugaSetting Setting) const;
        bool AtLimit(EFugaSetting Setting,int32 Direction) const;
        static const TCHAR* Label(EFugaSetting Setting);
    };

    void Save();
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
        EShoulderMode ShoulderMode=EShoulderMode::Automatic;
        // The shoulder key swaps sides for the rest of the match without changing the saved choice.
        bool bShoulderFlipped=false;
        float PreferredSide() const { return (ShoulderMode==EShoulderMode::Left)!=bShoulderFlipped ? -1.f : 1.f; }
        bool AvoidsWalls() const { return ShoulderMode==EShoulderMode::Automatic; }
    };
}
