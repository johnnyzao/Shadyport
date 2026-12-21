#pragma once

#include "CoreMinimal.h"

class UStaticMeshComponent;

// Hand motion for timed supplies (plates, food, drinks, kits and vests).
// The same gesture drives the camera arms and the body seen by the shoulder view and other players.
namespace ShadyportConsume
{
    enum class EGesture : uint8 { None, Plate, Eat, Kit, Repair, Vest, Inject, Snort };

    bool RepairGASP();
    FVector RepairShift(float Phase);
    EGesture For(int32 Item);
    // Plates and the medkit: opening fire cancels the use and its progress, and the item is kept.
    bool ShotCancels(int32 Item);

    // Progress through the use, 0..1, and the weight that eases the gesture in and out.
    float Progress(double Start,double End,double Now);
    float Blend(double Start,double End,double Now);

    // Palma, Ombro, Lançado (Painkillers), the car repair, the cocaine and the vests put the weapon away before the gesture and draw it
    // at the end, inside the same use time.
    enum class EBeat : uint8 { Hands, Stow, Draw };
    bool HasBeats(int32 Item);
    EBeat GestureBeat(int32 Item,double Start,double End,double Now);
    // Progress of the recorded hands. The stow takes its time from the approach, so the plate still seats on the sound.
    // The medkit takes it from the whole treatment and closes slower, so the hands never rush back to the weapon.
    float HandProgress(int32 Item,double Start,double End,double Now);
    // Weight of the procedural hands. With beats it only eases in: the draw takes over from the last pose.
    float HandBlend(int32 Item,double Start,double End,double Now);
    // After a shot that does not cancel the use, the weapon goes back to the holster before the hands carry on.
    constexpr double ShotHold=.3;
    double ShotPause(int32 Item);
    // Seconds of the stow. The cocaine has time to put the weapon away at the pace of a weapon switch.
    double StowTime(int32 Item);

    // Body component space relative to the midpoint of the shoulders:
    // +Y faces the runner's front, +X is the runner's left and Z is up.
    struct FBody
    {
        FVector Left=FVector::ZeroVector;
        FVector Right=FVector::ZeroVector;
        // Forward bend and twist of the upper body, plus head glance in degrees.
        float Bow=0;
        float Twist=0;
        float HeadPitch=0;
        float HeadYaw=0;
        // Optional finger grip curl on the right hand (0..1) for gripping held items like plates.
        float RightGrip=0;
        // Direction the fingers point, which turns the wrists and held article.
        FVector RightFingers=FVector(0,1,-.3f);
        FVector LeftFingers=FVector(-.28f,.85f,-.35f);
        // Elbow pole directions in mirrored shoulder space.
        FVector LeftPole=FVector(.32f,-.8f,-1.2f);
        FVector RightPole=FVector(-.32f,-.8f,-1.2f);
    };
    FBody Body(EGesture Gesture,float Phase,double Age);

    // Camera arms: offset in camera space (X forward, Y right, Z up) and a turn of the hands.
    struct FView
    {
        FVector Offset=FVector::ZeroVector;
        FRotator Turn=FRotator::ZeroRotator;
    };
    FView View(EGesture Gesture,float Phase,double Age);

    // The syringe is in the hand between the draw and the toss.
    bool SyringeHeld(float Phase);
    // Lays the syringe across the closed fist, needle out of the little finger side.
    void AimSyringe(UStaticMeshComponent* Holder,const class USkeletalMeshComponent& Hand);

    // Puts the article in the hand socket. Returns false when the gesture has no prop.
    bool Dress(UStaticMeshComponent* Holder,int32 Item);
}
