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
            {1.72f,.42f,.44f,.36f,1,1,1,1},
            {1.42f,.51f,.59f,.50f,.86f,1.10f,.92f,.95f}, // Bica
            {1.65f,.76f,.56f,0,.78f,.84f,1.18f,.89f}, // Wharf
            {2.38f,.94f,.36f,.35f,.83f,.79f,1.16f,1.14f}, // Thunder
            {1.88f,.68f,.54f,.40f,.91f,.92f,1.07f,1.08f}, // Apex
            {1.76f,.55f,.52f,0,.95f,.97f,1.09f,1.03f}, // Regent
            {1.74f,.46f,.47f,0,.98f,1.03f,.98f,1}, // Tidal GT
            {1.72f,.42f,.44f,.36f,1,1,1,1}, // Lambo
            {0,.61f,.48f,0,1.08f,.96f,1.12f,1}, // Wind RS
            {0,.58f,.49f,0,1.05f,1.10f,1.04f,1}, // Spark
            {1.90f,.65f,.52f,.42f,.94f,.95f,1.05f,1.04f} // Urus
        };
        return fleet[id>=1 && id<=10 ? id : 0];
    }

    inline float LockLimit(float u,float ratio,Profile car)
    {
        return Degree*(u<0 ? 34.f-9.f*ratio : 10.f+24.f*(1.f-ratio)*(1.f-.55f*ratio))*car.Steering;
    }

}
