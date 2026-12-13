#pragma once

#include "CoreMinimal.h"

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

    FVector Place(UWorld& World,const AActor* Ignore,const FVector& Eye,const FRotator& Look,
        float ThirdWeight,float ShoulderAim,bool bReduced,FRotator& OutLook,float ShoulderHeightOffset=0.f);
    FVector Focus(UWorld& World,const AActor* Ignore,const FVector& Camera,const FRotator& Look);
}
