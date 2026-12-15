#include "../Source/Fuga/Gameplay/FugaImpactRules.h"

using namespace FugaImpact;
static_assert(Landing(1800) == 0 && Landing(-455) == 0);
static_assert(Landing(-800) == 0 && Landing(-801) > 0);
static_assert(Landing(-1799) < 100 && Landing(-1800) == 100);
static_assert(Exit(0,false) == 0 && Exit(1500./3.6,false) == 0);
static_assert(Exit(2000./3.6,false) == 5 && Exit(2500./3.6,false) == 10);
static_assert(CanExit(MaxExitSpeed,false) && Exit(MaxExitSpeed,false)==15);
static_assert(!CanExit(MaxExitSpeed+.001,false) && CanExit(2950,true));
static_assert(Exit(2500,false) == 0 && Exit(2950,false) == 0);
static_assert(Exit(2950,true) == 0);

constexpr bool CheckCurve()
{
    for (int i=1; i<=4000; ++i)
    {
        if (Landing(-i)<Landing(1-i) || Landing(-i)>100) return false;
        if (CanExit(i,false) && Exit(i,false)<Exit(i-1,false)) return false;
        if (!CanExit(i,false) && Exit(i,false)) return false;
        if (Exit(i,false)>15 || Exit(i,true)) return false;
    }
    return true;
}
static_assert(CheckCurve());
