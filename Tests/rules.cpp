#include "../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h"
#include "../Source/Shadyport/Core/ShadyportPlayTimeCounter.h"
#include "../Source/Shadyport/Gameplay/ShadyportRules.h"
#include "../Source/Shadyport/Gameplay/ShadyportTradeRules.h"
#include "DownRules.cpp"

#include "../Source/Shadyport/Gameplay/ShadyportCatch.h"
#ifdef SHADYPORT_NO_CRT
extern "C" { int _fltused=0; }
#endif

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (false)

extern "C" int RunTests()
{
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
        constexpr float tops[]={0,75,85,100,125,132}, to60[]={0,3.8f,5.f,3.3f,2.3f,2.6f};
        constexpr float to100[]={0,0,0,7.5f,4.8f,5.2f};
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
        // Even at 150 km/h the tail stays behind the nose.
        Reset(150/.036f);
        for (int i=0;i<2*hz;++i)
        {
            Run(dt,1,1,false);
            CHECK(speed>0 && Abs(slip)<27);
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
            CHECK(slip*side<-38 && slip*side>-46 && speed>25/.036f && speed<entrySpeed && heading*side>90);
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
            CHECK(motion.Scrub==0 && speed>alignedSpeed);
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
        CHECK(slip<-42.5f);
        const Flats sets[]={one[1],one[3],{0,loss,0,loss},{0,0,loss,loss},{loss,loss,loss,loss}};
        float previous=top;
        for (const auto& flats : sets)
        {
            const bool all=flats.Lean()==0 && flats.Front()>0;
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
                CHECK(slip*side<-38 && slip*side>-46 && speed>34/.036f && speed<60/.036f && heading*side>90);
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
        CHECK(Order(K,Bica,0)==Poor && K.Credits==0 && !K.Has(Bica));
        K.Credits=1200;
        CHECK(Order(K,Bica,2)==Ok && K.Capacity()==4 && K.Credits==0);
        CHECK(Order(K,Bica,2)==Ok && K.Credits==0);
        CHECK(Order(K,Bica,3,true)==Full && K.Pack==Bica);
        CHECK(Order(K,Bica,2,true)==Ok && K.Pack==0 && K.Has(Bica));
        CHECK(Order(K,Bica,0)==Ok && K.Pack==Bica);
        CHECK(Order(K,-1,0)==Invalid && Order(K,Count,0)==Invalid);
        K.Credits=100000;
        CHECK(Order(K,Mareta,0)==Ok && K.Capacity()==8);
        CHECK(Order(K,Estiva,0)==Ok && K.Used()==3);
        CHECK(Order(K,Estiva,0)==Ok && Order(K,Estiva,0)==Ok && K.Used()==3); // Three repair kits share one stack.
        CHECK(Order(K,Estiva,0)==Ok && K.Used()==6);
        CHECK(Order(K,Calafate,0)==Ok && K.Used()==4 && K.Capacity()==5);
        const int Before=K.Credits;
        CHECK(Order(K,Bica,0)==Full && K.Pack==Calafate && K.Credits==Before);
        CHECK(Order(K,Lota,0)==Ok && K.Capacity()==6);
        CHECK(Order(K,Escuta,1)==Ok && Order(K,Escuta,1)==Already);
        CHECK(Order(K,Lota,1,true)==Full && K.Vest==Lota);
        CHECK(Order(K,Estiva,1,true)==Ok && K.Used()==2);
        const int Held=K.Credits;
        CHECK(Order(K,Estiva,1)==Ok && K.Credits==Held);
        CHECK(CanContinueUse(Estiva,true,0.) && !CanContinueUse(Estiva,true,1.) && !CanContinueUse(Estiva,false,0.));
        for (int Id=Fonte;Id<Count;++Id)
        {
            CHECK(CanContinueUse(Id,false,950.));
            CHECK(CanContinueUse(Id,true,1200.));
        }
        CHECK(!CanContinueUse(Lota,true,10.) && !CanContinueUse(Vigia,false,0.));
        CHECK(CanContinueUse(Vigia,true,560.) && !CanContinueUse(Ribeira,true,600.));
        CHECK(!Walk(Lota) && !Walk(Dobra) && Walk(Vigia) && Walk(Ribeira));
        Kit PlateStock;
        PlateStock.Owned=1<<Bica;
        PlateStock.Pack=Bica;
        CHECK(Stack(Plate)==5 && Stack(Dobra)==5 && Stack(Posto)==3 && Stack(Estiva)==3 && Stack(Cocaine)==10 && Stack(Seringa)==1);
        // Five plates fill one space and the sixth opens another. Three goods leave room for a single stack.
        PlateStock.Credits=6*Price[Plate];
        for (int I=0;I<5;++I) CHECK(Order(PlateStock,Plate,3)==Ok && PlateStock.Used()==1);
        CHECK(Order(PlateStock,Plate,3)==Full && PlateStock.Credits==Price[Plate]);
        CHECK(Order(PlateStock,Plate,0)==Ok && PlateStock.Used()==2 && PlateStock.Check());
        // Syringes never share a space.
        Kit Doses;
        Doses.Credits=3*Price[Seringa];
        CHECK(Order(Doses,Seringa,0)==Ok && Order(Doses,Seringa,0)==Ok && Doses.Used()==2 && Order(Doses,Seringa,0)==Full);
        // A full cocaine stack is also the most a player can carry.
        Kit Bags;
        Bags.Credits=11*Price[Cocaine];
        for (int I=0;I<10;++I) CHECK(Order(Bags,Cocaine,0)==Ok);
        CHECK(Bags.Used()==1 && Amount(Bags.Carry,Cocaine)==10 && Order(Bags,Cocaine,0)==Full && Bags.Check());
        CHECK(Order(PlateStock,Lota,0)==Poor);
        PlateStock.Credits=Price[Lota]+Price[Plate];
        CHECK(Order(PlateStock,Lota,3)==Ok && Order(PlateStock,Plate,3)==Ok);
        CHECK(Order(PlateStock,Lota,3,true)==Full && PlateStock.Vest==Lota);
        PlateStock.Reserve=Unit(Plate);
        CHECK(PlateStock.Check() && Amount(PlateStock.Reserve,Plate)==1);
        PlateStock.Carry|=uint64_t(1)<<StockBits;
        CHECK(!PlateStock.Check());
        const Goods Sale{1,1};
        CHECK(Sale.Load()==3 && Sale.Value()==1400);
        K.Pack=6;
        CHECK(!K.Check());
        K.Pack=Vazante;
        CHECK(!K.Check());
        for (int Id=Bica;Id<Count;++Id)
        {
            Kit Sample;
            Sample.Credits=Price[Mareta]+Price[Id]-1;
            CHECK(Order(Sample,Mareta,0)==Ok);
            if (Id==Mareta) continue;
            CHECK(Order(Sample,Id,0)==Poor && Sample.Credits==Price[Id]-1);
            ++Sample.Credits;
            CHECK(Order(Sample,Id,0)==Ok && !Sample.Credits && Sample.Check());
            CHECK(Order(Sample,Id,0,true)==Ok && Sample.Check());
            CHECK(Order(Sample,Id,0)==Ok && !Sample.Credits && Sample.Check());
        }
        Kit Packed;
        Packed.Credits=200000;
        CHECK(Order(Packed,Mareta,0)==Ok && Order(Packed,Lota,0)==Ok);
        for (int J=0;J<10;++J) CHECK(Order(Packed,Dobra,0)==Ok);
        CHECK(Packed.Used()==2);
        const int Saved=Packed.Credits;
        CHECK(Order(Packed,Dobra,0)==Full && Packed.Credits==Saved);
        CHECK(Order(Packed,Turno,7)==Full && !Packed.Has(Turno) && Packed.Vest==Lota);
        CHECK(Order(Packed,Giro,7)==Full && !Packed.Has(Giro) && Packed.Pack==Mareta);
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
        CHECK(CrashCost(169.f,false)==0 && CrashCost(169.f,true)==0);
        CHECK(CrashCost(170.f,false)==2 && CrashCost(170.f,true)==2);
        CHECK(CrashCost(450.f,false)==6 && CrashCost(2950.f,false)==57);
        CHECK(CrashCost(2950.f,true)==30 && CrashCost(5900.f,true)==100);
        CHECK(CrashCost(-1500.f,true)==0);
        const auto glass=AgainstPane(-2100.f),stone=AgainstWall(-2100.f);
        CHECK(glass.Closing==stone.Closing && glass.Rebound<stone.Rebound && glass.Grip>stone.Grip);
        CHECK(CrashCost(glass.Closing*.62f,false)<CrashCost(stone.Closing,false));
        CHECK(!CanIgnite(false,6000.f) && !CanIgnite(true,4399.f) && CanIgnite(true,4400.f));
        CHECK(Power(100)==1 && Power(45)<1 && Power(21)>.78f && Power(20)==0 && Power(0)==0);
        CHECK(Dent(Dent(0,0,45),3,55)==0x3700002du && Dent(0x3700002du,0,80)==0x37000064u);
        // A direct blow and several lower-speed blows to another panel accumulate independently.
        int hp=100-CrashCost(2950.f,false);
        unsigned dents=Dent(0,0,100-hp);
        for (int i=0;i<4;++i)
        {
            const int cost=CrashCost(450.f,false);
            hp-=cost;
            dents=Dent(dents,3,cost);
        }
        CHECK(hp==19 && dents==0x18000039u && !CanIgnite(false,2950.f));
        CHECK(Power(hp)==0);
        hp=100;
        dents=0;
        CHECK(Power(hp)==1 && Dent(dents,2,CrashCost(450.f,false))==0x00060000u);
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
            const int cost=CrashCost(speed,false);
            CHECK((cost==21 || cost==22) && !CanIgnite(false,speed));
            hp=hp>cost ? hp-cost : 0;
            dents=Dent(dents,hit%2==0 ? 0 : 3,cost);
        }
        CHECK(hp>0 && hp<=DisabledAt && Power(hp)==0 && int((dents&255u)+(dents>>24))==100-hp);
    }
    {
        using namespace ShadyportDriving;
        // The six classes keep the order of their reference models.
        constexpr Tune fleet[]={Profile(VehicleClass::Compact),Profile(VehicleClass::Supercar),
                                Profile(VehicleClass::Van),Profile(VehicleClass::OffRoad)};
        float lastMass=0;
        int lastWall=101, lastPair=101;
        for (auto tune : fleet)
        {
            const int wall=CrashCost(1800,false,tune.Mass), pair=CrashCost(1800,true,tune.Mass);
            CHECK(tune.Mass>lastMass && wall<lastWall && pair<lastPair && pair>0 && CrashCost(169,false,tune.Mass)==0);
            lastMass=tune.Mass; lastWall=wall; lastPair=pair;
        }
        // Top speed no longer decides a wall hit on its own: it costs what 106 km/h did.
        CHECK(CrashCost(5600.f,false)==CrashCost(2950.f,false));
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
    Plate target;
    CHECK(AfterHit(100,true,false,93)==100);
    CHECK(AfterHit(100,false,true,60)==100);
    CHECK(AfterHit(100,false,false,Designs[1].At(HitZone::Torso))==80);
    CHECK(AfterHit(100,false,false,Designs[0].At(HitZone::Torso))==70);
    CHECK(AfterHit(20,false,false,31)==0);
    CHECK(AfterHit(0,false,false,35)==0);
    CHECK(AfterHit(100,false,false,Designs[3].At(HitZone::Head))==0);
    // Damage falls with distance: full close in, a fixed floor far away.
    for (const auto& D:Designs)
    {
        CHECK(D.Scale(0)==1. && D.Scale(D.Near)==1. && D.Scale(D.Far)==D.Floor && D.Scale(D.Far*4)==D.Floor);
        CHECK(D.Floor>0. && D.Floor<=1. && D.Near<D.Far);
        for (int M=1;M<400;++M) CHECK(D.Scale(M)<=D.Scale(M-1));
    }
    CHECK(DamageProfile::Round(Designs[0].At(HitZone::Head)*Designs[0].Scale(15,HitZone::Head))==35);
    CHECK(DamageProfile::Round(Designs[0].At(HitZone::Head)*Designs[0].Scale(40,HitZone::Head))==35);
    CHECK(DamageProfile::Round(Designs[0].At(HitZone::Head)*Designs[0].Scale(100,HitZone::Head))==35);
    CHECK(DamageProfile::Round(7*Designs[2].At(HitZone::Torso)*Designs[2].Scale(30))==17);
    CHECK(Designs[3].Scale(500)==1.);
    CHECK(VestPlates(6)==4 && VestPlates(7)==4 && VestPlates(8)==3 && VestPlates(9)==2 && VestPlates(10)==1);
    CHECK(VestPlates(0)==0 && ApplyPlate(0,0)==0);
    for (int Vest=6;Vest<=10;++Vest)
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
    for (int I=0;I<4;++I) { Armor=ApplyPlate(Armor,6); CHECK(PlateCount(Armor,6)==I+1); }
    CHECK(Armor==100 && ApplyPlate(Armor,6)==100);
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
    CHECK(target.Remaining == 3);
    CHECK(target.Hit(0) && target.Remaining == 2);
    CHECK(target.Hit(100) && target.Remaining == 1);
    CHECK(target.Hit(200) && target.Remaining == 0);
    CHECK(!target.Hit(1799) && target.Remaining == 0);
    CHECK(target.Hit(1800) && target.Remaining == 2);
    return 0;
}

#ifndef SHADYPORT_NO_CRT
int main() { return RunTests(); }
#endif
