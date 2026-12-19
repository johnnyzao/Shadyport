#pragma once
#include "../Vehicles/ShadyportDriving.h"

namespace ShadyportDriving
{
    // Automatic parking resistance is not a driver locking the rear wheels.
    constexpr bool RearWheelsLocked(bool driven,bool brake,float gas,bool slidingExit,float speed)
    {
        return driven && brake && gas==0 && !slidingExit && speed!=0;
    }

    // An unattended car resists bumper pressure but can still roll.
    // Speeds in cm/s. A small constant term brings it to rest after release.
    inline float RollUnderPush(float speed,float step)
    {
        return Approach(speed,0.f,step*(22.f+.8f*Abs(speed)));
    }
}