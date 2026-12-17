#pragma once

namespace ShadyportImpact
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

    // A car meeting someone on foot: the person is flattened on the spot, the car
    // rolls on over them, and they get straight back up. No damage and no push, at any speed.
    namespace RunOver
    {
        // Any car moving into the person faster than a crawl flattens them. Slower, they hold it like a wall.
        constexpr double KnockAt = 5. / .036;   // cm/s
        // Flat at once, a moment on the ground, then the study's "Levantar sozinho": out of action for 4.2 s.
        constexpr double FallSeconds = .1;
        constexpr double GroundSeconds = .3;
        constexpr double RiseSeconds = 1.6;   // Erguer.bin, "Levantar sozinho" of the Caído study
        constexpr double OutSeconds = FallSeconds + GroundSeconds + RiseSeconds;
        // A car slower than this (cm/s) has stopped on top of someone: they move out by its nearest
        // side, nose or tail included. A faster car only moves them aside, never along its path.
        constexpr double ParkedAt = 50.;

        constexpr bool Knocks(double Closing) { return Closing >= KnockAt; }

        enum class Phase { Standing, Falling, Ground, Rising };
        constexpr Phase At(double Since)
        {
            if (!(Since >= 0.) || Since >= OutSeconds) return Phase::Standing;
            if (Since < FallSeconds) return Phase::Falling;
            if (Since < FallSeconds + GroundSeconds) return Phase::Ground;
            return Phase::Rising;
        }

        // How flat the body lies: 1 flat on the ground, 0 standing.
        constexpr double Flat(double Since)
        {
            switch (At(Since))
            {
            case Phase::Falling: return Since / FallSeconds;
            case Phase::Ground:  return 1.;
            case Phase::Rising:  return 1. - (Since - FallSeconds - GroundSeconds) / RiseSeconds;
            default:             return 0.;
            }
        }

        // Fraction of its speed the car keeps after rolling over someone.
        constexpr double Keep = .97;

        // How long before the same car can touch the same person again, in seconds.
        constexpr double Clear = .6;
    }
}
