#pragma once
#include "ShadyportHazeCanvas.h"
#include "ShadyportPings.h"

class AShadyportCharacter;
class AShadyportGameState;
class AShadyportPlayerController;
namespace ShadyportHUDCanvas
{
    const TCHAR* District(const UWorld* World,const FVector& Position);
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
