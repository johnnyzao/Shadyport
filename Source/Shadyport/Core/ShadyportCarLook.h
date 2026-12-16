#pragma once
#include "CoreMinimal.h"

// The mouse always wins. Once it rests, a moving car draws the view back behind it, as in GTA V.
struct FShadyportCarLook
{
    float Yaw=0, Pitch=0;
    bool bInitialized=false;
    static constexpr float Hold=1.5f, EaseIn=.6f;
    // Seconds since the mouse last moved. A new ride starts already following.
    float Rest=Hold+EaseIn;

    void BeginView(float Heading)
    {
        if (bInitialized) return;
        Yaw=FRotator::NormalizeAxis(Heading+Yaw);
        bInitialized=true;
    }

    FRotator Rotation() const { return FRotator(-13.f+Pitch,Yaw,0.f); }

    // Slip is the travel angle from the nose, in degrees. Speed is in cm/s.
    void Chase(float Dt,float Heading,float Slip,float Speed)
    {
        Rest=FMath::Min(Rest+Dt,Hold+EaseIn);
        // A parked car leaves the view where the player put it.
        const float Moving=FMath::Clamp((FMath::Abs(Speed)-60.f)/500.f,0.f,1.f);
        const float Weight=Moving*FMath::Clamp((Rest-Hold)/EaseIn,0.f,1.f);
        if (Weight<=0.f) return;
        // In a slide, look partly towards where the car is going.
        const float Target=Heading+(Speed>0.f ? FMath::Clamp(Slip*.5f,-25.f,25.f) : 0.f);
        Yaw=FRotator::NormalizeAxis(Yaw+FRotator::NormalizeAxis(Target-Yaw)*(1.f-FMath::Exp(-4.5f*Weight*Dt)));
        Pitch*=FMath::Exp(-2.5f*Weight*Dt);
    }

    void Update(float X,float Y,float Sensitivity)
    {
        if (X!=0 || Y!=0) Rest=0.f;
        if (X!=0) Yaw=FRotator::NormalizeAxis(Yaw+X*Sensitivity);
        if (Y!=0) Pitch=FMath::Clamp(Pitch+Y*Sensitivity,-53.f,17.f);
    }
};
