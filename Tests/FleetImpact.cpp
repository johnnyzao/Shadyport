#include "../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h"
#include "../Source/Shadyport/Gameplay/Equipment/ShadyportPairSupport.h"
#include <cstdio>
#include <initializer_list>
using namespace ShadyportDriving;
// The ten four-wheeled cars of the garage.
constexpr int Ids[]={7,10,11,12,13,14,15,16,17,18};
constexpr VehicleClass Types[]={VehicleClass::Supercar,VehicleClass::SportSUV,VehicleClass::Compact,VehicleClass::SportSedan,
    VehicleClass::Supercar,VehicleClass::Supercar,VehicleClass::Supercar,VehicleClass::Supercar,VehicleClass::Van,VehicleClass::OffRoad};
constexpr int Count=sizeof(Ids)/sizeof(int);
constexpr Tune Car(int i) { return FleetProfile(Types[i],Ids[i]); }
int main()
{
    Body cars[]={{229,104},{256,101},{213,89},{262,95},{230,89},{225,86},{226,91},{226,92},{239,92},{302,102}};
    static_assert(sizeof(cars)/sizeof(Body)==Count);
    for(int i=0;i<Count;++i)
    {
        const Tune car=Car(i);
        cars[i].Mass=car.Mass;
        for(int hz : {30,60,120,240})
        for(int steer : {-1,1})
        for(int gas : {0,1})
        for(float km : {0.f,5.f,15.f,24.9f})
        {
            float speed=km/.036f,rack=0,slip=0;
            Motion m;
            for(int k=0;k<2*hz;++k)
            {
                const float before=speed;
                Advance(1.f/hz,float(gas),float(steer),true,speed,rack,slip,car,m);
                if(!(speed>=0 && speed<=before+.01f && Abs(slip)<.01f)) return 1;
            }
            if(speed!=0) return 2;
        }
    }
    for(Body a : cars) for(Body b : cars)
    {
        const auto centre=SolvePair(1000,0,0,0,a.HalfLength,-b.HalfLength,a,b);
        if(centre.Normal!=NormalImpulse(1000,0,0,a,b) || centre.Tangent!=0) return 3;
        for(float slip : {-900.f,0.f,900.f})
        {
            float x=a.HalfWidth,y=-b.HalfWidth,u=a.HalfLength,v=-b.HalfLength;
            auto p=SolvePair(1000,slip,x,y,u,v,a,b);
            auto q=SolvePair(1000,slip,-y,-x,-v,-u,b,a);
            float cross=x*u*a.InvInertia()+y*v*b.InvInertia();
            float delta=p.Normal*EffectiveInvMass(a,b,x,y)+p.Tangent*cross;
            if(!(Abs(delta-1130)<.01f && Abs(p.Tangent)<=.24f*p.Normal+.001f
                && Abs(p.Normal-q.Normal)<.01f && Abs(p.Tangent-q.Tangent)<.01f)) return 4;
        }
    }
    if(SolvePair(-1,500,0,0,0,0,cars[0],cars[2]).Normal!=0) return 5;
    static_assert(!RearWheelsLocked(false,true,0,false,100));
    static_assert(RearWheelsLocked(true,true,0,false,100));
    // Incoming slip should fade gradually without growing or changing direction.
    for(int id=0;id<Count;++id)
    for(int hz : {30,60,120,240})
    for(int sign : {-1,1})
    for(int gas : {0,1})
    {
        const Tune car=Car(id);
        Motion m;
        float speed=24.9f/.036f,rack=0,slip=sign*20.f;
        for(int k=1;k<=2*hz;++k)
        {
            const float prior=Abs(slip);
            Advance(1.f/hz,float(gas),float(-sign),true,speed,rack,slip,car,m);
            if(!(sign*slip>=0 && Abs(slip)<=prior+.001f)) return 8;
            if(k==hz/10 && !(Abs(slip)>10.5f && Abs(slip)<16.f)) return 9;
        }
        if(speed!=0 || slip!=0) return 10;
    }
    // Straight bumper pressure from rest with the half-centimetre sweep clearance.
    for(int hz : {120,240})
    for(int i=0;i<Count;++i) for(int j=0;j<Count;++j)
    {
        const Tune drive=Car(i);
        Body a,b;
        a.Mass=drive.Mass; b.Mass=Car(j).Mass;
        float dt=1.f/hz,x=-.5f,y=0,v=0,w=0,rack=0,slip=0;
        Motion motion;
        for(int k=0;k<2*hz;++k)
        {
            Advance(dt,1,0,false,v,rack,slip,drive,motion);
            x+=dt*v;
            if(x>=y)
            {
                x=y-.5f;
                const auto p=SolvePair(v-w,0,0,0,a.HalfLength,-b.HalfLength,a,b);
                v-=p.Normal*a.InvMass();
                w+=p.Normal*b.InvMass();
                if(Abs(w)<1) w=0;
            }
            w=RollUnderPush(w,dt);
            y+=w*dt;
        }
        if(!(y>10)) { printf("blocked %d -> %d\n",Ids[i],Ids[j]); return 6; }
        if(hz==120 && j==Count-1) printf("%d -> truck %.2f m\n",Ids[i],y*.01f);
        for(int k=0;k<6*hz;++k) w=RollUnderPush(w,dt);
        if(w!=0) return 7;
    }
}