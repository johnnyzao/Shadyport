#pragma once

#include "CoreMinimal.h"
#include "FugaKeys.h"
#include "FugaSettings.h"

class FSlateWindowElementList;
struct FGeometry;

// The Definições screen shared by the main menu and the match (Esc).
// Sal & Cobalto layout in the 1280 × 720 menu space: general preferences on the
// left, the editable key map on the right.
namespace FugaSettingsPanel
{
    enum class EContext : uint8 { Menu, Match };
    enum class EResult : uint8 { None, Moved, Changed, Back, ExitToMenu };

    inline constexpr int32 SettingCount=7;
    inline constexpr EFugaSetting General[SettingCount]={
        EFugaSetting::Volume,EFugaSetting::Sensitivity,EFugaSetting::Fov,
        EFugaSetting::Motion,EFugaSetting::Confirmation,EFugaSetting::Perspective,EFugaSetting::AimBehavior
    };
    inline constexpr int32 PingRow=SettingCount;
    inline constexpr int32 GeneralCount=SettingCount+1;
    inline constexpr int32 KeyExtras=2;

    inline constexpr float GeneralLeft=76.f,GeneralTop=205.f,GeneralStep=48.f,GeneralHeight=42.f,GeneralWidth=474.f;
    inline constexpr float StepperLeft=300.f,StepperCentre=372.f,StepperRight=444.f,StepperButton=40.f;
    inline constexpr float ExitTop=604.f,ExitHeight=40.f;
    inline constexpr float PanelLeft=600.f,PanelTop=80.f,PanelWidth=604.f,PanelHeight=560.f;
    inline constexpr float KeyTop=136.f,KeyStep=30.f,KeyHeight=26.f,KeyWidth=280.f;
    inline constexpr float ExtraTop=560.f,ExtraHeight=38.f;

    inline float KeyLeft(int32 Index) { return Index<FugaKeys::SecondGroup ? 624.f : 912.f; }
    inline float KeyRowTop(int32 Index)
    {
        return KeyTop+KeyStep*(Index<FugaKeys::SecondGroup ? Index : Index-FugaKeys::SecondGroup);
    }
    inline float GeneralRowTop(int32 Row) { return GeneralTop+GeneralStep*Row; }
    bool IsToggle(int32 Row);

    // Converts a position inside a widget or viewport to the 1280 × 720 menu space.
    inline FVector2D ToMenu(FVector2D Position,FVector2D Size)
    {
        const double Scale=FMath::Max(.01,FMath::Min(Size.X/1280.,Size.Y/720.));
        return (Position-Size*.5)/Scale+FVector2D(640,360);
    }

    struct FPanel
    {
        EContext Context=EContext::Menu;
        bool bKeyPane=false;
        int32 Row=0;
        FugaKeys::FEditor Keys;

        // Applies a general preference: rows 0..SettingCount-1 follow General, PingRow cycles the ping button.
        using FStep=TFunctionRef<bool(int32 Row,int32 Direction)>;

        void Open(EContext InContext);
        int32 LeftCount() const { return GeneralCount+(Context==EContext::Match ? 1 : 0); }
        bool ExitSelected() const { return !bKeyPane && Row==GeneralCount; }
        EResult Input(const FKey& Key,bool bRepeat,const FugaSettings::FValues& Prefs,FStep Step);
        EResult Point(FVector2D Position,bool bClick,const FugaSettings::FValues& Prefs,FStep Step);
    };

    struct FView
    {
        const FPanel& Panel;
        const FugaSettings::FValues& Prefs;
        FString PingName;
        FString Status;        // top-right line: round clock or "Baía aberta" in the match
        bool bVeil=false;      // the match draws over the live game
    };

    int32 Paint(const FView& View,const FGeometry& Geometry,FSlateWindowElementList& Out,int32 Layer);
}
