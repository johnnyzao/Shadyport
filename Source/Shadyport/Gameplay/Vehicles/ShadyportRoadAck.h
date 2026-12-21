#pragma once
#include "CoreMinimal.h"
#include "ShadyportRoadDynamics.h"
#include "ShadyportRoadAck.generated.h"

// Owner-only checkpoint at the boundary immediately before applying Command.
USTRUCT()
struct FShadyportRoadAck
{
    GENERATED_BODY()
    UPROPERTY() uint32 Command=0;
    UPROPERTY() FVector_NetQuantize10 Position;
    UPROPERTY() float Yaw=0;
    UPROPERTY() float Speed=0;
    UPROPERTY() float Slip=0;
    UPROPERTY() float Rack=0;
    UPROPERTY() float Spin=0;
    UPROPERTY() float Lift=0;
    UPROPERTY() float Lock=0;
    UPROPERTY() float Shift=0;
    UPROPERTY() float Cooldown=0;
    UPROPERTY() float Ax=0;
    UPROPERTY() float Ay=0;
    UPROPERTY() uint8 Gear=0;
    UPROPERTY() bool Rolling=false;
    UPROPERTY() bool Burnout=false;
    UPROPERTY() bool Supported=false;
    UPROPERTY() float Load[6]={};
    UPROPERTY() float WheelSpeed[6]={};
};

struct FShadyportRoadCommand
{
    double At;
    uint32 Number;
    int8 Pedal,Steer,Pitch;
    bool Brake;
};

struct FShadyportRoadForecast
{
    ShadyportRoad::State Wheels;
    ShadyportDriving::Motion Motion;
    FVector Position=FVector::ZeroVector;
    float Yaw=0,Speed=0,Rack=0,Slip=0,Lift=0;
    double At=0;
};
