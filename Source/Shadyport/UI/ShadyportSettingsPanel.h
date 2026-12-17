#pragma once

#include "CoreMinimal.h"
#include "ShadyportKeys.h"
#include "ShadyportSettings.h"
#include "ShadyportCrosshairPage.h"

class FSlateWindowElementList;
struct FGeometry;

// The Definições screen shared by the main menu and the match (Esc).
namespace ShadyportSettingsPanel
{
    enum class EContext : uint8 { Menu, Match };
    enum class EResult : uint8 { None, Moved, Changed, Slid, Back, ExitToMenu };

    inline constexpr int32 SettingCount=ShadyportSettings::Count;
    inline constexpr EShadyportSetting General[SettingCount]={
        EShadyportSetting::Volume,EShadyportSetting::Sensitivity,EShadyportSetting::Fov,
        EShadyportSetting::Confirmation,EShadyportSetting::Perspective,EShadyportSetting::AimBehavior,
        EShadyportSetting::Environment,EShadyportSetting::Weapons,EShadyportSetting::Impacts,
        EShadyportSetting::Eliminations,EShadyportSetting::Effects,EShadyportSetting::Interface,EShadyportSetting::Shoulder,
        EShadyportSetting::Resolution,EShadyportSetting::Borderless,
        EShadyportSetting::VSync,
        EShadyportSetting::FrameCap,
        EShadyportSetting::RenderScale,
        EShadyportSetting::HudScale,
        EShadyportSetting::Preset,
        EShadyportSetting::Texture,
        EShadyportSetting::Shadow,
        EShadyportSetting::ViewDistance,
        EShadyportSetting::Reflection,
        EShadyportSetting::Shading,
        EShadyportSetting::VisualEffect,
        EShadyportSetting::Foliage,
        EShadyportSetting::PostProcessing,
        EShadyportSetting::AntiAliasing,
        EShadyportSetting::Method,
        EShadyportSetting::Sharpness,
        EShadyportSetting::Blur,
        EShadyportSetting::Bloom,
        EShadyportSetting::Dof,
        EShadyportSetting::Anisotropy,
        EShadyportSetting::AutoReload,
        EShadyportSetting::Language,
        EShadyportSetting::NametagNames,
        EShadyportSetting::ColorVision,
        EShadyportSetting::FriendColor,
        EShadyportSetting::EnemyColor,
        EShadyportSetting::Guild,
        EShadyportSetting::GuildShape,
        EShadyportSetting::GuildSymbol,
        EShadyportSetting::GuildAccent,
        EShadyportSetting::GuildColor
    };
    inline constexpr int32 KeyExtras=2;

    enum class EPage : uint8 { General, Graphics, Controls, Audio, Keys, Crosshair, Count };
    inline constexpr float TabTop=118,TabWidth=186,TabHeight=46;
    inline float TabLeft(EPage Page) { return 80.f+TabWidth*int32(Page); }
    inline constexpr float GeneralLeft=80,GeneralTop=226,GeneralStep=104,GeneralHeight=94,GeneralWidth=1120;
    inline constexpr float StepperLeft=798,StepperCentre=940,StepperRight=1080,StepperButton=46;
    // Continuous values: a click anywhere on the track jumps there and the drag follows the mouse.
    inline constexpr float SliderLeft=620,SliderWidth=380,SliderGrip=14,SliderValue=1032;
    inline constexpr float ExitTop=609,ExitHeight=44;
    inline constexpr float KeyTop=199,KeyStep=24,KeyHeight=22,KeyWidth=548;
    inline constexpr float ExtraTop=590,ExtraHeight=36,ExtraWidth=KeyWidth;
    inline float ExtraLeft(int32 Slot) { return Slot ? 652.f : 80.f; }
    inline constexpr int32 MaxScroll=16;
    inline float KeyLeft(int32 I)
    {
        return I==int32(EShadyportAction::FastMove) || (I/15)%2 ? 652.f : 80.f;
    }
    inline int32 KeyLine(int32 I)
    {
        if (I==int32(EShadyportAction::FastMove)) return 15;
        return I%15+(I>=30 ? 17 : 0);
    }
    inline float KeyRowTop(int32 I) { return KeyTop+KeyLine(I)*KeyStep; }
    inline float ChipLeft(float Left,bool Alt) { return Left+(Alt ? 398.f : 242.f); }
    inline constexpr float ChipWidth=150.f;
    inline float GeneralRowTop(int32 Row) { return GeneralTop+GeneralStep*Row; }
    // Longer pages tighten the spacing so the last row clears "Sair para o menu".
    inline constexpr float TightStep=86,TightHeight=78,DenseStep=74,DenseHeight=68;
    inline float GeneralRowTop(int32 Row,int32 Rows) { return GeneralTop+(Rows>4 ? DenseStep : Rows>3 ? TightStep : GeneralStep)*Row; }
    inline float GeneralRowHeight(int32 Rows) { return Rows>4 ? DenseHeight : Rows>3 ? TightHeight : GeneralHeight; }
    bool IsToggle(int32 Row);
    bool IsSlider(int32 Row);

    // Converts a position inside a widget or viewport to the 1280 × 720 menu space.
    inline FVector2D ToMenu(FVector2D Position,FVector2D Size)
    {
        const double Scale=FMath::Max(.01,FMath::Min(Size.X/1280.,Size.Y/720.));
        return (Position-Size*.5)/Scale+FVector2D(640,360);
    }

    struct FPanel
    {
        EContext Context=EContext::Menu;
        EPage Page=EPage::General;
        uint8 VideoGroup=0;
        bool OnKeys() const { return Page==EPage::Keys; }
        bool OnCrosshair() const { return Page==EPage::Crosshair; }
        void Select(EPage InPage);
        int32 Count() const;
        int32 Row=0;
        ShadyportKeys::FEditor Keys;
        int32 Scroll=0;
        bool bResetPrompt=false;
        ShadyportCrosshairPage::FEditor Crosshair;

        // Applies a general preference: rows 0..SettingCount-1 follow General.
        using FStep=TFunctionRef<bool(int32 Row,int32 Direction)>;

        // Sets a slider row to a 0..1 position along its range.
        using FSlide=TFunctionRef<bool(int32 Row,float Fraction)>;
        int32 DragRow=INDEX_NONE;
        bool Dragging() const { return DragRow!=INDEX_NONE || Crosshair.Drag!=INDEX_NONE; }
        // Ends the drag and writes the value to the settings file.
        EResult Release();

        void Open(EContext InContext);
        bool ExitSelected() const { return !OnKeys() && !OnCrosshair() && Row==Count(); }
        EResult Input(const FKey& Key,bool bRepeat,const ShadyportSettings::FValues& Prefs,FStep Step);
        EResult Point(FVector2D Position,bool bClick,const ShadyportSettings::FValues& Prefs,FStep Step,FSlide Slide);
    };

    struct FView
    {
        const FPanel& Panel;
        const ShadyportSettings::FValues& Prefs;
        FString Status;        // top-right line: round clock or "Baía aberta" in the match
        bool bVeil=false;      // the match draws over the live game
    };

    // Sound of an answer: chamber, tab, value or latch.
    void Sound(const UObject* Owner,const FPanel& Panel,EResult Result);

    int32 Paint(const FView& View,const FGeometry& Geometry,FSlateWindowElementList& Out,int32 Layer);
}
