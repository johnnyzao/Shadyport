#pragma once

namespace ShadyportFps
{
    inline constexpr double VagaInterval=.146, NorteInterval=.070, DunaInterval=.100; // Dune: automatic at 600 rpm
    inline constexpr double ServerIntervalFactor=.81;

    // Carry frame lateness only during continuous fire. Never queue catch-up shots.
    constexpr double NextRepeat(double now,double due,double interval)
    {
        const double earliest=now+(ServerIntervalFactor+.01)*interval;
        return due+interval<earliest ? earliest : due+interval;
    }
}
