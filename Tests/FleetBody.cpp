#include "../Source/Shadyport/Gameplay/Vehicles/ShadyportBody.h"
#include <cstdio>
#include <functional>
using namespace ShadyportBody;

// Drives the ten cars' bodies over simple roads outside the engine.
constexpr double Degree=.017453292519943295;
using Road=std::function<double(double,double)>;
struct Car0 { int Id; double Nose,Tail,Track,Belly,Front,Rear; };
const Car0 Fleet[]={{7,131,-131,81,13,235,-234},{10,150,-150,82,20,240,-240},{11,133,-133,76,16,205,-205},
    {12,155,-155,80,16,264,-259},{13,133,-133,78,14,231,-230},{14,126,-126,76,16,227,-226},{15,127,-127,77,14,226,-228},
    {16,122,-122,81,15,226,-226},{17,149,-149,80,22,238,-239},{18,190,-190,87,30,303,-302}};

struct Run
{
    State S; Wheel W[4]; Skid K[5]; Spec C; double X=0,V=0; int Hz=120; const Road& R; bool Still=false;
    Run(const Car0& c,const Road& r,double x,double v,int hz) : C(Car(c.Id)),X(x),V(v),Hz(hz),R(r)
    {
        for (int i=0;i<4;++i) { W[i].X=i<2 ? c.Nose : c.Tail; W[i].Y=i%2 ? c.Track : -c.Track; }
        for (int i=0;i<4;++i) K[i]={i<2 ? c.Front : c.Rear,i%2 ? 80. : -80.,c.Belly-Hub};
        K[4]={0,0,c.Belly-Hub};
        S.Z=r(x,0)+Hub;
    }
    void Step(double ahead=0,double across=0)
    {
        const double dt=1./Hz; X+=V*dt;
        for (auto& w:W)
        {
            const double x=X+w.X, y=w.Y;
            w.Level=R(x,y); w.Road=true;
            double sx=(R(x+1,y)-R(x-1,y))/2, sy=(R(x,y+1)-R(x,y-1))/2;
            if (std::fabs(sx)>1) sx=0;
            if (std::fabs(sy)>1) sy=0;
            w.SlopeX=sx; w.SlopeY=sy; w.Rise=sx*V;
        }
        for (auto& k:K) { k.Level=R(X+k.X,k.Y); double sx=(R(X+k.X+1,k.Y)-R(X+k.X-1,k.Y))/2; k.Rise=std::fabs(sx)>1 ? 0 : sx*V; }
        Still=Advance(S,C,W,4,K,5,ahead,across,V,dt);
    }
    int Down() const { int n=0; for (auto& w:W) n+=w.Down; return n; }
    double Gap() const { double g=1.e9; const Pose p(S); for (auto& k:K) g=std::fmin(g,S.Z+p.Height(k.X,k.Y,k.Z)-k.Level); return g; }
    bool Sane() const { return std::isfinite(S.Z+S.Pitch+S.Roll) && std::fabs(S.Pitch)<.7 && std::fabs(S.Roll)<.7; }
};
int Fail(const char* what,int id,double a=0,double b=0) { printf("FAIL %s car %d %.3f %.3f\n",what,id,a,b); return 1; }

int main()
{
    int bad=0, cases=0;
    const Road flat=[](double,double){ return 0.; };
    for (const auto& c:Fleet) for (int hz:{60,120,240})
    {
        ++cases;
        { Run r(c,flat,0,0,hz); for (int i=0;i<hz;++i) r.Step(); if (!r.Still || std::fabs(r.S.Z-Hub)>.01) bad+=Fail("rest",c.Id,r.S.Z); }
        // Dropped from one metre it settles level, without touching the road for longer than the first hit.
        {
            Run r(c,flat,0,0,hz); r.S.Z+=100; double again=0; bool hit=false; int still=0;
            for (int i=0;i<4*hz;++i) { r.Step(); if (r.Down()) hit=true; if (hit) again=std::fmax(again,r.S.Z-Hub); if (!r.Still) still=i; }
            if (!r.Still || std::fabs(r.S.Z-Hub)>.3 || std::fabs(r.S.Pitch)>.004) bad+=Fail("drop",c.Id,r.S.Z,r.S.Pitch/Degree);
            if (hz==120) printf("car %2d  drop 1 m: rebound %4.1f cm, still after %.2f s",c.Id,again,double(still)/hz);
        }
        // Bend and brake at the limit of the tyres.
        {
            Run r(c,flat,0,2500,hz); double roll=0; for (int i=0;i<hz;++i) { r.Step(0,2000); roll=r.S.Roll; }
            Run b(c,flat,0,2500,hz); for (int i=0;i<hz;++i) b.Step(-1800,0);
            if (roll>=0 || roll<-8*Degree || b.S.Pitch>=0 || b.S.Pitch<-4*Degree || r.Down()<4) bad+=Fail("lean",c.Id,roll/Degree,b.S.Pitch/Degree);
            if (hz==120) printf(", bend %4.1f deg, brake %4.1f deg\n",roll/Degree,b.S.Pitch/Degree);
        }
        for (double rise:{130.,240.}) for (double km:{20.,40.,60.,100.,140.,180.})
        {
            ++cases;
            const Road crest=[=](double x,double){ return std::fabs(x)<2200 ? rise*(1-std::fabs(x)/2200) : 0.; };
            Run r(c,crest,-3200,km/.036,hz); double leave=0,low=0,time=0,gap=1.e9; bool flown=false,air=false; double last=0;
            for (int i=0;i<12*hz && r.X<4500;++i)
            {
                r.Step();
                if (!r.Sane()) { bad+=Fail("crest pose",c.Id,km,r.S.Pitch/Degree); break; }
                gap=std::fmin(gap,r.Gap());
                if (std::fabs(r.S.Pitch-last)*hz>4.) { bad+=Fail("swing",c.Id,km,(r.S.Pitch-last)*hz/Degree); break; }
                last=r.S.Pitch;
                if (!r.Down() && r.X>-200) { if (!air && !flown) leave=r.S.Pitch; air=flown=true; time+=1./hz; low=std::fmin(low,r.S.Pitch); } else air=false;
            }
            for (int i=0;i<3*hz;++i) r.Step();
            if (std::fabs(r.S.Z-Hub)>.5+r.C.Downforce*r.V/100 || std::fabs(r.S.Pitch)>.01) bad+=Fail("after crest",c.Id,r.S.Z,r.S.Pitch/Degree);
            if (gap<-6) bad+=Fail("shell in the road",c.Id,km,gap);
            if (hz==120 && rise==240 && (c.Id==7 || c.Id==17)) printf("  crest %3.0f km/h: air %.2f s, leaves at %4.1f, lowest %5.1f deg, shell %.1f cm\n",km,time,leave/Degree,low/Degree,gap);
        }
        for (double fall:{60.,150.,300.}) for (double km:{40.,100.})
        {
            ++cases;
            const Road ledge=[=](double x,double){ return x<0 ? fall : 0.; };
            Run r(c,ledge,-800,km/.036,hz);
            for (int i=0;i<4*hz;++i) { r.Step(); if (!r.Sane()) { bad+=Fail("ledge pose",c.Id,km,r.S.Pitch/Degree); break; } }
            if (std::fabs(r.S.Z-Hub)>.5+r.C.Downforce*r.V/100 || std::fabs(r.S.Pitch)>.01) bad+=Fail("after ledge",c.Id,r.S.Z,r.S.Pitch/Degree);
        }
        // Parallel to a side slope the body lies along it, and mirrored slopes mirror it.
        {
            const Road left=[](double,double y){ return 500+.2*y; }, right=[](double,double y){ return 500-.2*y; };
            Run a(c,left,0,0,hz), b(c,right,0,0,hz);
            for (int i=0;i<4*hz;++i) { a.Step(); b.Step(); }
            if (a.S.Roll>=0 || std::fabs(a.S.Roll+b.S.Roll)>1.e-6 || std::fabs(a.S.Roll+std::atan(.2))>.12) bad+=Fail("bank",c.Id,a.S.Roll/Degree,b.S.Roll/Degree);
        }
    }
    // Landing tilted on the shell. The car has to end on its wheels, never held up by a panel.
    double slow=0;
    for (const auto& c:Fleet) for (int hz:{60,120}) for (double p:{-14.,-7.,0.,8.}) for (double q:{-11.,-5.,0.,11.}) for (double v:{0.,2450.})
    {
        ++cases;
        Run r(c,flat,0,v,hz); r.S.Pitch=p*Degree; r.S.Roll=q*Degree; r.S.Z=Hub+75; r.S.Fall=-150;
        int down=-1;
        for (int i=0;i<4*hz;++i) { r.Step(); if (r.Down()<4) down=i; if (!r.Sane()) { bad+=Fail("tilted pose",c.Id,p,q); break; } }
        slow=std::fmax(slow,double(down)/hz);
        if (r.Down()<4 || !r.Still || std::fabs(r.S.Roll)>.01 || std::fabs(r.S.Pitch)>.01) bad+=Fail("tilted landing",c.Id,p,q);
    }
    printf("tilted landings: all four wheels down for good after %.2f s at most\n",slow);
    // Off the side of a 1.2 m ramp, and parked half over a step.
    int over=0, sides=0;
    for (const auto& c:Fleet) for (double v:{1200.,2200.}) for (double drift:{250.,700.})
    {
        ++cases; ++sides;
        double y=-250;
        const Road side=[&](double,double at){ return at+y<0 ? 120. : 0.; };
        Run r(c,side,0,v,120); bool free=false;
        for (int i=0;i<480;++i)
        {
            y+=drift/120; r.Step();
            // The game hands the car to the rollover here.
            if (std::fabs(r.S.Roll)>32*Degree || (!r.Down() && (std::fabs(r.S.Roll)>12*Degree || std::fabs(r.S.RollRate)>.6))) { free=true; break; }
        }
        over+=free;
        if (!free && (r.Down()<4 || std::fabs(r.S.Z-Hub)>4)) bad+=Fail("ramp side",c.Id,v,r.S.Z);
    }
    printf("ramp side: %d of %d go to the rollover, the rest land on their wheels\n",over,sides);
    for (const auto& c:Fleet) for (double h:{6.,12.,25.})
    {
        ++cases;
        const Road half=[=](double x,double){ return x<60 ? h : 0.; };
        Run r(c,half,0,0,120);
        for (int i=0;i<720;++i) r.Step();
        if (!r.Still || r.Gap()<-.5) bad+=Fail("parked on a step",c.Id,h,r.Gap());
    }
    // On the flat the tyres get the load they already had, also while the body leans.
    double worst=0;
    for (const auto& c:Fleet)
    {
        Run r(c,flat,0,3000,120); for (int i=0;i<240;++i) r.Step(600,900);
        for (const auto& w:r.W) worst=std::fmax(worst,std::fabs(w.Load-1));
    }
    printf("steady load error on the flat %.4f\n",worst);
    if (worst>.02) bad+=Fail("load",0,worst);
    printf("%d cases, %d failures\n",cases,bad);
    return bad!=0;
}
