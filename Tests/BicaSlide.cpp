#include "../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h"
#include <cstdio>
#include <initializer_list>
using namespace ShadyportDriving;
int main()
{
    const Tune car=Profile(VehicleClass::Compact);
    int failures=0;
    for(int hz=30;hz<=240;hz*=2)
    for(int sign=-1;sign<=1;sign+=2)
    for(int kmh : {40,60,75})
    for(int gas=0;gas<=1;++gas)
    {
        float speed=kmh/.036f,rack=0,slip=0,yaw=0,peak=0;
        Motion motion;
        const float dt=1.f/hz;
        for(int i=1;i<=hz;++i)
        {
            yaw+=Advance(dt,float(gas),float(sign),true,speed,rack,slip,car,motion);
            if(speed>200 && Abs(slip)>peak) peak=Abs(slip);
            if(i==hz/2 && kmh==60 && Abs(slip)>(gas?26.f:30.f)) ++failures;
            if(i==hz/2 && sign==1 && hz==120)
                std::printf("%d km/h gas %d half second yaw %.2f slip %.2f speed %.2f ",kmh,gas,yaw,-slip,speed*.036f);
            if(speed<0) ++failures;
        }
        int n=0;
        while(Abs(slip)>3 && n<hz)
        {
            Advance(dt,1,0,false,speed,rack,slip,car,motion);
            ++n;
        }
        if(sign==1 && hz==120) std::printf("peak %.2f recovery %.3f\n",peak,n*dt);
        if(peak>(gas?31:39) || peak<(gas?26:12) || sign*yaw<45 || n==hz) ++failures;
    }
    // Check the playable Bica separately, with the throttle fully released.
    const Tune live=FleetProfile(VehicleClass::Compact,1);
    for(int hz=30;hz<=240;hz*=2)
    for(int sign : {-1,1})
    for(int kmh : {40,60,75})
    {
        float speed=kmh/.036f,rack=0,slip=0;
        Motion motion;
        for(int i=0;i<hz/2;++i)
            Advance(1.f/hz,0,float(sign),true,speed,rack,slip,live,motion);
        // Only the 40 km/h run crosses the 25 km/h grip threshold before 0.5 s.
        const float expected=kmh==40 ? 8.8f : kmh==60 ? 26.4f : 31.9f;
        if(Abs(-sign*slip-expected)>1.f || speed<=0) ++failures;
    }
    return failures;
}
