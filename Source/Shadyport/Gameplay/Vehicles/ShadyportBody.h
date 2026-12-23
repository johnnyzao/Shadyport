#pragma once
#include <cmath>

// Height, pitch and roll of a car as one rigid body on four springs. The tyre model keeps speed,
// slip and yaw. Centimetres, seconds and radians. Forces are per unit mass. Pitch is positive with
// the nose up and roll with the right side down, as in the engine.
namespace ShadyportBody
{
    constexpr double Gravity=1000.;     // cars only
    constexpr double AirDamping=.713;   // per second, on the rotation while a wheel hangs
    constexpr double SpringRate=400.;   // stiffness 1 as 1/s2
    constexpr double DamperRate=20.;    // damping 1 as 1/s
    constexpr double Hub=73.;           // from the pivot down to the road at rest

    struct Spec
    {
        double Stiffness, Compression, Rebound; // shares of SpringRate and DamperRate
        double Up, Down;                        // wheel travel from rest
        double Width, Height, Length;           // box that gives the inertia
        double Centre, Front;                   // height of the centre of mass and load on the front axle
        double Arm;                             // how far below the centre of mass the tyres push
        double Downforce;                       // per second, times speed
        double RollDamping;                     // per second, with four wheels down
        constexpr double Pitch() const { return (Height*Height+Length*Length)/12.; }
        constexpr double Roll() const { return (Width*Width+Height*Height)/12.; }
    };

    inline constexpr Spec Car(int id)
    {
        constexpr Spec fleet[]={
            {1.00,.72,.54,  4.5, 7.5, 203,114,465,  32,.43,  9,.075,2.79}, // Sturm
            {},{},                                                         // Motorcycles
            {.94,.66,.57,  11.0,12.0, 205,170,510,  85,.50, 13,.065,2.79}, // Koloss
            {.90,.59,.64,   9.5,12.0, 175,130,480,  45,.60,  9,.060,2.79}, // Tartan
            {.98,.67,.56,   7.0,12.0, 192,142,505,  59,.52, 12,.065,2.79}, // Stern
            {.88,.62,.61,   7.5,10.0, 200,138,525,  59,.55, 11,.065,2.79}, // Nightline
            {.88,.60,.63,   7.5, 9.0, 184,138,467,  51,.59,  9,.060,2.79}, // Kouki
            {.88,.62,.61,   7.5,10.0, 200,138,525,  59,.55, 11,.065,2.79}, // Sopra
            {1.00,.72,.54,  4.5, 7.5, 203,114,465,  32,.43,  9,.075,2.79}, // Rennard
            {.58,.54,.57,  12.0,15.0, 201,185,557, 102,.40, 18,.050,2.79}, // Proxity
            {.64,.56,.61,  18.0,15.0, 203,196,589,  88,.56, 12,.055,2.79}, // Ironhorn
        };
        return fleet[id>=7 && id<=18 ? id-7 : 0];
    }

    struct Wheel
    {
        double X=0, Y=0;                 // on the car, from the pivot
        bool Road=false;                 // something below to stand on
        double Level=0, Rise=0;          // height under the hub and its vertical speed
        double SlopeX=0, SlopeY=0;       // of the road, along and across the car
        double Travel=0, Load=0;         // result: compression and share of the load at rest
        bool Down=false;
    };
    // A point of the shell that can touch the road.
    struct Skid { double X=0, Y=0, Z=0, Level=-1.e9, Rise=0; bool Hit=false; };

    struct State
    {
        double Z=0, Pitch=0, Roll=0;     // of the pivot
        double Fall=0;                   // vertical speed of the centre of mass
        double PitchRate=0, RollRate=0;
    };

    struct Pose
    {
        double SP,CP,SR,CR;
        explicit Pose(const State& s) : SP(std::sin(s.Pitch)),CP(std::cos(s.Pitch)),SR(std::sin(s.Roll)),CR(std::cos(s.Roll)) {}
        double Height(double x,double y,double z) const { return x*SP-y*SR*CP+z*CR*CP; }
        double PitchArm(double x,double y,double z) const { return x*CP+y*SR*SP-z*CR*SP; }
        double RollArm(double y,double z) const { return -y*CR*CP-z*SR*CP; }
    };

    // Longitudinal position of the centre of mass that puts the right share on the front axle.
    template<class W> double CentreX(const W& wheels,int count,double front)
    {
        double nose=0, tail=0; int a=0, b=0;
        for (int i=0;i<count;++i) if (wheels[i].X>0) { nose+=wheels[i].X; ++a; } else { tail+=wheels[i].X; ++b; }
        return a && b ? front*nose/a+(1-front)*tail/b : 0.;
    }

    // Ahead and Across are the tyre forces, Speed the forward speed. Returns true once everything is still.
    template<class W,class S>
    bool Advance(State& s,const Spec& car,W& wheels,int count,S& skids,int points,
        double ahead,double across,double speed,double dt)
    {
        const double cx=CentreX(wheels,count,car.Front), cz=car.Centre-Hub;
        const double inertiaP=car.Pitch(), inertiaR=car.Roll();
        int nose=0;
        for (int i=0;i<count;++i) nose+=wheels[i].X>0;
        const auto share=[&](const Wheel& w) { return w.X>0 ? car.Front/nose : (1-car.Front)/(count-nose); };
        // Compression along the strut and its rate, over the road plane under the hub.
        const auto measure=[&](const Wheel& w,const Pose& p,double& rate)
        {
            const double x=w.X-cx, y=w.Y;
            const double centre=s.Z+p.Height(cx,0,cz);
            // The probe is below the hub before pitch and roll move it sideways.
            const double hub=centre+p.Height(x,y,-cz);
            const double dx=w.X*(p.CP-1)+0., dy=w.Y*(p.CR-1);
            const double fx=-p.CR*p.SP, fy=p.SR, fz=p.CR*p.CP;
            const double facing=fz-w.SlopeX*fx-w.SlopeY*fy;
            const double scale=facing>.5 ? facing : .5;
            rate=(w.Rise-s.Fall-s.PitchRate*p.PitchArm(x,y,-cz)-s.RollRate*p.RollArm(y,-cz))/scale;
            return Hub-(hub-w.Level-w.SlopeX*dx-w.SlopeY*dy)/scale;
        };
        // A hard contact stops the point and never pulls it back.
        const auto stop=[&](double closing,double ap,double ar)
        {
            if (closing<=0) return;
            const double j=closing/(1+ap*ap/inertiaP+ar*ar/inertiaR);
            s.Fall+=j; s.PitchRate+=j*ap/inertiaP; s.RollRate+=j*ar/inertiaR;
        };
        const auto lift=[&](double depth,double ap,double ar)
        {
            const double j=depth/(1+ap*ap/inertiaP+ar*ar/inertiaR);
            const Pose before(s);
            const double centre=s.Z+before.Height(cx,0,cz)+j;
            s.Pitch+=j*ap/inertiaP; s.Roll+=j*ar/inertiaR;
            s.Z=centre-Pose(s).Height(cx,0,cz);
        };
        double peak=0, weight=0;
        const int steps=int(std::ceil(dt*240.-1.e-6))<1 ? 1 : int(std::ceil(dt*240.-1.e-6));
        const double h=dt/steps;
        for (int i=0;i<points;++i) skids[i].Hit=false;
        for (int n=0;n<steps;++n)
        {
            const Pose p(s);
            double up=0, ap=0, ar=0; int down=0;
            for (int i=0;i<count;++i)
            {
                auto& w=wheels[i];
                double rate=0;
                const double x=w.Road ? measure(w,p,rate) : -car.Down;
                w.Down=w.Road && x>-car.Down;
                w.Load=0;
                if (!w.Down) continue;
                ++down;
                const double bend=x>car.Up ? car.Up : x;
                const double stiff=SpringRate*car.Stiffness*(1-(bend>0 ? car.Rebound : car.Compression));
                const double damp=DamperRate*(rate>0 ? car.Compression : car.Rebound);
                double force=Gravity+stiff*bend+damp*rate;
                if (force<0) force=0;
                w.Load=force/Gravity;
                force*=share(w);
                up+=force*p.CR*p.CP;
                ap+=force*(w.X-cx); ar-=force*w.Y;
            }
            if (down) { ap+=ahead*car.Arm; ar-=across*car.Arm; }
            const double fall=up-Gravity-car.Downforce*std::fabs(speed)*p.CR*p.CP;
            const double pitch=ap/inertiaP, roll=ar/inertiaR;
            weight=fall;
            peak=std::fabs(fall)+std::fabs(pitch)*200+std::fabs(roll)*100;
            s.Fall+=fall*h; s.PitchRate+=pitch*h; s.RollRate+=roll*h;
            const double keep=std::exp(-AirDamping*h);
            if (down<count) { s.PitchRate*=keep; s.RollRate*=keep; }
            else s.RollRate*=std::exp(-car.RollDamping*h);
            // Bump stops and the shell. Several passes share the hit between them.
            for (int pass=0;pass<4;++pass)
            {
                for (int i=0;i<count;++i)
                {
                    const auto& w=wheels[i];
                    double rate=0;
                    if (w.Road && measure(w,p,rate)>car.Up) stop(rate,p.PitchArm(w.X-cx,w.Y,-cz),p.RollArm(w.Y,-cz));
                }
                for (int i=0;i<points;++i)
                {
                    auto& k=skids[i];
                    if (s.Z+p.Height(k.X,k.Y,k.Z)>k.Level) continue;
                    k.Hit=true;
                    const double a=p.PitchArm(k.X-cx,k.Y,k.Z-cz), r=p.RollArm(k.Y,k.Z-cz);
                    stop(k.Rise-s.Fall-s.PitchRate*a-s.RollRate*r,a,r);
                }
            }
            const double centre=s.Z+p.Height(cx,0,cz)+s.Fall*h;
            s.Pitch+=s.PitchRate*h; s.Roll+=s.RollRate*h;
            s.Z=centre-Pose(s).Height(cx,0,cz);
            for (int pass=0;pass<3;++pass)
            {
                for (int i=0;i<count;++i)
                {
                    const auto& w=wheels[i];
                    const Pose q(s); double rate=0;
                    const double over=w.Road ? measure(w,q,rate)-car.Up : 0;
                    if (over>0) lift(over*.5,q.PitchArm(w.X-cx,w.Y,-cz),q.RollArm(w.Y,-cz));
                }
                for (int i=0;i<points;++i)
                {
                    const auto& k=skids[i];
                    const Pose q(s);
                    const double over=k.Level-s.Z-q.Height(k.X,k.Y,k.Z);
                    if (over>0) lift(over*.5,q.PitchArm(k.X-cx,k.Y,k.Z-cz),q.RollArm(k.Y,k.Z-cz));
                }
            }
        }
        const Pose p(s);
        // The tyre model already moves load between the wheels as the body leans and squats.
        // Give it only what the road and the springs add to that.
        double alongs=0, acrosses=0;
        for (int i=0;i<count;++i)
        {
            const auto& w=wheels[i];
            alongs+=share(w)*(w.X-cx)*(w.X-cx); acrosses+=share(w)*w.Y*w.Y;
        }
        int down=0; bool hit=false;
        for (int i=0;i<points;++i) hit|=skids[i].Hit;
        for (int i=0;i<count;++i)
        {
            auto& w=wheels[i];
            double rate=0;
            if (w.Down)
                w.Load+=(car.Arm*(ahead*(w.X-cx)/alongs+across*w.Y/acrosses)-car.Downforce*std::fabs(speed))/Gravity;
            const double x=w.Road ? measure(w,p,rate) : -car.Down;
            w.Travel=x<-car.Down ? -car.Down : x>car.Up ? car.Up : x;
            down+=w.Down;
        }
        if ((down==count || hit) && (peak<8 || (hit && weight<0)) && std::fabs(s.Fall)<.6 && std::fabs(s.PitchRate)<.003 && std::fabs(s.RollRate)<.004)
        {
            s.Fall=s.PitchRate=s.RollRate=0;
            return true;
        }
        return false;
    }
}
