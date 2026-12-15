#include "../Source/Fuga/Gameplay/Vehicles/FugaDriving.h"
#include "../Source/Fuga/Core/FugaPlayTimeCounter.h"
#include "../Source/Fuga/Gameplay/FugaRules.h"
#include "../Source/Fuga/Gameplay/FugaTeams.h"
#include "../Source/Fuga/Gameplay/FugaTradeRules.h"

#include "../Source/Fuga/Gameplay/FugaCatch.h"
#ifdef FUGA_NO_CRT
extern "C" { int _fltused=0; }
#endif

#define CHECK(expr) do { if (!(expr)) return __LINE__; } while (false)

extern "C" int RunTests()
{
    // Bica preview: accelerate, turn on the handbrake, release steering first.
    for (int direction=-1;direction<=1;direction+=2)
    {
        const auto compact=FugaDriving::Profile(FugaDriving::VehicleClass::Compact);
        float speed=0,rack=0,slip=0,peak=0,rotation=0,counter=0;
        FugaDriving::BicaState motion;
        for (int i=0;i<672;++i)
        {
            const float turn=i>=210 && i<298 ? float(direction) : 0.f;
            const float yaw=FugaDriving::Advance(1.f/120, i<432 ? 1.f : 0.f,turn,
                i>=210 && i<327,speed,rack,slip,compact,&motion);
            if (FugaDriving::Abs(slip)>peak) peak=FugaDriving::Abs(slip);
            if (FugaDriving::Abs(yaw)*120>rotation) rotation=FugaDriving::Abs(yaw)*120;
            if (i>=298 && -direction*rack>counter) counter=-direction*rack;
        }
        CHECK(peak>28.f && peak<=31.f);
        CHECK(rotation>139.f && rotation<144.f);
        CHECK(counter>.2f && counter<=.641f);
        CHECK(motion.Entry==0 && FugaDriving::Abs(slip)<.1f);
        speed=1800; rack=0; slip=-20;
        FugaDriving::Advance(.008f,1,1,true,speed,rack,slip,compact,&motion);
        CHECK(rack>0);
        // Sustained throttle must support a turn, even below the old slide cutoff.
        for (int initial=480;initial<=2080;initial+=1600)
        {
            motion={}; speed=float(initial); rack=slip=0;
            float yawRate=0;
            for (int i=0;i<1200;++i)
            {
                yawRate=120*FugaDriving::Advance(1.f/120,1,float(direction),true,speed,rack,slip,compact,&motion);
                CHECK(speed>0 && speed<=compact.ForwardSpeed);
            }
            CHECK(speed>1250 && speed<1450 && yawRate*direction>110 && slip*direction<-22);
            for (int i=0;i<90;++i)
                FugaDriving::Advance(1.f/120,1,0,true,speed,rack,slip,compact,&motion);
            CHECK(speed>0 && speed<1800);
            for (int i=0;i<240;++i)
                FugaDriving::Advance(1.f/120,0,float(direction),true,speed,rack,slip,compact,&motion);
            CHECK(speed==0);
        }
        // Full steering from 74.88 km/h, with and without a delayed brake.
        for (int delay=-45;delay<=90;delay+=45)
        {
            motion={};
            speed=2080; rack=slip=0;
            float heading=0;
            for (int i=0;i<240;++i)
            {
                const float before=speed;
                const bool brake=delay>=0 && i>=delay;
                heading+=FugaDriving::Advance(1.f/120,brake ? -1.f : 0.f,float(direction),
                    true,speed,rack,slip,compact,&motion);
                CHECK(speed>=0 && speed<=before);
            }
            CHECK(speed==0);
            if (delay<0) CHECK(heading*direction>85 && heading*direction<100);
            FugaDriving::Advance(.008f,0,0,false,speed,rack,slip,compact,&motion);
            FugaDriving::Advance(.008f,-1,0,false,speed,rack,slip,compact,&motion);
            CHECK(speed<0);
        }
        for (int brake=0;brake<=1;++brake)
        {
            motion={}; speed=2080; rack=slip=0;
            for (int i=0;i<120;++i)
                FugaDriving::Advance(1.f/120,-float(brake),float(direction),false,speed,rack,slip,compact,&motion);
            CHECK(brake ? speed==0 : speed>0 && speed<800);
        }
    }
    // Scaled head volume, finite segment, independent of movement collision.
    for (int Metres=5;Metres<=195;Metres+=5)
    {
        const double X=Metres*100./11.5;
        const double Travel=20000./11.5;
        const double Entry=FugaRules::SegmentEllipsoid(-X,0,0,Travel,0,0);
        CHECK(Entry>=0. && Entry<=1.);
        CHECK(Entry*Travel>X-1.00001 && Entry*Travel<X-.99999);
        CHECK(FugaRules::SegmentEllipsoid(-X,1.01,0,Travel,0,0)<0.);
        CHECK(FugaRules::SegmentEllipsoid(-X,0,0,X-2.,0,0)<0.);
        CHECK(FugaRules::SegmentEllipsoid(-X,0,-X,Travel,0,Travel)>0.);
    }
    CHECK(FugaRules::SegmentEllipsoid(0,0,0,0,0,0)==0.);
    CHECK(FugaRules::SegmentEllipsoid(2,0,0,0,0,0)<0.);
    CHECK(FugaRules::SegmentCapsule(-3,0,0,6,0,0,-1,1)>0.);
    CHECK(FugaRules::SegmentCapsule(-3,0,2.1,6,0,0,-1,1)<0.);
    {
        FugaPlayTime::FCounter Clock;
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
        using namespace FugaTrade;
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
        for (int Id=Estiva;Id<Count;++Id)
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
        PlateStock.Credits=5*Price[Plate];
        for (int I=0;I<4;++I) CHECK(Order(PlateStock,Plate,0)==Ok);
        CHECK(Amount(PlateStock.Carry,Plate)==4 && PlateStock.Check());
        CHECK(Order(PlateStock,Plate,0)==Full && PlateStock.Credits==Price[Plate]);
        CHECK(Order(PlateStock,Lota,0)==Poor);
        PlateStock.Credits=Price[Lota]+Price[Plate];
        CHECK(Order(PlateStock,Lota,0)==Ok && Order(PlateStock,Plate,0)==Ok);
        CHECK(Order(PlateStock,Lota,0,true)==Full && PlateStock.Vest==Lota);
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
        for (int J=0;J<9;++J) CHECK(Order(Packed,Dobra,0)==Ok);
        const int Saved=Packed.Credits;
        CHECK(Order(Packed,Dobra,0)==Full && Packed.Credits==Saved);
        CHECK(Order(Packed,Turno,0)==Full && !Packed.Has(Turno) && Packed.Vest==Lota);
        CHECK(Order(Packed,Giro,0)==Full && !Packed.Has(Giro) && Packed.Pack==Mareta);
        CHECK(Packed.Credits==Saved && Packed.Check());
    }
    FugaRules::Round city;
    city.Continuous=true;
    CHECK(city.Pickup(7,0,450000));
    CHECK(!city.Pickup(8,0,450001));
    CHECK(city.Drop(7) && city.Pickup(8,2,900000));
    const int rates[]={64,120,240};
    using FugaDriving::AgainstWall;
    {
        using namespace FugaDriving;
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
        using namespace FugaDriving;
        int hp=100;
        unsigned dents=0;
        for (int hit=0;hit<4;++hit)
        {
            float speed=0, rack=0, slip=0, distance=0;
            for (int frame=0;frame<4*hz && distance<950.f;++frame)
            {
                for (float left=1.f/hz;left>0 && distance<950.f;)
                {
                    const float step=Cap(left,0.f,1.f/120);
                    left-=step;
                    Advance(step,Power(hp),0,false,speed,rack,slip);
                    distance+=speed*step;
                }
            }
            CHECK(distance>=950.f && Abs(speed-1642.f)<5.f);
            const int cost=CrashCost(speed,false);
            CHECK(cost==26 && !CanIgnite(false,speed));
            hp=hp>cost ? hp-cost : 0;
            dents=Dent(dents,hit%2==0 ? 0 : 3,cost);
        }
        CHECK(hp==0 && Power(hp)==0 && dents==0x34000034u);
    }
    for (int hz=30;hz<=120;hz*=2)
    {
        using namespace FugaDriving;
        auto suv=Profile(VehicleClass::SportSUV);
        CHECK(suv.Kilograms()==2100.f && suv.ForwardSpeed==2870 && suv.ReverseSpeed==760);
        float v=0,r=0,a=0;
        for (int i=0;i<8*hz;++i) Advance(1.f/hz,1,0,false,v,r,a,suv);
        CHECK(v==2870);
        for (int kmh=50;kmh<=100;kmh+=50)
        {
            v=kmh/.036f;
            float metres=0;
            for (int i=0;i<4*hz && v>0;++i)
            {
                const float before=v;
                Advance(1.f/hz,0,0,true,v,r,a,suv);
                metres+=(before+v)/200.f/hz;
            }
            CHECK(v==0 && Abs(metres-(kmh==50 ? 10.95f : 43.79f))<.03f);
        }
        auto loaded=suv;
        loaded.Mass+=.2f;
        CHECK(loaded.StopRate(false)<suv.StopRate(false));
        suv.BrakeForceN=50000;
        CHECK(Abs(suv.StopRate(true)-931.95f)<.01f);
        constexpr Tune fleet[]={Profile(VehicleClass::Compact),Profile(VehicleClass::Supercar),
                                Profile(VehicleClass::Van),Profile(VehicleClass::OffRoad)};
        float lastDistance=0, lastYaw=360, lastMass=0;
        int lastWall=101, lastPair=101;
        for (auto tune : fleet)
        {
            const float dt=1.f/hz;
            float speed=0,rack=0,slip=0,yaw=0,distance=0;
            Advance(dt,1,0,false,speed,rack,slip,tune);
            CHECK(Abs(speed*hz-1770.f*tune.DriveResponse())<.01f);
            for (int i=0;i<4*hz;++i) Advance(dt,1,0,false,speed,rack,slip,tune);
            CHECK(speed==tune.ForwardSpeed);
            for (int i=0;i<4*hz;++i) Advance(dt,-1,0,false,speed,rack,slip,tune);
            CHECK(speed==-tune.ReverseSpeed);
            speed=1800;
            for (int i=0;i<hz;++i)
            {
                Advance(dt,0,0,true,speed,rack,slip,tune);
                distance+=speed*dt;
            }
            CHECK(speed==0 && distance>lastDistance);
            speed=1800;
            for (int i=0;i<hz/2;++i)
                yaw+=Advance(dt,1800.f/tune.ForwardSpeed,1,false,speed,rack,slip,tune);
            CHECK(tune.Mass>lastMass && yaw>0 && yaw<lastYaw);
            const int wall=CrashCost(1800,false,tune.Mass), pair=CrashCost(1800,true,tune.Mass);
            CHECK(wall<lastWall && pair<lastPair && pair>0 && CrashCost(169,false,tune.Mass)==0);
            lastMass=tune.Mass; lastDistance=distance; lastYaw=yaw; lastWall=wall; lastPair=pair;
        }
    }
    const auto frontal=AgainstWall(-2950.f);
    CHECK(frontal.Closing==2950.f && frontal.Rebound==275.f && frontal.Grip>.83f && frontal.Grip<.85f);
    const auto scrape=AgainstWall(-450.f);
    CHECK(scrape.Grip>.97f && scrape.Rebound>0.f && scrape.Rebound<35.f);
    CHECK(AgainstWall(-100.f).Rebound==0.f && AgainstWall(-100.f).Grip==1.f);
    CHECK(AgainstWall(980.f).Closing==0.f && AgainstWall(980.f).Rebound==0.f);
    for (int hz : rates)
    {
        float speed=2000, rack=0, slip=0, heading=0;
        for (int i=0;i<hz/2;++i)
            heading+=FugaDriving::Advance(1.f/hz,1,1,true,speed,rack,slip);
        CHECK(slip<=-40 && slip>=-43 && speed>1820 && speed<1900 && heading>65 && heading<80);
        // At 54 km/h, shed 5-8 km/h in a powered slide and settle within 350 ms.
        for (int model=0;model<int(FugaDriving::VehicleClass::Count);++model)
        {
            const auto tune=FugaDriving::Profile(FugaDriving::VehicleClass(model));
            float v=1500, steering=0, angle=0, yaw=0;
            for (int i=0;i<7*hz/10;++i)
                yaw+=FugaDriving::Advance(1.f/hz,1,-1,true,v,steering,angle,tune);
            CHECK(v>1280 && v<1360 && angle>=26 && angle<=31 && yaw<=-70 && yaw>=-90);
            for (int i=0;i<35*hz/100;++i)
                FugaDriving::Advance(1.f/hz,1,0,false,v,steering,angle,tune);
            CHECK(FugaDriving::Abs(angle)<2 && steering==0);
        }
        for (int i=0;i<hz/2;++i)
            FugaDriving::Advance(1.f/hz,1,0,false,speed,rack,slip);
        CHECK(FugaDriving::Abs(slip)<2 && rack==0 && speed>2000);
        for (int i=0;i<hz;++i)
            FugaDriving::Advance(1.f/hz,1,0,true,speed,rack,slip);
        CHECK(!speed && !slip);
        for (int i=0;i<hz;++i)
            heading=FugaDriving::Advance(1.f/hz,-1,1,false,speed,rack,slip);
        CHECK(speed==-980 && heading<0 && !slip);
        speed=1750; rack=slip=heading=0;
        for (int i=0;i<hz/2;++i)
            heading+=FugaDriving::Advance(1.f/hz,0,-1,true,speed,rack,slip);
        CHECK(slip>26 && slip<35 && heading<-58 && heading>-70 && speed>1280 && speed<1400);
        // Even the slowest steering response must complete a handbrake turn
        // from 65 km/h while the vehicle is still sliding.
        const auto heavy=FugaDriving::Profile(FugaDriving::VehicleClass::OffRoad);
        speed=1800; rack=slip=heading=0;
        for (int i=0;i<2*hz && heading<180.f;++i)
            heading+=FugaDriving::Advance(1.f/hz,1,1,true,speed,rack,slip,heavy);
        CHECK(heading>=180.f && speed>900.f && slip<-20.f);
        float previousPeak=0.f;
        const float entries[]={800.f,1100.f,1500.f,1900.f,2400.f};
        for (float entry:entries)
        {
            speed=entry; rack=slip=0;
            float peak=0.f;
            for (int i=0;i<hz;++i)
            {
                FugaDriving::Advance(1.f/hz,1,1,true,speed,rack,slip);
                if (-slip>peak) peak=-slip;
            }
            CHECK(peak>=previousPeak && peak<=43.f);
            if (entry<2400.f) CHECK(peak>previousPeak);
            if (entry==800.f) CHECK(peak<10.f);
            previousPeak=peak;
        }
        speed=1700.f; slip=-55.f; rack=1.f;
        for (int i=0;i<hz;++i)
        {
            FugaDriving::CoastSideways(1.f/hz,speed,rack,slip);
            CHECK(!speed || slip==-55.f);
        }
        CHECK(!speed && !slip && !rack);
        speed=450; rack=slip=0;
        for (int i=0;i<hz/3;++i)
            FugaDriving::Advance(1.f/hz,1,1,true,speed,rack,slip);
        CHECK(!speed && !slip);
    }
    const float exitSpeeds[]={2000,-950};
    for (int hz : rates)
    for (float initial : exitSpeeds)
    {
        const float dt=1.f/hz;
        float speed=initial, rack=0, slip=0, distance=0;
        for (int i=0;i<4*hz;++i)
        {
            const float previous=speed;
            FugaDriving::Advance(dt,0,0,false,speed,rack,slip);
            CHECK(speed*initial>=0 && FugaDriving::Abs(speed)<=FugaDriving::Abs(previous));
            distance+=FugaDriving::Abs(speed)*dt;
            if (i==hz/4) CHECK(FugaDriving::Abs(speed)>FugaDriving::Abs(initial)*.7f && speed!=initial);
        }
        CHECK(!speed && distance>FugaDriving::Abs(initial)*.65f);
    }
    using namespace FugaRules;
    // 0.4 replay, local cm. Outside even the chassis (half width 107), moving sideways.
    const int dx=0, dy=120, dz=0;
    const bool legacyCatch=dx*dx+dy*dy+dz*dz<133*133;
    using namespace FugaCatch;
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
        Round flight;
        CHECK(flight.Pickup(2,0,0) && flight.Drop(2));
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
        CHECK(!flight.Pickup(3,request,555) && flight.Pickup(3,3,555) && !flight.Pickup(4,3,555));
    }
    // A parked car starts at its new pose. No chord through a teleported opening.
    const Pose reset={{10000,0,0},1,0};
    const Pose original={{-300,0,0},1,0};
    const Pose moved={{300,0,0},1,0};
    CHECK(cast(original.Local({-186,0,95}),moved.Local({-186,0,47})).kind!=None);
    CHECK(cast(moved.Local({-186,0,95}),moved.Local({-186,0,47})).kind==None);
    CHECK(cast(reset.Local({-186,0,95}),reset.Local({-186,0,50})).kind==None);
    for (unsigned mask=0;mask<64;++mask)
    {
        const int seat=FugaTeams::NextSeat(mask);
        if (mask==63) { CHECK(seat==-1); continue; }
        CHECK(seat>=0 && seat<6 && !(mask & (1u<<seat)));
        int west=0,east=0;
        for (int i=0;i<3;++i) { west+=(mask>>i)&1; east+=(mask>>(3+i))&1; }
        CHECK((seat>=3)==(east<west));
        CHECK(FugaTeams::NextSeat(mask | (1u<<seat))!=seat);
    }
    Round game;
    CHECK(!game.Pickup(-1,0,0));
    CHECK(game.Pickup(17,0,0));
    CHECK(!game.Pickup(18,0,0));
    CHECK(!game.Drop(18));
    game.Advance(100,true,false);
    game.Advance(2099,true,false);
    CHECK(game.Outcome == Result::Open);
    CHECK(game.Drop(17));
    CHECK(game.Started < 0);
    CHECK(!game.Pickup(18,0,3000));
    CHECK(game.Pickup(18,2,3000));
    game.Advance(178000,true,true);
    game.Advance(180000,true,true);
    CHECK(game.Outcome == Result::East);
    CHECK(!game.Drop(18));
    game.Advance(181000,false,false);
    CHECK(game.Outcome == Result::East);

    Round extra;
    CHECK(extra.Pickup(4,0,179800));
    extra.Advance(179999,true,false);
    extra.Advance(180001,true,false);
    CHECK(extra.Outcome == Result::Open);
    extra.Advance(181999,true,false);
    CHECK(extra.Outcome == Result::West);

    Round lost;
    CHECK(lost.Pickup(5,0,179900));
    lost.Advance(179950,true,false);
    lost.Advance(180010,false,false);
    CHECK(lost.Outcome == Result::Expired);
    Round late;
    CHECK(!late.Pickup(4,0,180000));
    late.Advance(180000,true,false);
    CHECK(late.Outcome == Result::Expired);
    Plate target;
    CHECK(AfterHit(100,true,false,93)==100);
    CHECK(AfterHit(100,false,true,60)==100);
    CHECK(AfterHit(100,false,false,Designs[1].At(HitZone::Torso))==76);
    CHECK(AfterHit(100,false,false,Designs[0].At(HitZone::Torso))==69);
    CHECK(AfterHit(20,false,false,31)==0);
    CHECK(AfterHit(0,false,false,35)==0);
    CHECK(AfterHit(100,false,false,Designs[3].At(HitZone::Head))==0);
    // Damage falls with distance: full close in, a fixed floor far away.
    for (const auto& D:Designs)
    {
        CHECK(D.Scale(0)==1. && D.Scale(D.Near)==1. && D.Scale(D.Far)==D.Floor && D.Scale(D.Far*4)==D.Floor);
        CHECK(D.Floor>0. && D.Floor<1. && D.Near<D.Far);
        for (int M=1;M<400;++M) CHECK(D.Scale(M)<=D.Scale(M-1));
    }
    CHECK(DamageProfile::Round(Designs[0].At(HitZone::Head)*Designs[0].Scale(15))==93);
    CHECK(DamageProfile::Round(Designs[0].At(HitZone::Head)*Designs[0].Scale(40))==72);
    CHECK(DamageProfile::Round(Designs[0].At(HitZone::Head)*Designs[0].Scale(100))==51);
    CHECK(DamageProfile::Round(7*Designs[2].At(HitZone::Torso)*Designs[2].Scale(30))==17);
    CHECK(FacetDamage(false)==35 && FacetDamage(true)==65);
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
    Round interrupted;
    CHECK(interrupted.Pickup(12,0,50));
    interrupted.Advance(100,true,false);
    CHECK(interrupted.Drop(12) && !interrupted.Drop(12));
    CHECK(interrupted.Started==-1 && interrupted.Owner==-1);
    CHECK(!interrupted.Pickup(14,1,200));
    CHECK(interrupted.Pickup(14,2,200));
    interrupted.Advance(2100,true,true);
    CHECK(interrupted.Outcome==Result::Open);
    CHECK(target.Remaining == 3);
    CHECK(target.Hit(0) && target.Remaining == 2);
    CHECK(target.Hit(100) && target.Remaining == 1);
    CHECK(target.Hit(200) && target.Remaining == 0);
    CHECK(!target.Hit(1799) && target.Remaining == 0);
    CHECK(target.Hit(1800) && target.Remaining == 2);
    return 0;
}

#ifndef FUGA_NO_CRT
int main() { return RunTests(); }
#endif
