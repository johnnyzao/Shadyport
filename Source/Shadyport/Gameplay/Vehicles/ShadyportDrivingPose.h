#pragma once
#include "CoreMinimal.h"

// Sport 04. Face and steering rim relative to chassis pivot, ankle targets
// relative to pelvis in the mesh's forward/up axes. All distances in cm.
// The face also drives server hit tests. Passengers retain their own anchors.
namespace ShadyportDrivingPose
{
    // Vertical clearance from the driving anchor to the cushion, in cm.
    inline constexpr double CushionDrop[]={13.5,14.,15.,15.6,14.6,14.1,13.7,11.2,13.,13.,14.6};

    struct FFit
    {
        double X,Y,Z;
        double RimX,RimZ,TubeRadius;
        double FootForward,FootHeight;
    };

    inline constexpr FFit Profiles[]={
        {-26,-34,40,   22,16.5,1.7,   72,-18}, // Studio GT, Bica instruments
        {-22,-33,56,   12,31,1.7,     67,-25}, // Bica
        { 27,-39,93,   64,58,2.,     66,-30}, // Wharf
        { 68,-49,173, 106,140,2.5,  64,-34}, // Thunder
        {-11,-37,83,   25,57,1.9,     68,-27}, // Apex, Regent trim
        {-14,-37,72,   21.5,47,1.9,   70,-23}, // Regent
        {-33,-34,51,   15,16.2,1.7, 72.9,-18.8}, // Garage GT
        {-13,-32,28,  26,-2,2.,    72,2}, // Lambo
        {.5,0,103.1, 45.89,39.01,2.185, 0,-60.0}, // Wind RS
        {.5,0,103.8, 45.89,39.01,2.185, 0,-60.7}, // Spark 600
        {-8,-37,60, 29,33,1.9, 68,-27} // Urus
    };

    constexpr bool IsRider(int32 Model) { return Model==8 || Model==9; }

    constexpr bool HasProfile(int32 Model)
    {
        return Model>=0 && Model<int32(UE_ARRAY_COUNT(Profiles));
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
        constexpr double Cm[]={14.47,14.47,16.91,21.4,16.29,16.29,16.4,16.,37.03,37.03,16.3};
        return Cm[Model];
    }
    constexpr double WheelTilt(int32 Model)
    {
        constexpr double Degrees[]={-23.44,-23.44,-22.02,-18.78,-26.17,-26.17,-11.32,-11.86,0.,0.,-22.};
        return Degrees[Model];
    }
    inline FQuat WheelRotation(int32 Model,double Input)
    {
        const double Tilt=FMath::DegreesToRadians(WheelTilt(Model));
        const FVector Axis(FMath::Cos(Tilt),0,FMath::Sin(Tilt));
        return FQuat(Axis,FMath::DegreesToRadians(-42.*FMath::Clamp(Input,-1.,1.)));
    }
}
