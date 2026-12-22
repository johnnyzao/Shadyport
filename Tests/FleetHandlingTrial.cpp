#include "../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h"
#include <cstdio>
#include <initializer_list>
using namespace ShadyportDriving;
int main()
{
    int failures=0;
    constexpr int id=7; // Only the Lambo changes in this trial.
    {
        const auto stock=FleetProfile(VehicleClass::Supercar,id);
        const auto trial=FleetHandlingTrial(stock,id);
        float maxSlip=0,maxResidual=0,minGain=100;
        for(int hz : {30,60,120,240})
        for(int sign : {-1,1})
        {
            const float dt=1.f/hz;
            for(int mode=0;mode<5;++mode)
            {
                float v=stock.ForwardSpeed,r=0,s=0,y=0;
                Motion m;
                for(int i=0;i<3*hz;++i)
                {
                    float input=mode==1 ? .3f : mode==2 && i>=hz ? -1.f : 1.f;
                    if(i>=2*hz || (mode==4 && i>=hz)) input=0;
                    y+=Advance(dt,mode==3 ? 0.f : 1.f,sign*input,false,v,r,s,trial,m);
                    if(!(v>=0 && Abs(s)<45)) return 1;
                    if(Abs(s)>maxSlip)maxSlip=Abs(s);
                    if(mode==0 && i==hz-1)
                    {
                        float a=stock.ForwardSpeed,b=0,c=0,d=0;
                        Motion prior;
                        for(int j=0;j<hz;++j)d+=Advance(dt,1,sign,false,a,b,c,stock,prior);
                        const float gain=sign*(y+s-d-c);
                        if(gain<minGain)minGain=gain;
                    }
                }
                if(Abs(s)>maxResidual)maxResidual=Abs(s);
            }
            for(float km : {24.f,60.f})
            {
                float v=km/.036f,r=0,s=0;
                Motion m;
                bool crossed=false;
                for(int i=0;i<3*hz;++i)
                {
                    Advance(dt,1,i<hz ? sign : -sign,true,v,r,s,trial,m);
                    if(km==24 && Abs(s)>.01f)return 2;
                    if(i>=hz && s*sign>2)crossed=true;
                    if(!(v>=0 && Abs(s)<60))return 3;
                }
                if(km==60 && !crossed){printf("no reversal %d %d\n",id,hz);++failures;}
            }
        }
        printf("%d gain %.2f peak %.2f residual %.2f\n",id,minGain,maxSlip,maxResidual);
        if(minGain<4 || maxResidual>4)++failures;
    }
    return failures;
}
