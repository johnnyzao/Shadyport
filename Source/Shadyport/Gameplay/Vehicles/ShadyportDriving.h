#pragma once

#include "ShadyportTyres.h"

#ifndef SHADYPORT_NO_CRT
#include <cmath>
#endif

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
    // Keep fractional damage on the server. Integrity itself stays a replicated byte.
    constexpr int DamageScale=1000;
    struct CrashCurve
    {
        int At40=17, At60=14, At80=10, AtTop=8;
        static constexpr int Units(int hits)
        {
            return ((100-DisabledAt)*DamageScale+hits-1)/hits;
        }
        constexpr int Wall(float closing,float top) const
        {
            if (closing<30.f/.036f) return 0;
            const float kmh=closing*.036f;
            const float end=Cap(top*.036f,70.f,100.f);
            const float high=Cap(end-5.f,65.f,80.f);
            const auto blend=[kmh](float a,float b,int from,int to)
            {
                return from+int((to-from)*Cap((kmh-a)/(b-a),0.f,1.f)+.5f);
            };
            if (kmh<40) return blend(30,40,Units(2*At40),Units(At40));
            if (kmh<60) return blend(40,60,Units(At40),Units(At60));
            if (kmh<high) return blend(60,high,Units(At60),Units(At80));
            return blend(high,end,Units(At80),Units(AtTop));
        }
    };
    constexpr bool CanIgnite(bool pair,float closing) { return pair && closing>=4400.f; }
    constexpr float Exchange(float closing)
    {
        return closing>0 ? closing*(closing>170.f ? .565f : .5f) : 0.f;
    }
    // Mass is relative to a standard supercar. All distances are in cm.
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
    struct PairImpulse { float Normal, Tangent; };
    constexpr PairImpulse SolvePair(float closing,float slip,float na,float nb,float ta,float tb,Body a,Body b)
    {
        if (closing<=0) return {0,0};
        // At a corner, either impulse changes both components of contact velocity.
        const float n=EffectiveInvMass(a,b,na,nb), t=EffectiveInvMass(a,b,ta,tb);
        const float cross=na*ta*a.InvInertia()+nb*tb*b.InvInertia();
        const float delta=2.f*Exchange(closing);
        const float grip=(slip-cross*delta/n)/(t-cross*cross/n);
        const float push=(delta-cross*grip)/n;
        constexpr float friction=.24f;
        if (Abs(grip)<=friction*push) return {push,grip};
        const float ratio=grip<0 ? -friction : friction;
        const float limited=delta/(n+cross*ratio);
        return {limited,limited*ratio};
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

    inline float Sqrt(float x)
    {
#ifdef SHADYPORT_NO_CRT
        return __builtin_sqrtf(x);
#else
        return std::sqrt(x);
#endif
    }
    // Short series keep the rules independent of the C runtime. Inputs stay within a half turn.
    // Extra lateral grip for a light, immediate turn-in. Slides keep the plain tyre values.
    constexpr float CorneringAid=1.3f;
    constexpr float Pi=3.14159265f, Degree=Pi/180.f, Gravity=9.81f;
    constexpr float Sin(float x)
    {
        if (x>Pi*.5f) x=Pi-x; else if (x<-Pi*.5f) x=-Pi-x;
        const float q=x*x;
        return x*(1.f-q/6.f*(1.f-q/20.f*(1.f-q/42.f*(1.f-q/72.f*(1.f-q/110.f)))));
    }
    constexpr float Cos(float x) { return Sin(Pi*.5f-Abs(x)); }
    // Angle of (x,y) for x>=0.
    constexpr float Angle(float y,float x)
    {
        const float h=Abs(y);
        if (!h) return 0.f;
        const bool steep=h>x;
        const float z=steep ? x/h : h/x, q=z*z;
        const float r=z*(.9998660f+q*(-.3302995f+q*(.1801410f+q*(-.0851330f+.0208351f*q))));
        const float full=steep ? Pi*.5f-r : r;
        return y<0 ? -full : full;
    }

    // Arcade tyre model and class defaults.
    struct Tune
    {
        float ForwardSpeed=5500.f, ReverseSpeed=1520.f;  // cm/s
        float Wheelbase=292.f;  // cm
        float Mass=1.f;         // Relative to the GT. Used by collisions and drift response.
        float Drive=.34f, FrontDrive=0.f, Drag=9.2f;  // g in a 1:1 gear, share, 1e-4/m
        float Brake=.8f;
        float Lock=43.f;                           // Front wheels, degrees.
        float Grip=2.6f, SlideGrip=2.15f, Peak=22.5f;  // g, g, degrees of tyre slip
        float YawInertia=1.6f;
        float DriftPace=14.f, DriftAngle=.73f; // m/s and radians under power
        bool ScaleDriftInertia=false;
        // Static front share, centre height and body width (metres). Rear tandem is grouped.
        float FrontShare=.5f, CentreHeight=0.f, Width=2.14f, StockInertia=0.f;
        bool SmoothDrift=false;
        bool Integrated=false;
        bool ProgressiveDrift=false;
        float RoadLimit=0.f;
        float RearBreakaway=0.f;
        float TurnIn=1.f, RoadScrub=1.f, PeakCornerG=1.15f, SlideOnset=0.f;
        float PoweredResponse=1.f;
        float SmoothAngle=.51f, DriftCarry=0.f, DriftYawLimit=2.24f;
        float RearLockGrip=0.f, DriftEntryBoost=0.f, CoastGripLead=0.f;
        bool SingleTrack=false;
        float SustainedDriftAssist=0.f;
        float SlideResponse=0.f; // Garage-specific tyre loading rate relative to the GT.
        CrashCurve Resistance{};
        // Normal closing speed in cm/s. Panel in the receiving vehicle's frame:
        // 0 nose, 1 rear, 2/3 sides. Obstacles retain the original wall curve.
        constexpr int CollisionUnits(float closing,float otherMass=0.f,int panel=0) const
        {
            const int units=Resistance.Wall(closing,ForwardSpeed);
            if (!units || otherMass<=0) return units;
            const float kmh=closing*.036f;
            // Keep 40% of the mass advantage around an equal split.
            const float bias=.40f*(otherMass/(Mass+otherMass)-.5f);
            // Relative speed can exceed either vehicle's own speed limit.
            const float severity=.50f+.28f*Cap((kmh-30.f)/70.f,0.f,1.f)
                                     +.20f*Cap((kmh-100.f)/60.f,0.f,1.f);
            const float zone=panel==0 ? 1.f : panel==1 ? .70f : .85f;
            return int(units*(severity+bias)*zone+.5f);
        }
        constexpr float DriftResponse() const
        {
            // Longer, heavier models take longer to reverse yaw. The compact is the reference.
            if (!ScaleDriftInertia) return 1.f;
            const float stock=StockInertia>0 ? StockInertia : YawInertia;
            return Cap(1.f/(1.f+.16f*(Mass-.73f)+.0015f*(Wheelbase-238.5f)+.10f*(stock-1.1f)),.63f,1.f)*stock/YawInertia;
        }
        constexpr float Kilograms() const { return Mass*1500.f; }
        // m/s². The gearbox is continuous, from a 3.33 first gear to a .9 top gear.
        float Launch=0.f, Falloff=0.f, GearSpeed=0.f;
        float BrakeSizing=0.f;
        constexpr float DriveForce(float v) const
        {
            const float ratio=v>0 ? .9f*.01f*(GearSpeed>0 ? GearSpeed : ForwardSpeed)/v : 3.33f;
            return Drive*Gravity*Cap(ratio,.9f,3.33f);
        }
        // Arcade service brake in m/s². Launch and rated speed proxy brake
        // sizing; heavier bodies need more distance for the same equipment.
        constexpr float ServiceBrake() const
        {
            const float kmh=ForwardSpeed*.036f;
            if (SingleTrack)
                return 9.5f+.30f*Launch+.009f*(kmh-105.f)-4.f*(Mass-.29f);
            if (SlideResponse<=0.f) return 1.15f*BrakeForce();
            const float rated=10.4f+.55f*(BrakeSizing>0 ? BrakeSizing : Launch)+.042f*(kmh-65.f)-1.85f*(Mass-.73f);
            return Cap(rated,8.f,.9f*Grip*Gravity);
        }
        constexpr float BrakeForce() const { return Gravity*Cap(2.2f*Brake,0.f,Grip*.9f); }
        // Share of the axle load that a tyre turns into lateral force at a given slip.
        constexpr float Curve(float radians) const
        {
            const float x=Abs(radians)/(Peak*Degree);
            const float f=x<1.f ? Grip*x*(2.f-x) : Approach(Grip,SlideGrip,(x-1.f)*.5f*(Grip-SlideGrip));
            return radians<0 ? -f : f;
        }
    };

    // Models select a class. Only geometry and contact points vary within it.
    enum class VehicleClass : unsigned char { Supercar, Compact, Van, OffRoad, SportSUV, SportSedan, TouringBike, StreetBike, Count };
    constexpr Tune Profile(VehicleClass type)
    {
        // Forward and reverse limits, wheelbase, mass | drive, front share, drag | brake | lock | grip, slide, peak | inertia.
        constexpr Tune profiles[]={
            {},                                                                          // Supercar
            {4700.f,1350.f,238.5f,.73f, .29f,.50f,11.6f, .60f,35.f, 2.30f,2.05f,22.f,1.1f},   // Compact
            {4800.f,1300.f,286.8f,1.48f,.18f,0.f,6.f,    .60f,35.f, 1.80f,1.55f,22.f,1.5f,13.5f,.72f,true},   // Van
            {4350.f,1370.f,493.5f,2.95f,.28f,.35f,13.f,  .60f,35.f, 2.00f,1.70f,19.f,1.3f,13.f,.715f,true},   // Off-road
            {5600.f,1550.f,305.8f,1.40f,.32f,.40f,9.f,   .80f,37.5f,2.30f,2.00f,14.f,1.6f,14.8f,.725f,true},   // Sport SUV
            {5550.f,1500.f,316.4f,1.40f,.30f,0.f,7.25f,  .95f,40.f, 2.55f,2.25f,20.5f,1.8f,15.3f,.745f,true},  // Sport sedan
            {6000.f,240.f,174.455f,.34f,.38f,0.f,7.f, .95f,29.f,2.4f,2.1f,18.f,1.35f},
            {5300.f,240.f,165.6f,.29f,.33f,0.f,8.f, .85f,32.f,2.3f,2.f,18.f,1.25f}
        };
        static_assert(sizeof(profiles)/sizeof(Tune)==int(VehicleClass::Count));
        // Forward limits in km/h and net straight-line acceleration in m/s².
        struct Pace { float Kmh, Launch, Falloff; };
        constexpr Pace pace[]={
            {}, {75,5.53f,.127f}, {85,4.31f,.108f}, {100,6.65f,.175f},
            {125,9.08f,.2044f}, {132,7.80f,.156f}, {135,9.3f,.22f}, {105,7.6f,.222f}
        };
        static_assert(sizeof(pace)/sizeof(Pace)==int(VehicleClass::Count));
        Tune car=profiles[int(type)];
        // Full-health wall strikes to immobilisation, in VehicleClass order.
        constexpr CrashCurve resistance[]={
            {17,14,10,8}, {14,11,8,6}, {23,19,15,12}, {27,23,19,15},
            {20,16,13,10}, {20,16,13,10}, {10,7,5,4}, {10,7,5,4}
        };
        static_assert(sizeof(resistance)/sizeof(CrashCurve)==int(VehicleClass::Count));
        car.Resistance=resistance[int(type)];
        car.SingleTrack=type==VehicleClass::TouringBike || type==VehicleClass::StreetBike;
        const auto target=pace[int(type)];
        if (target.Kmh>0)
        {
            car.GearSpeed=car.ForwardSpeed; // Preserve the reverse gear curve.
            car.ForwardSpeed=target.Kmh/.036f;
            car.Launch=target.Launch;
            car.Falloff=target.Falloff;
        }
        // Compact: keep an initial flick, then support the rear on sustained slides.
        if (type==VehicleClass::Compact)
        {
            car.DriftAngle=.53f;
            car.DriftEntryBoost=.18f;
            car.RearLockGrip=.98f;
        }
        return car;
    }

    // The approved handling study: every class at 100% grip.
    constexpr Tune PreviewProfile(VehicleClass type)
    {
        struct Balance { float Front,Height,Width; };
        constexpr Balance setup[]={
            {.48f,.47f,2.14f}, {.59f,.54f,1.64f}, {.56f,.78f,1.88f},
            {.36f,1.08f,2.98f}, {.54f,.73f,2.28f}, {.52f,.59f,2.08f}, {.50f,.65f,.92f}, {.49f,.62f,.85f}
        };
        static_assert(sizeof(setup)/sizeof(Balance)==int(VehicleClass::Count));
        Tune tune=Profile(type);
        const auto balance=setup[int(type)];
        tune.FrontShare=balance.Front;
        tune.CentreHeight=balance.Height;
        tune.Width=balance.Width;
        tune.StockInertia=tune.YawInertia;
        tune.SmoothDrift=true;
        if (type==VehicleClass::Supercar || type==VehicleClass::SportSUV) tune.DriftCarry=.55f;
        if (type==VehicleClass::SportSedan) { tune.DriftCarry=.85f; tune.DriftYawLimit=2.34f; }
        // Rear tandem carries 64% of the load. Keep a usable slide angle.
        if (type==VehicleClass::OffRoad) tune.SmoothAngle=.55f;
        if (type==VehicleClass::OffRoad) tune.YawInertia=1.15f;
        return tune;
    }

    // Keep normal tyre loads and service braking outside the balance trial.
    constexpr Tune FleetProfile(VehicleClass type,int variant,bool balanceTrial=false)
    {
        const Tune trial=PreviewProfile(type);
        if (trial.SingleTrack) return balanceTrial ? trial : Profile(type);
        Tune car=balanceTrial || variant==7 ? trial : Profile(type);
        // Garage order from the Sturm. Preserve the existing reverse gearing and damage curves.
        // Net m/s² after mass and traction. Keep brake sizing independent of engine tuning.
        // Breakaway is the extra rear grip loss under power at full lock.
        struct Performance { float Kmh, Launch, Falloff, BrakeSizing, Breakaway; };
        constexpr Performance road[]={
            {150,11.8f,.254f,9.65f,.14f}, // Sturm
            {}, {}, // Motorcycles keep their class.
            {110,8.8f,.245f,7.5f,.12f}, // Auroch: AWD launch, steeper SUV falloff.
            {105,7.6f,.215f,6.9f,.05f}, // Tartan: hot hatch, the slowest of the small cars.
            {120,8.35f,.205f,7.2f,.10f}, // Stern: rear drive, stronger rolling pull.
            {125,9.15f,.2185f,7.8f,.03f}, // Nightline: all-wheel drive, a harder launch than the Sopra.
            {115,8.2f,.21f,7.2f,.08f}, // Kouki: rear drive, between the Tartan and the Stern.
            {125,8.9f,.212f,7.8f,.10f}, // Sopra: rear drive, the pace of the Nightline with a softer launch.
            {140,10.7f,.24f,8.9f,.04f}, // Rennard: all-wheel drive with the engine behind, just under the Sturm.
            {75,4.45f,.129f,4.45f,.14f}, // Proxity
            {90,5.95f,.188f,5.95f,.235f} // Ironhorn
        };
        if (variant==11)
        {
            // The compact class on a longer and heavier chassis.
            car.Wheelbase=262.5f;
            car.Mass=.92f;
            car.YawInertia=1.25f;
        }
        if (variant==12) car.Wheelbase=310.6f;
        if (variant==13)
        {
            car.Wheelbase=266.5f;
            car.Mass=1560.f/1500.f;
        }
        if (variant==14)
        {
            car.Wheelbase=252.5f;
            car.Mass=.86f;
        }
        if (variant==15)
        {
            car.Wheelbase=255.f;
            car.Mass=1585.f/1500.f;
        }
        if (variant==16)
        {
            car.Wheelbase=245.f;
            car.Mass=1640.f/1500.f;
            car.FrontDrive=.3f; // The class only drives the rear.
        }
        if (variant==17)
        {
            car.Wheelbase=297.5f;
            car.FrontDrive=1.f; // The class drives the rear.
        }
        if (variant==18)
        {
            // Two axles instead of the three of the class, and lighter.
            car.Wheelbase=379.1f;
            car.Mass=2.1f;
        }
        if (variant==7 || (variant>=10 && variant<=18))
        {
            const auto spec=road[variant-7];
            if (!car.GearSpeed) car.GearSpeed=car.ForwardSpeed;
            car.ForwardSpeed=spec.Kmh/.036f;
            car.Launch=spec.Launch;
            car.BrakeSizing=spec.BrakeSizing;
            car.Falloff=spec.Falloff;
            car.RearBreakaway=spec.Breakaway;
        }
        car.SmoothDrift=true;
        // Longer wheelbases and heavier bodies take longer to load the rear.
        const float body=variant==7 ? 1.24f : 1.f;
        car.SlideResponse=body*Cap(1.05f-.40f*(car.Mass-1.f)-.002f*(car.Wheelbase-292.f),.75f,1.30f);
        car.DriftCarry=trial.DriftCarry;
        car.DriftYawLimit=trial.DriftYawLimit;
        // The slide solver already scales the angle by front axle load.
        float angle=.51f;
        switch (type)
        {
        case VehicleClass::Compact: angle=.54f; break;
        case VehicleClass::Van:
            // Let the longer wheelbase set turn-in, then catch the rear before it spins.
            angle=.46f;
            car.RearLockGrip=.92f;
            car.CoastGripLead=.035f; // Radians earlier on a closed throttle.
            break;
        case VehicleClass::OffRoad:
            // Both rear axles share the rear contact model. Keep the
            // mass-based turn-in and add lateral support beyond 0.15 rad.
            angle=.44f;
            car.RearLockGrip=.90f;
            car.CoastGripLead=-.05f;
            car.SustainedDriftAssist=.35f;
            break;
        case VehicleClass::SportSUV:
            // Let the long wheelbase turn in before adding support at about 8 degrees.
            angle=.48f;
            car.RearLockGrip=.98f;
            car.CoastGripLead=-.045f;
            break;
        case VehicleClass::SportSedan:
            // Match the SUV's powered slide while retaining the sedan's longer wheelbase.
            angle=.48f;
            car.DriftCarry=.55f;
            car.RearLockGrip=.98f;
            car.CoastGripLead=-.10f;
            car.SustainedDriftAssist=.55f;
            car.SlideOnset=22.f;
            break;
        case VehicleClass::Supercar:
            if (variant==7)
            {
                angle=.46f; car.DriftCarry=.38f; car.DriftYawLimit=2.12f;
                car.TurnIn=1.18f;
                car.PeakCornerG=1.60f;
            }
            break;
        default: break;
        }
        car.SmoothAngle=angle/(1.f+.8f*(car.FrontShare-.5f));
        return car;
    }

    inline Tune IntegratedHandling(Tune car,int id)
    {
        if (id!=7) return car;
        car.PeakCornerG=2.1f;
        car.RearLockGrip=.98f;
        car.Integrated=true;
        car.ProgressiveDrift=true;
        if (car.DriftCarry<.38f) car.DriftCarry=.38f;
        return car;
    }

    inline Tune FleetHandlingTrial(Tune car,int id)
    {
        // Lateral acceleration in g at speed. Preserve existing stronger drift carry.
        if (id!=7 || car.SingleTrack) return car;
        car.RoadLimit=2.18f;
        car.ProgressiveDrift=true;
        if (car.DriftCarry<.38f) car.DriftCarry=.38f;
        return car;
    }
    inline void CoastSideways(float dt,float& speed,float& rack,float& slip)
    {
        // Keep the ground heading while the tyres scrub off lateral speed.
        speed=Approach(speed,0.f,dt*(1850.f+18.f*Abs(slip)));
        rack=Approach(rack,0.f,dt*10.f);
        if (!speed) slip=0;
    }

    // Yaw rate in rad/s. It survives between steps, so the body keeps rotating in a slide.
    // Sway is the phase of the tail's wander on flat tyres. It stays put on sound ones.
    constexpr float MinDriftKmh=25.f;
    struct Motion { float Spin=0, SwaySlow=0, SwayFast=0, Recovery=0, Scrub=0, Lean=0, LockIn=0, FastSlide=0, CornerLoad=0; };

    // Returns the yaw of this step in degrees. speed and slip describe the velocity
    // against the chassis. Beyond a quarter turn the car travels backwards.
    inline float Advance(float dt,float throttle,float steering,bool handbrake,
                         float& speed,float& rack,float& slip,Tune tune,Motion& motion,Flats flats={})
    {
        if (!speed) { slip=0; motion.Spin=motion.Recovery=motion.Scrub=motion.Lean=motion.LockIn=motion.FastSlide=0; }
        float forward=.01f*speed*Cos(slip*Degree), side=.01f*speed*Sin(slip*Degree);
        float spin=motion.Spin, heading=0;
        const float base=.01f*tune.Wheelbase, frontArm=base*(1.f-tune.FrontShare), rearArm=base*tune.FrontShare;
        const float inertia=base*base*.07f*tune.YawInertia;
        const float heightRatio=tune.CentreHeight/tune.Width;
        // A flat corner drags and grips less. The car stays drivable and pulls to that side.
        const float frontGrip=1.f-.30f*flats.Front();
        // One rear tyre carries the whole axle. Keep steering recoverable if both tyres fail.
        const float rearLoss=tune.SingleTrack ? .18f+.10f*(1.f-flats.Front()) : .18f;
        const float rearGrip=1.f-rearLoss*flats.Rear();
        const float swayScale=tune.SingleTrack ? 1.f-.2f*flats.Front() : 1.f;
        const float burden=.5f*(flats.Front()+flats.Rear());
        const float scrape=burden*.42f*tune.Drive*Gravity, pull=flats.Lean();
        const float limp=1.f-.42f*burden;
        // Once both rear tyres are gone the tail steps out by itself, and more so on four.
        const float gone=flats.Rear()*(.35f+.65f*flats.Front()), loose=Cap(3.f*(gone-.18f),0.f,1.07f);
        // A loose tail slides early, but the steering eases off before it can swap ends.
        const float ease=1.f-.4f*flats.Rear(), settle=2.2f*(1.f+1.2f*flats.Rear());
        for (float left=dt;left>0;)
        {
            const float h=Cap(left,0.f,1.f/240);
            left-=h;
            float v=Sqrt(forward*forward+side*side);
            const float direction=forward<0 ? -1.f : 1.f;
            const float drift=forward>2.f ? Angle(side,forward) : 0.f;
            const bool braking=throttle*forward<0 && Abs(forward)>.3f;
            // Throttle sustains a short slide until lateral scrub overwhelms drive.
            const bool lowBrake=handbrake && !tune.SingleTrack && v<MinDriftKmh/3.6f;
            if (lowBrake) motion.LockIn=motion.FastSlide=motion.Scrub=0;
            const bool powered=handbrake && !lowBrake && throttle>0 && forward>0 && (steering!=0 || Abs(drift)>.12f);
            const bool locked=handbrake && !lowBrake && !powered && throttle>=0;
            // Keep the entry intact. Ease tyre drag progressively only while driving through a slide.
            const float relief=powered ? tune.SustainedDriftAssist*throttle*Cap((motion.Scrub-1.f)*2.f,0.f,1.f) : 0.f;
            const float response=tune.SlideResponse>0 ? tune.SlideResponse*(powered ? tune.PoweredResponse : 1.f) : 1.f;
            const float fast=tune.SlideResponse>0 ? Cap((v-21.f)/20.f,0.f,1.f) : 0.f;
            motion.LockIn=Approach(motion.LockIn,locked ? 1.f : 0.f,h*(tune.SmoothDrift && steering!=0 ? 3.5f*(response>1.f ? 1.f : response)*(1.f-.25f*fast) : 5.f));
            if (!powered) motion.Lean=0;
            // Keep entry speed influence while the tyres slide. Dissipate
            // energy along travel, without changing the velocity direction.
            if (tune.SlideResponse>0 && throttle>=0 && v>0)
            {
                const float entry=handbrake ? Cap((v-21.f)/12.f,0.f,1.f) : 0.f;
                motion.FastSlide=entry>motion.FastSlide ? entry :
                    Approach(motion.FastSlide,0.f,h*(handbrake ? .08f : 2.f));
                const float lateral=Cap((Abs(side)/v-.08f)/.32f,0.f,1.f);
                const float scrub=motion.FastSlide*lateral*lateral*(powered ? .69f*(1.f-relief)/tune.PoweredResponse : 1.65f);
                const float scale=1.f-h*scrub;
                forward*=scale;
                side*=scale;
                v*=scale;
            }
            else motion.FastSlide=0;
            // Blend out only after an actual slide, never after straight braking.
            if (handbrake) motion.Recovery=Cap((Abs(drift)-.07f)/.22f,0.f,1.f);
            else if (forward<=2.f) motion.Recovery=0;
            const float recovery=handbrake ? 0.f : motion.Recovery;

            // Keep the front tyres near their peak instead of letting a key press wash wide.
            // A slide already adds tyre slip, so the same key then asks for less lock.
            const float into=locked ? 0.f : Cap(-drift*rack,0.f,.6f*tune.Peak*Degree);
            const float steerScale=tune.SingleTrack ? 1.f-.10f*Cap((v-20.f)/15.f,0.f,1.f) : 1.f;
            const float most=Cap(Angle(base*CorneringAid*tune.Grip*Gravity,v*v)+.8f*tune.Peak*Degree-into,0.f,tune.Lock*Degree)*ease*steerScale;
            // At road speed the driver must supply the opposite lock. Keep
            // the quicker rack for corrections and low-speed manoeuvres.
            const bool road=tune.SlideResponse>0.f && !tune.SingleTrack && !handbrake &&
                burden==0.f && recovery==0.f && forward>12.f && throttle>=0.f;
            const float fastRoad=road ? Cap((v-17.f)/11.f,0.f,1.f) : 0.f;
            // Build rear tyre load through a sustained fast bend. A brief
            // steering correction cannot charge it. Opposite lock unloads it.
            const float speedRatio=v/(.01f*tune.ForwardSpeed);
            const float loadTarget=road && tune.Integrated && steering*spin>=0.f ?
                Cap((speedRatio-.82f)/.075f,0.f,1.f)*Cap((Abs(steering)-.65f)/.35f,0.f,1.f)*
                Cap(steering*spin*v/Gravity,0.f,1.f)*throttle : 0.f;
            if (!road || steering*spin<0.f || steering*drift>.05f) motion.CornerLoad=0.f;
            else motion.CornerLoad=Approach(motion.CornerLoad,loadTarget,h*(loadTarget>motion.CornerLoad ? 1.65f : steering==0.f ? .30f : .14f));
            const float loaded=Cap((motion.CornerLoad-.46f)/.32f,0.f,1.f)*Cap((speedRatio-.62f)/.14f,0.f,1.f);
            const float releaseScale=tune.Integrated ? loaded : tune.RoadLimit>0 ? .25f : 1.f;
            const float slide=releaseScale*fastRoad*Cap((Abs(drift)-.12f)/.12f,0.f,1.f)*(.35f+.55f*throttle);
            const float freeSlide=tune.Integrated && road && steering==0.f ?
                loaded*Cap((Abs(drift)-.10f)/.14f+.15f,0.f,1.f)*Cap((v-12.f)/2.f,0.f,1.f) : 0.f;
            const float wanted=steering!=0 ? steering : Cap((.75f-.50f*recovery)*(1.f-slide)*(1.f-freeSlide*(.35f+.65f*throttle))*drift/most,-1.f,1.f);
            const float rackRate=wanted*rack<=0 ? 20.f :
                (steering*drift<=0 && Abs(wanted)>Abs(rack) ? 15.f-(tune.RoadLimit>0 ? 5.f : tune.Integrated ? 7.f : 10.f)*fastRoad : 15.f);
            rack=Approach(rack,wanted,h*rackRate);
            // The dragging corner tugs the front wheels, less as the bend tightens with speed.
            const float tug=pull*Cap(v*.2f,0.f,1.f)*Angle(base*.36f,v>5.f ? v : 5.f);
            const float wheel=rack*most*(1.f+fastRoad*(tune.TurnIn-1.f))+tug, c=Cos(wheel), s=Sin(wheel);
            // Fade out low-speed cornering assistance near the car's speed ceiling.
            // Limit the change of travel direction, not the driver's opposite lock.
            const float roadTop=.01f*tune.ForwardSpeed;
            const float start=Cap(.60f*roadTop,13.f,18.f);
            const float fraction=tune.SlideResponse>0 && !tune.SingleTrack && !handbrake &&
                burden==0.f && recovery==0.f && forward>0.f ?
                Cap((v-start)/Cap(.90f*roadTop-start,3.f,12.f),0.f,1.f) : 0.f;
            const float loadLimit=fraction*fraction*(3.f-2.f*fraction);
            const float maxSide=Gravity*((1.f-loadLimit)*CorneringAid*tune.Grip+loadLimit*(tune.RoadLimit>0 ? tune.RoadLimit : tune.PeakCornerG));

            const float loss=Cap(heightRatio*Cap(Abs(spin)*v/Gravity,0.f,1.8f)*.19f,0.f,.26f);
            // Sustained rear slip builds drag. A quick steering reversal keeps it,
            // releasing the handbrake smoothly clears it for the next corner.
            if (powered) motion.Scrub=Cap(motion.Scrub+h*(.6f+.4f*Cap(Abs(drift)/(tune.SmoothDrift ? .46f : .65f),0.f,1.f)),0.f,6.f);
            else motion.Scrub=Approach(motion.Scrub,0.f,h*(handbrake ? 1.f : 9.f));
            if (powered)
            {
                // Hold a wide, steady angle that the player opens, closes and reverses with the
                // steering keys. Drag eventually exceeds the available drive, even at full throttle.
                // The tyres load gradually and cross neutral before the tail changes side.
                if (tune.SmoothDrift)
                {
                    // Follow the rack progressively through neutral. Leave pedal forces alone.
                    const float demand=steering*rack<=0 ? steering : rack;

                    // Slow the initial flick at speed, retain authority to unwind it.
                    const float reversal=tune.ProgressiveDrift && demand*motion.Lean<0 ? 1.32f : 1.f;
                    const float rate=response*reversal*(1.f-(demand*motion.Lean<0 ? 0.f : .25f*fast));
                    motion.Lean+=Cap(8.f*(demand-motion.Lean),-3.4f,3.4f)*rate*h;
                }
                else motion.Lean=Approach(motion.Lean,steering,h*4.2f);
                const float lean=motion.Lean;
                const float t=motion.Scrub/6.f;
                const float drag=t*t*(3.f-2.f*t)*4.1f*14.f/tune.DriftPace;
                const float engine=throttle*Cap(2.5f*(1.f-v/tune.DriftPace),-1.5f,0.f);
                const float pace=engine-.18f-drag*(1.f-relief)-.9f*burden*Cap(v*.2f,0.f,1.f);
                if (v<=.05f-pace*h) { forward=side=spin=0; break; }
                // Keep some of the original path until the chassis crosses neutral.
                const float carry=tune.SmoothDrift && lean*drift>0 ?
                    tune.DriftCarry*Cap(Abs(drift)*6.f,0.f,1.f) : 0.f;
                // Retain the travel direction through a slide without adding speed.
                const float pathRetention=tune.ProgressiveDrift ? .13f*Cap(Abs(drift)/.35f,0.f,1.f) : 0.f;
                const float turn=(1.f-carry)*(1.f-pathRetention)*lean*Cap(v/6.f,0.f,1.f)*Cap(1.9f*v,0.f,.95f*tune.SlideGrip*Gravity)*(1.f-loss)*(1.f+.45f*(tune.FrontShare-.5f));
                const float angle=tune.SmoothDrift ? tune.SmoothAngle*(1.f-.36f*fast) :
                    tune.DriftAngle+tune.DriftEntryBoost*Cap((.38f-Abs(drift))/.17f,0.f,1.f);
                const float wide=-angle*(1.f+.05f*flats.Rear())*lean*Cap(v*.1f,0.f,1.f)*Cap(1.f+.8f*(tune.FrontShare-.5f)+loss,.65f,1.4f);
                const float correction=1.f+(response-1.f)*Cap(lean*drift*10.f,0.f,1.f);
                const float want=(v>.5f ? turn/v : 0.f)+3.5f*correction*(drift-wide);
                const float ahead=forward/v, across=side/v;
                const float next=forward+(pace*ahead-turn*across+side*spin)*h;
                side+=(pace*across+turn*ahead-forward*spin)*h;
                forward=next;
                const float limit=tune.SmoothDrift ? tune.DriftYawLimit*(1.f-.32f*fast) : 2.55f+1.15f*Cap((17.f-v)/6.f,0.f,1.f);
                const float target=Cap(want,-limit,limit);
                spin=Approach(spin,target,h*tune.DriftResponse()*(response>1.f ? response : 1.f)*Cap((tune.SmoothDrift ? 10.f : 16.f)*Abs(target-spin),0.f,tune.SmoothDrift ? 9.f : 14.f));
                heading+=spin*h;
                continue;
            }

            // S brakes along the actual travel vector. Do not convert lateral
            // momentum into reverse speed as the longitudinal component crosses zero.
            // Below drift speed keep steering and settle existing slip along travel.
            if (throttle<0 || lowBrake)
            {
                motion.Recovery=0;
                const bool stopping=forward>0 || handbrake;
                const float pedal=Abs(throttle);
                // Reserve grip for actual cornering, not just a steering key.
                const float lateral=tune.SlideResponse>0 ? Cap(Abs(spin)*v/(tune.Grip*Gravity),0.f,1.f) : 0.f;
                const float brake=tune.ServiceBrake()*(1.f-.16f*lateral*lateral)*(.6f*frontGrip+.4f*rearGrip);
                const float top=.01f*pedal*limp*tune.ReverseSpeed;
                const float drive=(.6f+.4f*pedal)*tune.DriveForce(v)*Cap((top-v)*.8f,0.f,1.f);
                const float speedNext=stopping ? Approach(v,0.f,brake*h) :
                    Cap(v+h*(drive-scrape-tune.Drag*.0001f*v*v),0.f,top);
                if (speedNext<=.001f)
                {
                    forward=side=spin=0;
                    break;
                }
                const float sign=forward>0 ? 1.f : -1.f;
                const float yawLimit=loadLimit>0.f ? Cap(maxSide*.8f/v,0.f,1.f) : 1.f;
                const float rate=sign*Cap(v/base*Sin(wheel),-yawLimit,yawLimit);
                // Ease existing slip out at the threshold. Restore full damping by 12 km/h.
                const float blend=lowBrake && throttle>=0 ? Cap((v*3.6f-12.f)/(MinDriftKmh-12.f),0.f,1.f) : 0.f;
                // Give an existing slide a little longer, fading the extra easing below six degrees.
                const float tail=tune.ProgressiveDrift ? .08f*Cap(Abs(drift)/.3f,0.f,1.f)*Cap(Abs(spin),0.f,1.f) : 0.f;
                const float easing=.5f+tail+.1f*Cap(Abs(drift)/(6.f*Degree),0.f,1.f);
                const float damping=1.f-easing*blend*blend*(3.f-2.f*blend);
                spin+=(rate-spin)*Cap(12.f*h*damping,0.f,1.f);
                const float angle=Angle(sign*side,Abs(forward))*(1.f-Cap(h*7.f*damping,0.f,1.f));
                forward=sign*speedNext*Cos(angle);
                side=sign*speedNext*Sin(angle);
                heading+=spin*h;
                continue;
            }

            const float nose=side+frontArm*spin, tail=side-rearArm*spin;
            const float frontAcross=nose*c-forward*s, frontAlong=forward*c+nose*s;
            const auto Slip=[](float across,float along) { return Angle(across,Abs(along)>2.5f ? Abs(along) : 2.5f); };

            float frontForce=0, rearForce=0;
            if (braking)
            {
                // Forward input while rolling backwards.

                const float stop=-direction*tune.BrakeForce();
                frontForce=stop*.6f*frontGrip;
                rearForce=stop*.4f*rearGrip;
            }
            else if (throttle!=0 && !handbrake)
            {
                // Damage lowers the throttle, and with it both the pull and the top speed.
                const float pedal=Abs(throttle), top=.01f*pedal*limp*(throttle>0 ? tune.ForwardSpeed : tune.ReverseSpeed);
                // Include aerodynamic drag in the requested force. Limit the final step to the remaining speed.
                const float drive=throttle>0 && tune.Launch>0 && v<=top
                    ? Cap((.6f+.4f*pedal)*(tune.Launch-tune.Falloff*v),0.f,(top-v)/h)+tune.Drag*.0001f*v*v
                    : (throttle>0 ? 1.f : -1.f)*(.6f+.4f*pedal)*tune.DriveForce(v)*Cap((top-v)*.8f,0.f,1.f);
                frontForce=drive*tune.FrontDrive;
                rearForce=drive-frontForce;
            }
            const float normal=Cap(tune.FrontShare-(frontForce+rearForce)*tune.CentreHeight/(Gravity*base),.22f,.78f);
            const float frontLoad=Gravity*normal, rearLoad=Gravity-frontLoad;
            const float frontMax=tune.Grip*frontLoad, rearMax=tune.Grip*rearLoad;
            frontForce=Cap(frontForce,-frontMax,frontMax);
            rearForce=Cap(rearForce,-rearMax,rearMax);
            // Driving or braking takes a little of the lateral grip.
            const auto Left=[](float force,float most2) { return Sqrt(1.f-.35f*(force/most2)*(force/most2)); };
            const float frontSide=-CorneringAid*tune.Curve(Slip(frontAcross,frontAlong))*frontLoad*Left(frontForce,frontMax)*frontGrip*(1.f-loss);
            // The rear tyres bite earlier than the front ones, which keeps fast bends stable.
            float rearSide=-CorneringAid*tune.Curve(1.35f*Slip(tail,forward))*rearLoad*Left(rearForce,rearMax)*rearGrip*(1.f-loss);
            // Sliding tyres stay loaded after release until slip falls or the
            // driver catches the tail. Do not stack losses during turn-in.
            if (road)
            {
                const float demand=rack*spin*v/(CorneringAid*tune.Grip*Gravity);
                const float overload=Cap((demand-.65f)/.55f,0.f,1.f);
                const float onset=Cap(.0065f*tune.ForwardSpeed,12.f,17.f);
                const float pace=Cap((forward-onset)/(.8f*onset),0.f,1.f);
                const float counter=Cap(rack*drift/.16f,0.f,1.f);
                const float lingering=.065f*slide*(1.f-counter)+freeSlide*(.02f+.16f*throttle);
                // Only load the rear when steering into the turn. Preserve small
                // corrections, opposite lock and the standalone comparison profile.
                const float hardTurn=Cap((Abs(rack)-.4f)/.6f,0.f,1.f);
                const float cornerLoad=Cap(rack*spin*v/Gravity,0.f,1.f);
                const float breakawayLoss=tune.RoadLimit>0.f ? 0.f :
                    (tune.RearBreakaway+.09f*Cap((Abs(drift)-.20f)/.24f,0.f,1.f))*loadLimit*hardTurn*cornerLoad*throttle;
                const float entry=.13f*pace*overload+breakawayLoss;
                const float relative=speedRatio;
                const float speedLoad=tune.Integrated ? Cap((relative-(tune.SlideOnset>0.f ? .68f : .57f))/.28f,0.f,1.f) :
                    tune.SlideOnset>0.f ? Cap((v-tune.SlideOnset)/9.f,0.f,1.f) : 1.f;
                // Once the rear tyres slide, they need less speed to sustain slip
                // than to break traction. Unload progressively as the car slows.
                const float sustained=freeSlide*Cap((relative-.54f)/.17f,0.f,1.f)*
                    Cap((.55f-Abs(drift))/.13f,0.f,1.f)*(.08f+(.30f+.16f*Cap((17.f-v)/3.f,0.f,1.f))*throttle);
                const float entryLoss=speedLoad*(entry>lingering ? entry : lingering);
                rearSide*=1.f-(sustained>entryLoss ? sustained : entryLoss);
            }
            if (locked)
            {
                const float scrub=Sqrt(forward*forward+tail*tail);
                const float drag=tune.SlideGrip*rearLoad*rearGrip*Cap(scrub,0.f,1.f)/(scrub>.01f ? scrub : .01f);
                rearForce=-drag*forward*.7f*motion.LockIn;
                // With the accelerator released, restore lateral grip slightly earlier.
                const float ramp=throttle==0.f ? (Abs(drift)-.10f+tune.CoastGripLead)/.34f : (Abs(drift)-.11f)/.36f;
                const float support=tune.RearLockGrip*Cap(ramp,0.f,1.f);
                rearSide+=motion.LockIn*(1.f-support)*(-drag*tail-rearSide);
            }

            if (loose>0)
            {
                const auto Turn=[](float& phase,float step) { phase+=step; if (phase>Pi) phase-=2.f*Pi; return Sin(phase); };
                const float wander=.62f*Turn(motion.SwaySlow,2.1f*h)+.38f*Turn(motion.SwayFast,3.7f*h);
                const float pace=Cap((v-4.f)*.1f,0.f,1.f), load=(throttle!=0 ? 1.f : .6f)*(steering!=0 ? .5f : 1.f);
                rearSide+=swayScale*loose*load*pace*wander*tune.Grip*rearLoad;
            }

            // Bends cost little pace: only part of the front scrub slows the car.
            float along=frontForce*c-.5f*frontSide*s+rearForce;
            const float lateralForce=frontForce*s+frontSide*c+rearSide;
            const float gripScale=loadLimit>0.f && Abs(lateralForce)>maxSide ? maxSide/Abs(lateralForce) : 1.f;
            const float across=gripScale*lateralForce;
            const float air=tune.Drag*.0001f*v;
            // Lifting off lets the engine hold the car back.
            const float roll=throttle!=0 ? 0.f : 2.6f*Cap(Abs(forward),0.f,1.f)*direction;
            along-=roll+scrape*Cap(Abs(forward),0.f,1.f)*direction;
            // Scrubbing across the road also costs speed when the driver lifts.
            if (road) along-=(1.f-throttle*(1.f-tune.RoadScrub))*loadLimit*Cap(Abs(side)/v,0.f,1.f)*Gravity;
            const float turn=gripScale*(frontArm*(frontForce*s+frontSide*c)-rearArm*rearSide)/inertia;
            const float nextForward=forward+(along-air*forward+side*spin)*h;
            side+=(across-air*side-forward*spin)*h;
            forward=nextForward;
            float yawAcceleration=turn-settle*spin;
            // Arrest growing slip only. Leave countersteering and deliberate drifts alone.
            if (road && tune.Integrated && spin*drift<0)
                yawAcceleration-=loadLimit*Cap((Abs(drift)-.25f)/.23f,0.f,1.f)*5.f*spin;
            if (road && tune.RoadLimit>0 && spin*drift<0)
                yawAcceleration-=loadLimit*Cap((Abs(drift)-.12f)/.18f,0.f,1.f)*5.f*spin;
            // When the rear is saturated, yaw follows the curved path
            // instead of snapping back to the velocity vector on release.
            if (loaded>0.f && steering==0.f && spin*drift<0.f)
            {
                const float pathRate=(across*forward-along*side)/(v*v);
                const float retention=Cap((.29f-Abs(drift))/.12f,0.f,1.f);
                const float coastRate=pathRate+retention*(spin-pathRate);
                if (yawAcceleration*spin<0.f)
                    yawAcceleration+=loaded*throttle*retention*((coastRate-spin)*12.f-yawAcceleration);
            }
            // Dampen the return swing only while yaw is closing the slip angle.
            // Steering input can arrive a few frames after the driver unwinds.
            if (road && spin*drift>0.f)
                yawAcceleration-=fastRoad*Cap(Abs(spin)-.45f,0.f,2.f)*7.f*spin;
            if (recovery>0)
            {
                // Tyre forces still carry the car through the bend. Dampen the
                // sudden yaw moment as the rear axle regains lateral grip.
                const float authority=Cap(1.f-Abs(drift),.24f,1.f);
                const float desired=(tune.SmoothDrift ? (steering!=0 ? rack : 0.f) : steering)*authority*Cap(tune.Grip*Gravity/v,0.f,1.45f);
                const float blend=Cap(recovery*3.f,0.f,1.f)*(1.f-.45f*burden);
                const float settleRate=tune.ProgressiveDrift ? 1.f-.18f*Cap(Abs(drift)/.4f,0.f,1.f)*Cap(Abs(spin),0.f,1.f) : 1.f;
                yawAcceleration+=blend*(settleRate*(tune.SmoothDrift && steering!=0 ? 12.f : 18.f)*(desired-spin)-yawAcceleration);
                motion.Recovery=Approach(recovery,0.f,h*(Abs(drift)>.035f ? .35f : 4.f));
            }
            spin=Cap(spin+yawAcceleration*h,-4.5f,4.5f);
            if ((throttle==0 || locked) && forward*forward+side*side<.01f)
            {
                forward=side=spin=0;
                break;
            }
            heading+=spin*h;
        }
        const float v=Sqrt(forward*forward+side*side);
        speed=forward<0 ? -100.f*v : 100.f*v;
        slip=v>0 ? Angle(forward<0 ? -side : side,Abs(forward))/Degree : 0.f;
        motion.Spin=spin;
        if (!speed) rack=0;
        return heading/Degree;
    }
}
