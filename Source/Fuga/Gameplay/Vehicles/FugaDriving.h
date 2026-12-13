#pragma once

// Server simulation. Signed cm/s and degrees. Keep travel separate from chassis
// heading so a handbrake turn retains momentum across the apex.
namespace FugaDriving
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

    // Arcade balance only. Speeds are signed cm/s. Treat two GTs as equal masses.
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
    constexpr int CrashCost(float closing,bool pair)
    {
        if (closing<170.f) return 0;
        const float k=Cap((closing-170.f)/(pair ? 5200.f : 2780.f),0.f,1.f);
        const float scaled=pair ? 98.f*k*k : 55.f*k*(.60f+.40f*k);
        return 2+int(scaled+.5f);
    }
    constexpr bool CanIgnite(bool pair,float closing) { return pair && closing>=4400.f; }
    constexpr float Exchange(float closing)
    {
        return closing>0 ? closing*(closing>170.f ? .565f : .5f) : 0.f;
    }
    // Rectangular rigid bodies, mass normalised to one GT. All distances in cm.
    constexpr float HalfLength=222.f,HalfWidth=107.f;
    constexpr float Inertia=(HalfLength*HalfLength+HalfWidth*HalfWidth)/3.f;
    constexpr float NormalImpulse(float closing,float leverA,float leverB)
    {
        return 2.f*Exchange(closing)/(2.f+(leverA*leverA+leverB*leverB)/Inertia);
    }
    constexpr float SpinDegrees(float moment) { return moment*57.29578f/Inertia; }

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

    struct Tune { float ForwardSpeed=2950.f; float Acceleration=1.f; };

    inline float Advance(float dt,float throttle,float steering,bool handbrake,
                         float& speed,float& rack,float& slip,Tune tune={})
    {
        const float v=Abs(speed);
        const float k=Cap(v/2950.f,0,1);
        const bool slide=handbrake && speed>610 && steering!=0 && throttle>=0;
        const bool stop=handbrake && !slide;
        const float target=stop ? 0.f : slide ? (throttle>0 ? 1680.f : 0.f)
                                               : throttle*(throttle<0 ? 980.f : tune.ForwardSpeed);
        const float rate=stop ? 3900.f : slide ? (speed<target ? 420.f : 880.f)
            : throttle*speed<0 ? 3450.f : !throttle ? 530.f+360.f*k : (1770.f-910.f*k)*tune.Acceleration;
        speed=Approach(speed,target,rate*dt);
        rack=Approach(rack,steering,dt*(steering*rack<=0 ? 10.f : 6.8f));
        const float yawLimit=slide ? 145.f : 123.f-37.f*k;
        const float yaw=Cap(speed*.132f,-yawLimit,yawLimit)*rack*dt;
        const float grip=slide ? 2.45f : (slip*steering>0 ? 13.f : 8.6f);
        const float limit=Cap((speed-260.f)*.043f,0.f,39.f);
        slip=Cap((slip-yaw)/(1.f+grip*dt),-limit,limit);
        if (!speed) rack=slip=0;
        return yaw;
    }
}
