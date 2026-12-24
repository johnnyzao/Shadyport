#include "../Source/Shadyport/Tests/ShadyportFalloffTest.h"
#include "../Source/Shadyport/Gameplay/ShadyportRules.h"
#include "../Source/Shadyport/Gameplay/Equipment/ShadyportCadence.h"
#include "../Source/Shadyport/Gameplay/Equipment/ShadyportRecoil.h"
#include <cassert>
#include <cmath>
#include <initializer_list>
#include <cstdio>

int main()
{
    using namespace ShadyportRules;
    constexpr int expected[][3]={
        {35,30,22},{28,20,15},{22,18,13},{150,95,62},
        {40,33,25},{29,21,16},{13,10,7},{25,18,13},{71,38,27}};
    constexpr int models=sizeof(Designs)/sizeof(Designs[0]);
    static_assert(models>=8 && models<=sizeof(expected)/sizeof(expected[0]));
    constexpr int armorLevels[]={0,25,33,50,67,75,100};
    int cases=0;
    for(int i=0;i<models;++i)
    for(int j=0;j<3;++j)
    for(int armor:armorLevels)
    {
        DamageEvent event;
        event.Add(Designs[i],static_cast<HitZone>(j),5.);
        assert(event.Head==(j==0));
        const int raw=expected[i][j];
        const int absorbed=raw<armor ? raw : armor;
        const int lost=raw-absorbed>100 ? 100 : raw-absorbed;
        const auto hit=event.Resolve({100,armor},false,false);
        assert(hit.Remaining.HP==100-lost && hit.Remaining.Armor==armor-absorbed);
        assert(hit.Applied==lost+absorbed);
        assert(!event.Resolve({100,armor},true,false).Applied);
        assert(!event.Resolve({100,armor},false,true).Applied);
        assert(!event.Resolve({0,armor},false,false).Applied);
        ++cases;
    }
    assert(ShadyportCheckFalloff());
    for (double metres : {18.,45.,200.})
    {
        constexpr int close[]={28,20,15}, distant[]={14,10,8};
        for (int zone=0;zone<3;++zone)
        {
            DamageEvent shot;
            shot.Add(Designs[1],static_cast<HitZone>(zone),metres);
            assert(DamageProfile::Round(shot.Total)==(metres==18. ? close : distant)[zone]);
        }
    }
    constexpr int knots[][4]={{0,40,35,30},{4,45,40,33},{5,15,29,21},{7,12,25,18},{2,8,22,18},{6,10,13,10}};
    for (const auto& k:knots)
        for (int zone=0;zone<2;++zone)
        {
            DamageEvent hit;
            hit.Add(Designs[k[0]],static_cast<HitZone>(zone),k[1]);
            assert(hit.Resolve({100,0},false,false).Applied==k[zone+2]);
        }
    for (int fps:{30,45,60,90,120,144,240})
    {
        auto elapsed=[fps](int shots,double interval)
        {
            double due=interval, last=0.;
            for (int frame=1;frame<=fps*5;++frame)
            {
                const double t=double(frame)/fps;
                if (t<due) continue;
                assert(t-last>=ShadyportFps::ServerIntervalFactor*interval);
                if (--shots==1) return t;
                due=ShadyportFps::NextRepeat(t,due,interval);
                last=t;
            }
            return 10.;
        };
        const double mk4a=elapsed(4,ShadyportFps::MK4AInterval);
        const double mx7=elapsed(5,ShadyportFps::MX7Interval);
        const double gr12=elapsed(2,ShadyportFps::GR12Interval);
        assert(gr12>=.25 && gr12<=.25+1.0/fps+1e-9);
        assert(mx7<mk4a);
        assert(elapsed(8,ShadyportFps::MX7Interval)>mk4a);
    }
    assert(ShadyportFps::PX9SInterval==.050);
    assert(ShadyportFps::GR12Interval==.25 && ShadyportFps::DesertHawkInterval==.225);
    assert(ShadyportFps::VX9Interval==.060 && ShadyportFps::KA47Interval==.150);

    DamageEvent fan;
    for(int i=0;i<8;++i) fan.Add(Designs[2],HitZone::Upper,25.);
    assert(fan.Resolve({100,0},false,false).Applied==0);
    DamageEvent close;
    for(int i=0;i<8;++i) close.Add(Designs[6],HitZone::Upper,5.);
    assert(close.Resolve({100,100},false,false).Applied==80);
    DamageEvent r880Close;
    for(int i=0;i<8;++i) r880Close.Add(Designs[2],HitZone::Upper,5.);
    assert(r880Close.Resolve({100,100},false,false).Applied==144);
    DamageEvent mixed;
    mixed.Add(Designs[6],HitZone::Upper,5.);
    mixed.Add(Designs[6],HitZone::Head,5.);
    mixed.Add(Designs[6],HitZone::Legs,5.);
    assert(mixed.Head && mixed.Resolve({7,25},false,false).Applied==30);
    assert(mixed.Resolve({100,35},false,false).Remaining.HP==100);
    for (int model : {2,6})
    {
        DamageEvent shot;
        for (int n=0;n<8;++n) shot.Add(Designs[model],HitZone::Head,0.);
        assert(shot.Resolve({100,100},false,false).Applied==(model==2 ? 145 : 90));
        for (int n=0;n<10;++n) shot.Add(Designs[model],HitZone::Head,0.);
        assert(shot.Resolve({100,100},false,false).Applied==(model==2 ? 145 : 90));
    }
    for (double distance : {0.,100.,150.,500.})
    {
        DamageEvent sniper;
        sniper.Add(Designs[3],HitZone::Head,distance);
        assert(sniper.Resolve({100,50},false,false).Remaining.HP==0);
        assert(sniper.Resolve({100,100},false,false).Remaining.HP==50);
    }
    // Desert Hawk: the third shot doubles the climb and the fourth triples it, unless the shooter waits.
    {
        ShadyportFps::FVerticalRecoil fast;
        constexpr double expectedRise[]={.70,.70,1.40,2.10,2.10};
        double now=10.;
        for (double want : expectedRise)
        {
            fast.Update(now,8,0.);
            assert(std::abs(fast.Fire(now,8,true,false,0.,ShadyportFps::DesertHawkInterval)-want)<1e-9);
            now+=ShadyportFps::DesertHawkInterval;
        }
        ShadyportFps::FVerticalRecoil slow;
        for (int n=0;n<6;++n)
        {
            slow.Update(20.+n*.46,8,0.);
            assert(std::abs(slow.Fire(20.+n*.46,8,true,false,0.,ShadyportFps::DesertHawkInterval)-.70)<1e-9);
        }
        // Ten held shots: the MK4-A stays easy to hold and the KA-47 climbs twice as much.
        const auto burst=[](int design,double interval)
        {
            ShadyportFps::FVerticalRecoil held;
            double rise=0.;
            for (int n=0;n<10;++n)
            {
                held.Update(30.+n*interval,design,0.,true);
                rise+=held.Fire(30.+n*interval,design,true,false,0.,interval);
            }
            return rise;
        };
        assert(std::abs(burst(0,ShadyportFps::MK4AInterval)-1.40)<1e-9);
        assert(std::abs(burst(4,ShadyportFps::KA47Interval)-2.80)<1e-9);
        ShadyportFps::FVerticalRecoil awx;
        assert(std::abs(awx.Fire(1.,3,true,false,0.,.82)-2.20)<1e-9);
    }
    std::printf("PASS %d zone/armor cases plus grouped contacts\n",cases);
}
