#pragma once
#include "ShadyportDriving.h"

// Single-track model. Rack is the replicated normalized curvature request.
// Both clients and authority derive fork angle and bank from the same state.
namespace ShadyportBike
{
    using namespace ShadyportDriving;
    struct Corner { float YawRate, Fork, Bank; }; // rad/s, radians, degrees
    inline float FastBlend(float speed)
    {
        const float u=Cap((Abs(speed)-17.f)/14.f,0.f,1.f);
        return u*u*(3.f-2.f*u);
    }
    inline Corner Curve(float speed,float rack,const Tune& tune,float grip=1.f)
    {
        const float v=speed*.01f, base=tune.Wheelbase*.01f;
        const float lock=(tune.Lock+5.f)*Degree;
        const float geometric=Sin(lock)/(Cos(lock)*base);
        // Keep city lock and add grip at speed, with progressive steering below.
        const float fast=FastBlend(v);

        const float limit=(base>1.7f ? 22.f+8.f*fast : 24.5f+8.f*fast)*grip;
        // Blend parking lock into a lateral acceleration limit at road speed.
        const float ratio=v*v*geometric/limit;
        const float curvature=rack*geometric/Sqrt(1.f+ratio*ratio);
        // Soft approach to the lean limit, including on partial steering inputs.
        const float lateral=v*v*curvature/Gravity;
        // Extra bank only under sustained lateral load, independent of yaw and fork.
        const float u=Cap((Abs(v)-14.f)/13.f,0.f,1.f);
        const float load=Cap(Abs(lateral)/2.5f,0.f,1.f);
        const float ceiling=36.f+14.f*u*u*(3.f-2.f*u)*load*load*(3.f-2.f*load);
        const float bank=ceiling*lateral/Sqrt(.72f+lateral*lateral);
        return {v*curvature,Angle(base*curvature,1.f),bank};
    }
    inline float Grip(const Flats& tyres)
    {
        return Cap(1.f-.54f*tyres.Front()-.28f*tyres.Rear(),.23f,1.f);
    }
    // Smooth loading and unloading around a small speed hysteresis in cm/s.
    inline float LiftStep(float phase,float dt,float speed,bool requested)
    {
        const bool raise=requested && speed>=(phase>0.f ? 330.f : 417.f);
        return Approach(phase,raise ? 1.f : 0.f,dt*(raise ? 1.8f : 2.8f));
    }
    // Visual travel uses its own momentum. Releasing halfway first slows the
    // fork, then lowers it. Fixed upper step keeps short taps stable at low FPS.
    inline float LiftTravel(float phase,float& rate,float dt,bool raising)
    {
        const float target=raising ? .94f : -1.32f;
        while (dt>0.f)
        {
            const float step=Cap(dt,0.f,1.f/120.f);
            dt-=step;
            rate=Approach(rate,target,step*11.f);
            phase=Cap(phase+rate*step,0.f,1.f);
            if (phase<=0.f || phase>=1.f) rate=0.f;
        }
        return phase;
    }
    inline float LiftWeight(float phase) { return phase*phase*(3.f-2.f*phase); }

    inline float AdvanceBike(float dt,float throttle,float steer,bool brake,float& speed,
        float& rack,float& slip,const Tune& tune,Motion& motion,const Flats& tyres,float lift=0.f)
    {
        const float v=Abs(speed)*.01f;
        const float road=Cap((v-2.f)/12.f,0.f,1.f);
        const float agility=tune.Wheelbase>170.f ? 1.f : 1.18f;
        const float grip=Grip(tyres);
        const bool stopping=brake || throttle*speed<0.f;
        const float demand=steer*(1.f-.65f*lift);
        const float fast=FastBlend(v);
        const float rate=agility*(9.f-3.4f*road+2.f*Cap((24.f-v)/15.f,0.f,1.f)+2.6f*fast);
        // Spend the remainder of a reversal at the normal rate past centre.
        const float unwind=1.65f+.45f*fast;
        const float extra=steer*rack<0.f ? (unwind-1.f)*Cap(Abs(rack)/unwind,0.f,dt*rate) : 0.f;
        rack=Approach(rack,demand,dt*rate*(steer==0 ? 1.35f : 1.f)+extra);
        const float bankLoad=Abs(rack)*road;
        const float accel=Cap(tune.Launch-v*tune.Falloff,1.f,tune.Launch);
        const float drag=.72f+.0013f*v*v;
        const bool sliding=brake && throttle>=0 && speed>0 && (steer!=0 || Abs(motion.Lean)>.01f);
        const bool powered=sliding && throttle>0;
        motion.Scrub=Approach(motion.Scrub,powered ? 5.f : 0.f,dt*(powered ? 1.f : 4.f));
        if (powered)
        {
            const float t=motion.Scrub/5.f;
            const float loss=.55f+Cap((v-16.f)*.26f,0.f,4.f)+5.f*t*t*(3.f-2.f*t);
            speed=Approach(speed,0.f,100.f*loss*dt);
        }
        else if (stopping || throttle==0.f)
        {
            const float decel=stopping ? (throttle<0 ? tune.ServiceBrake() : 10.f)*grip*(1.f-.16f*bankLoad) : drag;
            speed=Approach(speed,0.f,100.f*decel*dt);
        }
        else
        {
            const float hard=Cap((Abs(rack)-.45f)/.55f,0.f,1.f);
            // Roll off drive at full lock instead of accelerating wide through the bend.
            const float force=throttle<0 ? 1.6f : accel*(1.f-.32f*bankLoad-.67f*hard*hard*Cap((v-3.f)/7.f,0.f,1.f));
            const float boost=throttle>0.f ? lift : 0.f;
            const float limit=tune.ForwardSpeed*(1.f+.04f*boost);
            speed=Cap(speed+100.f*dt*throttle*force*grip*(1.f+.08f*boost),-tune.ReverseSpeed,limit);
        }
        const Corner arc=Curve(speed,rack,tune,grip);
        // Lean stores rear slide in degrees. Rotate around the travel direction.
        const float previous=motion.Lean;
        const float target=sliding ? rack*road*grip*(agility>1.f ? 18.f : 14.f) : 0.f;
        motion.Lean+=Cap((target-previous)*dt*6.f*agility,-dt*48.f,dt*48.f);
        if (!speed) motion.Lean=motion.Scrub=0;
        const float yaw=arc.YawRate*dt/Degree+motion.Lean-previous;
        motion.Spin=dt>0 ? yaw*Degree/dt : 0.f;
        // Velocity at the centre of the wheelbase lies between the wheel headings.
        slip=Approach(slip+previous,arc.Fork*(.5f/Degree),dt*95.f)-motion.Lean;
        if (!speed) { rack=0; slip=0; }
        return yaw;
    }
}
