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
        // A hit on the tail: seconds left and signed strength. See ShadyportPit.h.
        float Pit=0, Shove=0;
        float Lock=0, Shift=0, Cooldown=0, Ax=0, Ay=0;
        int Gear=0;
        bool Rolling=false, Burnout=false;
    };

    struct Profile
    {
        float Track, Height, Front, Drive, Grip, Steering, Inertia, Damping;
        float FrontGrip=0, RearGrip=0, Downforce=0;
    };

    // Force and torque are per unit mass. Use the box centre as the height datum.
    constexpr Profile Car(float track,float drive,float brakeScale,float steering,float damping,
        float front,float heightOffset,float width,float height,float length,
        float frontGrip,float rearGrip,float downforce)
    {
        return {track,height*.5f+heightOffset,front,drive,brakeScale,steering,
            (width*width+length*length)/12.f,damping,frontGrip,rearGrip,downforce};
    }

    inline constexpr Profile Chassis(int id)
    {
        constexpr Profile fleet[]={
            Car(1.72f,.36f,1,1,1, .43f,-.25f,2.03f,1.14f,4.65f, 2.52f,2.63f,.075f), // Sturm
            {0,.61f,.48f,0,1.08f,.96f,1.12f,1}, // Wind RS
            {0,.58f,.49f,0,1.05f,1.10f,1.04f,1}, // Spark
            Car(1.90f,.42f,.94f,.95f,1.04f, .50f,0,2.05f,1.70f,5.10f, 2.40f,2.53f,.065f), // Koloss
            Car(1.54f,.65f,.92f,1.05f,1, .60f,-.20f,1.75f,1.30f,4.80f, 2.22f,2.33f,.060f), // Tartan
            Car(1.62f,0,.94f,.95f,1.02f, .52f,-.12f,1.92f,1.42f,5.05f, 2.35f,2.48f,.065f), // Stern
            Car(1.48f,.40f,.98f,1.03f,1.02f, .55f,-.10f,2,1.38f,5.25f, 2.31f,2.38f,.065f), // Nightline
            Car(1.47f,0,.95f,1.06f,1, .59f,-.18f,1.84f,1.38f,4.67f, 2.34f,2.46f,.060f), // Kouki
            Car(1.52f,0,.97f,1.03f,1.02f, .55f,-.10f,2,1.38f,5.25f, 2.31f,2.38f,.065f), // Sopra
            Car(1.54f,.36f,.99f,1.03f,1.02f, .43f,-.25f,2.03f,1.14f,4.65f, 2.52f,2.63f,.075f), // Rennard
            Car(1.60f,1,.82f,.90f,.94f, .40f,.10f,2.01f,1.85f,5.57f, 1.84f,1.93f,.050f), // Proxity
            Car(1.74f,.35f,.82f,.84f,1.06f, .56f,-.10f,2.03f,1.96f,5.89f, 2.14f,2.23f,.055f) // Ironhorn
        };
        return fleet[id>=7 && id<=18 ? id-7 : 0];
    }

    inline float LockLimit(float u,float ratio,Profile car)
    {
        return Degree*(u<0 ? 34.f-9.f*ratio : 10.f+24.f*(1.f-ratio)*(1.f-.55f*ratio))*car.Steering;
    }

}
