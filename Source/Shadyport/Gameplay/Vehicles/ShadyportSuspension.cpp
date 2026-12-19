#include "ShadyportCar.h"

void AShadyportCar::ResetSuspension()
{
    VerticalSpeed=SuspensionTravel=0;
    EdgeRollRate=0;
    bAirborne=bSpringsMoving=bSplitSupport=false;
    TumbleMomentum=TumbleVelocity=FVector::ZeroVector;
    TumbleRest=0.;
    bTumbling=bOnRoof=false;
    SuspensionTilt=FVector2D::ZeroVector;
    Springs.Reset();
    WheelTravel.Reset();
}

// Roads keeps the hub index even when a ray misses. X is surface height
// in world cm, Y is the surface's vertical speed along the vehicle path.
void AShadyportCar::AdvanceSuspension(float Step,const FRotator& Pose,double PivotZ,
    TConstArrayView<FVector2D> Roads,double LandingRate)
{
    const int32 Count=Roads.Num();
    if (!Count) { ResetSuspension(); return; }
    if (Springs.Num()!=Count)
    {
        Springs.Reset();
        Springs.SetNum(Count);
        WheelTravel.SetNumZeroed(Count);
    }
    const FQuat Rotation=Pose.Quaternion();
    const double Up=FMath::Max(.5,Rotation.GetUpVector().Z);
    FVector Mean=FVector::ZeroVector;
    bSpringsMoving=false;
    for (int32 I=0;I<Count;++I)
    {
        const FVector H=WheelHub(I);
        auto& S=Springs[I];
        const double Foot=PivotZ+Rotation.RotateVector(FVector(H.X,H.Y,-73.)).Z;
        const double Error=(Roads[I].X-Foot)/Up;
        const bool Supported=!bAirborne && Error>=-12.;
        const double Rate=Supported ? Roads[I].Y : 0.;
        const double Closing=Rate-(LandingRate<0 ? LandingRate : S.PreviousRate);
        if (Supported && Closing>0) S.Velocity-=FMath::Min(300.,Closing*.65);
        S.PreviousRate=Rate;
        const double Rest=Supported ? 0. : 4.;
        S.Velocity+=((Rest-S.Displacement)*324.-22.*S.Velocity)*Step;
        S.Displacement+=S.Velocity*Step;
        if (S.Displacement<-8. || S.Displacement>4.)
        {
            S.Displacement=FMath::Clamp(S.Displacement,-8.,4.);
            S.Velocity=0;
        }
        if (FMath::Abs(S.Displacement-Rest)<.01 && FMath::Abs(S.Velocity)<.1)
        {
            S.Displacement=Rest;
            S.Velocity=0;
        }
        else bSpringsMoving=true;
        Mean+=FVector(H.X,H.Y,S.Displacement);
        WheelTravel[I]=bAirborne ? 0.f : float(FMath::Clamp(Error,-12.,10.));
    }
    Mean/=Count;
    // Project the independent spring responses onto the rigid cabin.
    // Inline motorcycles have no lateral spring lever arm.
    double XX=0,YY=0,XZ=0,YZ=0;
    for (int32 I=0;I<Count;++I)
    {
        const FVector D=WheelHub(I)-Mean;
        const double Z=Springs[I].Displacement-Mean.Z;
        XX+=D.X*D.X; YY+=D.Y*D.Y;
        XZ+=D.X*Z; YZ+=D.Y*Z;
    }
    const double Pitch=XX>1. ? XZ/XX : 0.;
    const double Bank=!IsMotorcycle() && YY>1. ? YZ/YY : 0.;
    SuspensionTravel=float(Mean.Z-Pitch*Mean.X-Bank*Mean.Y);
    SuspensionTilt=FVector2D(FMath::RadiansToDegrees(FMath::Atan(Pitch)),
        -FMath::RadiansToDegrees(FMath::Atan(Bank)));
    for (int32 I=0;I<Count;++I)
    {
        const FVector H=WheelHub(I);
        const double Cabin=SuspensionTravel+Pitch*H.X+Bank*H.Y;
        WheelTravel[I]=float(FMath::Clamp(WheelTravel[I]-Cabin,-12.,10.));
    }
}
