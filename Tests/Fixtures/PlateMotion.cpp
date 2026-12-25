#include "../../Source/Shadyport/Gameplay/ShadyportRules.h"
#include "../../Source/Shadyport/Visuals/Characters/ShadyportPlateMotion.h"
#include <cassert>
#include <cstdio>
int main()
{
    using namespace ShadyportRules;
    static_assert(PlateSeconds==2.);
    constexpr int slots[]={4,3,2,1};
    for (int v=7;v<=10;++v)
    {
        int armor=0,plateCarry=0;
        for (int n=1;n<=slots[v-7];++n)
        {
            armor=ApplyPlate(armor,v,plateCarry);
            assert(armor==(100*n+slots[v-7]/2)/slots[v-7]);
            std::printf("%d %d %d\n",v,n,armor);
        }
        assert(armor==100 && ApplyPlate(armor,v,plateCarry)==100);
    }
    float last=0;
    for (int ms=0;ms<=2000;++ms)
    {
        const auto m=ShadyportConsume::PlateMotion(float(ms/(1000.*PlateSeconds)));
        assert(m.Slide>=last && m.Slide<=1);
        assert(m.Held==(ms>120 && ms<1620));
        assert(m.Release==0 || (!m.Held && m.Slide==1));
        assert(m.Press>=0 && m.Press<=1);
        last=m.Slide;
    }
}
