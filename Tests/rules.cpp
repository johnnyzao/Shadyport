#include "../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h"
#include "../Source/Shadyport/Gameplay/Vehicles/ShadyportBike.h"
#include "../Source/Shadyport/Core/ShadyportPlayTimeCounter.h"
#include "../Source/Shadyport/Gameplay/ShadyportRules.h"
#include "../Source/Shadyport/Gameplay/ShadyportTradeRules.h"
#include "DownRules.cpp"
#include "FarmRules.cpp"

#include "../Source/Shadyport/Gameplay/ShadyportCatch.h"
#ifdef SHADYPORT_NO_CRT
extern "C" { int _fltused=0; }
#endif

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (false)

extern "C" int RunTests()
{
    if (const int failure = FarmChecks::Run()) return failure;
    // Bica: powered left drift from 54 km/h, then release and recover.
    {
        using namespace ShadyportDriving;
        for (int hz=60;hz<=240;hz*=2)
        {
            const auto tune=Profile(VehicleClass::Compact);
            Motion motion;
            float speed=1500,rack=0,slip=0,yaw=0;
            for (int i=0;i<int(.69f*hz+.5f);++i)
                yaw+=Advance(1.f/hz,1,-1,true,speed,rack,slip,tune,motion);
            CHECK(yaw<=-70 && slip>=26 && slip<=40 && speed>=1030);
            for (int i=0;i<hz;++i) Advance(1.f/hz,1,0,false,speed,rack,slip,tune,motion);
            CHECK(Abs(slip)<3 && Abs(motion.Spin)<.1f);
        }
        constexpr VehicleClass models[]={VehicleClass::StreetBike,VehicleClass::TouringBike,
            VehicleClass::Compact,VehicleClass::Supercar,VehicleClass::Van,
            VehicleClass::SportSedan,VehicleClass::SportSUV,VehicleClass::OffRoad};
        constexpr int expected[][4]={{10,7,5,4},{10,7,5,4},{14,11,8,6},{17,14,10,8},
            {23,19,15,12},{20,16,13,10},{20,16,13,10},{27,23,19,15}};
        static_assert(sizeof(models)/sizeof(VehicleClass)==int(VehicleClass::Count));
        for (int i=0;i<int(VehicleClass::Count);++i)
        {
            const auto tune=Profile(models[i]);
            const float high=i==2 ? 70.f : 80.f, top=i==2 ? 75.f : i==4 ? 85.f : 100.f;
            const float speeds[]={40,60,high,top};
            constexpr int budget=(100-DisabledAt)*DamageScale;
            for (int j=0;j<4;++j)
            {
                const int units=tune.CollisionUnits(speeds[j]/.036f);
                CHECK(units>0 && (budget+units-1)/units==expected[i][j]);
            }
            int previous=0;
            for (int n=0;n<=15000;++n)
            {
                const float speed=(n*.01f)/.036f;
                const int units=tune.CollisionUnits(speed);
                CHECK(units>=previous && (n<3000 ? units==0 : units>0));
                CHECK(tune.CollisionUnits(speed,.29f)<=tune.CollisionUnits(speed,2.95f));
                const int front=tune.CollisionUnits(speed,2.95f);
                const int side=tune.CollisionUnits(speed,2.95f,2);
                const int rear=tune.CollisionUnits(speed,2.95f,1);
                CHECK(side==tune.CollisionUnits(speed,2.95f,3));
                CHECK(n<3000 ? !front && !side && !rear : front>side && side>rear && rear>0);
                previous=units;
            }
            CHECK(tune.CollisionUnits(tune.ForwardSpeed)==previous);
            CHECK(tune.CollisionUnits(29.999f/.036f,2.95f)==0 && tune.CollisionUnits(-1000)==0);
        }
    }
    // Straight-line garage performance, including the three shared GT chassis.
    {
        using namespace ShadyportDriving;
        struct Run { int Variant; VehicleClass Type; float To100, ToMax, Kmh; };
        constexpr Run runs[]={
            {0,VehicleClass::Supercar,5.05f,9.14f,130},
            {4,VehicleClass::SportSUV,6.06f,7.77f,110},
            {5,VehicleClass::SportSedan,5.59f,8.33f,120},
            {6,VehicleClass::Supercar,4.67f,8.34f,130},
            {7,VehicleClass::Supercar,3.59f,8.94f,150}
        };
        for (auto run : runs)
        {
            const auto car=FleetProfile(run.Type,run.Variant);
            Motion m;
            float v=0,rack=0,slip=0;
            int first100=0,firstMax=0;
            for (int j=1;j<=20*120;++j)
            {
                Advance(1.f/120,1,0,false,v,rack,slip,car,m);
                if (!first100 && v*.036f>=100.f) first100=j;
                if (!firstMax && v>=car.ForwardSpeed-.02f) firstMax=j;
            }
            CHECK(Abs(first100/120.f-run.To100)<.08f);
            CHECK(Abs(firstMax/120.f-run.ToMax)<.08f);
            CHECK(Abs(v*.036f-run.Kmh)<.1f);
        }
    }
    // Same 75 km/h entry: compare yaw build-up and sustained pace across the fleet.
    {
        using namespace ShadyportDriving;
        float pace[int(VehicleClass::Count)]={},entry[int(VehicleClass::Count)]={};
        for (int model=0;model<int(VehicleClass::Count);++model)
        {
            const auto tune=Profile(VehicleClass(model));
            Motion motion;
            float speed=75.f/.036f,rack=0,slip=0;
            for (int step=1;step<=480;++step)
            {
                Advance(1.f/120,1,1,true,speed,rack,slip,tune,motion);
                if (step==36) entry[model]=Abs(slip);
            }
            pace[model]=speed*.036f;
        }
        constexpr int van=int(VehicleClass::Van), truck=int(VehicleClass::OffRoad);
        constexpr int compact=int(VehicleClass::Compact), suv=int(VehicleClass::SportSUV);
        CHECK(entry[truck]<entry[van] && entry[van]<entry[compact]);
        CHECK(pace[truck]<pace[van] && pace[van]<pace[compact]);
        CHECK(pace[compact]<pace[suv] && pace[suv]<pace[int(VehicleClass::SportSedan)]);
    }
    // Compare the same flick across bodies, then check control at top speed.
    for (int hz=30;hz<=240;hz*=2)
    for (int sign=-1;sign<=1;sign+=2)
    {
        using namespace ShadyportDriving;
        float entry[8]={};
        int cross[8]={};
        for (int variant=0;variant<8;++variant)
        for (int high=0;high<=1;++high)
        {
            const auto car=FleetProfile(VehicleClass(variant<6 ? variant : 0),variant);
            Motion m;
            float v=high ? car.ForwardSpeed : 75/.036f,r=0,s=0,y=0;
            for (int j=1;j<=hz;++j)
            {
                y+=Advance(1.f/hz,1,float(sign),true,v,r,s,car,m);
                if (!high && j==3*hz/10) entry[variant]=y*sign;
            }
            if (high && (variant==0 || variant==6 || variant==4)) CHECK(-s*sign>25 && -s*sign<37);
            if (high && variant==7) CHECK(-s*sign>12 && -s*sign<24);
            int steps=0;
            while (s*sign<0 && steps<hz)
            {
                Advance(1.f/hz,1,float(-sign),true,v,r,s,car,m);
                ++steps;
            }
            CHECK(steps<hz && steps>hz/3);
            if (!high) cross[variant]=steps;
        }
        CHECK(entry[1]>2*entry[3] && entry[0]>entry[7] && entry[7]>entry[2] && entry[4]>entry[7]);
        CHECK(cross[3]-cross[7]>hz/4 && cross[4]>=cross[1] && cross[4]-cross[1]<hz/10);
        for (int model=int(VehicleClass::TouringBike);model<=int(VehicleClass::StreetBike);++model)
        for (int turn=0;turn<=1;++turn)
        {
            const auto bike=Profile(VehicleClass(model));
            float v=100/.036f,r=0,s=0,y=0,distance=0;
            Motion m;
            for (int j=1;j<=4*hz && v>0;++j)
            {
                y+=ShadyportBike::AdvanceBike(1.f/hz,-1,float(turn*sign),false,v,r,s,bike,m,{});
                distance+=v*.01f/hz;
                if (turn && j==hz)
                {
                    const float target=model==int(VehicleClass::TouringBike) ? 60.f : 66.5f;
                    CHECK(Abs(y*sign-target)<2.f);
                }
                CHECK(!m.Lean);
            }
            CHECK(!v && distance>30 && distance<(turn ? 40 : 35));
        }
    }
    // Right-angle urban turn at 40 km/h without releasing the accelerator.
    for (int hz=30;hz<=240;hz*=2)
    for (int sign=-1;sign<=1;sign+=2)
    {
        using namespace ShadyportBike;
        for (int i=6;i<=7;++i)
        {
            const auto bike=Profile(VehicleClass(i));
            float v=40/.036f,r=0,s=0,y=0,x=0;
            Motion m;
            for (int j=0;j<2*hz && y*sign<90;++j)
            {
                y+=AdvanceBike(1.f/hz,1,float(sign),false,v,r,s,bike,m,{});
                x+=v*Cos((y+s)*Degree)*.01f/hz;
            }
            CHECK(y*sign>=90 && x>4 && x<8 && v>=40/.036f);
        }
    }
    // Full-lock cornering at bike top speed and energy lost over a 90 degree drift.
    for (int hz=30;hz<=240;hz*=2)
    for (int sign=-1;sign<=1;sign+=2)
    {
        using namespace ShadyportDriving;
        for (int i=6;i<=7;++i)
        {
            const auto bike=Profile(VehicleClass(i));
            float v=0,r=0,s=0,y=0;
            Motion run;
            int first60=0,first100=0,top=0;
            for (int j=1;j<=12*hz;++j)
            {
                ShadyportBike::AdvanceBike(1.f/hz,1,0,false,v,r,s,bike,run,{});
                if (!first60 && v*.036f>=60) first60=j;
                if (!first100 && v*.036f>=100) first100=j;
                if (!top && v>=bike.ForwardSpeed) top=j;
            }
            CHECK(Abs(v*.036f-(i==6 ? 135.f : 105.f))<.01f);
            CHECK(Abs(float(first60)/hz-(i==6 ? 2.28f : 3.01f))<.06f);
            CHECK(Abs(float(first100)/hz-(i==6 ? 4.87f : 7.51f))<.06f);
            CHECK(Abs(float(top)/hz-(i==6 ? 9.92f : 8.60f))<.06f);
            Motion m;
            for (int j=0;j<hz;++j)
                y+=ShadyportBike::AdvanceBike(1.f/hz,1,float(sign),false,v,r,s,bike,m,{});
            CHECK(Abs(y*sign-(i==6 ? 43.5f : 60.f))<1.5f);
            // At 100 km/h, reverse lock without discontinuities or a plateau in bank.
            v=100/.036f;
            r=float(sign);
            const auto corner=ShadyportBike::Curve(v,r,bike);
            const float radius=Abs(v*.01f/corner.YawRate);
            CHECK(radius>23.f && radius<28.f);
            CHECK(Abs(corner.Bank)>46.f && Abs(corner.Bank)<50.f && Abs(corner.Bank)>Abs(ShadyportBike::Curve(v,.8f*r,bike).Bank));
            const auto city=ShadyportBike::Curve(50/.036f,r,bike);
            CHECK(Abs(city.Bank)<36.f && Abs(city.Bank)>28.f);
            CHECK(corner.Bank*sign>0 && ShadyportBike::Curve(v,0,bike).Bank==0.f);
            int swaps=0;
            while (r*sign>-.99f && swaps<hz)
            {
                ShadyportBike::AdvanceBike(1.f/hz,1,float(-sign),false,v,r,s,bike,m,{});
                ++swaps;
            }
            CHECK(float(swaps)/hz<=(i==6 ? .23f : .20f));
        }
        constexpr float maxima[]={130,65,75,90,110,120,130,150};
        for (int i=0;i<8;++i)
        {
            const auto car=FleetProfile(VehicleClass(i<6 ? i : 0),i);
            Motion m;
            float v=0,r=0,s=0;
            constexpr float toMax[]={9.14f,4.72f,7.18f,8.30f,7.77f,8.33f,8.34f,8.94f};
            constexpr float to100[]={5.05f,0,0,0,6.06f,5.59f,4.67f,3.59f};
            int first80=0,firstMax=0,first100=0;
            for (int j=1;j<=20*hz;++j)
            {
                Advance(1.f/hz,1,0,false,v,r,s,car,m);
                if (!first80 && v>=.8f*car.ForwardSpeed) first80=j;
                if (!first100 && v*.036f>=100.f) first100=j;
                if (!firstMax && v>=car.ForwardSpeed-.02f) firstMax=j;
            }
            CHECK(Abs(float(firstMax)/hz-toMax[i])<.08f);
            CHECK(Abs(float(first100)/hz-to100[i])<.08f);
            CHECK(first80>0 && (maxima[i]<110 || firstMax-first80>3*hz));
            CHECK(Abs(v*.036f-maxima[i])<.1f);
            if (maxima[i]<140) continue;
            for (int gas=0;gas<=1;++gas)
            {
                m={}; v=car.ForwardSpeed; r=s=0;
                float y=0;
                for (int j=0;j<4*hz && y*sign<90;++j)
                    y+=Advance(1.f/hz,float(gas),float(sign),true,v,r,s,car,m);
                CHECK(y*sign>=90 && v>0 && v<car.ForwardSpeed*.5f);
            }
        }
    }
    // S from a common speed and from each vehicle's limit, with both steering signs.
    for (int i=0;i<10;++i)
    for (int hz=30;hz<=240;hz*=2)
    {
        using namespace ShadyportDriving;
        constexpr float at60[]={8.2f,10.4f,11.7f,13.1f,9.2f,9.f,8.1f,7.4f,11.2f,11.8f};
        constexpr float atMax[]={38.5f,12.2f,18.3f,29.4f,30.8f,36.f,38.f,46.2f,56.9f,36.1f};
        const auto tune=FleetProfile(VehicleClass(i<6 ? i : i<8 ? 0 : i-2),i);
        for (int test=0;test<4;++test)
        {
            Motion motion;
            float v=test ? tune.ForwardSpeed : 60/.036f,r=0,s=0,distance=0;
            const float turn=test<2 ? 0.f : test==2 ? -1.f : 1.f;
            const auto brake=[&](bool hold)
            {
                if (tune.SingleTrack) ShadyportBike::AdvanceBike(1.f/hz,-1,turn,hold,v,r,s,tune,motion,{});
                else Advance(1.f/hz,-1,turn,hold,v,r,s,tune,motion);
            };
            for (int j=0;j<5*hz && v>0;++j)
            {
                const float before=v;
                brake(false);
                CHECK(v>=0 && v<before && !motion.Lean);
                distance+=(before+v)*.005f/hz;
            }
            CHECK(v==0);
            if (!turn) CHECK(Abs(distance-(test ? atMax[i] : at60[i]))<.15f);
            else CHECK(distance>atMax[i] && distance<1.22f*atMax[i]);
            brake(true);
            CHECK(v==0);
            brake(false);
            CHECK(v<0);
        }
    }
    // Production garage order includes two GT bodies and the Lambo.
    for (int variant=0;variant<8;++variant)
    for (int hz=30;hz<=240;hz*=2)
    for (int sign=-1;sign<=1;sign+=2)
    {
        using namespace ShadyportDriving;
        const auto type=VehicleClass(variant<6 ? variant : 0);
        const auto car=FleetProfile(type,variant);
        CHECK(car.SmoothDrift && car.Brake==Profile(type).Brake);
        Motion motion;
        float speed=75/.036f,rack=0,slip=0,yaw=0;
        for (int i=0;i<hz;++i)
            Advance(1.f/hz,1,float(sign),true,speed,rack,slip,car,motion);
        const bool strong=variant==0 || variant==4 || variant==6;
        CHECK(-sign*slip>(strong ? 32 : 23) && -sign*slip<(strong ? 38 : 33) && speed*.036f>68 && speed*.036f<73);
        for (int i=0;i<hz;++i)
        {
            Advance(1.f/hz,1,float(-sign),true,speed,rack,slip,car,motion);
            if (i<hz/3) CHECK(sign*slip<0);
        }
        CHECK(sign*slip>5);
        for (int i=0;i<2*hz;++i)
        {
            yaw+=Advance(1.f/hz,1,0,false,speed,rack,slip,car,motion);
            CHECK(Abs(yaw)<7);
        }
        CHECK(Abs(slip)<1);
        for (int i=0;i<5*hz;++i)
            Advance(1.f/hz,-1,float(sign),false,speed,rack,slip,car,motion);
        CHECK(speed<0 && !motion.Lean);
    }
    // Fleet trial: softer onset and reversal, with each model's original speed envelope.
    for (int model=0;model<int(ShadyportDriving::VehicleClass::Count);++model)
    for (int direction=-1;direction<=1;direction+=2)
    for (int hz=30;hz<=240;hz*=2)
    {
        using namespace ShadyportDriving;
        const auto tune=PreviewProfile(VehicleClass(model));
        auto reference=tune;
        reference.SmoothDrift=false;
        Motion motion,prior;
        float speed=75/.036f,rack=0,slip=0,yaw=0,oldSpeed=speed,oldRack=0,oldSlip=0;
        for (int i=1;i<=4*hz;++i)
        {
            yaw+=Advance(1.f/hz,1,float(direction),true,speed,rack,slip,tune,motion);
            Advance(1.f/hz,1,float(direction),true,oldSpeed,oldRack,oldSlip,reference,prior);
            CHECK(Abs(speed-oldSpeed)*.036f<.6f);
            if (i==hz/5) CHECK(yaw*direction>1 && yaw*direction<7);
            if (i>=hz) CHECK(Abs(slip)>30 && Abs(slip)<37);
            if (i==hz*3/2)
            {
                auto copy=motion;
                float v=speed,r=rack,s=slip;
                for (int j=0;j<hz;++j)
                {
                    Advance(1.f/hz,1,float(-direction),true,v,r,s,tune,copy);
                    CHECK(Abs(copy.Spin)<=tune.DriftYawLimit+.01f && tune.DriftYawLimit<2.4f);
                }
                CHECK(s*direction>18);
            }
        }
    }
    // Releasing the handbrake: no steering snap, even at high speed.
    for (int model=0;model<int(ShadyportDriving::VehicleClass::Count);++model)
    for (int hz=30;hz<=240;hz*=2)
    for (int sign=-1;sign<=1;sign+=2)
    for (int kmh=75;kmh<=150;kmh+=75)
    for (int input=-1;input<=1;++input)
    {
        using namespace ShadyportDriving;
        const auto tune=PreviewProfile(VehicleClass(model));
        Motion motion;
        float speed=kmh/.036f,rack=0,slip=0,yaw=0;
        for (int i=0;i<2*hz;++i)
            Advance(1.f/hz,1,float(sign),true,speed,rack,slip,tune,motion);
        CHECK(slip*sign<-30.f);
        for (int i=0;i<2*hz;++i)
        {
            yaw+=Advance(1.f/hz,1,float(input),false,speed,rack,slip,tune,motion);
            if (!input) CHECK(Abs(yaw)<10.f && yaw*sign>-2.f);
            if (input && i>=hz/2) CHECK(yaw*input>0.f);
            if (!input && i>=3*hz/2) CHECK(Abs(slip)<5.f);
        }
    }
    // S must pass through rest before reversing. Test both pedal-only and
    // overlapping handbrake input, including a change of steering direction.
    for (int model=0;model<int(ShadyportDriving::VehicleClass::Count);++model)
    for (int hz=30;hz<=240;hz*=2)
    for (int hand=0;hand<=1;++hand)
    {
        using namespace ShadyportDriving;
        const auto tune=PreviewProfile(VehicleClass(model));
        Motion motion;
        float speed=65/.036f,rack=0,slip=0;
        bool rested=false;
        for (int i=0;i<4*hz;++i)
        {
            const float before=speed;
            Advance(1.f/hz,-1,i<hz ? 1.f : -1.f,hand!=0,speed,rack,slip,tune,motion);
            CHECK(Abs(slip)<1 && !motion.Lean);
            if (!rested) CHECK(speed>=0 && speed<=before+.01f);
            rested=rested || speed==0;
        }
        CHECK(rested && (hand ? speed==0 : speed<0));
        motion={}; speed=65/.036f; rack=slip=0;
        float heading=0;
        for (int i=0;i<hz;++i)
        {
            heading+=Advance(1.f/hz,1,1,true,speed,rack,slip,tune,motion);
            if (i<hz/5) CHECK(heading<13);
        }
        CHECK(slip<-25);
        for (int i=0;i<hz;++i)
        {
            Advance(1.f/hz,1,-1,true,speed,rack,slip,tune,motion);
            CHECK(Abs(motion.Spin)<3.f); // Below 172 deg/s throughout the reversal at this entry speed.
        }
        CHECK(slip>20);
        for (int i=0;i<hz/2;++i)
        {
            const float before=Abs(slip);
            Advance(1.f/hz,-1,1,false,speed,rack,slip,tune,motion);
            CHECK(Abs(slip)<=before+.01f);
        }
        CHECK(Abs(slip)<2);
    }
    // Separate powered drift, closed-throttle handbrake and ordinary steering.
    for (int hz=30;hz<=240;hz*=2)
    for (int sign=-1;sign<=1;sign+=2)
    for (int id=0;id<8;++id)
    {
        using namespace ShadyportDriving;
        if (id>0 && id<4) continue;
        const auto car=FleetProfile(VehicleClass(id<6 ? id : 0),id);
        for (int mode=0;mode<3;++mode)
        {
            Motion m;
            float speed=95/.036f,rack=0,slip=0,yaw=0,peak=0;
            for (int i=0;i<hz;++i)
            {
                const int steer=id==5 && mode==0 && i>=hz/3 ? -sign : sign;
                yaw+=Advance(1.f/hz,mode==2 ? 0.f : 1.f,float(steer),mode>0,speed,rack,slip,car,m);
                if (Abs(slip)>peak) peak=Abs(slip);
                if (mode==1 && i+1==hz*2/5 && (id==0 || id==4 || id==6)) CHECK(-sign*slip>12);
            }
            if (id==0 || id==6)
            {
                if (!mode) CHECK(peak<17 && speed*.036f>85);
                if (mode==2) CHECK(peak>30 && peak<40 && speed>=0);
            }
            if (id==4 && mode==2) CHECK(peak>34 && peak<39);
            if (id==4 && !mode) CHECK(sign*(yaw+slip)>28 && sign*(yaw+slip)<32);
            if (id==5 && !mode) CHECK(peak<14);
            if (id==7 && !mode) CHECK(sign*(yaw+slip)>36);
        }
    }
    // Measure the path, not just chassis yaw. Brake in a straight line first,
    // then use identical throttle and full steering for one second.
    for (int id=0;id<8;++id)
    for (int hz=30;hz<=240;hz*=2)
    for (int sign=-1;sign<=1;sign+=2)
    {
        using namespace ShadyportDriving;
        const auto car=FleetProfile(VehicleClass(id<6 ? id : 0),id);
        float radius[2]={};
        for (int brake=0;brake<2;++brake)
        {
            Motion motion;
            float speed=car.ForwardSpeed,rack=0,slip=0,yaw=0,distance=0,peakSlip=0;
            for (int i=0;brake && i<4*hz && speed*.036f>55;++i)
                Advance(1.f/hz,-1,0,false,speed,rack,slip,car,motion);
            if (brake) CHECK(speed*.036f<=55 && speed*.036f>49);
            for (int i=0;i<hz;++i)
            {
                yaw+=Advance(1.f/hz,1,float(sign),false,speed,rack,slip,car,motion);
                distance+=speed*.01f/hz;
                if (Abs(slip)>peakSlip) peakSlip=Abs(slip);
            }
            if (!brake) CHECK(peakSlip>(id==1 ? 14.f : 20.f) && peakSlip<65.f);
            const float arc=sign*(yaw+slip)*Degree;
            CHECK(arc>0 && speed>0);
            radius[brake]=distance/arc;
        }
        CHECK(radius[0]>2*radius[1] && radius[1]<21);
        if (id==0) CHECK(radius[0]>90 && radius[1]<15);
    }
    // Garage GT, healthy tyres, throttle held and no handbrake.
    for (int hz=30;hz<=240;hz*=2)
    for (int sign=-1;sign<=1;sign+=2)
    for (int scenario=0;scenario<3;++scenario)
    {
        using namespace ShadyportDriving;
        const auto gt=FleetProfile(VehicleClass::Supercar,0);
        float speed=(scenario==0 ? 60.f : 130.f)/.036f,rack=0,slip=0,peak=0;
        Motion motion;
        for (int i=0;i<hz;++i)
        {
            Advance(1.f/hz,1,sign*(scenario==1 ? .3f : 1.f),false,speed,rack,slip,gt,motion);
            if (Abs(slip)>peak) peak=Abs(slip);
        }
        CHECK(scenario==2 ? peak>32 && peak<45 && sign*slip<0 : peak<10);
        if (scenario==2) continue;
        for (int i=0;i<hz;++i) Advance(1.f/hz,1,0,false,speed,rack,slip,gt,motion);
        CHECK(speed>0 && Abs(slip)<2);
    }
    // Same corner entry. Wait for a human reaction, then catch the slide,
    // lift off, or stay on the throttle without correcting.
    for (int hz=30;hz<=240;hz*=2)
    for (int sign=-1;sign<=1;sign+=2)
    for (int action=0;action<4;++action)
    {
        using namespace ShadyportDriving;
        const auto gt=FleetProfile(VehicleClass::Supercar,0);
        float speed=gt.ForwardSpeed,rack=0,slip=0;
        Motion motion;
        for (int i=0;i<hz && sign*slip>-21;++i)
            Advance(1.f/hz,1,float(sign),false,speed,rack,slip,gt,motion);
        CHECK(sign*slip<=-21);
        bool correcting=action==1 || action==3;
        int releaseDelay=action==3 ? hz/15 : 0;
        for (int i=0;i<hz*6/5;++i)
        {
            if (i==hz/5) CHECK(sign*slip<-20);
            if (correcting && sign*slip>-6 && releaseDelay--<=0) correcting=false;
            Advance(1.f/hz,action==2 ? 0.f : 1.f,correcting && i>=hz/5 ? -float(sign) : 0.f,
                false,speed,rack,slip,gt,motion);
            if (i==hz*4/5 && action==0) CHECK(sign*slip<-30);
        }
        if (action==1 || action==3) CHECK(speed*.036f>95 && Abs(slip)<2);
        if (action==2) CHECK(speed*.036f<90 && Abs(slip)<3);
    }
    // Arcade driving, every model at the frame rates the server can run.
    for (int model=0;model<int(ShadyportDriving::VehicleClass::Count);++model)
    for (int hz=30;hz<=240;hz*=2)
    {
        using namespace ShadyportDriving;
        const auto tune=Profile(VehicleClass(model));
        const float dt=1.f/hz;
        float speed=0,rack=0,slip=0,heading=0;
        Motion motion;
        const auto Reset=[&](float v) { speed=v; rack=slip=heading=0; motion={}; };
        const auto Run=[&](float seconds,float throttle,float steering,bool handbrake) {
            for (int i=0;i<int(seconds*hz+.5f);++i)
                heading+=Advance(dt,throttle,steering,handbrake,speed,rack,slip,tune,motion);
        };
        // Every garage model has a distinct launch and speed ceiling.
        constexpr float tops[]={0,75,85,100,125,132,135,105}, to60[]={0,3.8f,5.f,3.3f,2.3f,2.6f,2.28f,3.01f};
        constexpr float to100[]={0,0,0,7.5f,4.8f,5.2f,4.87f,7.51f};
        static_assert(sizeof(tops)/sizeof(float)==int(VehicleClass::Count));
        float first60=0,first100=0;
        for (int n=1;n<=40*hz;++n)
        {
            Run(dt,1,0,false);
            if (!first60 && speed*.036f>=60) first60=n*dt;
            if (!first100 && speed*.036f>=99.999f) first100=n*dt;
        }
        CHECK(!slip && !heading);
        if (model==0) CHECK(speed>tune.ForwardSpeed*.93f && speed<=tune.ForwardSpeed);
        else
        {
            CHECK(Abs(speed*.036f-tops[model])<.02f);
            CHECK(Abs(first60-to60[model])<.05f && Abs(first100-to100[model])<.05f);
        }
        // Holding reverse brakes to a stop and then backs up without another key press.
        Reset(100/.036f);
        Run(2.7f,-1,0,false);
        CHECK(speed<=0);
        Run(12,-1,0,false);
        CHECK(speed<-tune.ReverseSpeed*.9f && speed>=-tune.ReverseSpeed);
        Run(.5f,-1,1,false);
        CHECK(heading<0);
        // A full bend under power at 60 km/h is sharp, keeps its pace and never spins.
        for (int side=-1;side<=1;side+=2)
        {
            Reset(60/.036f);
            float wide=0;
            for (int i=0;i<hz;++i)
            {
                Run(dt,1,float(side),false);
                if (Abs(slip)>wide) wide=Abs(slip);
            }
            CHECK(heading*side>58 && heading*side<100 && speed>55/.036f && wide<12);
            // Straighten up as soon as the key is released.
            Run(.8f,1,0,false);
            CHECK(Abs(slip)<2.5f && Abs(rack)<.15f);
        }
        // Base profiles without the garage tyre model retain their original stability.
        for (int side=-1;side<=1;side+=2)
        {
            Reset(150/.036f);
            for (int i=0;i<2*hz;++i)
            {
                Run(dt,1,float(side),false);
                CHECK(speed>0 && Abs(slip)<27);
            }
            CHECK(heading*side>25);
        }
        // A short slide stays controllable, but holding the handbrake eventually stops the car.
        for (int side=-1;side<=1;side+=2)
        for (int kmh=40;kmh<=100;kmh+=20)
        {
            Reset(kmh/.036f);
            Run(.7f,1,float(side),true);
            CHECK(slip*side<-24 && slip*side>-46 && speed>(kmh-5)/.036f);
            const float entrySpeed=speed;
            Run(1.3f,1,float(side),true);
            CHECK((model==int(VehicleClass::Compact) ? slip*side<-29 && slip*side>-35 : slip*side<-38 && slip*side>-46) && speed>25/.036f && speed<entrySpeed && heading*side>90);
            for (int i=0;i<8*hz;++i)
            {
                const float before=speed;
                Run(dt,1,float(side),true);
                CHECK(speed>=0 && speed<=before+.01f);
            }
            CHECK(!speed && !slip && !rack);
            Run(1,1,0,false);
            CHECK(speed>0 && motion.Scrub==0);
            // Opposite lock swings the car over to the other side.
            Reset(kmh/.036f);
            Run(.8f,1,float(side),true);
            const float carried=motion.Scrub;
            Run(kmh==40 ? 1.4f : 1.2f,1,float(-side),true);
            CHECK(motion.Scrub>carried);
            CHECK(slip*side>25);
            Run(1.f,1,0,false);
            const float alignedSpeed=speed;
            Run(.5f,1,0,false);
            CHECK(motion.Scrub==0 && (speed>alignedSpeed || (speed==alignedSpeed && speed==tune.ForwardSpeed)));
            CHECK(Abs(slip)<2 && speed>1200);
        }
        // Without throttle the locked rear axle turns the car and stops it.
        Reset(60/.036f);
        Run(4,0,1,true);
        CHECK(!speed && !slip && !rack && heading>55 && heading<150);
        Reset(60/.036f);
        Run(4,0,0,true);
        CHECK(!speed && !heading);
        // A standing handbrake holds the car against the throttle.
        Run(2,1,1,true);
        CHECK(!speed && !slip);
    }
    for (float radius=28;radius<64;radius+=3)
    {
        using namespace ShadyportTyres;
        const float rim=radius*.6f;
        CHECK(!Sink(State::Sound,radius,rim) && ShadyportDriving::Abs(Sink(State::Rim,radius,rim)-(radius-rim))<.001f);
    }
    // Gunfire wears each tyre on its own, until it bursts and only the rim is left.
    for (int armoured=0;armoured<2;++armoured)
    for (int wheel=0;wheel<ShadyportTyres::MaxWheels;++wheel)
    {
        using namespace ShadyportTyres;
        const bool tough=armoured!=0;
        unsigned hits=0;
        for (int shot=1;shot<=40;++shot)
        {
            hits=Hit(hits,wheel,tough);
            const State expected=shot<(tough ? 12 : 4) ? State::Sound : State::Rim;
            CHECK(At(hits,wheel,tough)==expected);
            for (int other=0;other<MaxWheels;++other)
                CHECK(other==wheel || (!Count(hits,other) && At(hits,other,tough)==State::Sound));
        }
        CHECK(Hit(hits,-1,tough)==hits && Hit(hits,MaxWheels,tough)==hits);
    }
    // Bare rims pull towards their own side and slow the car, but it can always be driven.
    for (int model=0;model<int(ShadyportDriving::VehicleClass::Count);++model)
    for (int hz=30;hz<=240;hz*=2)
    {
        using namespace ShadyportDriving;
        const auto tune=Profile(VehicleClass(model));
        const float dt=1.f/hz;
        float speed=0,rack=0,slip=0,heading=0;
        Motion motion;
        const auto Run=[&](float start,float seconds,float throttle,float steering,bool handbrake,Flats flats) {
            if (start>=0) { speed=start/.036f; rack=slip=heading=0; motion={}; }
            for (int i=0;i<int(seconds*hz+.5f);++i)
                heading+=Advance(dt,throttle,steering,handbrake,speed,rack,slip,tune,motion,flats);
        };
        Run(0,3,1,0,false,{});
        const float cleanLaunch=speed;
        Run(0,40,1,0,false,{});
        const float top=speed;
        Run(60,1,1,1,false,{});
        const float tail=slip;
        const float loss=ShadyportTyres::Loss(ShadyportTyres::State::Rim);
        // Left front, right front, left rear, right rear. Hands off the wheel.
        const Flats one[]={{loss,0,0,0},{0,loss,0,0},{0,0,loss,0},{0,0,0,loss}};
        if (!tune.SingleTrack)
        {
            float pull[4]={};
            for (int wheel=0;wheel<4;++wheel)
            {
                const float side=wheel%2 ? 1.f : -1.f;
                Run(60,1,.4f,0,false,one[wheel]);
                pull[wheel]=heading*side;
                CHECK(pull[wheel]>2.5f && pull[wheel]<11 && Abs(slip)<3);
                // A light touch of opposite steering is enough to go the other way.
                Run(60,1,.4f,-side,false,one[wheel]);
                CHECK(heading*side<-35 && speed>45/.036f);
                // Reversing, the drag still turns the car around the flat corner.
                Run(-30,1,-1,0,false,one[wheel]);
                CHECK(heading*side<0);
            }
            CHECK(Abs(pull[0]-pull[1])<.01f && Abs(pull[2]-pull[3])<.01f && pull[0]>pull[2]);
        }
        // Flats on the rear axle let the tail step out further than on sound tyres.
        float widest=0;
        for (int side=-1;side<=1;side+=2)
        {
            Run(60,1,1,float(side),false,{0,0,loss,loss});
            widest=Abs(slip)>widest ? Abs(slip) : widest;
        }
        // The six wheeled car understeers here either way.
        CHECK((tail>0 || widest>Abs(tail)+.2f) && widest<60);
        Run(60,2,1,1,true,{0,0,loss,loss});
        CHECK(slip<(model==int(VehicleClass::Compact) ? -(tune.DriftAngle/Degree+1.f) : -42.5f));
        const Flats sets[]={one[1],one[3],{0,loss,0,loss},{0,0,loss,loss},{loss,loss,loss,loss}};
        float previous=top;
        // TyreFlats mirrors each motorcycle tyre onto both corners of its axle.
        const Flats bikeSets[]={{loss,loss,0,0},{0,0,loss,loss},{loss,loss,loss,loss}};
        const int setCount=tune.SingleTrack ? int(sizeof(bikeSets)/sizeof(Flats)) : int(sizeof(sets)/sizeof(Flats));
        for (int set=0;set<setCount;++set)
        {
            const auto& flats=tune.SingleTrack ? bikeSets[set] : sets[set];
            const bool all=flats.Front()==1 && flats.Rear()==1;
            Run(0,3,1,0,false,flats);
            CHECK(speed>cleanLaunch*.75f && speed<cleanLaunch);
            Run(-1,37,1,0,false,flats);
            CHECK(speed<top*.97f && speed>top*.5f && speed<=previous+60);
            if (all) CHECK(speed<top*.78f);
            previous=speed;
            for (int side=-1;side<=1;side+=2)
            {
                Run(60,1,1,float(side),false,flats);
                CHECK(heading*side>25 && Abs(slip)<70);
                Run(-1,1.5f,1,0,false,flats);
                CHECK(Abs(slip)<(all ? 15 : 5));
                // The approved slide keeps its angle.
                Run(60,2,1,float(side),true,flats);
                CHECK((model==int(VehicleClass::Compact) ? slip*side<-29 && slip*side>-35 : slip*side<-38 && slip*side>-46) && speed>34/.036f && speed<60/.036f && heading*side>90);
            }
            Run(60,6,-1,0,false,flats);
            CHECK(speed<0);
            Run(60,6,0,0,true,flats);
            CHECK(!speed && !slip);
        }
        // On four flats the car slides by itself, without ever turning round,
        // and a player who corrects the heading keeps it on the road.
        for (int held=0;held<2;++held)
        {
            Run(80,0,1,0,false,{});
            float most=0,away=0;
            for (int i=0;i<10*hz;++i)
            {
                const float steer=!held || Abs(heading)<4 ? 0.f : heading>0 ? -1.f : 1.f;
                Run(-1,dt,1,steer,false,{loss,loss,loss,loss});
                most=Abs(slip)>most ? Abs(slip) : most;
                away=Abs(heading)>away ? Abs(heading) : away;
            }
            CHECK(most>(held ? 4 : 7) && most<45);
            if (held) CHECK(away<8);
        }
    }
    // Scaled head volume, finite segment, independent of movement collision.
    for (int Metres=5;Metres<=195;Metres+=5)
    {
        const double X=Metres*100./11.5;
        const double Travel=20000./11.5;
        const double Entry=ShadyportRules::SegmentEllipsoid(-X,0,0,Travel,0,0);
        CHECK(Entry>=0. && Entry<=1.);
        CHECK(Entry*Travel>X-1.00001 && Entry*Travel<X-.99999);
        CHECK(ShadyportRules::SegmentEllipsoid(-X,1.01,0,Travel,0,0)<0.);
        CHECK(ShadyportRules::SegmentEllipsoid(-X,0,0,X-2.,0,0)<0.);
        CHECK(ShadyportRules::SegmentEllipsoid(-X,0,-X,Travel,0,Travel)>0.);
    }
    CHECK(ShadyportRules::SegmentEllipsoid(0,0,0,0,0,0)==0.);
    CHECK(ShadyportRules::SegmentEllipsoid(2,0,0,0,0,0)<0.);
    CHECK(ShadyportRules::SegmentCapsule(-3,0,0,6,0,0,-1,1)>0.);
    CHECK(ShadyportRules::SegmentCapsule(-3,0,2.1,6,0,0,-1,1)<0.);
    {
        ShadyportPlayTime::FCounter Clock;
        // A departure before the first checkpoint keeps both whole and partial milliseconds.
        Clock.Accumulate(.0005);
        Clock.Accumulate(2.);
        CHECK(!Clock.CheckpointDue() && Clock.Pending()==2000);
        Clock.Commit(2000);
        Clock.Accumulate(.0625);
        CHECK(Clock.Pending()==63);
        Clock.Accumulate(-1.);
        Clock.Accumulate(60.);
        CHECK(Clock.Pending()==63);
        for (int Frame=0;Frame<1920;++Frame) Clock.Accumulate(1./64.);
        CHECK(Clock.CheckpointDue() && Clock.Pending()==30063);
        Clock.Accumulate(.125); // An unsuccessful checkpoint leaves the previous time pending.
        CHECK(Clock.CheckpointDue() && Clock.Pending()==30188);
        Clock.Commit(30188);
        CHECK(!Clock.CheckpointDue() && Clock.Pending()==0);
    }
    {
        using namespace ShadyportTrade;
        Kit K;
        CHECK(K.Check() && K.Capacity()==2 && K.Used()==0);
        CHECK(Order(K,Duffel1,0)==Poor && K.Credits==0 && !K.Has(Duffel1));
        K.Credits=1200;
        CHECK(Order(K,Duffel1,2)==Ok && K.Capacity()==4 && K.Credits==0);
        CHECK(Order(K,Duffel1,2)==Ok && K.Credits==0);
        CHECK(Order(K,Duffel1,3,true)==Full && K.Pack==Duffel1);
        CHECK(Order(K,Duffel1,2,true)==Ok && K.Pack==0 && K.Has(Duffel1));
        CHECK(Order(K,Duffel1,0)==Ok && K.Pack==Duffel1);
        CHECK(Order(K,-1,0)==Invalid && Order(K,Count,0)==Invalid);
        K.Credits=100000;
        CHECK(Order(K,Duffel4,0)==Ok && K.Capacity()==8);
        CHECK(Order(K,RepairKit,0)==Ok && K.Used()==3);
        CHECK(Order(K,RepairKit,0)==Ok && Order(K,RepairKit,0)==Ok && K.Used()==3); // Three repair kits share one stack.
        CHECK(Order(K,RepairKit,0)==Ok && K.Used()==6);
        CHECK(Order(K,Duffel5,0)==Ok && K.Used()==4 && K.Capacity()==5);
        const int Before=K.Credits;
        CHECK(Order(K,Duffel1,0)==Full && K.Pack==Duffel5 && K.Credits==Before);
        CHECK(Order(K,Harbor,0)==Ok && K.Capacity()==5);
        CHECK(Order(K,RetiredRadio,0)==Invalid && Order(K,RetiredCompass,0)==Invalid);
        CHECK(Order(K,RetiredCanteen,0)==Invalid && Order(K,RetiredTin,0)==Invalid);
        CHECK(Order(K,Harbor,0,true)==Ok && !K.Vest);
        CHECK(Order(K,RepairKit,1,true)==Ok && K.Used()==1);
        const int Held=K.Credits;
        CHECK(Order(K,RepairKit,0)==Ok && K.Credits==Held);
        CHECK(CanContinueUse(RepairKit,true,0.) && !CanContinueUse(RepairKit,true,1.) && !CanContinueUse(RepairKit,false,0.));
        for (int Id=RepairKit+1;Id<Count;++Id)
        {
            if (!Valid(Id)) { CHECK(!CanContinueUse(Id,true,0.) && !Price[Id]); continue; }
            CHECK(CanContinueUse(Id,false,950.));
            CHECK(CanContinueUse(Id,true,1200.));
        }
        CHECK(!CanContinueUse(Harbor,true,10.) && !CanContinueUse(Lookout,false,0.));
        CHECK(CanContinueUse(Lookout,true,560.) && !CanContinueUse(Riverside,true,600.));
        CHECK(!Walk(Harbor) && !Walk(Pills) && Walk(Lookout) && Walk(Riverside));
        CHECK(!Valid(RetiredVest) && !Wear(RetiredVest) && Order(K,RetiredVest,0)==Invalid);
        Kit Legacy;
        Legacy.Owned=1<<RetiredVest;
        Legacy.Vest=RetiredVest;
        Legacy.Carry=3*Unit(Syringe);
        CHECK(!Legacy.Check());
        UpgradeVest(Legacy);
        CHECK(Legacy.Check() && Legacy.Vest==Harbor && Legacy.Owned==(1<<Harbor));
        CHECK(Legacy.Carry==2*Unit(Syringe) && Legacy.Reserve==Unit(Syringe));
        // Accounts saved before the radio, compass, canteen and sardines left the game load with a refund.
        Kit Retiring;
        Retiring.Credits=10;
        Retiring.Carry=Unit(RetiredRadio)+2*Unit(RetiredTin)+Unit(Pills);
        Retiring.Reserve=Unit(RetiredCompass)+3*Unit(RetiredCanteen);
        CHECK(!Retiring.Check());
        DropRetired(Retiring);
        CHECK(Retiring.Check() && Retiring.Carry==Unit(Pills) && !Retiring.Reserve);
        CHECK(Retiring.Credits==10+2700+2*125+12000+3*50);
        Kit PlateStock;
        PlateStock.Owned=1<<Duffel1;
        PlateStock.Pack=Duffel1;
        CHECK(Stack(Plate)==5 && Stack(MedicKit)==3 && Stack(RepairKit)==3 && Stack(Cocaine)==10 && Stack(Syringe)==1 && Stack(Pills)==6);
        // Five plates fill one space and the sixth opens another. Three goods leave room for a single stack.
        PlateStock.Credits=6*Price[Plate];
        for (int I=0;I<5;++I) CHECK(Order(PlateStock,Plate,3)==Ok && PlateStock.Used()==1);
        CHECK(Order(PlateStock,Plate,3)==Full && PlateStock.Credits==Price[Plate]);
        CHECK(Order(PlateStock,Plate,0)==Ok && PlateStock.Used()==2 && PlateStock.Check());
        // Syringes never share a space.
        Kit Doses;
        Doses.Credits=3*Price[Syringe];
        CHECK(Order(Doses,Syringe,0)==Ok && Order(Doses,Syringe,0)==Ok && Doses.Used()==2 && Order(Doses,Syringe,0)==Full);
        // A full cocaine stack is also the most a player can carry.
        Kit Bags;
        Bags.Credits=11*Price[Cocaine];
        for (int I=0;I<10;++I) CHECK(Order(Bags,Cocaine,0)==Ok);
        CHECK(Bags.Used()==1 && Amount(Bags.Carry,Cocaine)==10 && Order(Bags,Cocaine,0)==Full && Bags.Check());
        CHECK(Order(PlateStock,Harbor,0)==Poor);
        PlateStock.Credits=Price[Harbor]+Price[Plate];
        CHECK(Order(PlateStock,Harbor,2)==Ok && Order(PlateStock,Plate,2)==Ok);
        CHECK(Order(PlateStock,Harbor,3,true)==Full && PlateStock.Vest==Harbor);
        PlateStock.Reserve=Unit(Plate);
        CHECK(PlateStock.Check() && Amount(PlateStock.Reserve,Plate)==1);
        PlateStock.Carry|=uint64_t(1)<<StockBits;
        CHECK(!PlateStock.Check());
        const Goods Sale{1,1};
        CHECK(Sale.Load()==3 && Sale.Value()==1400);
        K.Pack=6;
        CHECK(!K.Check());
        K.Pack=Duffel2;
        CHECK(!K.Check());
        for (int Id=Duffel1;Id<Count;++Id)
        {
            Kit Sample;
            if (!Valid(Id)) { CHECK(Order(Sample,Id,0)==Invalid); continue; }
            Sample.Credits=Price[Duffel4]+Price[Id]-1;
            CHECK(Order(Sample,Duffel4,0)==Ok);
            if (Id==Duffel4) continue;
            CHECK(Order(Sample,Id,0)==Poor && Sample.Credits==Price[Id]-1);
            ++Sample.Credits;
            CHECK(Order(Sample,Id,0)==Ok && !Sample.Credits && Sample.Check());
            CHECK(Order(Sample,Id,0,true)==Ok && Sample.Check());
            CHECK(Order(Sample,Id,0)==Ok && !Sample.Credits && Sample.Check());
        }
        Kit Packed;
        Packed.Credits=200000;
        CHECK(Order(Packed,Duffel4,0)==Ok && Order(Packed,Harbor,0)==Ok);
        for (int J=0;J<10;++J) CHECK(Order(Packed,Pills,0)==Ok);
        CHECK(Packed.Used()==2);
        const int Saved=Packed.Credits;
        CHECK(Order(Packed,Pills,0)==Full && Packed.Credits==Saved);
        CHECK(Order(Packed,Shift,7)==Full && !Packed.Has(Shift) && Packed.Vest==Harbor);
        CHECK(Order(Packed,Duffel3,7)==Full && !Packed.Has(Duffel3) && Packed.Pack==Duffel4);
        CHECK(Packed.Credits==Saved && Packed.Check());
    }
    ShadyportRules::CaseState city;
    CHECK(city.Pickup(7,0));
    CHECK(!city.Pickup(8,0));
    CHECK(city.Drop(7) && city.Pickup(8,2));
    const int rates[]={64,120,240};
    using ShadyportDriving::AgainstWall;
    {
        using namespace ShadyportDriving;
        const auto gt=Profile(VehicleClass::Supercar);
        CHECK(!gt.CollisionUnits(450) && gt.CollisionUnits(2950)==10*DamageScale);
        CHECK(gt.CollisionUnits(100.f/.036f,gt.Mass)==7800);
        const auto glass=AgainstPane(-2100.f),stone=AgainstWall(-2100.f);
        CHECK(glass.Closing==stone.Closing && glass.Rebound<stone.Rebound && glass.Grip>stone.Grip);
        CHECK(gt.CollisionUnits(glass.Closing*.62f)<gt.CollisionUnits(stone.Closing));
        CHECK(!CanIgnite(false,6000.f) && !CanIgnite(true,4399.f) && CanIgnite(true,4400.f));
        CHECK(Power(100)==1 && Power(45)<1 && Power(21)>.78f && Power(20)==0 && Power(0)==0);
        CHECK(Dent(Dent(0,0,45),3,55)==0x3700002du && Dent(0x3700002du,0,80)==0x37000064u);
        // A direct blow and several lower-speed blows to another panel accumulate independently.
        int hp=100-gt.CollisionUnits(2950)/DamageScale;
        unsigned dents=Dent(0,0,100-hp);
        int remainder=0;
        for (int i=0;i<14;++i)
        {
            remainder+=gt.CollisionUnits(60.f/.036f);
            const int cost=remainder/DamageScale;
            remainder%=DamageScale;
            hp-=cost;
            dents=Dent(dents,3,cost);
        }
        CHECK(hp==10 && dents==0x5000000au && !CanIgnite(false,2950.f));
        CHECK(Power(hp)==0 && Power(100)==1 && Dent(0,2,gt.CollisionUnits(450)/DamageScale)==0);
        CHECK(Exchange(-1)==0 && Exchange(0)==0);
        const auto centre=NormalImpulse(2100.f,0,0);
        const auto nose=NormalImpulse(2100.f,0,145.f);
        CHECK(centre==Exchange(2100.f) && nose<centre && nose>0);
        CHECK(nose==NormalImpulse(2100.f,0,-145.f));
        CHECK(SpinDegrees(-145.f*nose)<0 && SpinDegrees(145.f*nose)>0);
        CHECK(SpinDegrees(0)==0 && NormalImpulse(-5,0,120)==0);
        // Equal masses. Check rebound at the struck point, including rotational
        // energy, rather than only testing the velocity of the centres.
        for (int loc=-210;loc<=210;loc+=15)
        {
            const float distance=float(loc);
            const float impulse=NormalImpulse(2100.f,0,distance);
            constexpr float Inertia=1.f/Body{}.InvInertia();
            const float omega=-distance*impulse/Inertia;
            const float forward=2100.f-impulse;
            const float approach=forward-(impulse-omega*distance);
            CHECK(Abs(approach+2100.f*.13f)<.01f);
            CHECK(forward*forward+impulse*impulse+Inertia*omega*omega<2100.f*2100.f);
            const float front=impulse-165.f*omega,rear=impulse+165.f*omega;
            CHECK(loc==0 ? front==rear : (front-rear)*loc>0);
        }
        const Body truck{392.f,149.f,2.95f};
        const Body compact{193.f,82.f,.73f};
        const float mixed=NormalImpulse(2100.f,0,0,compact,truck);
        const float compactAfter=2100.f-mixed*compact.InvMass();
        const float truckAfter=mixed*truck.InvMass();
        CHECK(compactAfter<truckAfter && Abs(compactAfter-truckAfter+2100.f*.13f)<.01f);
        CHECK(Abs(compactAfter*compact.Mass+truckAfter*truck.Mass-2100.f*compact.Mass)<.01f);
        auto folds=SideDent(0,true,165,25);
        CHECK(folds==(25ull<<40));
        folds=SideDent(folds,false,-165,20);
        folds=SideDent(folds,true,0,15);
        CHECK(folds==((25ull<<40)|(15ull<<32)|20ull));
        CHECK(SideDent(folds,false,-175,99)==((25ull<<40)|(15ull<<32)|100ull));
        const float j=Exchange(4500.f), a=2500.f-j, b=-2000.f+j;
        CHECK(a<b && Abs(a+b-500.f)<.01f && a*a+b*b<2500.f*2500.f+2000.f*2000.f);
        CHECK(ModuleAt(155,15,68)==Module::Motor && ModuleAt(-160,0,45)==Module::Reserve);
        CHECK(ModuleAt(155,-75,68)==Module::None && ModuleAt(0,0,80)==Module::None);
        CHECK(ModuleAt(155,0,110)==Module::None && ModuleAt(-160,0,10)==Module::None);
        hp=100;
        for (int count=1;count<=CriticalLimit;++count)
        {
            hp=Remaining(hp,count);
            CHECK((hp>DisabledAt)==(count<Cutoff));
            CHECK((hp==0)==(count==CriticalLimit));
            CHECK(Remaining(1,count)==(count<CriticalLimit ? 1 : 0));
        }
    }
    // Four 9.5 m approaches separated by a reset of pose and velocity, preserving damage.
    // Match the track's 120 Hz cap on the simulation step under slower frames.
    const int frameRates[]={10,30,60};
    for (const int hz : frameRates)
    {
        using namespace ShadyportDriving;
        int hp=100;
        unsigned dents=0;
        for (int hit=0;hit<4;++hit)
        {
            float speed=0, rack=0, slip=0, distance=0;
            Motion motion;
            for (int frame=0;frame<4*hz && distance<950.f;++frame)
            {
                for (float left=1.f/hz;left>0 && distance<950.f;)
                {
                    const float step=Cap(left,0.f,1.f/120);
                    left-=step;
                    Advance(step,Power(hp),0,false,speed,rack,slip,Profile(VehicleClass::Supercar),motion);
                    distance+=speed*step;
                }
            }
            CHECK(distance>=950.f && Abs(speed-1420.f)<40.f);
            const int cost=Profile(VehicleClass::Supercar).CollisionUnits(speed)/DamageScale;
            CHECK(cost==5 && !CanIgnite(false,speed));
            hp-=cost;
            dents=Dent(dents,hit%2==0 ? 0 : 3,cost);
        }
        CHECK(hp==80 && Power(hp)>0 && int((dents&255u)+(dents>>24))==100-hp);
    }
    {
        using namespace ShadyportDriving;
        const auto compact=Profile(VehicleClass::Compact), truck=Profile(VehicleClass::OffRoad);
        CHECK(compact.CollisionUnits(1800,truck.Mass)>truck.CollisionUnits(1800,compact.Mass));
        const auto bica=FleetProfile(VehicleClass::Compact,1), trovao=FleetProfile(VehicleClass::OffRoad,3);
        const int light=bica.CollisionUnits(100.f/.036f,trovao.Mass);
        const int heavy=trovao.CollisionUnits(100.f/.036f,bica.Mass);
        CHECK(light>=11950 && light<=12050 && heavy>=3450 && heavy<=3550);
        CHECK(trovao.CollisionUnits(160.f/.036f,bica.Mass)>heavy);
        CHECK(trovao.CollisionUnits(180.f/.036f,bica.Mass)==trovao.CollisionUnits(160.f/.036f,bica.Mass));
        CHECK(Profile(VehicleClass::SportSUV).Kilograms()==2100.f);
        const auto sport=Profile(VehicleClass::Supercar), van=Profile(VehicleClass::Van);
        CHECK(sport.DriveForce(0)>van.DriveForce(0) && sport.BrakeForce()>van.BrakeForce());
        CHECK(sport.Curve(.1f)==-sport.Curve(-.1f) && sport.Curve(sport.Peak*Degree)>sport.Curve(1.5f));
        for (int i=-90;i<=90;i+=5)
            CHECK(Abs(Sin(i*Degree)*Sin(i*Degree)+Cos(i*Degree)*Cos(i*Degree)-1.f)<1e-5f &&
                  Abs(Angle(Sin(i*Degree),Cos(i*Degree))-i*Degree)<2e-4f);
    }
    const auto frontal=AgainstWall(-2950.f);
    CHECK(frontal.Closing==2950.f && frontal.Rebound==275.f && frontal.Grip>.83f && frontal.Grip<.85f);
    const auto scrape=AgainstWall(-450.f);
    CHECK(scrape.Grip>.97f && scrape.Rebound>0.f && scrape.Rebound<35.f);
    CHECK(AgainstWall(-100.f).Rebound==0.f && AgainstWall(-100.f).Grip==1.f);
    CHECK(AgainstWall(980.f).Closing==0.f && AgainstWall(980.f).Rebound==0.f);
    for (int hz : rates)
    {
        float speed=0, rack=0, slip=0;
        speed=1700.f; slip=-55.f; rack=1.f;
        for (int i=0;i<hz;++i)
        {
            ShadyportDriving::CoastSideways(1.f/hz,speed,rack,slip);
            CHECK(!speed || slip==-55.f);
        }
        CHECK(!speed && !slip && !rack);
    }
    const float exitSpeeds[]={2000,-950};
    for (int hz : rates)
    for (float initial : exitSpeeds)
    {
        const float dt=1.f/hz;
        float speed=initial, rack=0, slip=0, distance=0;
        ShadyportDriving::Motion motion;
        for (int i=0;i<9*hz;++i)
        {
            const float previous=speed;
            ShadyportDriving::Advance(dt,0,0,false,speed,rack,slip,{},motion);
            CHECK(speed*initial>=0 && ShadyportDriving::Abs(speed)<=ShadyportDriving::Abs(previous));
            distance+=ShadyportDriving::Abs(speed)*dt;
            if (i==hz/4) CHECK(ShadyportDriving::Abs(speed)>ShadyportDriving::Abs(initial)*.7f && speed!=initial);
        }
        CHECK(!speed && distance>ShadyportDriving::Abs(initial)*.65f);
    }
    using namespace ShadyportRules;
    // 0.4 replay, local cm. Outside even the chassis (half width 107), moving sideways.
    const int dx=0, dy=120, dz=0;
    const bool legacyCatch=dx*dx+dy*dy+dz*dz<133*133;
    using namespace ShadyportCatch;
    auto cast=[](V a,V b,bool open=true,int id=0) {
        return Sweep(a,b,Bag,open ? .374607 : 1.,open ? .927184 : 0.,open,id);
    };
    CHECK(legacyCatch && cast({-183,180,45},{-183,120,45}).kind==Metal);
    CHECK(cast({-183,170,45},{-183,150,45}).kind==None);
    CHECK(cast({-186,0,120},{-186,0,20}).kind==Receive);
    CHECK(cast({-186,0,120},{-186,0,20},false).kind==Lid);
    CHECK(cast({-186,0,65},{-186,0,120}).kind!=Receive);
    CHECK(cast({-186,33,90},{-186,33,60}).kind==Receive);
    CHECK(cast({-186,33.01,90},{-186,33.01,60}).kind==Metal);
    CHECK(cast({-188.5,0,90},{-188.5,0,60}).kind==Receive);
    CHECK(cast({-188.51,0,90},{-188.51,0,60}).kind==Metal);
    CHECK(cast({-174,0,120},{-174,0,60}).kind==Lid);
    CHECK(cast({0,0,120},{0,0,50}).kind==Metal);
    CHECK(Sweep({-186,0,120},{-186,0,60},Bag,.707,.707,true,0).kind==Lid);
    CHECK(Sweep({-186,0,120},{-186,0,60},Footprint(0,1),.374607,.927184,true,0).kind!=Receive);
    Event wall=cast({-186,0,115},{-186,0,60});
    wall.Consider(Box({-186,0,115},{-186,0,60},{-210,-20,90},{-170,20,99},World,-1));
    CHECK(wall.kind==World);
    Event tie=cast({-186,0,115},{-186,0,60});
    tie.Consider({tie.time,World,-1,{0,0,1}});
    CHECK(tie.kind==World);
    // Compare the exact horizontal pass used in the map at all three frame caps.
    for (int hz=30;hz<=120;hz*=2)
    for (int mode=0;mode<3;++mode)
    {
        const double x=mode ? 1320 : 910;
        const double start=mode ? 2094 : 2321;
        const double speed=mode ? 650 : 0;
        auto local=[&](double t) {
            return V{x+1250*t-start-speed*t,0,340+280*t-490*t*t-73};
        };
        Event contact;
        for (int i=0;i<hz && contact.kind==None;++i)
        {
            V a=local(double(i)/hz), b=local(double(i+1)/hz);
            contact=cast(a,b,true,mode==2 ? 1 : 0);
            if (mode==2) contact.Consider(cast(a-V{886,0,0},b-V{886,0,0},true,0));
        }
        CHECK(contact.kind==Receive && contact.id==(mode==2 ? 1 : 0));
    }
    for (int reverse=0;reverse<2;++reverse)
    {
        const Event first=cast({-186,0,90},{-186,0,50},true,1);
        Event second=cast({-186,0,95},{-186,0,55},true,0);
        Event pick=reverse ? first : second;
        pick.Consider(reverse ? second : first);
        CHECK(pick.kind==Receive && pick.id==1);
        second.time=first.time;
        pick=reverse ? first : second;
        pick.Consider(reverse ? second : first);
        CHECK(pick.id==0);
    }
    // Same world-space flight. The car travels at 6.5 or 29.5 m/s, yaw crosses zero at impact.
    for (int hz=30;hz<=120;hz*=2)
    for (int fast=0;fast<=1;++fast)
    for (int curve=0;curve<=1;++curve)
    {
        CaseState flight;
        CHECK(flight.Pickup(2,0) && flight.Drop(2));
        const int request=flight.Revision;
        int transitions=0, winner=-1;
        auto at=[&](double t) {
            const double yaw=curve*t*.6;
            // Rational parametrisation of a unit circle.
            return Pose{{(fast ? 2950 : 650)*t,0,0},(1-yaw*yaw)/(1+yaw*yaw),2*yaw/(1+yaw*yaw)};
        };
        auto bag=[](double t) { return V{-186+1250*t,0,71-680*t-490*t*t}; };
        for (int frame=0;frame<hz && winner<0;++frame)
        {
            const double a=double(frame)/hz-.473, b=double(frame+1)/hz-.473;
            const Pose pose=at((a+b)*.5);
            Event e=Sweep(at(a).Local(bag(a)),at(b).Local(bag(b)),Footprint(pose.c,pose.s),.374607,.927184,true,1);
            if (e.kind==None) continue;
            if (fast) { CHECK(e.kind==Lid); winner=-2; break; }
            CHECK(e.kind==Receive);
            winner=e.id;
            transitions+=flight.EndFlight(request);
            transitions+=flight.EndFlight(request);
        }
        if (fast) { CHECK(winner==-2 && !transitions && flight.Revision==2); continue; }
        CHECK(winner==1 && transitions==1 && flight.Revision==3 && flight.Owner==-1);
        CHECK(!flight.Pickup(3,request) && flight.Pickup(3,3) && !flight.Pickup(4,3));
    }
    // A parked car starts at its new pose. No chord through a teleported opening.
    const Pose reset={{10000,0,0},1,0};
    const Pose original={{-300,0,0},1,0};
    const Pose moved={{300,0,0},1,0};
    CHECK(cast(original.Local({-186,0,95}),moved.Local({-186,0,47})).kind!=None);
    CHECK(cast(moved.Local({-186,0,95}),moved.Local({-186,0,47})).kind==None);
    CHECK(cast(reset.Local({-186,0,95}),reset.Local({-186,0,50})).kind==None);
    CaseState game;
    CHECK(!game.Pickup(-1,0));
    CHECK(game.Pickup(17,0));
    CHECK(!game.Pickup(18,0));
    CHECK(!game.Drop(18));
    game.Started=100;
    CHECK(game.Drop(17));
    CHECK(game.Started < 0);
    CHECK(!game.Pickup(18,0));
    CHECK(game.Pickup(18,2));
    CHECK(game.Drop(18));
    CHECK(AfterHit(100,true,false,93)==100);
    CHECK(AfterHit(100,false,true,60)==100);
    CHECK(AfterHit(100,false,false,Designs[1].At(HitZone::Upper))==88); // PX9-S: 12 damage at close range.
    CHECK(AfterHit(100,false,false,Designs[0].At(HitZone::Upper))==70);
    CHECK(AfterHit(20,false,false,31)==0);
    CHECK(AfterHit(0,false,false,35)==0);
    CHECK(AfterHit(100,false,false,Designs[3].At(HitZone::Head))==0);
    // Damage falls with distance: full close in, a fixed floor far away.
    for (const auto& D:Designs)
    {
        CHECK(D.Scale(0)==1. && D.Scale(D.Near)==1. && D.Scale(D.Far)==D.Floor && D.Scale(D.Far*4)==D.Floor);
        const bool shotgun=&D==&Designs[2] || &D==&Designs[6];
        CHECK((shotgun ? D.Floor==0. && D.Far==20. : D.Floor>0.) && D.Floor<=1. && D.Near<D.Far);
        for (int M=1;M<400;++M) CHECK(D.Scale(M)<=D.Scale(M-1));
    }
    CHECK(DamageProfile::Round(Designs[0].At(HitZone::Head)*Designs[0].Scale(15,HitZone::Head))==35);
    CHECK(DamageProfile::Round(Designs[0].At(HitZone::Head)*Designs[0].Scale(40,HitZone::Head))==35);
    CHECK(DamageProfile::Round(Designs[0].At(HitZone::Head)*Designs[0].Scale(100,HitZone::Head))==26);
    CHECK(DamageProfile::Round(7*Designs[2].At(HitZone::Upper)*Designs[2].Scale(30))==0);
    CHECK(Designs[3].Scale(500)==1.);
    CHECK(VestPlates(6)==0 && VestPlates(7)==4 && VestPlates(8)==3 && VestPlates(9)==2 && VestPlates(10)==1);
    CHECK(VestPlates(0)==0 && ApplyPlate(0,0)==0);
    for (int Vest=7;Vest<=10;++Vest)
    {
        const int Slots=VestPlates(Vest);
        int Value=0;
        for (int Used=0;Used<=Slots;++Used)
        {
            for (int Slot=0;Slot<Slots;++Slot)
                CHECK(PlateFill(float(Value),Slot,Slots)==(Slot<Used ? 1.f : 0.f));
            Value=ApplyPlate(Value,Vest);
        }
        CHECK(Value==100);
    }
    CHECK(PlateFill(50,1,3)==.5f && PlateFill(50,0,1)==.5f);
    {
        PlateDisplay View;
        View.Update(8,60,10,12);
        CHECK(View.Visible==60);
        View.Update(8,60,11,12);
        CHECK(View.Visible==63.5f && View.Last==60);
        View.Update(8,60,11.1,0);
        CHECK(View.Visible==60);
        View.Update(8,60,14,14);
        CHECK(View.Visible==67);
        View.Update(8,67,14,14);
        CHECK(View.Visible==67);
        View.Update(8,47,15,0);
        CHECK(View.Visible==47 && View.Trail==67);
        View.Update(8,47,15.3,0);
        CHECK(View.Trail==57);
        View.Update(8,47,15.61,0);
        CHECK(View.Trail==47);
        View.Update(10,0,16,0);
        CHECK(View.Trail==0 && View.Visible==0);
    }
    int Armor=0;
    for (int I=0;I<4;++I) { Armor=ApplyPlate(Armor,7); CHECK(PlateCount(Armor,7)==I+1); }
    CHECK(Armor==100 && ApplyPlate(Armor,7)==100);
    Armor=ApplyPlate(0,8); CHECK(Armor==33 && PlateCount(Armor,8)==1);
    Armor=ApplyPlate(Armor,8); CHECK(Armor==67 && PlateCount(Armor,8)==2);
    Armor=ApplyPlate(Armor,8); CHECK(Armor==100 && PlateCount(Armor,8)==3);
    Protection Protected{100,33};
    Protected=ApplyDamage(Protected,false,false,40);
    CHECK(Protected.HP==93 && Protected.Armor==0);
    Protected=ApplyDamage({100,100},false,false,100);
    CHECK(Protected.HP==100 && Protected.Armor==0);
    Protected=ApplyDamage({100,100},false,true,40);
    CHECK(Protected.HP==100 && Protected.Armor==100);
    Protected=ApplyDamage({100,100},false,false,200);
    CHECK(Protected.HP==0 && Protected.Armor==0);
    CaseState interrupted;
    CHECK(interrupted.Pickup(12,0));
    interrupted.Started=100;
    CHECK(interrupted.Drop(12) && !interrupted.Drop(12));
    CHECK(interrupted.Started==-1 && interrupted.Owner==-1);
    CHECK(!interrupted.Pickup(14,1));
    CHECK(interrupted.Pickup(14,2));
    return 0;
}

#ifndef SHADYPORT_NO_CRT
int main() { return RunTests(); }
#endif
