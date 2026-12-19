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

// Cosmetic layers. The authoritative timers never wait for the presentation.
struct FShadyportReloadView
{
    void Update(UStaticMeshComponent& Model,int32 Design,float Phase);
    bool Showing() const { return LastPhase>=0; }
private:
    TWeakObjectPtr<UStaticMeshComponent> Fixed,Piece,Loose,Insert,Brass,Style;
    FTransform StyleBind=FTransform::Identity;
    FTransform DropStart=FTransform::Identity;
    int32 Current=INDEX_NONE;
    float LastPhase=-1;
};
