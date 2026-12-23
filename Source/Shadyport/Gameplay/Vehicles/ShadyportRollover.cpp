#include "ShadyportCar.h"
#include "ShadyportBody.h"
#include "Engine/World.h"

void AShadyportCar::CheckRollover(TConstArrayView<FVector2D> Roads)
{
    const double Bank=GetActorRotation().Roll;
    // At full droop a tyre below the chassis no longer supports it.
    // Transfer to gravity and the actual contact patch even at a standstill.
    bool Left=false, Right=false;
    for (int32 I=0;I<Roads.Num();++I)
    {
        const FVector H=WheelHub(I);
        const double Foot=GetActorLocation().Z+GetActorQuat().RotateVector(FVector(H.X,H.Y,-73.)).Z;
        if (Roads[I].X<Foot-12.) continue;
        if (H.Y<0.) Left=true;
        else Right=true;
    }
    // At low speed let the contact solver take over as the suspension
    // unloads, before the fitted plane can lift the entire low axle.
    const bool SlowEdge=!bAirborne && FMath::Abs(Speed)<1500.f && FMath::Abs(Bank)>=19.;
    const bool Unsupported=!bAirborne && (SlowEdge || (Left!=Right && FMath::Abs(Bank)>24.));
    const bool Beyond=FMath::Abs(Bank)>32. || FMath::Abs(GetActorRotation().Pitch)>50.;
    const bool Released=bAirborne || Unsupported || Beyond;
    if (!Released && (FMath::Abs(Bank)<21. || FMath::Abs(Speed)<100.)) return;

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
    // d(atan(height difference / track))/dt, from the measured tyre planes.
    // With equal ramp velocities both sides rise together, with zero roll.
    const double Omega=Released ? RollRate :
        Delta/Width*FMath::Square(FMath::Cos(Angle));
    const double Gravity=ShadyportBody::Gravity;
    // Allow for the four centimetres absorbed by suspension extension.
    if (!Released && .5*Radius2*Omega*Omega<Gravity*(Lift+4.)) return;

    bTumbling=true;
    bWaitForRelease=Driver && Gas>0 && Turn!=0 && !Brake;
    bSplitSupport=Unsupported;
    SetRollInertia(Height);
    const FQuat Q=GetActorQuat();
    const FVector Forward=FRotator(0,GetActorRotation().Yaw+Slip,0).Vector();
    TumbleVelocity=Forward*Speed+ContactVelocity;
    // The loaded outside tyre is the instantaneous pivot. A lateral
    // component only comes from the centre's actual height above that pivot.
    if (!Released)
    {
        const double Arm=Height*FMath::Cos(Angle)+Half*FMath::Sin(Angle);
        TumbleVelocity+=Q.GetRightVector().GetSafeNormal2D()*(Omega*Arm);
    }
    TumbleVelocity.Z=VerticalSpeed;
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
    const FVector InitialRollSpin=Released ? FVector(-Omega,-PitchRate,0.) :
        FVector(-Omega,-XRise/FMath::Max(1.,XX),0.);
    TumbleMomentum=Q.RotateVector(TumbleInertia*(InitialRollSpin+Q.UnrotateVector(FVector::UpVector)*(FMath::DegreesToRadians(double(YawKick))+DriveMotion.Spin)));
    ContactVelocity=FVector::ZeroVector;
    DriveMotion.Spin=0;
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

void AShadyportCar::SetRollInertia(double Height)
{
    const FVector E=CollisionExtent();
    TumbleCentre=FVector(0,0,Height-73.);
    TumbleInertia=FVector(E.Y*E.Y+E.Z*E.Z,E.X*E.X+E.Z*E.Z,E.X*E.X+E.Y*E.Y)/3.;
}

#if !UE_BUILD_SHIPPING
void AShadyportCar::DropInvertedForTest(double Slide)
{
    ResetSuspension();
    const auto Tune=DriveTune();
    SetRollInertia(Tune.CentreHeight>0 ? Tune.CentreHeight*100. : FMath::Clamp(CollisionExtent().Z*.8,45.,110.));
    LastRoadPosition=GetActorLocation();
    WheelTravel.Init(-4.f,FleetVariant ? FleetHubs.Num() : 4);
    bTumbling=bAirborne=true;
    bWaitForRelease=true;
    TumbleVelocity.X=Slide;
}
#endif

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
    const FVector Gravity(0,0,IsMotorcycle() ? GetWorld()->GetGravityZ() : -ShadyportBody::Gravity);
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
    double LowestRoad=BIG_NUMBER, HighestRoad=-BIG_NUMBER;
    const auto Probe=[&](const FVector& Offset,EPart Part)
    {
        const FVector Point=To+Offset;
        FHitResult Hit;
        // A corner can only penetrate by its travel over this substep.
        const double Reach=18.+Step*(FMath::Abs(TumbleVelocity.Z)+Angular(Q,TumbleMomentum).Size()*Offset.Size());
        if (!GetWorld()->LineTraceSingleByChannel(Hit,Point+FVector(0,0,Reach),
            Point-FVector(0,0,5000),ECC_WorldStatic,Query) || Hit.bStartPenetrating || Hit.ImpactNormal.Z<.9 ||
            Hit.ImpactPoint.Z<-1. || Cast<APawn>(Hit.GetActor()) || Cast<AShadyportCar>(Hit.GetActor())) return;
        const double Level=Hit.ImpactPoint.Z-Offset.Z+(Part==EPart::Wheel ? 0. : 2.);
        LowestRoad=FMath::Min(LowestRoad,Hit.ImpactPoint.Z);
        HighestRoad=FMath::Max(HighestRoad,Hit.ImpactPoint.Z);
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
        // A ridge can pass between every corner of a door or roof. Sweep
        // the actual oriented section down over the small contact interval.
        // Keep the corner contacts for flat, distributed support.
        if (Up.Z<.8)
        {
            const FVector Offset=Q.RotateVector(B.Centre);
            const double Reach=18.+Step*(FMath::Abs(TumbleVelocity.Z)+
                Angular(Q,TumbleMomentum).Size()*(Offset.Size()+B.Extent.Size()));
            const FVector SweepTop=To+Offset+FVector(0,0,Reach);
            FHitResult Patch;
            if (GetWorld()->SweepSingleByChannel(Patch,SweepTop,To+Offset-FVector(0,0,2.),Q,
                ECC_WorldStatic,FCollisionShape::MakeBox(B.Extent),Query) &&
                !Patch.bStartPenetrating && Patch.ImpactNormal.Z>.9 && Patch.ImpactPoint.Z>=-1. &&
                !Cast<APawn>(Patch.GetActor()) && !Cast<AShadyportCar>(Patch.GetActor()))
            {
                const double Level=Patch.Location.Z-Offset.Z+2.;
                if (Level>Floor+.1)
                {
                    Floor=Level;
                    const FVector Arm=Patch.ImpactPoint-Patch.Location+Offset-Q.RotateVector(TumbleCentre);
                    Supports.Add(FSupport{Arm,Patch.ImpactNormal,Level,Door ? EPart::Door : Roof ? EPart::Roof : EPart::Body});
                }
            }
        }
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
    // Tall vehicles can still balance on a sill at 30 degrees. Keep the
    // driver's leverage until the load has passed onto the tyres.
    if (bRecovering && (!Driver || Gas<=0 || Turn*RecoveryHold<=0 || Brake || Up.Z>.82))
        bRecovering=false;
    if (!bAirborne)
    {
        To.Z=Floor;
        // When the chassis bridges a sharp edge the effective contact plane
        // slopes towards the unsupported side. Resolve sliding on that plane
        // until the upper contact clears the lip or the car tips over.
        const bool Bridging=bSplitSupport && Up.Z>.5 && FMath::Abs(Up.Y)>.27 &&
            HighestRoad-LowestRoad>12. && TumbleVelocity.Size2D()<1500.;
        if (bSplitSupport && Up.Z>.5)
        {
            const FVector Along=Q.GetForwardVector().GetSafeNormal2D();
            const FVector Across=FVector::UpVector^Along;
            if (Bridging) TumbleVelocity+=Across*(Gravity.Z*Up.Y*Up.Z*Step);
            // Sliding sideways does not release the longitudinal brakes.
            if (Brake)
            {
                const double Longitudinal=TumbleVelocity.Dot(Along);
                const double Limit=-Gravity.Z*.72*Step;
                TumbleVelocity-=Along*FMath::Clamp(Longitudinal,-Limit,Limit);
            }
        }
        // Solve normal and tangential impulses at the actual lever arms.
        // Revisit simultaneous contacts to share load across the axle or roof.
        double PanelLoad=0.;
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
            FVector Slide=FVector::VectorPlaneProject(PointVelocity(),C.Normal);
            // A rolling tyre does not have the chassis's full forward speed
            // relative to the road. Only the locked tyre skids longitudinally.
            if (Tyre && !Brake)
            {
                const FVector Rolling=FVector::VectorPlaneProject(Q.GetForwardVector(),C.Normal).GetSafeNormal();
                Slide-=Rolling*Slide.Dot(Rolling);
            }
            const FVector Tangent=Slide.GetSafeNormal();
            // A sliding sidewall must not suddenly regain full tread grip
            // as the last corner clears the lip. That impulse trips the car.
            const double Tread=FMath::SmoothStep(.45,.95,Up.Z);
            if (!Tyre) PanelLoad+=J;
            const double Mu=bSplitSupport && Up.Z>.5 && FMath::Abs(Up.Y)>.18 ? .07 :
                Tyre ? FMath::Lerp(.30,.85,Tread) : C.Part==EPart::Door ? .55 : .48;
            const FVector Friction=-Tangent*FMath::Min(Mu*J,Slide.Size()/InverseMass(Tangent));
            TumbleVelocity+=Friction;
            TumbleMomentum+=C.Arm^Friction;
#if !UE_BUILD_SHIPPING
            if (Closing>30.) RollContactsForTest|=uint8(C.Part);
#endif
        }
        // Sustained scraping acts across the loaded panels. Cap the load
        // at one weight per step so a hard corner impact cannot multiply
        // this distributed resistance or introduce extra angular impulse.
        if (PanelLoad>0. && Up.Z<.65)
        {
            const double Horizontal=TumbleVelocity.Size2D();
            const double Scrub=FMath::SmoothStep(100.,900.,Horizontal)*
                (1.-FMath::SmoothStep(.25,.65,Up.Z));
            const double Loss=.34*Scrub*FMath::Min(PanelLoad,-Gravity.Z*Step);
            TumbleVelocity-=TumbleVelocity.GetSafeNormal2D()*FMath::Min(Loss,Horizontal);
        }
        // Dissipate low-speed rocking through the finite contact patch.
        // This only acts under support and fades out before a fast impact.
        const double Patch=FMath::Clamp(1.-TumbleVelocity.Size()/150.,0.,1.);
        // The dampers dissipate rotation while the tyres still bear load.
        // Once both sides are within suspension travel, damp the residual
        // oscillation even at high road speed. Never stabilise a single edge.
        bool LeftLoaded=false,RightLoaded=false;
        if (Up.Z>.98)
        for (const FSupport& C:Supports)
        {
            if (C.Part!=EPart::Wheel || Floor-C.Floor>5.) continue;
            if (C.Arm.Dot(Q.GetRightVector())<0.) LeftLoaded=true;
            else RightLoaded=true;
        }
        const double SuspensionDamping=LeftLoaded && RightLoaded ? 12. :
            Bridging ? 14. : (bSplitSupport && Up.Z>.5 ? 6. : 0.);
        TumbleMomentum*=FMath::Exp(-(4.*Patch+SuspensionDamping)*Step);
        if (bRecovering)
        {
            // Ground-assisted roll about the longitudinal axis. Leave the
            // landing to gravity and the same contact impulses as a crash.
            const FVector Axis=Q.GetForwardVector();
            const double Rate=Angular(Q,TumbleMomentum).Dot(Axis);
            // Positive right-hand spin about +X rolls towards -Y at the ground.
            // Dissipate sliding speed only while supported, preserving vertical impulses.
            const double Drag=FMath::Exp(-1.25*Step);
            TumbleVelocity.X*=Drag;
            TumbleVelocity.Y*=Drag;
            const double Target=-Turn*1.60;
            // Assist only until gravity takes over. Never brake a faster fall.
            const double Accel=-Turn*FMath::Clamp((Rate-Target)*Turn*52.,0.,36.);
            TumbleMomentum+=Axis*(TumbleInertia.X*Accel*Step);
        }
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
    // Hand a rolling landing back to the tyres only after both sides
    // are down. Preserve forward and lateral velocity across the change.
    if (Grounded && !bRecovering && Up.Z>.999 && FMath::Abs(TumbleVelocity.Z)<35.
        && Angular(Q,TumbleMomentum).Size()<.45 && TumbleVelocity.Size2D()>(Driver ? 18. : 150.))
    {
        bool Left=false,Right=false;
        for (const FSupport& C:Supports)
        {
            if (C.Part!=EPart::Wheel || Floor-C.Floor>5.) continue;
            if (C.Arm.Dot(Q.GetRightVector())<0.) Left=true;
            else Right=true;
        }
        if (Left && Right)
        {
            const FVector Along=Q.GetForwardVector().GetSafeNormal2D();
            Speed=TumbleVelocity.Dot(Along);
            ContactVelocity=FVector(TumbleVelocity.X,TumbleVelocity.Y,0.)-Along*Speed;
            ResetSuspension();
            ForceNetUpdate();
            return;
        }
    }
    const bool Quiet=Grounded && !bRecovering && (!bSplitSupport || Up.Z<.5 || FMath::Abs(Up.Y)<.08) &&
        TumbleVelocity.Size()<18. && Angular(Q,TumbleMomentum).Size()<.18;
    TumbleRest=Quiet ? TumbleRest+Step : 0.;
    if (TumbleRest>(Up.Z<.5 ? .075 : .18))
    {
        ResetSuspension();
        bOnRoof=Up.Z<.5;
        // Steering through the crash is not a request to flip the car.
        bWaitForRelease=bOnRoof && Driver && Gas>0 && Turn!=0 && !Brake;
        Speed=Slip=YawKick=0;
        ForceNetUpdate();
    }
}
