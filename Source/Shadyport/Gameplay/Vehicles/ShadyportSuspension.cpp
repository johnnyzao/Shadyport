#include "ShadyportCar.h"

void AShadyportCar::ResetSuspension()
{
    WheeliePeak=0.f;
    VerticalSpeed=SuspensionTravel=0;
    RollRate=0;
    PitchRate=HullHold=0;
    BikePitchRate=BikeRollRate=FreeDriveSpeed=0.;
    bBikeLanding=false;
    bAirborne=bSpringsMoving=bSplitSupport=false;
    TumbleMomentum=TumbleVelocity=FVector::ZeroVector;
    TumbleRest=0.;
    RecoveryHold=0.;
    bRecovering=bWaitForRelease=false;
    bTumbling=bOnRoof=false;
    SuspensionTilt=FVector2D::ZeroVector;
    RoadState={};
    Springs.Reset();
    WheelTravel.Reset();
}

void AShadyportCar::AdvanceBikeFlight(double Step,FRotator& Face)
{
    const FRotator Current=GetActorRotation();
    const auto Tune=DriveTune();
    // Rider weight shift and rear wheel torque rotate the chassis. They
    // cannot steer its centre of mass or change its ballistic trajectory.
    const double Response=FMath::Clamp(165./Tune.Wheelbase*FMath::Sqrt(435./Tune.Kilograms()),.7,1.2);
    const double Lift=Driver ? BikePitchInput : 0.;
    const auto Integrate=[&](double Angle,double& Rate,double Torque,double Limit)
    {
        const double Stop=FMath::Max(0.,FMath::Abs(Angle)-Limit*.75);
        Rate+=(Torque*Response-Rate*3.4-FMath::Sign(Angle)*Stop*32.)*Step;
        const double Next=Angle+Rate*Step;
        if (FMath::Abs(Next)>Limit) Rate=0.;
        return FMath::Clamp(Next,-Limit,Limit);
    };
    Face.Pitch=Integrate(Current.Pitch,BikePitchRate,Lift*185.,34.);
    Face.Roll=Integrate(Current.Roll,BikeRollRate,0.,30.);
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
    const auto Tune=DriveTune();
    const bool Bike=IsMotorcycle();
    const double Droop=Bike ? 16. : 12.;
    const double Bump=Bike ? 13. : 10.;
    // Scale spring stiffness sublinearly with sprung load per wheel.
    // The reference car carries 375 kg per corner. A fork has its own rate.
    const auto Chassis=ShadyportRoad::Chassis(FleetVariant);
    const double Front=Count==6 ? .36 : (Bike ? Tune.FrontShare : Chassis.Front);
    const double Reference=Bike ? 230. : 375.;
    FVector Mean=FVector::ZeroVector;
    // Convert the front wheel drop into one damped impulse. Ramp landings
    // already receive the vertical velocity of the whole bike.
    double ForkSpeed=0.;
    if (Bike && (bAirborne || WheeliePhase<=0.f))
    {
        if (!bAirborne && LandingRate>=0. && !bBikeLanding)
            ForkSpeed=180.*FMath::Sqrt(WheeliePeak);
        WheeliePeak=0.f;
    }
    bSpringsMoving=false;
    bFullSupport=true;
    int RearCount[2]={};
    for (int32 I=0;I<Count;++I)
    {
        const FVector H=WheelHub(I);
        auto& S=Springs[I];
        // Match the contact solver: the tyre radius stays vertical when
        // pitching, only its hub rotates with the chassis.
        const double Foot=PivotZ+(Bike && bBikeLanding ?
            Rotation.RotateVector(FVector(H.X,H.Y,H.Z-59.)).Z-(H.Z+14.) :
            Rotation.RotateVector(FVector(H.X,H.Y,-73.)).Z);
        const double Error=(Roads[I].X-Foot)/Up;
        // During touchdown the extended tyre has only four cm of reach.
        // Do not load the opposite spring while that wheel is still hanging.
        const bool Settling=Bike && bBikeLanding;
        const double Reach=Settling ? 4. : Droop;
        const bool Supported=!bAirborne && Error>=-Reach;
        const int Side=H.Y>0 && !Bike ? 1 : 0;
        const int Corner=H.X>0 ? Side : 2+Side+(RearCount[Side]++ ? 2 : 0);
        bFullSupport&=Supported;
        const double Compression=FMath::Clamp(Error-S.Displacement,-8.,8.);
        const double Damping=S.Velocity<0 ? .004 : .0025;
        RoadState.Load[Corner]=Supported ?
            FMath::Clamp(1.+.065*Compression-Damping*S.Velocity,.15,1.8) : 0.;
        const int32 FrontCount=Bike ? 1 : 2;
        const double Share=H.X>0 ? Front/FrontCount : (1.-Front)/FMath::Max(1,Count-FrontCount);
        const double Load=FMath::Clamp(Tune.Kilograms()*Share/Reference,.45,2.5);
        const double Frequency=(Bike ? 16. : 18.)/FMath::Sqrt(FMath::Sqrt(Load));
        const double Rate=Supported ? Roads[I].Y : 0.;
        double Closing=Rate-(LandingRate<0 ? LandingRate : S.PreviousRate);
        if (Settling && Supported && LandingRate>=0. && Step>0.)
        {
            // Recover last step's road gap before the cabin correction. The
            // second contact is driven by pitch, not the spent fall velocity.
            const double PreviousError=WheelTravel[I]+S.Displacement;
            if (PreviousError<-Reach+.001 && Error>-Reach+.001)
            {
                // The other axle acts as pivot while this tyre falls.
                const FVector Span=H-WheelHub(1-I);
                const double RotationDrop=(GetActorQuat().RotateVector(Span).Z-Rotation.RotateVector(Span).Z)/Up;
                Closing=FMath::Max(Closing,FMath::Max(Error-PreviousError,RotationDrop)/Step);
            }
        }
        if (Supported && Closing>0) S.Velocity-=FMath::Min(300.,Closing*(Settling ? .74 : .65));
        if (Supported && ForkSpeed>0.)
        {
            if (I==0) S.Velocity-=FMath::Min(ForkSpeed,FMath::Max(0.,240.+S.Velocity));
            else S.Velocity+=.09*ForkSpeed;
        }
        else if (I==0) ForkSpeed=0.;
        S.PreviousRate=Rate;
        const double Rest=Supported ? 0. : 4.;
        S.Velocity+=((Rest-S.Displacement)*Frequency*Frequency-
            (Bike ? (S.Velocity<0. ? 1.18 : 1.38) : (S.Velocity<0. ? 1.46 : 1.10)*Chassis.Damping)*Frequency*S.Velocity)*Step;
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
        WheelTravel[I]=bAirborne ? 0.f : float(FMath::Clamp(Error,-Reach,Bump));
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
        WheelTravel[I]=float(FMath::Clamp(WheelTravel[I]-Cabin,-Droop,Bump));
    }
}
