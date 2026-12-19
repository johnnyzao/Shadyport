#pragma once
#include "CoreMinimal.h"

class AShadyportCar;
class AShadyportCharacter;

// Seat picker of the local rider. Swap opens it inside a car, then a number key
// or a click on a free seat asks the server to move there. Nobody changes seat otherwise.
namespace ShadyportSeats
{
    // Plan of the cabin in HUD units: the two front seats and, below, the back bench.
    constexpr float Width=288, Pad=12, Gap=6, Head=44, Foot=44, TileHeight=92;
    inline float Height(int32 Count) { return Head+TileHeight+(Count>2 ? Gap+TileHeight : 0)+Foot; }
    inline FBox2D Tile(int32 Seat)
    {
        constexpr float Wide=Width-2*Pad, Half=(Wide-Gap)*.5f;
        const FVector2D At(Seat==1 ? Pad+Half+Gap : Pad,Seat==2 ? Head+TileHeight+Gap : Head);
        return FBox2D(At,At+FVector2D(Seat==2 ? Wide : Half,TileHeight));
    }
    // The engine scales raw mouse counts by .07 (BaseInput.ini), which suits view angles.
    // Undo it so the pointer runs like a desktop cursor, faster or slower with the player's sensitivity.
    inline float PointerScale(float Sensitivity) { return Sensitivity/(.07f*.12f); }
    bool IsOpen(const AShadyportCharacter& Runner);
    FVector2D Pointer();
    // Seat under the pointer, or INDEX_NONE.
    int32 Pointed(int32 Count);
    void Close(const AShadyportCharacter& Runner);
}
