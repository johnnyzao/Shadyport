#include "../Source/Shadyport/Gameplay/Vehicles/ShadyportDriving.h"
#include <cstdio>
#include <initializer_list>
using namespace ShadyportDriving;

struct Run
{
    Motion state;
    float speed,rate=0,slip=0,yaw=0,peak=0;
    explicit Run(float v):speed(v){}
    void step(const Tune& t,int hz,float gas,float steer,bool brake=false)
    {
        yaw+=Advance(1.f/hz,gas,steer,brake,speed,rate,slip,t,state);
        if(Abs(slip)>peak) peak=Abs(slip);
    }
    float path() const { return Abs(yaw+slip); }
};
int main()
{
    int failures=0;
    for(int id=1;id<=7;++id)
    for(int hz:{30,60,120,240})
    for(float sign:{-1.f,1.f})
    {
        const auto stock=FleetProfile(id<6 ? VehicleClass(id) : VehicleClass::Supercar,id);
        const auto t=IntegratedHandling(stock,id);
        Run base(t.ForwardSpeed),turn=base,small=base,braked=base;
        for(int i=0;i<hz/2;++i) braked.step(t,hz,-1,0);
        for(int i=0;i<hz;++i)
        {
            base.step(stock,hz,1,sign);
            turn.step(t,hz,1,sign);
            small.step(t,hz,1,.2f*sign);
            braked.step(t,hz,1,sign);
        }
        // Release at two thirds of a second, before the slower cars straighten.
        Run hold(t.ForwardSpeed);
        for(int i=0;i<2*hz/3;++i) hold.step(t,hz,1,sign);
        const float initial=Abs(hold.slip);
        Run lift=hold,counter=hold,reverse=turn;
        float unassisted=0;
        float alignedAt=0;
        float caught=0;
        for(int i=0;i<hz;++i)
        {
            hold.step(t,hz,1,0);
            if(!unassisted && hold.slip*sign>-6) { unassisted=float(i+1)/hz; alignedAt=hold.speed/t.ForwardSpeed; }
            lift.step(t,hz,0,0);
            counter.step(t,hz,1,caught ? 0 : -sign);
            reverse.step(t,hz,1,-sign);
            if(!caught && counter.slip*sign>-6) caught=float(i+1)/hz;
            if(i==hz/3-1 && hz==120 && sign==1)
                printf("%d path %.1f->%.1f slip %.1f km %.1f brake %.1f small %.1f recovery %.1f %.1f %.1f ",id,base.path(),turn.path(),turn.peak,turn.speed*.036f,braked.path(),small.peak,Abs(hold.slip),Abs(lift.slip),Abs(counter.slip));
        }
        for(int i=hz;i<3*hz && !unassisted;++i)
        {
            hold.step(t,hz,1,0);
            if(hold.slip*sign>-6) { unassisted=float(i+1)/hz; alignedAt=hold.speed/t.ForwardSpeed; }
        }
        // Regente replay, 00:20-00:23. Release by time, even at modest slip.
        Run bend(t.ForwardSpeed*5.f/6.f);
        for(int i=0;i<3*hz/2;++i) bend.step(t,hz,1,sign);
        Run unwind=bend;
        for(int i=0;i<hz/2;++i)
        {
            bend.step(t,hz,1,0);
            unwind.step(t,hz,1,i<hz/10 ? -sign : 0);
        }
        if(hz==120 && sign==1) printf("bend %.1f corrected %.1f ",bend.slip,unwind.slip);
        if(!(Abs(bend.slip)<3 && Abs(unwind.slip)<5)) ++failures;
        // A brief full-lock input should settle even at top speed.
        for(float fraction:{.8f,1.f})
        {
            Run tap(t.ForwardSpeed*fraction);
            for(int i=0;i<3*hz/10;++i) tap.step(t,hz,1,sign);
            for(int i=0;i<hz/2;++i) tap.step(t,hz,1,0);
            if(!(Abs(tap.slip)<3)) ++failures;
        }
        Run sustained=turn;
        for(int i=0;i<2*hz;++i) sustained.step(t,hz,1,sign);
        if(hz==120 && sign==1) printf("long %.1f peaks40/60/75/90 ",sustained.peak);
        for(float fraction:{.4f,.6f,.75f,.9f})
        {
            Run entry(t.ForwardSpeed*fraction);
            for(int i=0;i<hz;++i) entry.step(t,hz,1,sign);
            if(hz==120 && sign==1) printf("%.1f ",entry.peak);
            if(fraction<=.4f && entry.peak>13) ++failures;
        }
        Run drift(60/.036f),drop(60/.036f),slow(24/.036f);
        float crossed=0;
        for(int i=0;i<2*hz;++i)
        {
            drift.step(t,hz,1,i<hz ? sign : -sign,true);
            if(i>=hz && !crossed && drift.slip*sign>0) crossed=float(i-hz+1)/hz;
            if(i<hz) drop.step(t,hz,0,sign,true);
            slow.step(t,hz,1,sign,true);
        }
        if(id==6 || id==4)
        {
            Run normal(95/.036f),powered=normal,coast=normal;
            for(int i=0;i<hz;++i)
            {
                normal.step(t,hz,1,sign);
                powered.step(t,hz,1,sign,true);
                coast.step(t,hz,0,sign,true);
                if(i+1==hz*2/5 && powered.peak<12) ++failures;
            }
            if(!(powered.peak>30 && coast.peak>30 && coast.peak<40 &&
                 (id!=6 || normal.speed*.036f>85))) ++failures;
        }
        if(hz==120 && sign==1) printf("at %.1f peak %.1f %.2f caught %.2f/%.2f residual %.1f reverse %.1f drift %.1f drop %.1f switch %.3f\n",initial,hold.peak,alignedAt,unassisted,caught,counter.slip,reverse.peak,drift.peak,drop.peak,crossed);
        if(!(sustained.peak<36 && turn.path()>20 && braked.path()>turn.path() && turn.path()>base.path() && turn.peak>10 && turn.peak<34 && small.peak<6 &&
            (alignedAt<.76f && hold.peak<34 && caught+.35f<unassisted) && caught>0 && Abs(counter.slip)<5 && reverse.peak<40 && crossed>0 &&
            drop.peak<42 && drift.peak<45 && slow.peak<.01f)) ++failures;
    }
    printf("failures %d\n",failures);
    return failures!=0;
}
