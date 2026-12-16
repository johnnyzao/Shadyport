#pragma once

// Server simulation. Signed cm/s and degrees. Keep travel separate from chassis
// heading so a handbrake turn retains momentum across the apex.
namespace ShadyportDriving
{
    constexpr float Abs(float x) { return x < 0 ? -x : x; }
    constexpr float Cap(float x,float low,float high) { return x<low ? low : x>high ? high : x; }
    constexpr float Approach(float x,float to,float delta) { return x+Cap(to-x,-delta,delta); }

    struct Contact
    {
        float Closing;
        float Grip;
        float Rebound;
    };

    // Components perpendicular and parallel to the obstacle, in cm/s.
    constexpr Contact AgainstWall(float normalSpeed)
    {
        const float closing=Cap(-normalSpeed,0.f,4000.f);
        const float impact=Cap((closing-170.f)/2780.f,0.f,1.f);
        return {closing,1.f-impact*.16f,275.f*impact};
    }

    // A solid glazed barrier still blocks travel. The pane gives and returns
    // less energy than concrete. A glazed facade over a wall keeps wall support.
    constexpr Contact AgainstPane(float normalSpeed)
    {
        const Contact wall=AgainstWall(normalSpeed);
        return {wall.Closing,1.f-(1.f-wall.Grip)*.55f,wall.Rebound*.24f};
    }

    // Damage rules use signed speeds in cm/s.
    constexpr int DisabledAt=20;
    // Authored zones on the fictional GT. Use the undamaged mesh position
    // so a bent panel never changes its game region. Glass and trim are inert.
    enum class Module : unsigned char { None, Motor, Reserve };
    constexpr Module ModuleAt(float x,float y,float z)
    {
        if (Abs(y)>56.f || z<24.f || z>94.f) return Module::None;
        return x>111.f ? Module::Motor : x<-125.f ? Module::Reserve : Module::None;
    }
    constexpr int CriticalLimit=50, CriticalCost=2;
    constexpr int Cutoff=(100-DisabledAt)/CriticalCost;
    static_assert(CriticalLimit*CriticalCost==100);
    // Previous crash damage can stop a GT early, but never primes a burst.
    constexpr int Remaining(int hp,int critical)
    {
        return hp==0 || critical>=CriticalLimit ? 0 : hp<=CriticalCost ? 1 : hp-CriticalCost;
    }
    // Keep enough power to drive out of a scrape and reach another meaningful impact.
    constexpr float Power(int hp) { return hp<=DisabledAt ? 0.f : Cap(.73f+.0027f*hp,0.f,1.f); }
    constexpr int CrashCost(float closing,bool pair,float mass=1.f)
    {
        if (closing<170.f) return 0;
        const float k=Cap((closing-170.f)/(pair ? 5200.f : 2780.f),0.f,1.f);
        const float scaled=pair ? 98.f*k*k : 55.f*k*(.60f+.40f*k);
        // Blend chassis protection with inverse mass, keeping GT costs unchanged.
        return int((2.f+scaled)*(2.f/(1.f+mass))+.5f);
    }
    constexpr bool CanIgnite(bool pair,float closing) { return pair && closing>=4400.f; }
    constexpr float Exchange(float closing)
    {
        return closing>0 ? closing*(closing>170.f ? .565f : .5f) : 0.f;
    }
    // Mass is relative to the Maré GT. All distances are in cm.
    constexpr float HalfLength=222.f,HalfWidth=107.f;
    struct Body
    {
        float HalfLength=ShadyportDriving::HalfLength, HalfWidth=ShadyportDriving::HalfWidth, Mass=1.f;
        constexpr float InvMass() const { return 1.f/Mass; }
        constexpr float InvInertia() const { return 3.f/(Mass*(HalfLength*HalfLength+HalfWidth*HalfWidth)); }
    };
    constexpr float EffectiveInvMass(Body a,Body b,float leverA,float leverB)
    {
        return a.InvMass()+b.InvMass()+leverA*leverA*a.InvInertia()+leverB*leverB*b.InvInertia();
    }
    constexpr float NormalImpulse(float closing,float leverA,float leverB,Body a={},Body b={})
    {
        return 2.f*Exchange(closing)/EffectiveInvMass(a,b,leverA,leverB);
    }
    constexpr float SpinDegrees(float moment,Body body={}) { return moment*57.29578f*body.InvInertia(); }

    // Three independently retained creases on each side, ordered rear to nose.
    // Blend near a seam rather than snapping a dent between adjacent panels.
    constexpr unsigned long long SideDent(unsigned long long packed,bool right,float along,int cost)
    {
        const float k=Cap(Abs(along)/(HalfLength*.73f),0.f,1.f);
        const int tip=int(cost*k+.5f);
        const int offset=right ? 3 : 0;
        for (int i=0;i<2;++i)
        {
            const int shift=8*(offset+(i==0 ? 1 : (along<0 ? 0 : 2)));
            const int level=int((packed>>shift)&255ull)+(i==0 ? cost-tip : tip);
            packed=(packed & ~(255ull<<shift))|((level>100 ? 100ull : (unsigned long long)level)<<shift);
        }
        return packed;
    }

    constexpr unsigned Dent(unsigned packed,int zone,int cost)
    {
        const int shift=8*zone;
        const int value=int((packed>>shift)&255u)+cost;
        return (packed & ~(255u<<shift)) | (unsigned(value>100 ? 100 : value)<<shift);
    }

    struct Tune
    {
        float ForwardSpeed=2950.f, Acceleration=1.f;
        float Wheelbase=292.f, DriftYaw=1.f;
        float Mass=1.f, ReverseSpeed=980.f;
        float BrakeForceN=0.f;
        constexpr float Kilograms() const { return Mass*1500.f; }
        // Larger brakes and tyres compensate for part of the extra load.
        constexpr float DriveResponse() const { return Acceleration/(1.f+.10f*(Mass-1.f)); }
        constexpr float StopRate(bool handbrake) const
        {
            // Dry road. Limit force by available grip and convert m/s² to cm/s².
            if (BrakeForceN>0) return 100.f*Cap(BrakeForceN/Kilograms(),0.f,.95f*9.81f);
            return (handbrake ? 3900.f : 3450.f)/(1.f+.30f*(Mass-1.f));
        }
        constexpr float Steering() const { return 1.f/(1.f+.18f*(Mass-1.f)); }
    };

    // Models select a class. Only geometry and contact points vary within it.
    enum class VehicleClass : unsigned char { Supercar, Compact, Van, OffRoad, SportSUV, SportSedan, Count };
    constexpr Tune Profile(VehicleClass type)
    {
        // Forward limit, engine response, effective wheelbase, drift yaw, mass, reverse limit.
        constexpr Tune sport={2870.f,.38f,305.8f,.98f,1.4f,760.f,18500.f};
        constexpr Tune profiles[]={
            {},
            {2080.f,.85f,238.5f,1.03f,.73f,820.f},
            {1860.f,.68f,286.8f,.94f,1.48f,680.f},
            {2310.f,.79f,493.5f,.88f,2.95f,590.f},
            sport,
            {sport.ForwardSpeed,sport.Acceleration,316.4f,sport.DriftYaw,sport.Mass,sport.ReverseSpeed,sport.BrakeForceN}
        };
        static_assert(sizeof(profiles)/sizeof(Tune)==int(VehicleClass::Count));
        return profiles[int(type)];
    }

    // A handbrake at parking speed mainly stops the wheels. Build up rear
    // slip between 22 and 68 km/h, with a smooth transition at both ends.
    constexpr float DriftFactor(float speed)
    {
        const float t=Cap((speed-600.f)/1300.f,0.f,1.f);
        return t*t*(3.f-2.f*t);
    }

    inline void CoastSideways(float dt,float& speed,float& rack,float& slip)
    {
        // Keep the ground heading while the tyres scrub off lateral speed.
        speed=Approach(speed,0.f,dt*(1850.f+18.f*Abs(slip)));
        rack=Approach(rack,0.f,dt*10.f);
        if (!speed) slip=0;
    }

    struct BicaState
    {
        float Entry=0;
        bool Braking=false;
    };

    inline float Advance(float dt,float throttle,float steering,bool handbrake,
                         float& speed,float& rack,float& slip,Tune tune={},BicaState* bica=nullptr)
    {
        const float v=Abs(speed);
        const float k=Cap(v/2950.f,0,1);
        // A continuous S press that started in forward motion ends at rest.
        if (bica) bica->Braking=throttle<0 && (speed>0 || bica->Braking);
        const bool braking=bica && bica->Braking;
        // Keep driving through the turn and through brief steering reversals.
        const bool powered=bica && handbrake && throttle>0 && speed>0 &&
            (steering!=0 || Abs(slip)>7.f || bica->Entry>0);
        const bool slide=powered || (handbrake && speed>600.f && (throttle>=0 || braking) &&
            (steering!=0 || Abs(slip)>7.f));
        const bool stop=handbrake && !slide;
        const float target=braking || stop || slide ? 0.f : throttle*(throttle<0 ? tune.ReverseSpeed : tune.ForwardSpeed);
        // The rear wheels scrub more speed as the car turns sideways.
        const float sideways=Abs(slip);
        const float coast=530.f+360.f*k;
        const float rate=braking ? tune.StopRate(handbrake) : stop ? tune.StopRate(true) : slide ? (throttle>0 ? 155.f+5.f*sideways : coast+3.f*sideways)
            : throttle*speed<0 ? tune.StopRate(false) : !throttle ? coast : (1770.f-910.f*k)*tune.DriveResponse();
        // Tyre scrub increases with speed, steering load and actual sideslip.
        // Apply it even off the handbrake, without reversing through zero.
        if (bica && speed>0)
        {
            const float lock=rack*rack;
            const float lateral=Cap(sideways/31.f,0.f,1.f);
            const float load=Cap(v/2080.f,0.f,1.f);
            const float scrub=load*(lock*(slide ? 350.f : 1050.f)+900.f*lateral);
            const float drive=throttle>0 && !handbrake ? rate*(1.f-.8f*lock*load) : rate;
            if (powered)
            {
                // Wheel torque balances rear brake drag and tyre scrub at speed.
                const float traction=throttle*1250.f;
                const float resistance=load*(850.f+700.f*(1.f-lock))+scrub;
                speed=Cap(speed+(traction-resistance)*dt,0.f,tune.ForwardSpeed);
            }
            else speed=Approach(Approach(speed,target,drive*dt),0.f,scrub*dt);
        }
        else speed=Approach(speed,target,rate*dt);
        // Only the Bica supplies persistent handbrake engagement.
        float yawScale=1.f;
        if (bica)
        {
            const float entry=Approach(bica->Entry,slide ? 1.f : 0.f,dt/(powered ? .26f : slide ? .38f : .23f));
            bica->Entry=speed>0 ? entry : 0.f;
            if (slide) yawScale=(powered ? .77f : .70f)*(.48f+.52f*entry*entry*(3.f-2.f*entry));
            if (!steering && sideways>2.f && speed>0)
                steering=Cap(slip/32.f,-.64f,.64f);
        }
        rack=Approach(rack,steering,dt*tune.Steering()*(steering*rack<=0 ? 12.f : 8.f));
        const float cornering=Cap(292.f/tune.Wheelbase*tune.Steering(),.55f,1.22f);
        const float drift=powered ? DriftFactor(speed*1.17f) : DriftFactor(speed);
        if (powered) yawScale*=Cap(speed/600.f,0.f,1.f);
        const float rotation=slide ? (43.f+136.f*drift)*tune.DriftYaw*yawScale
                                   : Cap(speed*.132f,-123.f,123.f-37.f*k)*cornering;
        // Ease the rotation near the apex and regain grip when steering unwinds.
        const float yaw=rotation*rack*dt*(slide ? 1.f-.18f*Cap((sideways-24.f)/16.f,0.f,1.f) : 1.f);
        const float grip=slide ? (1.2f+3.6f*(1.f-drift)*(1.f-drift))*(bica ? 2.1f : 1.f)
                               : (slip*steering>0 ? 13.f : 8.6f+3.4f*Cap((sideways-7.f)/10.f,0.f,1.f));
        const float limit=Cap((speed-170.f)*.035f,0.f,7.f)+(slide ? (bica ? 24.f : 36.f) : 66.f)*drift;
        slip=Cap((slip-yaw)/(1.f+grip*dt),-limit,limit);
        if (speed<=0) slip=0;
        if (!speed) rack=0;
        return yaw;
    }
}
