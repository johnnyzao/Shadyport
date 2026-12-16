#pragma once

// Tyre condition after gunfire. A tyre holds until its last shot, then bursts and leaves the bare rim.
namespace ShadyportTyres
{
    enum class State : unsigned char { Sound, Rim };
    constexpr int MaxWheels=6, HitBits=5;
    // Any shot counts once per tyre, whatever the weapon or the number of pellets.
    constexpr int Hits=4, ArmouredHits=12;

    constexpr int Limit(bool armoured) { return armoured ? ArmouredHits : Hits; }
    constexpr int Count(unsigned packed,int wheel)
    {
        return wheel<0 || wheel>=MaxWheels ? 0 : int((packed>>(HitBits*wheel))&((1u<<HitBits)-1u));
    }
    constexpr State At(unsigned packed,int wheel,bool armoured)
    {
        return Count(packed,wheel)<Limit(armoured) ? State::Sound : State::Rim;
    }
    constexpr unsigned Hit(unsigned packed,int wheel,bool armoured)
    {
        if (wheel<0 || wheel>=MaxWheels || At(packed,wheel,armoured)==State::Rim) return packed;
        return packed+(1u<<(HitBits*wheel));
    }
    static_assert(ArmouredHits<(1<<HitBits) && MaxWheels*HitBits<=32);

    // Share of the tyre's work that is gone.
    constexpr float Loss(State state) { return state==State::Sound ? 0.f : 1.f; }
    // How far the hub sinks until the metal touches the road.
    constexpr float Sink(State state,float radius,float rim) { return state==State::Sound ? 0.f : radius-rim; }
}

namespace ShadyportDriving
{
    // Loss at each corner. Two rear axles share the rear corners.
    struct Flats
    {
        float FrontLeft=0, FrontRight=0, RearLeft=0, RearRight=0;
        constexpr float Front() const { return .5f*(FrontLeft+FrontRight); }
        constexpr float Rear() const { return .5f*(RearLeft+RearRight); }
        // Positive when the right side drags more.
        constexpr float Lean() const { return .5f*(FrontRight-FrontLeft)+.3f*(RearRight-RearLeft); }
    };
}
