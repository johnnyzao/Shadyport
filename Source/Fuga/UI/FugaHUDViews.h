#pragma once
#include "FugaBrumaCanvas.h"
#include "FugaPings.h"

class AFugaCharacter;
class AFugaGameState;
class AFugaPlayerController;
namespace FugaHUDCanvas
{
    const TCHAR* District(const FVector& Position);
    FString RoundClock(const AFugaGameState& State);
    struct FObjective
    {
        FVector Point;
        FString Mode,Task,Detail;
        EBrumaIcon Icon=EBrumaIcon::None;
    };
    // One draw only. The minimap, status list and world labels see the same players.
    struct FTeamOverlay
    {
        TArray<const AFugaCharacter*,TInlineAllocator<5>> Allies;
        TArray<FugaPings::FMarker> Markers;
        FTeamOverlay(const AFugaCharacter& Player,const AFugaGameState& State,bool IncludeAllies=true);
    };
    void DrawChart(const FBruma& B,UTexture2D* Map,const AFugaCharacter& Player,
        const AFugaPlayerController& PC,const AFugaGameState& State,const FObjective& Target,
        const FTeamOverlay& Team,bool Mini);
    void DrawRanking(const FBruma& B,const AFugaCharacter& Player,const AFugaPlayerController& PC,const AFugaGameState& State);
    void DrawBruma(const FBruma& B,UTexture2D* Map,const AFugaCharacter& Player,
        const AFugaPlayerController& PC,const AFugaGameState& State,const FObjective& Target);
}
