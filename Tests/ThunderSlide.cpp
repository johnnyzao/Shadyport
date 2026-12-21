#include "../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h"
#include <cstdio>
#include <initializer_list>
using namespace ShadyportDriving;

int main()
{
    const Tune truck=FleetProfile(VehicleClass::OffRoad,3);
    Tune previous=truck;
    previous.CoastGripLead=-.08f; // Trovão V1
    int failures=0;
    for(int hz : {30,60,120,240})
    for(int sign : {-1,1})
    for(int km : {40,60,75,90})
    for(int mode=0;mode<6;++mode)
    {
        // Held lock, powered drift, straight stop, release, one or both tyres on one rear side lost.
        Flats flats;
        if(mode>=4) flats.RearLeft=mode==4 ? .5f : 1.f;
        const float dt=1.f/hz;
        float v=km/.036f,r=0,s=0,y=0,peak=0,u=v,q=0,a=0;
        Motion m,old;
        for(int i=1;i<=4*hz;++i)
        {
            const bool release=mode==3 && i>hz/2;
            const float gas=mode==1 || release ? 1.f : 0.f;
            const float steer=mode==2 || release ? 0.f : float(sign);
            const float turn=Advance(dt,gas,steer,!release,v,r,s,truck,m,flats);
            const float prior=Advance(dt,gas,steer,!release,u,q,a,previous,old,flats);
            if(mode==2 || mode==1)
                if(v!=u || s!=a || r!=q || turn!=prior) return 101;
            if(i<=hz/2) y+=turn*sign;
            if(v>200 && Abs(s)>peak) peak=Abs(s);
            if(!(v>=0 && Abs(s)<=90)) return 102;
            if(mode==1 && i==hz)
            {
                if(-sign*s<=12) ++failures;
                float speed=v,rack=r,slip=s;
                for(int n=0;n<2*hz && speed>0;++n) CoastSideways(dt,speed,rack,slip);
                if(speed || slip) ++failures;
            }
        }
        if(mode==0 && (peak>(km==60 ? 20.5f : km==75 ? 27.f : 30.f) || y<24 || y>42 || v!=0)) ++failures;
        if(mode==1 && (v<=0 || v>=km/.036f)) ++failures;
        if(mode==3 && (Abs(s)>3 || v<=0)) ++failures;
        if(mode>=4 && (peak>=60 || v!=0)) ++failures;
        if(hz==120 && mode<2 && sign==1)
            std::printf("%d gas %d yaw %.1f peak %.1f 4s %.1f -> %.1f\n",km,mode,y,peak,u*.036f,v*.036f);
    }
    return failures;
}
