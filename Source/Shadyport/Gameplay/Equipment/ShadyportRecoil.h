#pragma once

#include <algorithm>

namespace ShadyportFps
{
    // Degrees after each shot at full climb, in Shipyard design order.
    inline constexpr double Climb[]={.20,.35,1.10,2.20,.40,.18,1.45,.20,.70};

    // The Desert Hawk climbs harder from the third shot. A pause as long as its old cadence resets it.
    inline constexpr int HawkDesign=8;
    inline constexpr double HawkReset=.45;
    constexpr double HawkClimb(int Shot) { return Shot<=2 ? 1. : Shot==3 ? 2. : 3.; }

    struct FVerticalRecoil
    {
        int Model=-1;
        int Shots=0;
        double Last=0;
        double Remaining=0;
        double Returned=0;

        double Update(double Now,int Design,double MousePitch,bool Continuous=false)
        {
            if (Model!=Design || Now<Last)
            {
                *this={};
                return 0;
            }
            // Downward input consumes the outstanding rise before automatic recovery.
            Remaining=std::max(0.,Remaining+std::min(MousePitch,0.));
            if (Continuous && !Returned) return 0;
            const double T=std::clamp((Now-Last-.15)/.30,0.,1.);
            const double Fraction=.70*T*(2.-T);
            const double Drop=Remaining*(Fraction-Returned)/(1.-Returned);
            Remaining-=Drop;
            Returned=Fraction;
            if (T>=1.) *this={};
            return Drop;
        }

        double Fire(double Now,int Design,bool Aiming,bool Crouched,double Pitch,double Interval)
        {
            if (!Climb[Design]) return 0;
            if (Model!=Design || Now-Last>=(Design==HawkDesign ? HawkReset : .20)) Shots=0;
            Model=Design;
            Last=Now;
            Returned=0;
            Shots=std::min(Shots+1,8);
            // Slow actions always reset before the next shot, so use their isolated impulse.
            const double Ramp=Design==HawkDesign ? HawkClimb(Shots) : Interval>.20 ? 1. : .40+.12*std::max(0,Shots-3);
            const double Scale=(Aiming ? 1. : 1.25)*(Crouched ? .8 : 1.);
            const double Rise=std::clamp(84.-Pitch,0.,Climb[Design]*Ramp*Scale);
            Remaining+=Rise;
            return Rise;
        }
    };
}
