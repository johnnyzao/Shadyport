#pragma once

#include "CoreMinimal.h"

class UStaticMeshComponent;

// Hand motion for timed supplies (plates, bandages, food, drinks, kits and vests).
// The same gesture drives the camera arms and the body seen by the shoulder view and other players.
namespace FugaConsume
{
    enum class EGesture : uint8 { None, Plate, Wrap, Drink, Eat, Kit, Repair, Vest };

    EGesture For(int32 Item);

    // Progress through the use, 0..1, and the weight that eases the gesture in and out.
    float Progress(double Start,double End,double Now);
    float Blend(double Start,double End,double Now);

    // Body component space relative to the midpoint of the shoulders:
    // +Y faces the runner's front, +X is the runner's left and Z is up.
    struct FBody
    {
        FVector Left=FVector::ZeroVector;
        FVector Right=FVector::ZeroVector;
        // Forward bend of the upper body in degrees.
        float Bow=0;
        // Direction the right fingers point, which turns the held article with the wrist.
        FVector RightFingers=FVector(0,1,-.3f);
    };
    FBody Body(EGesture Gesture,float Phase,double Age);

    // Camera arms: offset in camera space (X forward, Y right, Z up) and a turn of the hands.
    struct FView
    {
        FVector Offset=FVector::ZeroVector;
        FRotator Turn=FRotator::ZeroRotator;
    };
    FView View(EGesture Gesture,float Phase,double Age);

    // Puts the article in the hand socket. Returns false when the gesture has no prop.
    bool Dress(UStaticMeshComponent* Holder,int32 Item);
}
