#pragma once
#include "ShadyportBike.h"

// Fleet contact model. Metres, seconds and radians internally. Forces are per unit mass.
namespace ShadyportRoad
{
    using namespace ShadyportDriving;
    struct State
    {
        float Load[6]={1,1,1,1,1,1}; // Front pair, rear pair, optional tandem pair. Bikes use slots 0 and 2.
        float WheelSpeed[6]={};
        float Lock=0, Shift=0, Cooldown=0, Ax=0, Ay=0;
        int Gear=0;
        bool Rolling=false, Burnout=false;
    };

    struct Profile
    {
        float Track, Height, Front, Drive, Grip, Steering, Inertia, Damping;
    };

    inline constexpr Profile Chassis(int id)
    {
        // Track and centre height in metres, static front load, front torque share,
        // tyre, steering and yaw response, then suspension damping scale.
        constexpr Profile fleet[]={
            {1.72f,.42f,.44f,.36f,1,1,1,1}, // Lambo
            {0,.61f,.48f,0,1.08f,.96f,1.12f,1}, // Wind RS
            {0,.58f,.49f,0,1.05f,1.10f,1.04f,1}, // Spark
            {1.90f,.65f,.52f,.42f,.94f,.95f,1.05f,1.04f}, // Auroch
            {1.54f,.52f,.60f,.65f,.92f,1.05f,.96f,1.f}, // Tartan
            {1.62f,.53f,.52f,0,.94f,.95f,1.11f,1.02f}, // Stern
            {1.48f,.46f,.55f,.40f,.98f,1.03f,.98f,1.02f}, // Nightline
            {1.47f,.45f,.55f,0,.95f,1.06f,.94f,1.f}, // Kouki
            {1.52f,.45f,.53f,0,.97f,1.03f,1.f,1.02f}, // Sopra
            {1.54f,.44f,.41f,.36f,.99f,1.03f,.97f,1.02f}, // Rennard
            {1.60f,.66f,.58f,1.f,.82f,.90f,1.10f,.94f}, // Proxity, front drive
            {1.74f,.80f,.55f,.35f,.82f,.84f,1.18f,1.06f} // Ironhorn, four-wheel drive
        };
        return fleet[id>=7 && id<=18 ? id-7 : 0];
    }

    inline float LockLimit(float u,float ratio,Profile car)
    {
        return Degree*(u<0 ? 34.f-9.f*ratio : 10.f+24.f*(1.f-ratio)*(1.f-.55f*ratio))*car.Steering;
    }

}
