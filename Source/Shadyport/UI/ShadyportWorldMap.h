#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "ShadyportSfx.h"

class FSlateWindowElementList;
struct FGeometry;

// World map of PLAY: a paper chart on the wall bench of the basement, approved on 2026-12-22.
// The bench, the chart and the lamps are the level MenuBasement; AShadyportMenuScene moves the camera and the light.
// Here: the state of the shot, the list of destinations and their names over the chart. Units are 1280 by 720.
namespace ShadyportWorldMap
{
    // In the order of the list and of the keys 1 to 4. TestZone is temporary.
    enum EPlace : int32 { Twin, Marina, Home, TestZone, PlaceCount };
    enum class EResult { None, Close, EnterMarina, EnterHome, EnterTwin, EnterTestZone };

    // Seconds of the shot: its length, when each lamp strikes and until when the menu rows are in view.
    constexpr float Length = 1.8f, LampAt = .88f, SpotAt = 1.22f, NearMenu = .75f;

    struct FMap
    {
        int32 Focus = Twin, Entering = INDEX_NONE;
        float Fly = 0;          // place in the shot: 0 in the menu, Length over the bench
        float Since = 10;       // seconds since the destination changed
        float Enter = 0;        // seconds since the destination was confirmed
        float Rows = 1;         // menu rows and wallet: 1 in place, 0 gone
        float List = 0;         // title, destinations and Esc: 1 in place
        float Names = 0;        // names over the chart
        bool bSent = false;
        // Where the scene shows each destination. The panel fills it before painting.
        mutable FVector2D Spot[PlaceCount];
        mutable bool bSpots = false;
        // Sound requested by this frame. Whoever owns the map plays it.
        ShadyportSfx::EMenu Cue = ShadyportSfx::EMenu::None;
        ShadyportSfx::EMenu TakeCue() { const auto Result = Cue; Cue = ShadyportSfx::EMenu::None; return Result; }
        bool There() const { return Fly >= Length; }
    };

    // At once: the camera is already over the bench (coming back from a destination).
    void Open(FMap& Map, bool bAtOnce);
    // Runs with the menu too, to finish the way back. bOpen = the map is the page in use.
    EResult Tick(FMap& Map, bool bOpen, float Dt);
    int32 Paint(const FMap& Map, const FGeometry& G, FSlateWindowElementList& Out, int32 Layer);

    EResult Key(FMap& Map, const FKey& Key);
    void MouseMove(FMap& Map, FVector2D At);
    EResult MouseDown(FMap& Map, FVector2D At);

    // A lamp that strikes, catches and settles. T = seconds since the switch.
    float Strike(float T);
}
