#pragma once
#include "CoreMinimal.h"

// Sport 04. Face and steering rim relative to chassis pivot, ankle targets
// relative to pelvis in the mesh's forward/up axes. All distances in cm.
// The face also drives server hit tests. Passengers retain their own anchors.
namespace ShadyportDrivingPose
{
    // Vertical clearance from the driving anchor to the cushion, in cm.
    inline constexpr double CushionDrop[]={0,0,0,0,0,0,0,11.2,13.,13.,14.6,13.1,13.6,13.1,12.75,12.75,12.75,13.6,13.6};

    struct FFit
    {
        double X,Y,Z;
        double RimX,RimZ,TubeRadius;
        double FootForward,FootHeight;
    };

    inline constexpr FFit Profiles[]={
        {},{},{},{},{},{},{}, // Retired IDs
        {-13,-32,28,  26,-2,2.,    72,2}, // Lambo
        {.5,0,103.1, 45.89,39.01,2.185, 0,-60.0}, // Wind RS
        {.5,0,103.8, 45.89,39.01,2.185, 0,-60.7}, // Spark 600
        {-8,-37,60, 29,33,1.9, 68,-27}, // Auroch
        {-12,-35,49.6, 24,24,1.9, 71,-18}, // Tartan
        {-3,-37,46, 34,20,1.9, 68,-27}, // Stern
        {-12,-35,45.8, 27,17,1.9, 71,-18}, // Nightline
        {-15,-34.5,40.45, 24,11.5,1.9, 71,-15}, // Kouki
        {-25,-34.5,39, 13,11.5,1.9, 71,-15}, // Sopra
        {-17,-34.5,37.5, 21,11,1.9, 71,-15}, // Rennard
        {24,-39,74.5, 61,49,1.9, 68,-27}, // Proxity
        {46,-41,85, 84,58,1.9, 68,-27} // Ironhorn
    };

    constexpr bool IsRider(int32 Model) { return Model==8 || Model==9; }

    constexpr bool HasProfile(int32 Model)
    {
        return Model>=7 && Model<int32(UE_ARRAY_COUNT(Profiles));
    }

    // The profiles were measured on a taller torso. The hips stay on the cushion or saddle and the face sits this much lower.
    constexpr double TorsoDrop(int32 Model) { return IsRider(Model) ? 4.24 : 3.96; }

    constexpr FFit Fit(int32 Model)
    {
        FFit Pose=Profiles[Model];
        Pose.Z-=TorsoDrop(Model);
        return Pose;
    }
    // Height of the face anchor above the cushion, in cm.
    constexpr double Cushion(int32 Model) { return CushionDrop[Model]-TorsoDrop(Model); }

    // The top of each rim leans away from the driver. Radius is measured
    // to the centre of the grip tube, before the cabin height adjustment.
    constexpr double Radius(int32 Model)
    {
        constexpr double Cm[]={0,0,0,0,0,0,0,16.,37.03,37.03,16.3,16.3,16.3,16.3,16.3,16.3,16.3,16.3,16.3};
        return Cm[Model];
    }
    constexpr double WheelTilt(int32 Model)
    {
        constexpr double Degrees[]={0,0,0,0,0,0,0,-11.86,0.,0.,-22.,-22.,-22.,-22.,-22.,-22.,-22.,-22.,-22.};
        return Degrees[Model];
    }
    inline FQuat WheelRotation(int32 Model,double Input)
    {
        const double Tilt=FMath::DegreesToRadians(WheelTilt(Model));
        const FVector Axis(FMath::Cos(Tilt),0,FMath::Sin(Tilt));
        return FQuat(Axis,FMath::DegreesToRadians(-42.*FMath::Clamp(Input,-1.,1.)));
    }
}
