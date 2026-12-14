#include "../Source/Fuga/Gameplay/FugaRules.h"
#include <cassert>
#include <cstdio>

int main()
{
    using namespace FugaRules;
    constexpr int expected[][4]={
        {93,31,25,22},{60,24,19,17},{18,12,10,8},{150,90,72,63},
        {90,30,24,21},{44,20,16,14},{36,22,18,15}};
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
    assert(fan.Resolve({100,0},false,false).Applied==17);
    DamageEvent mixed;
    mixed.Add(Designs[6],HitZone::Torso,5.);
    mixed.Add(Designs[6],HitZone::Head,5.);
    mixed.Add(Designs[6],HitZone::Legs,5.);
    assert(mixed.Head && mixed.Resolve({7,25},false,false).Applied==32);
    assert(mixed.Resolve({100,25},false,false).Remaining.HP==52);
    std::printf("PASS %d zone/armor cases plus grouped contacts\n",cases);
}
