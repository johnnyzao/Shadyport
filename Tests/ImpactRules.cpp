#include "../Source/Shadyport/Gameplay/ShadyportImpactRules.h"

using namespace ShadyportImpact;
static_assert(Landing(1800) == 0 && Landing(-455) == 0);
static_assert(Landing(-800) == 0 && Landing(-801) > 0);
static_assert(Landing(-1799) < 100 && Landing(-1800) == 100);
// Leaving a moving car: free up to 30 km/h, everything from 150 km/h.
constexpr int ExitKmh(double Kmh) { return Exit(Kmh/3.6*100.); }
static_assert(Exit(0) == 0 && Exit(SafeExitSpeed) == 0 && Exit(SafeExitSpeed+.001) == 1);
static_assert(ExitKmh(50) == 8 && ExitKmh(80) == 26 && ExitKmh(100) == 42 && ExitKmh(120) == 62);
static_assert(Exit(LethalExitSpeed-.001) < 100 && Exit(LethalExitSpeed) == 100 && Exit(9000) == 100);

constexpr bool CheckCurve()
{
    for (int i=1; i<=4000; ++i)
    {
        if (Landing(-i)<Landing(1-i) || Landing(-i)>100) return false;
        if (Exit(i)<Exit(i-1) || Exit(i)>100) return false;
    }
    return true;
}
static_assert(CheckCurve());

// Run-over: the direction of the contact decides. No damage.
namespace RunOverChecks
{
    using namespace ShadyportImpact::RunOver;
    // 25 km/h along the nose or the tail. A door, a slope or a slower car does not knock.
    static_assert(Hits(1, 700) && Hits(-1, 700) && !Hits(1, 699) && !Hits(1, -900));
    static_assert(!Hits(.7, 5000) && Hits(.71, 700) && !Hits(0, 5000));
    // A car on top only crushes someone supported.
    static_assert(Crushes(-1, 10, true) && !Crushes(-1, 10, false) && !Crushes(-1, 9, true) && !Crushes(-.7, 50, true) && !Crushes(1, 50, true));
    static_assert(Pins(-1, 12) && !Pins(-1, 11) && !Pins(-.7, 50) && !Pins(1, 50));
    // .8 s down, .2 s on the ground, 1 s back up.
    static_assert(OutSeconds > 1.99 && OutSeconds < 2.01 && At(0) == Phase::Falling && At(.79) == Phase::Falling && At(.9) == Phase::Ground && At(1.1) == Phase::Rising);
    static_assert(At(2.01) == Phase::Standing && At(-1) == Phase::Standing);
    static_assert(Flat(0) == 0 && Flat(.4) > .24 && Flat(.4) < .26 && Flat(.9) == 1 && Flat(1.5) > .49 && Flat(1.5) < .51 && Flat(2.01) == 0);
}
