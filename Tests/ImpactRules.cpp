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

// Run-over: flattened on the spot, no damage, no push.
namespace RunOverChecks
{
    using namespace ShadyportImpact::RunOver;
    // Anything faster than a crawl flattens; slower, the person holds the car.
    static_assert(!Knocks(KnockAt - 1) && Knocks(KnockAt) && Knocks(200 / .036) && !Knocks(-500));
    // Flat at once, a moment down, then the study's "Levantar sozinho": 4.2 s out of action.
    static_assert(OutSeconds > 1.99 && OutSeconds < 2.01 && At(0) == Phase::Falling && At(.1) == Phase::Ground && At(.4) == Phase::Rising);
    static_assert(At(2.01) == Phase::Standing && At(-1) == Phase::Standing);
    static_assert(Flat(0) == 0 && Flat(.1) == 1 && Flat(.39) == 1 && Flat(1.2) > .49 && Flat(1.2) < .51 && Flat(2.01) == 0);
}
