#pragma once

namespace ShadyportFps
{
    inline constexpr double VagaInterval=.146, NorteInterval=.070, DunaInterval=.150; // Dune: automatic at 400 rpm
    inline constexpr double BrasaInterval=.050; // Ember: semiautomatic at 1200 rpm
    inline constexpr double CorrenteInterval=.060; // Riptide: automatic at 1000 rpm
    inline constexpr double BasaltoInterval=.93; // Basalt: single shot at 65 rpm
    inline constexpr double ServerIntervalFactor=.81;

    // Carry frame lateness only during continuous fire. Never queue catch-up shots.
    constexpr double NextRepeat(double now,double due,double interval)
    {
        const double earliest=now+(ServerIntervalFactor+.01)*interval;
        return due+interval<earliest ? earliest : due+interval;
    }
}
