#pragma once

// Level of every running sound of a vehicle: engine, ignition, road, skid and bare rims. One trim keeps
// their balance. At 1 the engine alone was as loud as a shot and made the master compressor duck the game.
inline constexpr float ShadyportVehicleLevel=.30f;

// Audio only. Speeds are fractions of this model's forward or reverse limit.
struct FShadyportMotorGears
{
    struct FBox
    {
        int Count;
        float ShiftSeconds;
        float Limits[7];
    };
    static constexpr FBox Profile(int Model)
    {
        switch (Model)
        {
        // Only ratios reachable at the in-game speed caps. Keep the engine
        // pulling through city speeds instead of compressing every gear into them.
        case 7: return {4,.26f,{.40f,.66f,.86f,1.f}};  // Lambo 60 / 99 / 129 km/h
        case 10: return {3,.29f,{.43f,.74f,1.f}};      // Auroch
        case 11: case 14: return {3,.39f,{.44f,.76f,1.f}}; // Tartan, Kouki
        case 12: return {3,.33f,{.42f,.73f,1.f}};      // Stern
        case 17: return {4,.44f,{.32f,.58f,.81f,1.f}}; // Proxity
        case 18: return {3,.38f,{.40f,.72f,1.f}};      // Ironhorn
        default:return {4,.30f,{.38f,.64f,.85f,1.f}};
        }
    }

    int Gear=0;
    float Rev=0.f;
    float Shift=0.f;
    float ShiftFrom=0.f;
    float Hold=0.f;
    float Cut=0.f;
    float Load=0.f;
    float Blip=0.f;
    float Impact=0.f;
    bool Down=false;
    bool Reverse=false;

    static float Unit(float X) { return X<0.f ? 0.f : X>1.f ? 1.f : X; }
    void Update(int Model,float SpeedRatio,float Pedal,bool Backwards,float Dt)
    {
        const FBox Box=Profile(Model);
        const float V=Unit(SpeedRatio);
        const float Gas=Unit(Pedal);
        if (!Gear || Reverse!=Backwards)
        {
            *this={};
            Reverse=Backwards;
            Gear=1;
            while (!Reverse && Gear<Box.Count && V>Box.Limits[Gear-1]) ++Gear;
        }
        Hold-=Dt;
        if (!Reverse && Hold<=0.f)
        {
            // Different thresholds prevent repeated shifts at a constant road speed.
            const bool Up=Gear<Box.Count && V>=Box.Limits[Gear-1];
            const bool Lower=Gear>1 && V<Box.Limits[Gear-2]*.77f;
            if (Up || Lower)
            {
                Down=Lower;
                Gear+=Up ? 1 : -1;
                while (Gear>1 && V<Box.Limits[Gear-2]*.77f) --Gear;
                ShiftFrom=Rev;
                Shift=Box.ShiftSeconds;
                Hold=Down ? .65f : 1.05f;
            }
        }
        if (V<.015f) { Gear=1; Shift=Hold=0.f; }
        const float Phase=Unit(1.f-Shift/Box.ShiftSeconds);
        const float Dip=4.f*Phase*(1.f-Phase);
        Cut=Down ? 0.f : Dip*Dip;
        Blip=Down ? Dip : 0.f;
        const float Contact=Unit(1.f-((Phase-.81f)*(Phase-.81f))/.0361f);
        Impact=Down ? 0.f : .55f*Contact*Contact;
        const float Wheel=Reverse ? .78f*V : V/Box.Limits[Gear-1];
        const float Clutch=Gas*.23f*Unit(1.f-Wheel*1.65f);
        const float Target=Unit(Wheel+Clutch+.04f*Blip);
        // Release torque first, then settle onto the new ratio over the shift.
        const float Blend=Phase*Phase*(3.f-2.f*Phase);
        if (Shift>0.f) Rev=ShiftFrom+(Target-ShiftFrom)*Blend;
        else Rev+=(Target-Rev)*Unit(Dt*(Target>Rev ? 7.f : 5.f));
        Load=Gas*(1.f-.45f*Cut)+.09f*Blip;
        Shift=Shift>Dt ? Shift-Dt : 0.f;
    }
};
