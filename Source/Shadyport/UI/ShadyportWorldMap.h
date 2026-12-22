#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "ShadyportSfx.h"

class UTexture2D;
class FSlateWindowElementList;
struct FGeometry;

// World map, proposal 03 · Tactical (output/mapa-mundo-1214/#tatico).
// Procedural relief matching the preview, with a hexagonal grid and fog of war
// outside the known places: the Marina, Porto/Gaia, my base (empty plot) and, temporarily, TestZone.
namespace ShadyportWorldMap
{
    enum EPlace : int32 { Marina, Home, Twin, TestZone, PlaceCount };
    enum class EResult { None, Close, EnterMarina, EnterHome, EnterTwin, EnterTestZone };

    constexpr int32 Width = 1280, Height = 640;

    struct FMap
    {
        int32 Focus = INDEX_NONE, Hover = INDEX_NONE, Entering = INDEX_NONE;
        double Zoom = 1, CX = Width * .5, CY = Height * .46;
        double Time = 0;
        // Focus and entry animation
        double TweenT = 1, TweenLength = .7;
        double FromZoom = 1, FromX = 0, FromY = 0, ToZoom = 1, ToX = 0, ToY = 0;
        // Mouse drag, in widget pixels
        bool bDrag = false, bMoved = false;
        FVector2D DragFrom = FVector2D::ZeroVector;
        double DragX = 0, DragY = 0;
        mutable FVector2D View = FVector2D(1280, 720);
        // Sound requested by this frame. Whoever owns the map plays it.
        ShadyportSfx::EMenu Cue = ShadyportSfx::EMenu::None;
        ShadyportSfx::EMenu TakeCue() { const auto Result = Cue; Cue = ShadyportSfx::EMenu::None; return Result; }
    };

    // Creates the relief and fog textures. The owner keeps them in a UPROPERTY.
    void Build(UTexture2D*& Terrain, UTexture2D*& Fog);
    void Open(FMap& Map);
    EResult Tick(FMap& Map, float Dt);
    int32 Paint(const FMap& Map, UTexture2D* Terrain, UTexture2D* Mist,
        const FGeometry& G, FSlateWindowElementList& Out, int32 Layer);

    // Positions in local widget pixels.
    EResult Key(FMap& Map, const FKey& Key);
    void MouseMove(FMap& Map, FVector2D Local);
    EResult MouseDown(FMap& Map, FVector2D Local);
    EResult MouseUp(FMap& Map, FVector2D Local);
    void Wheel(FMap& Map, float Delta);

    const TCHAR* Name(int32 Place);
}
