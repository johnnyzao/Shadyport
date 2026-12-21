#pragma once

namespace ShadyportFps
{
    inline constexpr double MK4AInterval=.146, MX7Interval=.070, KA47Interval=.150; // KA-47: automatic at 400 rpm
    inline constexpr double PX9SInterval=.050; // PX9-S: semiautomatic at 1200 rpm
    inline constexpr double VX9Interval=.060; // VX-9: automatic at 1000 rpm
    inline constexpr double GR12Interval=.25; // GR-12: semiautomatic at 240 rpm
    inline constexpr double DesertHawkInterval=.225; // Desert Hawk: semiautomatic at 267 rpm
    inline constexpr double ServerIntervalFactor=.81;

    // Carry frame lateness only during continuous fire. Never queue catch-up shots.
    constexpr double NextRepeat(double now,double due,double interval)
    {
        const double earliest=now+(ServerIntervalFactor+.01)*interval;
        return due+interval<earliest ? earliest : due+interval;
    }
}
