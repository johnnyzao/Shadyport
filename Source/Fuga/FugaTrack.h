#pragma once
#include "CoreMinimal.h"

class AFugaCar;

// Local practice only. Use the same Maré, steering, drivetrain and chase camera as the match.
struct FFugaTrack
{
    static constexpr int32 Count=9;
    static constexpr double Lanes[Count]={0,-2400,2400,4800,-4800,0,-2400,2400,0};
    static constexpr const TCHAR* Names[Count]={TEXT("Salto longo"),TEXT("Rampa baixa"),TEXT("Impacto"),TEXT("Slalom"),TEXT("Travagem"),TEXT("Frente a frente"),TEXT("Em T"),TEXT("Resistência"),TEXT("Dois GT")};
    TWeakObjectPtr<AFugaCar> Car,Partner;
    bool PairHit=false,Launched=false;
    bool PairView=false,Inspect=false,AutoInspect=false,LastPair=false;
    float Orbit=-80,Elevation=22,ContactAge=10,InspectionBlend=0;
    int32 HitPanel=INDEX_NONE;
    void ShowContact(const FVector& Outward,bool Pair);
    void SwitchCar();
    void BlastSample();
#if !UE_BUILD_SHIPPING
    int32 PitView=0;
#endif
    int32 Pulses=0;
    float PulseDelay=0;
    void DamageSample();
    void StepPartner(float H);
    int32 Lane=0;
    bool Paused=false, Reduced=false, Muted=false, Air=false;
    float Vertical=0, AirTime=0, Metres=0, Impact=0, SlipPeak=0;
    float Velocity=0, Pitch=0, Roll=0;
    FVector Launch=FVector::ZeroVector;
    int32 Landings=0, Hits=0;
    void Build(UWorld* World);
    void Step(float Dt);
    void Reset(int32 Index);
};
