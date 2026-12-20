#pragma once

namespace ShadyportConsume
{
    bool PlateB();
    // Proposal 04, recorded in PlacaPalma.bin (ShadyportMedkit).
    bool PlatePalma();

    // Arco, proposal 02. Shoulder coordinates in cm, seconds and degrees.
    struct FArc
    {
        double Time, Left, Forward, Up, Roll, Bow, Twist, Look, Grip, Clearance;
    };
    FArc PlateArc(float Phase);

    // One normalized clock for camera arms, replicated body and the held mesh.
    struct FPlateMotion
    {
        float Lift, Draw, Slide, Release, Press;
        bool Held;
    };

    constexpr FPlateMotion PlateMotion(float Phase)
    {
        constexpr float Seated=.81f;
        const auto EaseAt=[Phase](float A,float B)
        {
            const float T=(Phase-A)/(B-A);
            return T<=0.f ? 0.f : T>=1.f ? 1.f : T*T*(3.f-2.f*T);
        };
        return {EaseAt(.05f,.36f),EaseAt(.32f,.54f),EaseAt(.51f,Seated),
            EaseAt(Seated,.94f),EaseAt(.78f,.86f)-EaseAt(.86f,.96f),
            Phase>.06f && Phase<Seated};
    }
}
