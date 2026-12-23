#pragma once

#include "CoreMinimal.h"

class UStaticMesh;

// The glass of a display, broken with the elbow (ShadyportSmash.h). The blow is worked out once by the server; every machine
// then builds the same kind of pane in pieces, one mesh whose whole fall runs in the vertex shader of M_BrokenGlass.
// No physics, no particles and nothing per frame. Piece space in cm: +X the front, +Z up, so +Y is the left of whoever faces it.
namespace ShadyportGlass
{
    // Seconds before the piece opens. A wait of Twice or more has a first blow, which only cracks the glass, Again earlier.
    constexpr double Last=.42,Again=.5,Twice=1.45;
    // The elbow lands this far to the free side of the runner. With the weapon over the left shoulder it is the right one.
    constexpr double Aside=17.;
    // Radius of the crack of the first blow.
    constexpr double Crack=24.;

    struct FBoard { double From,To; };
    // Tests/smash.py compares it with the prop.json and the meshes of each piece.
    struct FPane
    {
        int32 Model;
        // Plane of the glass, and where the intact mesh has its pivot.
        double X;
        FVector Pivot;
        double Left[2],Height[2];
        // From the glass to the front of the piece, and to its back.
        double Front,Depth;
        // Two doors with the same pane on each side of the middle. Only the one that is struck breaks.
        bool bTwin;
        // Tops of the boards, each with the bottom of the next one.
        TArray<FBoard,TInlineAllocator<4>> Open;
        // The intact mesh is a glass box: its sides and top stay when the front breaks.
        FBox Box=FBox(ForceInit);
    };
    const FPane* Find(int32 Model);
    // Where a runner who stands at At hits the glass, in piece space.
    FVector Strike(const FPane& Pane,const FVector& At,bool bLow,bool bMirror);
    // The pane in pieces round the blow, in the space of the intact mesh. Null without the materials.
    UStaticMesh* Shatter(const FPane& Pane,const FVector& Hit);
}
