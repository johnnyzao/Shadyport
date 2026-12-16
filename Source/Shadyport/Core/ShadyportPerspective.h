#pragma once

#include "CoreMinimal.h"

class AActor;
class UWorld;

namespace ShadyportPerspective
{
    struct FState
    {
        float ThirdWeight() const { return FMath::SmoothStep(0.f,1.f,Third); }
        void Update(float Dt,bool bFirst);
        void Restore(bool bFirst);

    private:
        float Third=1.f;
    };

    // Which shoulder the third-person lens sits over: +1 right, -1 left, blended in between.
    struct FShoulder
    {
        float Side() const { return FMath::SmoothStep(0.f,1.f,.5f*(Blend+1.f))*2.f-1.f; }
        float Target() const { return Wanted; }
        // Preferred is the side the player chose (+1 right, -1 left).
        void Update(float Dt,float Preferred);
        void Restore(float Preferred);

    private:
        float Blend=1.f,Wanted=1.f;
    };

    FVector Place(UWorld& World,const AActor* Ignore,const FVector& Eye,const FRotator& Look,
        float ThirdWeight,float ShoulderAim,FRotator& OutLook,float ShoulderHeightOffset=0.f,float Side=1.f);
    FVector Focus(UWorld& World,const AActor* Ignore,const FVector& Camera,const FRotator& Look);
}
