#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "ShadyportCrosshair.h"

class FSlateWindowElementList;
struct FGeometry;

// The Mira page of Definições. Same 1280 × 720 menu space as ShadyportSettingsPanel.
namespace ShadyportCrosshairPage
{
    enum class EAnswer : uint8 { None, Moved, Changed, Slid, Exit };

    // Everything that can be selected, also used as the hit region.
    enum EItem : int32
    {
        Shape, Motion, Size, Length, Thickness, Gap, CentreDot, Tee, Outline, AimMode, AimSize, Ally, RowEnd,
        Colour=20, ColourEnd=23,
        Copy=30, Paste, Undo, Reset, ActionEnd,
        Preset=40, Stored=50,
        Backdrop=60, Zoom, Sight, ToggleEnd,
        ExitMenu=70, Preview=80,
        Plane=90, HueBar, AlphaBar, Swatch=100, Close=120
    };

    struct FEditor
    {
        int32 Focus=Shape;
        int32 Target=INDEX_NONE;     // colour being edited: crosshair, outline or sight dot
        int32 Field=0;               // keyboard row of the picker: saturation, brightness, hue, opacity
        float Hue=0,Saturation=0,Value=1,Opacity=1;
        FString Hex;                 // digits typed so far
        int32 Drag=INDEX_NONE;
        int32 Scene=0;
        bool bZoom=false,bSight=false;
        double FiredAt=-10;
        FString Notice;
        bool bWarning=false;
        bool bUndo=false;
        ShadyportCrosshair::FStyle Before;

        void Open();
        bool Picking() const { return Target!=INDEX_NONE; }
        // Esc closes the picker before it leaves the page.
        bool Dismiss();
        bool Release();
        EAnswer Input(const FKey& Key,bool bRepeat,bool bMatch);
        EAnswer Point(FVector2D Position,bool bClick,bool bMatch);
        // Text copied by a friend, or a #RRGGBB colour while the picker is open.
        bool Import(const FString& Text);
    private:
        EAnswer Use(int32 Item,int32 Direction,bool bMatch);
        bool Slide(int32 Item,FVector2D Position);
        void Replace(const ShadyportCrosshair::FStyle& Style,const FString& Message);
        void Pick(int32 InTarget);
        void ApplyColour(bool bSave);
        void SetColour(FColor Color);
    };

    FBox2D Area(int32 Item,const ShadyportCrosshair::FStyle& Style);
    int32 Paint(const FEditor& Editor,bool bMatch,const FGeometry& Geometry,FSlateWindowElementList& Out,int32 Layer);
}
