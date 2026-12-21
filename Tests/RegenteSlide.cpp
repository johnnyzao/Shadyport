#include "../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h"
#include <cstdio>
#include <initializer_list>
using namespace ShadyportDriving;

struct Result { float yaw=0, angle=0, drop=0, distance=0, peak=0, recovery=0; };
Result Run(Tune car,int km,int sign,int hz)
{
    const float dt=1.f/hz;
    float speed=km/.036f,rack=0,slip=0;
    Motion motion;
    Result result;
    for(int i=1;i<=hz;++i)
    {
        float step=Advance(dt,1,float(sign),true,speed,rack,slip,car,motion);
        if(i<=hz/2) result.yaw+=sign*step;
    }
    result.angle=-sign*slip;
    // Voluntary exit with no braking, as in ReleaseDriver.
    if(speed>0 && result.angle>12)
    {
        float v=speed,r=rack,s=slip;
        for(int i=0;i<3*hz && v>0;++i)
        {
            CoastSideways(dt,v,r,s);
            result.drop+=dt;
            result.distance+=v*dt*.01f;
        }
    }
    for(int i=0;i<2*hz && Abs(slip)>3;++i)
    {
        Advance(dt,1,0,false,speed,rack,slip,car,motion);
        result.recovery+=dt;
    }
    motion={}; speed=km/.036f; rack=slip=0;
    for(int i=0;i<3*hz;++i)
    {
        Advance(dt,0,float(sign),true,speed,rack,slip,car,motion);
        if(speed>200 && Abs(slip)>result.peak) result.peak=Abs(slip);
        if(speed<0) result.peak=180;
    }
    return result;
}
int main()
{
    int failures=0;
    for(int hz : {30,60,120,240})
    for(int sign : {-1,1})
    for(int km : {40,60,75,90,110,120})
    {
        auto a=Run(FleetProfile(VehicleClass::SportSedan,5),km,sign,hz);
        // The Regent matches the original Apex, before its faster powered drift.
        auto reference=FleetProfile(VehicleClass::SportSUV,4);
        reference.PoweredResponse=1.f;
        reference.SmoothAngle=.48f/(1.f+.8f*(reference.FrontShare-.5f));
        auto b=Run(reference,km,sign,hz);
        const auto apex=Run(FleetProfile(VehicleClass::SportSUV,4),km,sign,hz);
        if(apex.peak!=b.peak || (km>=60 && apex.angle<b.angle+6.f)) ++failures;
        if(hz==120 && sign==1)
            std::printf("%d yaw %.1f/%.1f angle %.1f/%.1f drop %.2f/%.2f m %.2f/%.2f recovery %.2f/%.2f peak %.2f\n",
                km,a.yaw,b.yaw,a.angle,b.angle,a.drop,b.drop,a.distance,b.distance,a.recovery,b.recovery,a.peak);
        if(a.peak>39 || a.drop<=0 || a.drop>=3 || a.recovery>=1 || a.angle<12) ++failures;
        if(km>=60 && km<=110 && (Abs(a.yaw-b.yaw)>3 || Abs(a.angle-b.angle)>3 ||
           Abs(a.drop-b.drop)>.08f || Abs(a.distance-b.distance)>1.5f)) ++failures;
    }
    // A one-second entry (including the drop) and unpowered braking must match V1.
    const Tune live=FleetProfile(VehicleClass::SportSedan,5);
    Tune prior=live;
    prior.SustainedDriftAssist=0;
    for(int hz : {30,60,120,240})
    for(int sign : {-1,1})
    for(int km : {40,60,75,90,110,120})
    {
        const auto a=Run(live,km,sign,hz), b=Run(prior,km,sign,hz);
        if(a.angle!=b.angle || a.drop!=b.drop || a.distance!=b.distance ||
           a.peak!=b.peak || a.recovery!=b.recovery) ++failures;
        auto sustain=[&](Tune car,float& atThree){
            Motion motion;
            float v=km/.036f,r=0,s=0;
            int ticks=0;
            while(v>0 && ticks<hz*18)
            {
                Advance(1.f/hz,1,float(sign),true,v,r,s,car,motion);
                if(++ticks==3*hz) atThree=v*.036f;
            }
            return float(ticks)/hz;
        };
        float oldSpeed=0,newSpeed=0;
        const float was=sustain(prior,oldSpeed), now=sustain(live,newSpeed);
        if(now<was+1 || now>=18 || newSpeed<=oldSpeed || newSpeed>=km) ++failures;
        if(hz==120 && sign==1) std::printf("%d km/h: 3s %.1f -> %.1f, stop %.2f -> %.2f s\n",
                                           km,oldSpeed,newSpeed,was,now);
    }
    return failures;
}
