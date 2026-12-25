#pragma once
#include "CoreMinimal.h"

// The range and the character use the same cadence. Other players are heard in space, with their footfalls alone.
struct FShadyportFootAudio
{
    enum ECue : uint8 { Run, Sprint, Crouch, Jump, Land, Stop, Equip, Pack, Count };
    // Equip uses the WeaponSwap bank and Pack the Movement 12 bank, with four takes each.
    static constexpr int32 MaxTakes=10;
    static constexpr int32 Takes(ECue Cue) { return Cue<=Stop ? MaxTakes : 4; }
    // Remote range only. Crouched steps are local. Standing steps have a shorter HUD range.
    static constexpr float SprintRange=1800.f;
    static constexpr float Reach(bool Quiet,double Speed) { return Quiet ? 0.f : Speed>=540. ? SprintRange : 1200.f; }
    static constexpr float LandingThreshold=175.f;
    void RemoteLanding(const AActor& Runner,float Speed,bool Sand,float Distance,float Range);
    void Play(const UObject* Owner,ECue Cue,float GainScale=1.f);
    void Update(const UObject* Owner,float Dt,float Speed,float Vertical,bool Grounded,bool Quiet,
        bool Sand,const class USkeletalMeshComponent* Legs);
    // For another player on the ground. Distance and Range are measured from the listener's body.
    void UpdateRemote(const AActor& Runner,float Dt,float Speed,bool Quiet,
        const class USkeletalMeshComponent* Legs,float Distance,float Range);
    float RemoteGain=0; // Zero for the local player, who is heard in 2D.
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
