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

    // Stepping out of a moving car. Free up to 30 km/h, then it hurts more the faster it goes.
    // Same scale as a fall, straight to health: 50 km/h 8, 80 km/h 26, 100 km/h 42, 150 km/h everything.
    constexpr double SafeExitSpeed = 3000. / 3.6;
    constexpr double LethalExitSpeed = 15000. / 3.6;
    constexpr int Exit(double HorizontalCmSec)
    {
        return Loss(HorizontalCmSec, SafeExitSpeed, LethalExitSpeed);
    }

    // A car meeting someone on foot. The direction of the contact decides: a knock takes a hit along
    // the car's nose or tail, a car coming down on someone, or a person squeezed against something.
    // Jumping gives no immunity, but a contact from below points up and does not knock.
    // No damage. The car is never slowed: it rolls over whoever it knocks and shoves everyone else.
    namespace RunOver
    {
        // Cosine a contact needs against the axis it is tested on: about 45 degrees.
        constexpr double AxisDot = .7;
        // Speed of the car (cm/s) towards the person: 25 km/h. The person's own speed never counts.
        constexpr double KnockAt = 700.;
        // Overlap (cm) of a car above someone standing or swimming. Nobody is crushed in the air.
        constexpr double CrushDepth = 10.;
        // Overlap (cm) left once the person has nowhere to go: .3 of the capsule radius.
        constexpr double PinDepth = 12.;
        // How far (cm) feet may be under a bonnet's edge and still go over it: a 40 cm capsule's
        // round end meets the edge at AxisDot there.
        constexpr double FootSlack = 11.;
        constexpr double FallSeconds = .8;
        constexpr double GroundSeconds = .2;
        constexpr double RiseSeconds = 1.;   // Rise.bin, played faster to fit
        constexpr double OutSeconds = FallSeconds + GroundSeconds + RiseSeconds;
        // A car slower than this (cm/s) has stopped on top of someone: they move out by its nearest
        // side, nose or tail included. A faster car only moves them aside, never along its path.
        constexpr double ParkedAt = 50.;

        // Axis: contact direction, into the person, against the car's forward axis, either sign.
        constexpr bool Hits(double Axis, double Closing)
        {
            return (Axis > AxisDot || Axis < -AxisDot) && Closing >= KnockAt;
        }
        // Up: vertical part of the contact direction, negative when the car is above.
        constexpr bool Crushes(double Up, double Depth, bool bSupported)
        {
            return bSupported && Up < -AxisDot && Depth >= CrushDepth;
        }
        // Against: the direction into the person against the way out of the obstacle behind them.
        constexpr bool Pins(double Against, double Left) { return Against < -AxisDot && Left >= PinDepth; }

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
            case Phase::Falling: return (Since / FallSeconds) * (Since / FallSeconds);
            case Phase::Ground:  return 1.;
            case Phase::Rising:  return 1. - (Since - FallSeconds - GroundSeconds) / RiseSeconds;
            default:             return 0.;
            }
        }

        // How long before the same car can touch the same person again, in seconds.
        constexpr double Clear = .6;
    }
}
