#include "../Source/Shadyport/Gameplay/ShadyportImpactRules.h"

using namespace ShadyportImpact;
static_assert(Landing(1800) == 0 && Landing(-455) == 0);
static_assert(Landing(-800) == 0 && Landing(-801) > 0);
static_assert(Landing(-1799) < 100 && Landing(-1800) == 100);
static_assert(CanExit(0,false) && CanExit(MaxExitSpeed,false));
static_assert(!CanExit(MaxExitSpeed+.001,false) && CanExit(2950,true));

constexpr bool CheckCurve()
{
    for (int i=1; i<=4000; ++i)
    {
        if (Landing(-i)<Landing(1-i) || Landing(-i)>100) return false;
    }
    return true;
}
static_assert(CheckCurve());
