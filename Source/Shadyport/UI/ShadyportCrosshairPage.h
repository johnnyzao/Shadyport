#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "ShadyportCrosshair.h"
#include "ShadyportSettingsPlane.h"

namespace ShadyportSettingsBoard { struct FPen; }

// The crosshair in Settings: its rows on the panel and its sheet of paper. Positions are units of the panel (ShadyportSettingsPlane).
namespace ShadyportCrosshairPage
{
    enum class EAnswer : uint8 { None, Moved, Changed, Slid };

    // Everything that can be selected, also used as the hit region.
    enum EItem : int32
    {
        Shape, Motion, Size, Length, Thickness, Gap, CentreDot, Tee, Outline, Ally, RowEnd,
        Colour=20, ColourEnd=22,
        Copy=30, Paste, Undo, Reset, ActionEnd,
        Preset=40, Stored=50,
        Backdrop=60, Zoom, ToggleEnd,
        Preview=80,
        Plane=90, HueBar, AlphaBar, Swatch=100, Close=120
    };

    struct FEditor
    {
        int32 Focus=Shape;
        int32 Target=INDEX_NONE;     // colour being edited: crosshair or outline
        int32 Field=0;               // place in the picker: saturation, brightness, hue, opacity, the swatches and Done
        float Hue=0,Saturation=0,Value=1,Opacity=1;
        FString Hex;                 // digits typed so far
        int32 Drag=INDEX_NONE;
        int32 Scene=1;
        bool bZoom=true;
        double FiredAt=-10;
        FString Notice;
        bool bWarning=false;
        bool bUndo=false;
        ShadyportCrosshair::FStyle Before;

        // The match splits the page in two: the rows, and the sheet with everything else.
        bool bMatch=false;
        int32 Group=0;

        void Open(bool bInMatch);
        void SetGroup(int32 InGroup);
        bool Picking() const { return Target!=INDEX_NONE; }
        // Esc closes the picker before it leaves the page.
        bool Dismiss();
        bool Release();
        EAnswer Input(const FKey& Key,bool bRepeat);
        EAnswer Point(FVector2D Position,bool bClick);
        // Text copied by a friend, or a #RRGGBB colour while the picker is open.
        bool Import(const FString& Text);

        bool HasRows() const { return !bMatch || Group==0; }
        bool HasSheet() const { return !bMatch || Group==1; }
        float RowTop() const { return bMatch ? 226.f : 172.f; }
        float RowStep() const { return bMatch ? 70.f : 92.f; }
        TArray<ShadyportSettingsPlane::FControl> Controls() const;
        // Where an item is, and where a click leaves it at a fraction of its course.
        FBox2D Area(int32 Item) const;
        FVector2D Spot(int32 Item,float Fraction=.5f) const;
        // True on the last item in that direction, and the way back in from the other end.
        bool AtEdge(int32 Along) const;
        void Enter(bool bTop);
        bool OnCode() const { return Focus>=Copy && Focus<ActionEnd; }
        // Size of the crosshair in the sample.
        float Magnify() const { return bZoom ? (HasSheet() ? 3.f : 2.f) : 1.f; }
        bool Animated() const;
    private:
        TArray<TArray<int32>> Lines() const;
        EAnswer Use(int32 Item,int32 Direction);
        bool Slide(int32 Item,FVector2D Position);
        void Replace(const ShadyportCrosshair::FStyle& Style,const FString& Message);
        void Pick(int32 InTarget);
        void ApplyColour(bool bSave);
        void SetColour(FColor Color);
        void TakeSwatch(int32 Index);
    };

    // The sample and the sheet. The rows belong to ShadyportSettingsBoard.
    void Paint(const FEditor& Editor,ShadyportSettingsBoard::FPen& Pen);
}
