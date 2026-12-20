#pragma once

#include "CoreMinimal.h"

class AShadyportCharacter;
struct FReferenceSkeleton;

namespace ShadyportCashCadence
{
    // "Por cima do ombro", recorded by Tools/Atelier/BakeDinheiro.cjs in Motion/DinheiroOmbro.bin.
    // The bag stays on the back. The free left arm reaches out and throws, the other keeps the weapon.
    // With the weapon over the left shoulder everything is mirrored. Times are normalised, except for the duration in seconds.
    constexpr double Duration=66./60.;
    constexpr double Take=.32/Duration;
    constexpr double Drop=.64/Duration;
    constexpr double Stowed=.98/Duration;

    // Shared by the body and the stack. Negative outside a pickup.
    double Phase(const AShadyportCharacter& Runner);
    bool Held(const AShadyportCharacter& Runner);
    // Stack being taken, in centimetres from the tabletop origin.
    FVector Spot(const AShadyportCharacter& Runner);
    // Picks the free hand for the next pickup. It stays the same until the pickup ends.
    void ChooseHand(const AShadyportCharacter& Runner);
    bool Mirrored(const AShadyportCharacter& Runner);
    // Where the runner stands, from the tabletop origin: beside the stack, at the distance that stretches the arm.
    FVector2D Stand(const FVector& Spot,bool bMirror);
    // Recorded stack: X left of the runner, Y forward, Z above the floor.
    FTransform Bundle(double T,const FVector& Spot,bool bMirror=false);
    // The same path, starting at the exact place of the stack and ending in the mouth of the worn bag, if there is one.
    FTransform Carry(double T,const FVector& Spot,const FVector& Seat,const FVector* Mouth=nullptr,bool bMirror=false);
    double Blend(double T);
    // How far the working wrist follows the real stack.
    double Follow(double T);
    // The arm that holds the weapon keeps its own pose over the moving chest.
    void Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,double T,double Floor,const FVector& Spot,bool bMirror);
}
