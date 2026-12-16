#pragma once
#include "CoreMinimal.h"

// Local listener only. The range and the character use the same cadence.
struct FShadyportFootAudio
{
    enum ECue : uint8 { Walk, Run, Crouch, Jump, Land, Slide, Equip, Pack, Stop, Count };
    void Play(const UObject* Owner,ECue Cue,float GainScale=1.f);
    void Update(const UObject* Owner,float Dt,float Speed,float Vertical,bool Grounded,bool Quiet,bool Sliding,
        bool Sand,const class USkeletalMeshComponent* Legs);
    TSharedPtr<struct FShadyportFootSamples> Bank;
    FRandomStream Variation{1977};
    bool Lifted[2]={};
    float LastHeight[2]={};
    float SinceLift=1.f, SinceStep=1.f;
    float Phase=0, Lockout=0, FallSpeed=0;
    uint8 LastTake[Count]={};
    bool OnSand=false, CanStop=false;
    bool Started=false, WasGrounded=false;
};
