#pragma once
#include "CoreMinimal.h"

class UStaticMeshComponent;

// The Crag's bolt sits on the right of the weapon and the right hand works it at the end of the reload.
namespace ShadyportBolt
{
    inline constexpr int32 Design=3;
    // The knob at rest, in the model's own space (X along the barrel, Y right, Z up).
    inline const FVector Knob(7.48,6.52,6.52);
    // The bolt's transform in the model's own space: lift, pull, push and close.
    FTransform At(double Phase);
    // How far the right hand has left the grip for the knob, 0..1.
    double Hand(double Phase);
}

// The Brine's fore-end slides on the magazine tube during the reload and the support hand goes with it.
namespace ShadyportPump
{
    inline constexpr int32 Design=2;
    // How far back the fore-end is, in centimetres. Seven would touch the barrel's collar.
    double Back(double Phase);
    // How far the support hand has closed on the fore-end, 0..1.
    double Hand(double Phase);
}

// The Basalt swaps its drum. From empty it starts a little sooner, to leave room for the charging handle on the left.
// The beats are the contacts of the two approved takes.
namespace ShadyportDrum
{
    inline constexpr int32 Design=6;
    struct FBeats { double Pull, Release, Reappear, Lift, Seat; };
    const FBeats& Beats(bool bEmpty);
    // How far back the charging handle is, in centimetres.
    double Handle(double Phase);
    // Where the drum is against its place in the model, on the way out and back in.
    FTransform Pose(double Phase,bool bEmpty);
    // How far the support hand has closed on the drum and on the handle, 0..1.
    // Without the handle to work, the hand stays on the drum until the clip brings its own past it.
    double Hand(double Phase,bool bEmpty,bool bHandle);
    double HandleHand(double Phase,bool bEmpty);
}

// Cosmetic layers. The authoritative timers never wait for the presentation.
struct FShadyportReloadView
{
    void Update(UStaticMeshComponent& Model,int32 Design,float Phase,bool bEmpty=false);
    bool Showing() const { return LastPhase>=0; }
private:
    TWeakObjectPtr<UStaticMeshComponent> Fixed,Piece,Loose,Insert,Brass,Style;
    FTransform StyleBind=FTransform::Identity;
    FTransform DropStart=FTransform::Identity;
    int32 Current=INDEX_NONE;
    float LastPhase=-1;
};
