#pragma once
#include "ShadyportDrivingPose.h"

namespace ShadyportPassengerPose
{
    constexpr bool HasSeat(int32 Model,int32 Seat)
    {
        return ShadyportDrivingPose::HasProfile(Model) && !ShadyportDrivingPose::IsRider(Model) && (Seat==1 || (Seat==2 && Model!=7));
    }

    // Give knees clearance behind the front passenger on short wheelbases.
    constexpr double FrontSlide(int32 Model)
    {
        return Model==0 ? 14. : Model==1 ? 12. : Model==6 ? 16. : 0.;
    }

    constexpr ShadyportDrivingPose::FFit Fit(int32 Model,int32 Seat)
    {
        auto Pose=ShadyportDrivingPose::Fit(Model);
        if (Seat==1)
        {
            Pose.Y=-Pose.Y;
            Pose.X+=FrontSlide(Model);
        }
        else if (HasSeat(Model,Seat))
        {
            struct FRear { double X,Y,Z,Forward,Height; };
            constexpr FRear Rear[]={
                {-94,35,42,52,-26}, {-92,36,61,48,-34}, {-122,39,134,54,-24},
                {-16,54,176,51,-42}, {-96,41,88,49,-36}, {-101,41,76,51,-35},
                {-99,34,54,49,-26}, {}, {}, {}, {-97,39,61,49,-36}
            };
            const auto& R=Rear[Model];
            Pose.X=R.X;
            Pose.Y=R.Y;
            Pose.Z=R.Z-ShadyportDrivingPose::TorsoDrop(Model);
            Pose.FootForward=R.Forward;
            Pose.FootHeight=R.Height;
        }
        return Pose;
    }

    // The rear leg angle changes the trouser contact patch. These are
    // independent of the front buckets and of the 1.2 cm test tolerance.
    constexpr double RearTop(int32 Model)
    {
        constexpr double Drop[]={12.35,14.,12.,15.85,14.6,14.1,12.35,0.,0.,0.,14.6};
        return Fit(Model,2).Z+ShadyportDrivingPose::TorsoDrop(Model)-Drop[Model];
    }
    constexpr double DonorPanTop=74.637497;
}
