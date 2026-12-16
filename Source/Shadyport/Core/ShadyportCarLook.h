#pragma once
#include "CoreMinimal.h"

// Seed the world heading once on entry. Only the local mouse changes it afterwards.
struct FShadyportCarLook
{
    float Yaw=0, Pitch=0;
    bool bInitialized=false;

    void BeginView(float Heading)
    {
        if (bInitialized) return;
        Yaw=FRotator::NormalizeAxis(Heading+Yaw);
        bInitialized=true;
    }

    FRotator Rotation() const { return FRotator(-13.f+Pitch,Yaw,0.f); }

    void Update(float X,float Y,float Sensitivity)
    {
        if (X!=0) Yaw=FRotator::NormalizeAxis(Yaw+X*Sensitivity);
        if (Y!=0) Pitch=FMath::Clamp(Pitch+Y*Sensitivity,-53.f,17.f);
    }
};
