#pragma once

namespace FugaImpact
{
    // Fraction of kinetic energy above the safe threshold. Keep 100 for lethal impacts.
    constexpr int Loss(double Speed, double Safe, double Lethal)
    {
        if (!(Speed > Safe)) return 0;
        if (Speed >= Lethal) return 100;
        const double Fraction = (Speed*Speed - Safe*Safe) / (Lethal*Lethal - Safe*Safe);
        return 1 + static_cast<int>(99 * Fraction);
    }

    constexpr int Landing(double VerticalCmSec)
    {
        return Loss(-VerticalCmSec, 800., 1800.);
    }

    constexpr double MaxExitSpeed = 3000. / 3.6;
    constexpr bool CanExit(double HorizontalCmSec, bool Forced)
    {
        return Forced || HorizontalCmSec <= MaxExitSpeed;
    }

    constexpr int Exit(double HorizontalCmSec, bool Forced)
    {
        if (Forced || !CanExit(HorizontalCmSec, false)) return 0;
        const double Excess = HorizontalCmSec * .036 - 15.;
        return Excess > 0 ? static_cast<int>(Excess + .5) : 0;
    }
}
