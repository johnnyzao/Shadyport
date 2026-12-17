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

    // Arcade tyre model. The fields and their values follow the stock GTA V handling data
    // of the closest model, so grip is well above a real road car and slides are wide.
    struct Tune
    {
        float ForwardSpeed=5500.f, ReverseSpeed=1520.f;  // cm/s
        float Wheelbase=292.f;  // cm
        float Mass=1.f;         // Relative to the GT. Used by collisions only.
        float Drive=.34f, FrontDrive=0.f, Drag=9.2f;  // g in a 1:1 gear, share, 1e-4/m
        float Brake=.8f;
        float Lock=43.f;                           // Front wheels, degrees.
        float Grip=2.6f, SlideGrip=2.15f, Peak=22.5f;  // g, g, degrees of tyre slip
        float YawInertia=1.6f;
        constexpr float Kilograms() const { return Mass*1500.f; }
        // m/s². The gearbox is continuous, from a 3.33 first gear to a .9 top gear.
        float Launch=0.f, Falloff=0.f, GearSpeed=0.f;
        constexpr float DriveForce(float v) const
        {
            const float ratio=v>0 ? .9f*.01f*(GearSpeed>0 ? GearSpeed : ForwardSpeed)/v : 3.33f;
            return Drive*Gravity*Cap(ratio,.9f,3.33f);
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
    enum class VehicleClass : unsigned char { Supercar, Compact, Van, OffRoad, SportSUV, SportSedan, Count };
    constexpr Tune Profile(VehicleClass type)
    {
        // Forward and reverse limits, wheelbase, mass | drive, front share, drag | brake | lock | grip, slide, peak | inertia.
        constexpr Tune profiles[]={
            {},                                                                          // Comet
            {4700.f,1350.f,238.5f,.73f, .29f,.50f,11.6f, .60f,35.f, 2.30f,2.05f,22.f,1.1f},   // Brioso
            {4800.f,1300.f,286.8f,1.48f,.18f,0.f,6.f,    .60f,35.f, 1.80f,1.55f,22.f,1.5f},   // Speedo
            {4350.f,1370.f,493.5f,2.95f,.28f,.35f,13.f,  .60f,35.f, 2.00f,1.70f,19.f,1.3f},   // Dubsta 6x6
            {5600.f,1550.f,305.8f,1.40f,.32f,.40f,9.f,   .80f,37.5f,2.30f,2.00f,14.f,1.6f},   // Toros
            {5550.f,1500.f,316.4f,1.40f,.30f,0.f,7.25f,  .95f,40.f, 2.55f,2.25f,20.5f,1.8f}   // Schafter V12
        };
        static_assert(sizeof(profiles)/sizeof(Tune)==int(VehicleClass::Count));
        // Forward limits in km/h and net straight-line acceleration in m/s².
        struct Pace { float Kmh, Launch, Falloff; };
        constexpr Pace pace[]={
            {}, {75,5.53f,.127f}, {85,4.31f,.108f}, {100,6.65f,.175f},
            {125,9.08f,.2044f}, {132,7.80f,.156f}
        };
        static_assert(sizeof(pace)/sizeof(Pace)==int(VehicleClass::Count));
        Tune car=profiles[int(type)];
        const auto target=pace[int(type)];
        if (target.Kmh>0)
        {
            car.GearSpeed=car.ForwardSpeed; // Preserve the reverse gear curve.
            car.ForwardSpeed=target.Kmh/.036f;
            car.Launch=target.Launch;
            car.Falloff=target.Falloff;
        }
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
    struct Motion { float Spin=0, SwaySlow=0, SwayFast=0; };

    // Returns the yaw of this step in degrees. speed and slip describe the velocity
    // against the chassis. Beyond a quarter turn the car travels backwards.
    inline float Advance(float dt,float throttle,float steering,bool handbrake,
                         float& speed,float& rack,float& slip,Tune tune,Motion& motion,Flats flats={})
    {
        if (!speed) { slip=0; motion.Spin=0; }
        float forward=.01f*speed*Cos(slip*Degree), side=.01f*speed*Sin(slip*Degree);
        float spin=motion.Spin, heading=0;
        const float base=.01f*tune.Wheelbase, arm=base*.5f;
        const float inertia=base*base*.07f*tune.YawInertia;
        const float axle=.5f*Gravity;
        // A flat corner drags and grips less. The car stays drivable and pulls to that side.
        const float frontGrip=1.f-.30f*flats.Front(), rearGrip=1.f-.18f*flats.Rear();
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
            const float v=Sqrt(forward*forward+side*side);
            const float direction=forward<0 ? -1.f : 1.f;
            const float drift=forward>2.f ? Angle(side,forward) : 0.f;
            const bool braking=throttle*forward<0 && Abs(forward)>.3f;
            // With the throttle open the handbrake swings the tail but the car keeps its pace.
            const bool powered=handbrake && throttle>0 && forward>0 && (steering!=0 || Abs(drift)>.12f);
            const bool locked=handbrake && !powered;

            // Keep the front tyres near their peak instead of letting a key press wash wide.
            // A slide already adds tyre slip, so the same key then asks for less lock.
            const float into=locked ? 0.f : Cap(-drift*rack,0.f,.6f*tune.Peak*Degree);
            const float most=Cap(Angle(base*CorneringAid*tune.Grip*Gravity,v*v)+.8f*tune.Peak*Degree-into,0.f,tune.Lock*Degree)*ease;
            // With no key pressed the front wheels follow the slide and straighten the car.
            const float wanted=steering!=0 ? steering : Cap(.75f*drift/most,-1.f,1.f);
            rack=Approach(rack,wanted,h*(wanted*rack<=0 ? 20.f : 15.f));
            // The dragging corner tugs the front wheels, less as the bend tightens with speed.
            const float tug=pull*Cap(v*.2f,0.f,1.f)*Angle(base*.36f,v>5.f ? v : 5.f);
            const float wheel=rack*most+tug, c=Cos(wheel), s=Sin(wheel);

            if (powered)
            {
                // Hold a wide, steady angle that the player opens, closes and reverses with the
                // steering keys. Pace settles near 50 km/h, so a slide can last as long as the throttle.
                const float lean=steering!=0 ? rack : 0.f;
                const float pace=throttle*Cap(2.5f*(1.f-v/14.f),-1.5f,2.5f)-.9f*burden*Cap(v*.2f,0.f,1.f);
                const float turn=lean*Cap(1.9f*v,0.f,.95f*tune.SlideGrip*Gravity);
                const float wide=-.73f*(1.f+.05f*flats.Rear())*lean*Cap(v*.1f,0.f,1.f);
                const float want=(v>.5f ? turn/v : 0.f)+3.5f*(drift-wide);
                const float ahead=forward/v, across=side/v;
                const float next=forward+(pace*ahead-turn*across+side*spin)*h;
                side+=(pace*across+turn*ahead-forward*spin)*h;
                forward=next;
                spin=Approach(spin,Cap(want,-3.8f,3.8f),17.f*h);
                heading+=spin*h;
                continue;
            }

            const float nose=side+arm*spin, tail=side-arm*spin;
            const float frontAcross=nose*c-forward*s, frontAlong=forward*c+nose*s;
            const auto Slip=[](float across,float along) { return Angle(across,Abs(along)>2.5f ? Abs(along) : 2.5f); };

            float frontForce=0, rearForce=0;
            if (braking)
            {
                // Extra pedal braking only when reversing input while moving forward.
                const float boost=forward>0.f && throttle<0.f && !handbrake ? 1.15f : 1.f;
                const float stop=-direction*tune.BrakeForce()*boost;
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
            const float most2=tune.Grip*axle;
            frontForce=Cap(frontForce,-most2,most2);
            rearForce=Cap(rearForce,-most2,most2);
            // Driving or braking takes a little of the lateral grip.
            const auto Left=[most2](float force) { return Sqrt(1.f-.35f*(force/most2)*(force/most2)); };
            const float frontSide=-CorneringAid*tune.Curve(Slip(frontAcross,frontAlong))*axle*Left(frontForce)*frontGrip;
            // The rear tyres bite earlier than the front ones, which keeps fast bends stable.
            float rearSide=-CorneringAid*tune.Curve(1.35f*Slip(tail,forward))*axle*Left(rearForce)*rearGrip;
            if (locked)
            {
                const float scrub=Sqrt(forward*forward+tail*tail);
                const float drag=tune.SlideGrip*axle*rearGrip*Cap(scrub,0.f,1.f)/(scrub>.01f ? scrub : .01f);
                rearForce=-drag*forward*.7f;
                rearSide=-drag*tail;
            }

            if (loose>0)
            {
                const auto Turn=[](float& phase,float step) { phase+=step; if (phase>Pi) phase-=2.f*Pi; return Sin(phase); };
                const float wander=.62f*Turn(motion.SwaySlow,2.1f*h)+.38f*Turn(motion.SwayFast,3.7f*h);
                const float pace=Cap((v-4.f)*.1f,0.f,1.f), load=(throttle!=0 ? 1.f : .6f)*(steering!=0 ? .5f : 1.f);
                rearSide+=loose*load*pace*wander*tune.Grip*axle;
            }

            // Bends cost little pace: only part of the front scrub slows the car.
            float along=frontForce*c-.5f*frontSide*s+rearForce;
            const float across=frontForce*s+frontSide*c+rearSide;
            const float air=tune.Drag*.0001f*v;
            // Lifting off lets the engine hold the car back.
            const float roll=throttle!=0 ? 0.f : 2.6f*Cap(Abs(forward),0.f,1.f)*direction;
            along-=roll+scrape*Cap(Abs(forward),0.f,1.f)*direction;
            const float turn=arm*(frontForce*s+frontSide*c-rearSide)/inertia;
            const float nextForward=forward+(along-air*forward+side*spin)*h;
            side+=(across-air*side-forward*spin)*h;
            forward=nextForward;
            spin=Cap(spin+(turn-settle*spin)*h,-4.5f,4.5f);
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
