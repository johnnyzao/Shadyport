#include "../Source/Shadyport/Gameplay/ShadyportRules.h"
#include "../Source/Shadyport/Gameplay/Equipment/ShadyportCadence.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>

int main()
{
    using namespace ShadyportRules;
    constexpr int expected[][4]={
        {35,30,25,22},{27,20,17,15},{13,12,10,8},{150,95,73,62},
        {35,28,24,21},{22,15,13,11},{10,9,8,7},{19,13,11,9}};
    static_assert(sizeof(Designs)/sizeof(Designs[0])==8);
    constexpr int armorLevels[]={0,25,33,50,67,75,100};
    int cases=0;
    for(int i=0;i<8;++i)
    for(int j=0;j<4;++j)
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
    constexpr int ranges[][5]={{0,35,30,22,15},{10,35,30,22,15},{20,35,30,20,14},
        {35,35,30,17,12},{50,35,30,14,10},{75,35,30,11,8},{100,35,30,9,6},
        {150,32,27,8,5},{200,30,25,8,5},{300,30,25,8,5}};
    for (const auto& r:ranges)
        for (int j=0;j<4;++j)
        {
            DamageEvent hit;
            hit.Add(Designs[j<2 ? 0 : 5],j%2 ? HitZone::Torso : HitZone::Head,r[0]);
            assert(hit.Resolve({100,0},false,false).Applied==r[j+1]);
        }
    for (int fps:{30,45,60,90,120,144,240})
    {
        auto elapsed=[fps](int shots,double interval)
        {
            double due=interval, last=0.;
            for (int frame=1;frame<=fps*2;++frame)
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
        const double vaga=elapsed(4,ShadyportFps::VagaInterval);
        const double norte=elapsed(7,ShadyportFps::NorteInterval);
        assert(fps<60 ? norte<=vaga : norte<vaga);
        assert(elapsed(8,ShadyportFps::NorteInterval)>vaga);
    }
    DamageEvent fan;
    for(int i=0;i<7;++i) fan.Add(Designs[2],HitZone::Torso,25.);
    assert(fan.Resolve({100,0},false,false).Applied==17);
    DamageEvent close;
    for(int i=0;i<7;++i) close.Add(Designs[6],HitZone::Torso,5.);
    assert(close.Resolve({100,0},false,false).Applied==63);
    DamageEvent mixed;
    mixed.Add(Designs[6],HitZone::Torso,5.);
    mixed.Add(Designs[6],HitZone::Head,5.);
    mixed.Add(Designs[6],HitZone::Legs,5.);
    assert(mixed.Head && mixed.Resolve({7,25},false,false).Applied==26);
    assert(mixed.Resolve({100,25},false,false).Remaining.HP==99);
    for (int model : {2,6})
    {
        DamageEvent shot;
        for (int n=0;n<7;++n) shot.Add(Designs[model],HitZone::Head,0.);
        assert(shot.Resolve({100,0},false,false).Applied==(model==2 ? 90 : 70));
        for (int n=0;n<10;++n) shot.Add(Designs[model],HitZone::Head,0.);
        assert(shot.Resolve({100,0},false,false).Applied==(model==2 ? 90 : 70));
    }
    for (double distance : {0.,100.,150.,500.})
    {
        DamageEvent sniper;
        sniper.Add(Designs[3],HitZone::Head,distance);
        assert(sniper.Resolve({100,50},false,false).Remaining.HP==0);
        assert(sniper.Resolve({100,100},false,false).Remaining.HP==50);
    }
    std::printf("PASS %d zone/armor cases plus grouped contacts\n",cases);
}
