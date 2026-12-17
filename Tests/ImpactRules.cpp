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

// Run-over: speed lent by a push never counts, a slowing push never adds.
// A car never kills: at most 60, the vest first, and at least 1 HP left.
namespace RunOverChecks
{
    using namespace ShadyportImpact::RunOver;
    static_assert(Own(1500, 1500) == 0 && Own(1500, 1800) == 0);
    static_assert(Own(900, -400) == 900 && Own(900, 300) == 600 && Own(-200, 0) == 0);
    static_assert(Classify(0) == Tier::Shove && Classify(KnockAt) == Tier::Knock && Classify(HeavyAt) == Tier::Heavy);
    static_assert(Damage(0) == 0 && Damage(KnockAt - 1) == 0 && Damage(KnockAt) == 8 && Damage(HeavyAt) == 25);
    static_assert(Damage(TopAt) == MaxDamage && Damage(200 / .036) == MaxDamage && MaxDamage == 60);
    // Vest first, then health, never below 1.
    static_assert(Apply(100, 50, 60).HP == 90 && Apply(100, 50, 60).Armor == 0);
    static_assert(Apply(100, 80, 60).HP == 100 && Apply(100, 80, 60).Armor == 20);
    static_assert(Apply(30, 0, 60).HP == 1 && Apply(1, 0, 60).HP == 1 && Apply(100, 0, 60).HP == 40);
    // A shunted car at any speed only shoves, and the shove stays on the ground.
    static_assert(Fling(3000, Own(3000, 3000)).Along <= 650 && Fling(3000, 0).Lift < 800);
    static_assert(Fling(5500, 5500).Along <= 2400 && Fling(5500, 5500).Lift < 800);

    constexpr bool Rising()
    {
        for (int v = 0; v <= 8000; v += 5)
            if (Damage(v + 5) < Damage(v) || Damage(v) > MaxDamage) return false;
        return true;
    }
    static_assert(Rising());
}
