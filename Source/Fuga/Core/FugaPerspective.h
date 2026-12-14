#pragma once

#include "CoreMinimal.h"

class AActor;
class UWorld;

namespace FugaPerspective
{
    struct FState
    {
        float ThirdWeight() const { return FMath::SmoothStep(0.f,1.f,Third); }
        void Update(float Dt,bool bReduced,bool bFirst);
        void Restore(bool bFirst);

    private:
        float Third=1.f;
    };

    // Which shoulder the third-person lens sits over: +1 right, -1 left, blended in between.
    struct FShoulder
    {
        float Side() const { return FMath::SmoothStep(0.f,1.f,.5f*(Blend+1.f))*2.f-1.f; }
        float Target() const { return Wanted; }
        // Preferred is the side the player chose. With bAvoid, a side whose lens is boxed in
        // (score below 1, see Room) gives way to a clearly freer opposite side until it clears again.
        void Update(float Dt,bool bReduced,float Preferred,bool bAvoid,float PreferredRoom,float OtherRoom);
        void Restore(float Preferred);

    private:
        float Blend=1.f,Wanted=1.f,LastPreferred=1.f,ClearFor=0.f;
    };

    FVector Place(UWorld& World,const AActor* Ignore,const FVector& Eye,const FRotator& Look,
        float ThirdWeight,float ShoulderAim,bool bReduced,FRotator& OutLook,float ShoulderHeightOffset=0.f,float Side=1.f);
    FVector Focus(UWorld& World,const AActor* Ignore,const FVector& Camera,const FRotator& Look);
    // 0..1: how much of the full shoulder boom on this side is free, and how far the lens
    // can see past the pawn before a wall or corner closes its view.
    float Room(UWorld& World,const AActor* Ignore,const FVector& Eye,const FRotator& Look,
        float ShoulderAim,bool bReduced,float ShoulderHeightOffset,float Side);
}
