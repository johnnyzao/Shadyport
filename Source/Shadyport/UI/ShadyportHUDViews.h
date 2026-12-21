#pragma once
#include "ShadyportHazeCanvas.h"
#include "ShadyportPings.h"

class AShadyportCharacter;
class AShadyportGameState;
class AShadyportPlayerController;
namespace ShadyportHUDCanvas
{
    const TCHAR* District(const UWorld* World,const FVector& Position);
    // Minimap and objective share the margin and the width of the health bar. Units of the 1600x900 HUD.
    namespace MiniColumn
    {
        inline constexpr float L=32,T=28,W=246,H=146;
        inline constexpr float Mode=194,Task=222,Detail=254,Place=290,City=315,Pack=340,Sale=364;
    }
    struct FObjective
    {
        FVector Point;
        FString Mode,Task,Detail;
        EHazeIcon Icon=EHazeIcon::None;
    };
    // One draw only. The minimap, status list and world labels see the same players.
    struct FTeamOverlay
    {
        TArray<const AShadyportCharacter*,TInlineAllocator<5>> Allies;
        TArray<ShadyportPings::FMarker> Markers;
        FTeamOverlay(const AShadyportCharacter& Player,const AShadyportGameState& State,bool IncludeAllies=true);
    };
    void DrawChart(const FHaze& B,UTexture2D* Map,const AShadyportCharacter& Player,
        const AShadyportPlayerController& PC,const AShadyportGameState& State,const FObjective& Target,
        const FTeamOverlay& Team,bool Mini);
    void DrawHaze(const FHaze& B,UTexture2D* Map,const AShadyportCharacter& Player,
        const AShadyportPlayerController& PC,const AShadyportGameState& State,const FObjective& Target);
}
