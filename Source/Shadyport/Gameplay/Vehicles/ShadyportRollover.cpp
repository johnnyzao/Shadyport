#include "ShadyportCar.h"
#include "Engine/World.h"

void AShadyportCar::CheckRollover(TConstArrayView<FVector2D> Roads)
{
    const double Bank=GetActorRotation().Roll;
    const bool Released=bAirborne;
    if ((!Released && FMath::Abs(Bank)<21.) || FMath::Abs(Speed)<100.) return;

    // Measure both sides, including the middle axle. A missing probe is
    // not evidence of a ramp and must never generate a launch impulse.
    double Rise[2]={}, Track[2]={};
    int32 Count[2]={};
    for (int32 I=0;I<Roads.Num();++I)
    {
        if (!Released && Roads[I].X<-1.) return;
        const double Y=WheelHub(I).Y;
        const int32 Side=Y>0 ? 1 : 0;
        Rise[Side]+=Roads[I].Y;
        Track[Side]+=Y;
        ++Count[Side];
    }
    if (!Count[0] || !Count[1]) return;
    const double Width=Track[1]/Count[1]-Track[0]/Count[0];
    const double Delta=Rise[0]/Count[0]-Rise[1]/Count[1];
    if (Width<60. || (!Released && Delta*Bank<=0.)) return;

    // Compare rotational energy per unit mass with the work required
    // to lift the centre of mass over the outside tyre contact line.
    const double Half=Width*.5;
    const auto Tune=DriveTune();
    const double Height=Tune.CentreHeight>0 ? Tune.CentreHeight*100. :
        FMath::Clamp(CollisionExtent().Z*.8,45.,110.);
    const double Angle=FMath::DegreesToRadians(FMath::Abs(Bank));
    const double Radius2=Half*Half+Height*Height;
    const double Lift=FMath::Sqrt(Radius2)-Half*FMath::Sin(Angle)-Height*FMath::Cos(Angle);
    const double Omega=Released ? FMath::DegreesToRadians(EdgeRollRate) : Delta/Width;
    const double Gravity=FMath::Abs(GetWorld()->GetGravityZ());
    // Allow for the four centimetres absorbed by suspension extension.
    if (!Released && .5*Radius2*Omega*Omega<Gravity*(Lift+4.)) return;

    bTumbling=true;
    const FVector E=CollisionExtent();
    TumbleCentre=FVector(0,0,Height-73.);
    // Principal moments per kg for a box with the fleet dimensions (cm^2).
    TumbleInertia=FVector(E.Y*E.Y+E.Z*E.Z,E.X*E.X+E.Z*E.Z,E.X*E.X+E.Y*E.Y)/3.;
    const FQuat Q=GetActorQuat();
    const FVector Forward=FRotator(0,GetActorRotation().Yaw+Slip,0).Vector();
    TumbleVelocity=Forward*Speed+ContactVelocity;
    if (!Released) TumbleVelocity+=(FVector::UpVector^Forward)*FMath::Clamp(Omega*Height*1.6,-550.,550.);
    TumbleVelocity.Z=Released ? VerticalSpeed : FMath::Abs(Delta)*.55;
    // Front/rear differences in ramp velocity tilt the nose. Preserve yaw from a hit.
    double XX=0.,XRise=0.,MeanX=0.,MeanRise=0.;
    for (int32 I=0;I<Roads.Num();++I)
    {
        MeanX+=WheelHub(I).X/Roads.Num();
        MeanRise+=Roads[I].Y/Roads.Num();
    }
    for (int32 I=0;I<Roads.Num();++I)
    {
        const double X=WheelHub(I).X-MeanX;
        XX+=X*X;
        XRise+=X*(Roads[I].Y-MeanRise);
    }
    const FVector InitialRollSpin=Released ? FVector(-Omega,0.,0.) :
        FVector(-FMath::Clamp(Omega*1.65,-5.5,5.5),-XRise/FMath::Max(1.,XX),0.);
    TumbleMomentum=Q.RotateVector(TumbleInertia*(InitialRollSpin+Q.UnrotateVector(FVector::UpVector)*FMath::DegreesToRadians(double(YawKick))));
    ContactVelocity=FVector::ZeroVector;
    YawKick=Slip=0;
    TumbleRest=0.;
#if !UE_BUILD_SHIPPING
    RollContactsForTest=0;
#endif
    Rack=0;
    SuspensionTravel=0;
    SuspensionTilt=FVector2D::ZeroVector;
    Springs.Reset();
    WheelTravel.Init(-4.f,Roads.Num());
    ForceNetUpdate();
}

void AShadyportCar::AdvanceRollover(float Step)
{
    const FVector From=GetActorLocation();
    const FQuat Start=GetActorQuat();
    const auto Angular=[&](const FQuat& Q,const FVector& Momentum)
    {
        return Q.RotateVector(Q.UnrotateVector(Momentum)/TumbleInertia);
    };
    const auto Rotate=[&](const FVector& W,double Dt)
    {
        const double Rate=W.Size();
        return Rate>1.e-9 ? (FQuat(W/Rate,Rate*Dt)*Start).GetNormalized() : Start;
    };
    // Midpoint integration. The angular velocity can precess even as world
    // angular momentum stays fixed between contacts.
    const FQuat Mid=Rotate(Angular(Start,TumbleMomentum),Step*.5);
    const FQuat Q=Rotate(Angular(Mid,TumbleMomentum),Step);
    const FVector Up=Q.UnrotateVector(FVector::UpVector);
    const FVector Gravity(0,0,GetWorld()->GetGravityZ());
    FVector To=From+Start.RotateVector(TumbleCentre)-Q.RotateVector(TumbleCentre)
        +(TumbleVelocity+Gravity*(.5*Step))*Step;
    TumbleVelocity+=Gravity*Step;
    if (To.X>15600. && From.X<=15600.)
    {
        To.X=15600.;
        TumbleVelocity.X=FMath::Min(0.,TumbleVelocity.X);
    }

    enum class EPart : uint8 { Wheel=1, Door=2, Roof=4, Body=8 };
    struct FSupport { FVector Arm,Normal; double Floor; EPart Part; };
    TArray<FSupport,TInlineAllocator<48>> Supports;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(Rollover),false,this);
    double Floor=-BIG_NUMBER;
    const auto Probe=[&](const FVector& Offset,EPart Part)
    {
        const FVector Point=To+Offset;
        FHitResult Hit;
        if (!GetWorld()->LineTraceSingleByChannel(Hit,Point+FVector(0,0,120),
            Point-FVector(0,0,5000),ECC_WorldStatic,Query) || Hit.ImpactNormal.Z<.9 ||
            Hit.ImpactPoint.Z<-1. || Cast<APawn>(Hit.GetActor()) || Cast<AShadyportCar>(Hit.GetActor())) return;
        const double Level=Hit.ImpactPoint.Z-Offset.Z+(Part==EPart::Wheel ? 0. : 2.);
        Floor=FMath::Max(Floor,Level);
        Supports.Add(FSupport{Offset-Q.RotateVector(TumbleCentre),Hit.ImpactNormal,Level,Part});
    };
    const auto Boxes=CollisionShapes(FleetVariant);
    double Top=-BIG_NUMBER;
    for (const auto& B:Boxes) Top=FMath::Max(Top,B.Centre.Z+B.Extent.Z);
    for (const auto& B:Boxes)
    {
        const bool Roof=Up.Z<0 && B.Centre.Z+B.Extent.Z>=Top-5.;
        const bool Door=FMath::Abs(Up.Y)>.6 && FMath::Abs(B.Centre.X)<CollisionExtent().X*.6;
        for (double X : {-B.Extent.X,B.Extent.X})
        for (double Y : {-B.Extent.Y,B.Extent.Y})
            Probe(Q.RotateVector(B.Centre+FVector(X,Y,Up.Z>0 ? -B.Extent.Z : B.Extent.Z)),
                Door ? EPart::Door : Roof ? EPart::Roof : EPart::Body);
    }
    // Tyre tread follows the wheel plane, not the vertical of the world.
    const FVector Radial=FVector(Up.X,0,Up.Z).GetSafeNormal();
    for (int32 I=0;I<WheelTravel.Num();++I)
    {
        const FVector Hub=WheelHub(I);
        const double Radius=FMath::Max(15.,Hub.Z+14.-(TyreSink.IsValidIndex(I) ? TyreSink[I] : 0.f));
        Probe(Q.RotateVector(FVector(Hub.X,Hub.Y,Radius-73.)-Radius*Radial),EPart::Wheel);
    }
    if (Supports.IsEmpty())
    {
        // Keep the last safe transform if the vehicle leaves the playable surface.
        ResetSuspension();
        bOnRoof=GetActorUpVector().Z<.5;
        Speed=Slip=YawKick=0;
        ForceNetUpdate();
        return;
    }
    bAirborne=To.Z>Floor+.1;
    if (!bAirborne)
    {
        To.Z=Floor;
        // Solve normal and tangential impulses at the actual lever arms.
        // Revisit simultaneous contacts to share load across the axle or roof.
        for (int32 Pass=0;Pass<5;++Pass)
        for (const FSupport& C:Supports)
        {
            if (Floor-C.Floor>1.5) continue;
            const auto PointVelocity=[&](){ return TumbleVelocity+(Angular(Q,TumbleMomentum)^C.Arm); };
            const auto InverseMass=[&](const FVector& Axis)
            {
                const FVector Lever=C.Arm^Axis;
                return 1.+Lever.Dot(Angular(Q,Lever));
            };
            const double Closing=-PointVelocity().Dot(C.Normal);
            if (Closing<=0.) continue;
            const bool Tyre=C.Part==EPart::Wheel;
            const double Bounce=Tyre ? .24 : C.Part==EPart::Roof ? .06 : .11;
            const double J=Closing*(1.+(Pass==0 && Closing>140. ? Bounce : 0.))/InverseMass(C.Normal);
            TumbleVelocity+=J*C.Normal;
            TumbleMomentum+=J*(C.Arm^C.Normal);
            const FVector Slide=FVector::VectorPlaneProject(PointVelocity(),C.Normal);
            const FVector Tangent=Slide.GetSafeNormal();
            const double Mu=Tyre ? .85 : C.Part==EPart::Door ? .55 : .48;
            const FVector Friction=-Tangent*FMath::Min(Mu*J,Slide.Size()/InverseMass(Tangent));
            TumbleVelocity+=Friction;
            TumbleMomentum+=C.Arm^Friction;
#if !UE_BUILD_SHIPPING
            if (Closing>30.) RollContactsForTest|=uint8(C.Part);
#endif
        }
        // Dissipate low-speed rocking through the finite contact patch.
        // This only acts under support and fades out before a fast impact.
        const double Patch=FMath::Clamp(1.-TumbleVelocity.Size()/150.,0.,1.);
        TumbleMomentum*=FMath::Exp(-4.*Patch*Step);
    }
    FRotator Pose=Q.Rotator();
    const double Z=To.Z;
    Speed=TumbleVelocity.Size2D();
    const FVector Direction=TumbleVelocity.GetSafeNormal2D();
    const FVector Swept=SweepDrive(FVector(From.X,From.Y,FMath::Max(From.Z,Z)),To,Pose,Direction,Step);
    // A lateral obstruction interrupts free flight even if no tyre or
    // body corner has yet reached the road. It cannot support rest alone.
    const bool Grounded=!bAirborne;
    if (FVector::DistSquared2D(Swept,To)>1.e-12)
    {
        bAirborne=false;
#if !UE_BUILD_SHIPPING
        RollContactsForTest|=16;
#endif
        const FVector Response=Direction*Speed+ContactVelocity;
        TumbleVelocity.X=Response.X;
        TumbleVelocity.Y=Response.Y;
        ContactVelocity=FVector::ZeroVector;
    }
    To=FVector(Swept.X,Swept.Y,Z);
    SetActorLocationAndRotation(To,Q);
    VerticalSpeed=TumbleVelocity.Z;
    const bool Quiet=Grounded && TumbleVelocity.Size()<18. && Angular(Q,TumbleMomentum).Size()<.18;
    TumbleRest=Quiet ? TumbleRest+Step : 0.;
    if (TumbleRest>.18)
    {
        ResetSuspension();
        bOnRoof=Up.Z<.5;
        Speed=Slip=YawKick=0;
        ForceNetUpdate();
    }
}
