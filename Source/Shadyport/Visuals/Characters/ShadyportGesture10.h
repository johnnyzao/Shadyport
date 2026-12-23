#pragma once
#include "CoreMinimal.h"
#include "ShadyportShipyard.h"

// The body runs one as a visual clock. The server runs its own (AShadyportCharacter::DrawClock) to hold the shot
// until the weapon is out. The inventory remains authoritative even during a reversal.
struct FShadyportGesture10
{
    int32 Model=INDEX_NONE;
    int32 Shown=INDEX_NONE;
    double Time=0;
    double Release=0;
    // Hand-over from the gesture to the live pose after putting the weapon away, long enough that
    // the arm eases into the idle instead of snapping back to it.
    static constexpr double Settle=.45;
    bool Initialized=false;
    bool Moving=false;
    // How the key sets are mixed on screen: standing, running, and which clock runs them. Starting to run
    // crosses 260-400 cm/s in two frames, so each mix follows its target on a critically damped spring
    // instead of swapping the walking keys and clock for the running ones in one frame.
    struct FEase
    {
        double X=0, V=0;
        bool bReady=false;
        double Step(double Target,double Dt,double Omega=14.)
        {
            if (!bReady || Dt<=0. || Dt>.25) { bReady=true; V=0.; return X=Target; }
            const double Decay=FMath::Exp(-Omega*Dt), Push=V+Omega*(X-Target);
            X=Target+(X-Target+Push*Dt)*Decay;
            V=(V-Omega*Push*Dt)*Decay;
            return X;
        }
    };
    FEase Still, Fast, RunClock;
    bool Active() const { return Moving || Release>0; }
    bool Small() const { return Shipyard::IsPistol(Model); }
    double Gesture() const { return Small() ? .4816 : .56; }
    // The live rig owns the transition to aim. The inventory clock ends at carry.
    double Duration() const { return Gesture(); }
    bool Visible() const { return Model!=INDEX_NONE && Time>=Gesture()*.36; }

    // Time since the gesture started moving, and its weight at that moment: a draw eases in from there
    // instead of taking the whole body in one frame.
    double Entry=1.;
    double EntryFrom=0.;
    double Weight() const
    {
        const double Out=Moving ? 1. : FMath::SmoothStep(0.,Settle,Release);
        return Moving ? FMath::Lerp(EntryFrom,Out,FMath::SmoothStep(0.,.15,Entry)) : Out;
    }

    void Tick(int32 Target,double Dt)
    {
        const bool bWasMoving=Moving;
        const double Before=Weight();
        Advance(Target,Dt);
        if (Moving && !bWasMoving) { Entry=0.; EntryFrom=Before; }
        else Entry+=Dt;
    }

    void Advance(int32 Target,double Dt)
    {
        if (!Initialized)
        {
            Initialized=true;
            Model=Target;
            Time=Target==INDEX_NONE ? 0. : Duration();
            return;
        }
        if (Model!=Target && Model!=INDEX_NONE)
        {
            Moving=true;
            Release=0;
            // Switching weapons turns at the holster: the outgoing weapon goes in and the next one comes out in
            // one motion, instead of the empty hand travelling back to rest and out to the holster again.
            const double Turn=Target!=INDEX_NONE ? FMath::Min(Time,Gesture()*.36) : 0.;
            if (Dt<Time-Turn) { Time-=Dt; return; }
            Dt-=Time-Turn;
            const double Phase=Turn/Gesture();
            Model=Target;
            Time=Phase*Gesture();
        }
        if (Target==INDEX_NONE)
        {
            if (Moving) Release=Settle;
            Moving=false;
        }
        else
        {
            Model=Target;
            if (Time<Duration())
            {
                Time=FMath::Min(Duration(),Time+Dt);
                Moving=Time<Duration();
                Release=Moving ? 0. : .12;
                return;
            }
        }
        Release=FMath::Max(0.,Release-Dt);
    }

    // Seconds until Target is in the hand, following the same path as Advance.
    double Remaining(int32 Target) const
    {
        if (!Initialized || Target==INDEX_NONE) return 0.;
        if (Model==Target) return FMath::Max(0.,Duration()-Time);
        FShadyportGesture10 Next;
        Next.Model=Target;
        if (Model==INDEX_NONE) return Next.Duration();
        const double Turn=FMath::Min(Time,Gesture()*.36);
        return Time-Turn+Next.Duration()-Turn/Gesture()*Next.Gesture();
    }

    double Sample() const
    {
        const double X=Time/Gesture();
        const auto Ease=[](double T){return T*.65+.35*T*T*(3.-2.*T);};
        if (X<.3475) return 6.*Ease(X/.3475);
        if (X<.3725) return 6.;
        if (X<1.) return 6.+9.*Ease((X-.3725)/.6275);
        return 15.;
    }
};
