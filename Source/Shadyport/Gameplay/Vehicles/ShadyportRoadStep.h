#pragma once
#include "ShadyportRoadDynamics.h"
#include "ShadyportPit.h"

namespace ShadyportRoad
{
    inline float Advance(State& q,float dt,float pedal,float steer,bool hand,
        float& speed,float& rack,float& slip,const Tune& tune,Motion& motion,Flats flats,int id,float lift=0.f)
    {
        const Profile car=Chassis(id);
        const bool bike=tune.SingleTrack, tandem=id==3;
        const float base=tune.Wheelbase*.01f, track=car.Track;
        const float power=id==7 ? 1.f : tune.Launch/11.8f;
        const float gripScale=car.Grip;
        const float yawInertia=bike ? base*base*.23f*car.Inertia : car.Inertia;
        const float top=tune.ForwardSpeed*.01f*(1.f+.04f*lift);
        const float damage[]={flats.FrontLeft,flats.FrontRight,flats.RearLeft,flats.RearRight};
        float u=speed*.01f*Cos(slip*Degree), v=speed*.01f*Sin(slip*Degree);
        float yaw=0, spin=motion.Spin;
        if (!q.Rolling)
        {
            for (float& w:q.WheelSpeed) w=u;
            q.Lock=rack*.3f;
            q.Gear= u>top*.64f ? 2 : u>top*.32f ? 1 : 0;
            q.Rolling=true;
        }
        while (dt>1.e-7f)
        {
            const float h=Cap(dt,0.f,1.f/240.f);
            dt-=h;
            const float ratio=Cap(Abs(u)/(u<0 ? tune.ReverseSpeed*.01f : top),0.f,1.f);
            const float limit=LockLimit(u,ratio,car);
            const float rate=Degree*(154.f-76.f*ratio)*car.Steering;
            // A hit on the tail takes the wheel for a moment, past the high-speed lock limit.
            const bool forced=q.Pit>ShadyportPit::Recover;
            const float pit=ShadyportPit::Weight(q.Pit,q.Shove);
            if (forced)
            {
                const float full=Degree*ShadyportPit::Lock*car.Steering*pit, reach=full>limit ? full : limit;
                q.Lock=Approach(q.Lock,q.Shove<0 ? -reach : reach,h*Degree*ShadyportPit::LockRate);
            }
            else q.Lock=Approach(q.Lock,steer*limit,h*rate);
            q.Pit=Approach(q.Pit,0,h);
            rack=Cap(q.Lock/limit,-1.f,1.f)*(1.f-.65f*lift);
            // The rider cannot hold a curvature whose lateral demand exceeds
            // the two contact patches. Preserve full fork travel at low speed.
            if (bike)
            {
                const auto full=ShadyportBike::Curve(u*100.f,1.f,tune,ShadyportBike::Grip(flats));
                const float demand=Abs(u*full.YawRate);
                const float available=Gravity*1.52f*gripScale*ShadyportBike::Grip(flats);
                if (demand>available) rack*=available/demand;
            }
            const auto corner=bike ? ShadyportBike::Curve(u*100.f,rack,tune,ShadyportBike::Grip(flats)) : ShadyportBike::Corner{};

            q.Shift=Approach(q.Shift,0,h);
            q.Cooldown=Approach(q.Cooldown,0,h);
            if (q.Cooldown==0)
            {
                const int next=u<=0 ? 0 : ratio>.66f ? 2 : ratio<.20f ? 0 :
                    ratio>.32f && q.Gear==0 ? 1 : ratio<.51f && q.Gear==2 ? 1 : q.Gear;
                if (q.Gear!=next) { q.Gear=next; q.Shift=.085f; q.Cooldown=.24f; }
            }
            const bool stop=hand && pedal<0;
            const bool braking=stop || pedal*u<-.08f;
            q.Burnout=lift==0 && hand && pedal>0 && Abs(u)<(q.Burnout ? 4.f : 1.8f) &&
                Abs(spin)<(q.Burnout ? 2.2f : .45f) && (bike ? q.Load[2] : q.Load[2]+q.Load[3])>0;
            const float gears[]={12.4f,9.3f,6.1f};
            const float drive=braking || q.Shift>0 ? 0 : pedal*(pedal<0 ? (bike ? 1.6f : 8.f) : gears[q.Gear]*power*(1.f+.08f*lift))*
                Cap(((pedal<0 ? tune.ReverseSpeed*.01f : top)*Abs(pedal)-Abs(u))*1.6f,0.f,1.f);
            // Transfer is a share of the total normal load, including aerodynamic load.
            const float normal=bike ? Gravity+.0025f*u*u : 10.f+car.Downforce*Abs(u);
            const float support=bike ? Gravity : normal;
            const float front=Cap(car.Front-car.Height*q.Ax/(base*support),.24f,.72f)*(1.f-lift);
            const float left=bike ? 1.f : Cap(.5f+car.Height*q.Ay/(track*support),.14f,.86f);
            float ax=-.0021f*u*Abs(u), ay=0, torque=0;
            for (int i=0;i<(tandem ? 6 : 4);i+=bike ? 2 : 1)
            {
                const bool nose=i<2;
                const float pair=tandem && !nose ? .5f : 1.f;
                const float rearOffset=tandem && !nose ? (i<4 ? .68f : -.68f) : 0.f;
                const float x=base*(nose ? 1.f-car.Front : -car.Front)+rearOffset;
                const float y=(i%2 ? .5f : -.5f)*track;
                const float load=normal*(nose ? front : 1-front)*(bike ? 1.f : y<0 ? left : 1-left)*q.Load[i]*pair;
                if (load<=0) continue;
                // The inner front wheel follows a tighter circle than the outer one.
                const float a=!nose ? 0.f : bike ? corner.Fork : Angle(base*Sin(q.Lock),base*Cos(q.Lock)-y*Sin(q.Lock));
                const float s=Sin(a), c=Cos(a);
                const float along=(u-y*spin)*c+(v+x*spin)*s;
                const float across=(v+x*spin)*c-(u-y*spin)*s;
                const bool locked=hand && !nose && !q.Burnout;
                const float share=(bike ? 1.f : .5f)*pair;
                const float brake=share*(braking ? (nose ? 13.4f : 8.2f)*gripScale : pedal==0 ? .86f : 0.f);
                const float request=share*(q.Burnout ? (nose ? 0.f : 16.f) : drive*(nose ? car.Drive : 1.f-car.Drive));
                const float grip=load*(bike ? gripScale : (nose ? car.FrontGrip : car.RearGrip))*(1-.64f*damage[i>=4 ? i-2 : i]);
                const float mx=bike ? grip*1.86f : grip;
                const float my=bike ? grip*(nose ? 1.73f : 1.84f) : nose ? grip : grip*(1.f-ShadyportPit::RearLoss*pit);
                float& w=q.WheelSpeed[i];
                const float ref=Abs(along)+2.f;
                const float target=along+ref*.12f*Cap(request/mx,-1.6f,1.6f);
                // Let a released tyre roll with the road before reapplying torque.
                if (!locked && w==0 && !bike && id!=7) w=along;
                w=Approach(w,target,h*90.f);
                if (locked) w=0;
                else if (brake>0 || (q.Burnout && nose))
                    w=Approach(along,0,ref*.12f*(q.Burnout ? 1.f : brake/mx));
                else if (request==0) w=along;
                const float longitudinal=Cap((w-along)/(.12f*ref),-1.f,1.f);
                float fx=mx*longitudinal;
                if (locked && pedal>0 && id!=7 && !bike)
                    fx*=tandem ? .45f : .58f;
                if (brake>0 || locked || (nose && q.Burnout))
                    fx=Cap(fx,-Abs(along)*.22f/h,Abs(along)*.22f/h);
                const float t=Angle(across,Abs(along)+2.5f)/(Degree*(nose ? 10.5f : 11.f));
                const float z=Abs(t);
                const float lateral=z<1 ? z*(2-z) : 1-.17f*Cap((z-1)*.5f,0.f,1.f);
                float fy=-my*(t<0 ? -lateral : lateral);
                if (locked || (q.Burnout && !nose)) fy*=.16f;
                const float ellipse=fx*fx/(mx*mx)+fy*fy/(my*my);
                if (ellipse>1) { const float scale=1.f/Sqrt(ellipse); fx*=scale; fy*=scale; }
                const float X=fx*c-fy*s, Y=fx*s+fy*c;
                ax+=X; ay+=Y; torque+=x*Y-y*X;
            }
            q.Ax+=h*16.f*(ax-q.Ax);
            q.Ay+=h*16.f*(ay-q.Ay);
            spin=Cap(spin+h*(torque/yawInertia-spin*(.78f+.018f*Abs(u))),-3.8f,3.8f);
            // A rider balances around the contact line. Limit yaw to attainable
            // curvature and close the slip angle when the rear tyre hooks up.
            if (bike)
            {
                const float rear=Cap(q.Load[2],0.f,1.f);
                const float contact=Cap(q.Load[0]+lift,0.f,1.f)*rear;
                const float drift=Angle(v,Abs(u)+1.f);
                const float target=corner.YawRate*contact;
                const float correction=Cap(drift*(hand ? 1.f : 4.f),-1.6f,1.6f)*(u<0 ? -1.f : 1.f);
                const float range=hand ? .8f : .23f;
                spin=Cap(spin,target-range,target+range);
                spin+=h*18.f*(target+rear*correction-spin);
            }
            // Damp the return swing only while the rear is sliding away.
            if (!bike && id!=7 && !hand && steer==0 && spin*v<0 && q.Pit<=0)
                spin=Approach(spin,0,h*Abs(spin)*8.f*Cap(Abs(v)*.5f,0.f,1.f));
            const float angle=spin*h, f=u+ax*h, side=v+ay*h;
            u=f*Cos(angle)+side*Sin(angle);
            v=side*Cos(angle)-f*Sin(angle);
            yaw+=angle;
            if ((stop || pedal==0) && u*u+v*v<.0064f)
            {
                u=v=spin=0;
                q.Rolling=false;
                break;
            }
        }
        speed=(u<0 ? -100.f : 100.f)*Sqrt(u*u+v*v);
        slip=Angle(u<0 ? -v : v,Abs(u))/Degree;
        motion.Spin=spin;
        return yaw/Degree;
    }
}
