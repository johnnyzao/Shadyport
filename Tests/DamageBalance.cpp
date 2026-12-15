#include "../Source/Fuga/Gameplay/FugaRules.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>

int main()
{
    using namespace FugaRules;
    constexpr int expected[][4]={
        {23,15,13,11},{22,15,13,11},{11,9,7,6},{150,86,66,56},
        {25,16,14,12},{18,12,10,9},{18,13,11,9}};
    static_assert(sizeof(Designs)/sizeof(Designs[0])==7);
    constexpr int armorLevels[]={0,25,33,50,67,75,100};
    int cases=0;
    for(int i=0;i<7;++i)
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
    DamageEvent fan;
    for(int i=0;i<7;++i) fan.Add(Designs[2],HitZone::Torso,25.);
    assert(fan.Resolve({100,0},false,false).Applied==13);
    DamageEvent mixed;
    mixed.Add(Designs[6],HitZone::Torso,5.);
    mixed.Add(Designs[6],HitZone::Head,5.);
    mixed.Add(Designs[6],HitZone::Legs,5.);
    assert(mixed.Head && mixed.Resolve({7,25},false,false).Applied==32);
    assert(mixed.Resolve({100,25},false,false).Remaining.HP==85);
    for (int model : {2,6})
    {
        DamageEvent shot;
        for (int n=0;n<(model==2 ? 7 : 3);++n) shot.Add(Designs[model],HitZone::Head,0.);
        assert(shot.Resolve({100,0},false,false).Applied==(model==2 ? 77 : 54));
        for (int n=0;n<10;++n) shot.Add(Designs[model],HitZone::Head,0.);
        assert(shot.Resolve({100,0},false,false).Applied==90);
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
