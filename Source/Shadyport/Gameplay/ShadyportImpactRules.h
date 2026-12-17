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

    // A car meeting someone on foot. Only the speed the car made on its own counts:
    // speed lent by another car's push never hurts anyone, so a shunted car only clears the way.
    namespace RunOver
    {
        enum class Tier { Shove, Knock, Heavy };
        constexpr double KnockAt = 15. / .036;   // cm/s
        constexpr double HeavyAt = 40. / .036;
        // A car never kills: the hardest hit takes 60, the vest first, and leaves at least 1 HP.
        constexpr double TopAt = 72. / .036;
        constexpr int MaxDamage = 60;

        constexpr double Max(double A, double B) { return A > B ? A : B; }
        constexpr double Min(double A, double B) { return A < B ? A : B; }

        // Closing is the car's whole speed towards the person. Lent is the part of it
        // that came from being pushed. A push that slowed the car never adds speed.
        constexpr double Own(double Closing, double Lent)
        {
            return Max(0., Min(Closing, Closing - Lent));
        }

        constexpr Tier Classify(double OwnSpeed)
        {
            return OwnSpeed >= HeavyAt ? Tier::Heavy : OwnSpeed >= KnockAt ? Tier::Knock : Tier::Shove;
        }

        constexpr int Damage(double OwnSpeed)
        {
            if (OwnSpeed < KnockAt) return 0;
            if (OwnSpeed < HeavyAt) return 8 + static_cast<int>(17. * (OwnSpeed - KnockAt) / (HeavyAt - KnockAt));
            if (OwnSpeed >= TopAt) return MaxDamage;
            return 25 + static_cast<int>((MaxDamage - 25.) * (OwnSpeed - HeavyAt) / (TopAt - HeavyAt));
        }

        // HP left after a hit: the vest absorbs first, and a car never knocks anyone out.
        struct Left { int HP, Armor; };
        constexpr Left Apply(int HP, int Armor, int Amount)
        {
            const int Absorbed = Amount < Armor ? Amount : Armor;
            const int Rest = HP - (Amount - Absorbed);
            return { Rest < 1 ? (HP < 1 ? HP : 1) : Rest, Armor - Absorbed };
        }

        // Launch of the person, along the push and out to the free side of the car.
        // A shove stays low and slow: the car clears the person aside rather than throwing them.
        // Faster hits throw harder to the side, so the car does not carry anyone on its bonnet.
        // Lift stays well below the landing threshold so the fall itself never hurts.
        struct Launch { double Along, Aside, Lift; };
        constexpr Launch Fling(double Closing, double OwnSpeed)
        {
            switch (Classify(OwnSpeed))
            {
            case Tier::Shove: return { Min(Max(Closing, 0.) + 150., 650.), 380., 110. };
            case Tier::Knock: return { Min(OwnSpeed * .9 + 200., 1300.), 350., 320. };
            default:          return { Min(Max(Closing, 0.) * .8 + 200., 2400.), 550., 520. };
            }
        }

        // Fraction of its speed the car keeps after the contact.
        constexpr double Keep(double OwnSpeed)
        {
            switch (Classify(OwnSpeed))
            {
            case Tier::Shove: return .97;
            case Tier::Knock: return .93;
            default:          return .9;
            }
        }

        // How long before the same car can hurt the same person again, in seconds.
        constexpr double Clear = .6;
    }
}
