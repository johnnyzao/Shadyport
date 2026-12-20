#include "../Source/Shadyport/Tests/ShadyportFalloffTest.h"
#include "../Source/Shadyport/Gameplay/ShadyportRules.h"
#include "../Source/Shadyport/Gameplay/Equipment/ShadyportCadence.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>

int main()
{
    using namespace ShadyportRules;
    constexpr int expected[][3]={
        {35,30,22},{16,12,9},{17,16,11},{150,95,62},
        {35,28,21},{24,17,13},{16,15,8},{21,15,11},{55,36,26}};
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
        constexpr int close[]={16,12,9}, distant[]={14,10,8};
        for (int zone=0;zone<3;++zone)
        {
            DamageEvent shot;
            shot.Add(Designs[1],static_cast<HitZone>(zone),metres);
            assert(DamageProfile::Round(shot.Total)==(metres==18. ? close : distant)[zone]);
        }
    }
    constexpr int knots[][4]={{0,40,35,30},{4,45,35,28},{5,15,24,17},{7,12,21,15},{2,8,17,16},{6,10,16,15}};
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
        const double vaga=elapsed(4,ShadyportFps::VagaInterval);
        const double norte=elapsed(6,ShadyportFps::NorteInterval);
        const double basalto=elapsed(2,ShadyportFps::BasaltoInterval);
        assert(basalto>=.93 && basalto<=.93+1.0/fps+1e-9);
        assert(fps<60 ? norte<=vaga : norte<vaga);
        assert(elapsed(8,ShadyportFps::NorteInterval)>vaga);
    }
    assert(ShadyportFps::BrasaInterval==.050);
    assert(ShadyportFps::BasaltoInterval==.93);
    assert(ShadyportFps::CorrenteInterval==.060 && ShadyportFps::DunaInterval==.150);

    DamageEvent fan;
    for(int i=0;i<7;++i) fan.Add(Designs[2],HitZone::Upper,25.);
    assert(fan.Resolve({100,0},false,false).Applied==0);
    DamageEvent close;
    for(int i=0;i<7;++i) close.Add(Designs[6],HitZone::Upper,5.);
    assert(close.Resolve({100,100},false,false).Applied==105);
    DamageEvent salinaClose;
    for(int i=0;i<7;++i) salinaClose.Add(Designs[2],HitZone::Upper,5.);
    assert(salinaClose.Resolve({100,100},false,false).Applied==110);
    DamageEvent mixed;
    mixed.Add(Designs[6],HitZone::Upper,5.);
    mixed.Add(Designs[6],HitZone::Head,5.);
    mixed.Add(Designs[6],HitZone::Legs,5.);
    assert(mixed.Head && mixed.Resolve({7,25},false,false).Applied==32);
    assert(mixed.Resolve({100,25},false,false).Remaining.HP==86);
    for (int model : {2,6})
    {
        DamageEvent shot;
        for (int n=0;n<7;++n) shot.Add(Designs[model],HitZone::Head,0.);
        assert(shot.Resolve({100,100},false,false).Applied==(model==2 ? 110 : 105));
        for (int n=0;n<10;++n) shot.Add(Designs[model],HitZone::Head,0.);
        assert(shot.Resolve({100,100},false,false).Applied==(model==2 ? 110 : 105));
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
