#include "../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h"
#include <cstdio>
#include <initializer_list>
using namespace ShadyportDriving;
int main()
{
    const Tune suv=FleetProfile(VehicleClass::SportSUV,4);
    Tune previous=suv;
    previous.RearLockGrip=previous.CoastGripLead=0;
    int failures=0;
    for(int hz : {30,60,120,240})
    for(int kmh : {40,60,75,90,110})
    for(int sign : {-1,1})
    for(int mode=0;mode<4;++mode)
    {
        float speed=kmh/.036f,rack=0,slip=0,yaw=0,peak=0;
        float oldSpeed=speed,oldRack=0,oldSlip=0;
        Motion motion,prior;
        const float dt=1.f/hz;
        // Hold, release after half a second, brake straight, drift under power.
        for(int i=1;i<=4*hz;++i)
        {
            const bool release=mode==1 && i>hz/2;
            const float gas=mode==3 || release ? 1.f : 0.f;
            const float steer=mode==2 || release ? 0.f : float(sign);
            const float step=Advance(dt,gas,steer,!release,speed,rack,slip,suv,motion);
            yaw+=step;
            if(mode>=2)
            {
                const float oldStep=Advance(dt,gas,steer,true,oldSpeed,oldRack,oldSlip,previous,prior);
                if(speed!=oldSpeed || rack!=oldRack || slip!=oldSlip || step!=oldStep) return 100;
            }
            if(mode==0 && speed>200 && Abs(slip)>peak) peak=Abs(slip);
            if(mode==0 && speed<0) return 101;
            if(mode==0 && i==hz/2)
            {
                if(sign==1 && hz==120) std::printf("%d km/h yaw %.2f slip %.2f ",kmh,yaw,-slip);
                if(yaw*sign<45 || yaw*sign>56 || (kmh>=60 && -slip*sign<15) || -slip*sign>33) ++failures;
            }
            if(mode==1 && i==hz*2 && (Abs(slip)>3 || speed<=0)) ++failures;
        }
        if(mode==0 && hz==120 && sign==1) std::printf("peak %.2f stop %.2f\n",peak,speed);
        if(mode==0 && (peak>39 || speed!=0)) ++failures;
    }
    return failures;
}
