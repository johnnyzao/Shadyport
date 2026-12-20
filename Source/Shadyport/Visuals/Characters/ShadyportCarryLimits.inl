// Final pass for the standalone TestZone comparison. Rotations use the driver bind,
// distances and anatomical axes use the visible body (same axes, different lengths).
namespace ShadyportCarryLimits
{
    struct FRig
    {
        TArrayView<FTransform> Pose;
        const FReferenceSkeleton& Ref;
        const FReferenceSkeleton& Skin;
        double Weight;
        bool Reloading;

        FVector Bind(int32 I) const
        {
            const int32 J=Skin.FindBoneIndex(Ref.GetBoneName(I));
            return J>=0 ? FAnimationRuntime::GetComponentSpaceTransformRefPose(Skin,J).GetLocation()
                : FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,I).GetLocation();
        }
        FQuat Frame(int32 I) const
        {
            return Pose[I].GetRotation()*FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,I).GetRotation().Inverse();
        }
        FVector Dir(int32 A,int32 B) const {return (Pose[B].GetLocation()-Pose[A].GetLocation()).GetSafeNormal();}
        void Rotate(int32 Root,const FQuat& Q) const
        {
            TransformBranch(Pose,Ref,Root,FQuat::Slerp(FQuat::Identity,Q,Weight),Pose[Root].GetLocation());
        }
        void Leg(int32 Hip,int32 Knee,int32 Foot,int32 Toe,int32 Pelvis,double Floor,bool Grounded) const
        {
            if (Hip<0 || Knee<0 || Foot<0 || Toe<0) return;
            const FQuat Base=Frame(Pelvis);
            const FVector V=Base.UnrotateVector(Dir(Hip,Knee)), Rest=Bind(Knee)-Bind(Hip);
            const double Flex=FMath::Atan2(V.Y,-V.Z)-FMath::Atan2(Rest.Y,-Rest.Z);
            // Reserve the difference between the drive and street bind axes
            // measured at push-off (5.7 degrees at the hip, 2.7 at the ankle).
            const double Angle=FMath::Clamp(Flex,FMath::DegreesToRadians(-13.),FMath::DegreesToRadians(119.));
            if (Angle!=Flex) Rotate(Hip,FQuat(Base.GetAxisX(),Angle-Flex));
            // Separate the knees at crossover without widening the planted stance.
            const double Out=Bind(Hip).X>0. ? 1. : -1.;
            const double Clearance=Out*((Pose[Knee].GetLocation()-Pose[Pelvis].GetLocation())|Base.GetAxisX());
            const double Spread=FMath::Clamp((9.-Clearance)/44.,0.,.025);
            if (Spread>0.) Rotate(Hip,FQuat(Base.GetAxisY(),-Out*Spread));

            const FQuat Calf=Frame(Knee);
            const FVector F=Calf.UnrotateVector(Dir(Foot,Toe)), R=(Bind(Toe)-Bind(Foot)).GetSafeNormal();
            const double Zero=FMath::Atan2(-R.Z,R.Y);
            const double Pitch=Zero+FMath::Clamp(FMath::Atan2(-F.Z,F.Y)-Zero,FMath::DegreesToRadians(-16.),FMath::DegreesToRadians(49.));
            const double Side=FMath::Asin(R.X)+FMath::Clamp(FMath::Asin(F.X)-FMath::Asin(R.X),FMath::DegreesToRadians(-19.),FMath::DegreesToRadians(19.));
            const FVector Target(FMath::Sin(Side),FMath::Cos(Side)*FMath::Cos(Pitch),-FMath::Cos(Side)*FMath::Sin(Pitch));
            Rotate(Foot,FQuat::FindBetweenNormals(Dir(Foot,Toe),Calf.RotateVector(Target)));
            if (!Grounded) return;

            // Preserve the ankle angles. During push-off, flex the knee instead
            // of running the unconstrained two-bone solver over the limits.
            const FVector Pivot=Pose[Knee].GetLocation(), Ball=Pose[Toe].GetLocation();
            const FQuat FootBasis=Frame(Foot), ToeBasis=Frame(Toe);
            FVector Low=Ball;
            for (double X : {-5.5,5.5})
            {
                const FVector Edge=Ball+FootBasis.RotateVector(FVector(X,3.,-1.6));
                const FVector Tip=Ball+ToeBasis.RotateVector(FVector(X,7.,-1.6));
                if (Edge.Z<Low.Z) Low=Edge;
                if (Tip.Z<Low.Z) Low=Tip;
            }
            const FVector Lever=Low-Pivot;
            const double Span=Lever.Size();
            if (Low.Z<Floor && Span>1.)
            {
                const FVector LiftAxis=FVector::CrossProduct(Lever,FVector::UpVector).GetSafeNormal();
                const double Lift=FMath::Asin(FMath::Clamp((Floor-Pivot.Z)/Span,-1.,1.))-FMath::Asin(Lever.Z/Span);
                if (!LiftAxis.IsNearlyZero()) Rotate(Knee,FQuat(LiftAxis,FMath::Clamp(Lift,0.,.5)));
            }
        }
        void Arm(int32 Upper,int32 Elbow,int32 Hand,int32 Finger,int32 Thumb,const FQuat& Chest,bool Holding,double Aim) const
        {
            if (Upper<0 || Elbow<0 || Hand<0 || Finger<0 || Thumb<0) return;
            const FVector U=Chest.UnrotateVector(Dir(Upper,Elbow));
            if (U.Z<0.)
            {
                const double Excess=FMath::Atan2(-U.Y,-U.Z)-FMath::DegreesToRadians(58.);
                if (Excess>0.) Rotate(Upper,FQuat(Chest.GetAxisX(),Excess));
            }
            // Open the elbow away from the ribs on the circle between shoulder
            // and hand. The grip stays at the same point and keeps its orientation.
            if (Aim>.001)
            {
                const FVector Pivot=Pose[Upper].GetLocation(), Wrist=Pose[Hand].GetLocation();
                const FVector Axis=(Wrist-Pivot).GetSafeNormal();
                const FVector Mid=Pose[Elbow].GetLocation()-Pivot;
                const FVector Pole=FVector::VectorPlaneProject(Mid,Axis);
                const double Sign=Bind(Upper).X>0 ? 1. : -1.;
                const FVector Out=Chest.GetAxisX()*Sign;
                const double Extra=FMath::Clamp(11.-FVector::DotProduct(Mid,Out),0.,15.);
                const double Slope=FVector::DotProduct(FVector::CrossProduct(Axis,Pole),Out);
                if (FMath::Abs(Slope)>1. && Extra>0.)
                {
                    const FQuat Q(Axis,FMath::Clamp(Extra/Slope,-.8,.8)*Aim*Weight);
                    TransformBranch(Pose,Ref,Upper,Q,Pivot);
                    TransformBranch(Pose,Ref,Hand,Q.Inverse(),Wrist);
                }
            }
            // Limit axial shoulder twist without moving the elbow or downstream grip.
            const int32 Clavicle=Ref.GetParentIndex(Upper);
            if (Clavicle>=0)
            {
                FQuat Local=(Frame(Clavicle).Inverse()*Frame(Upper)).GetNormalized();
                Local.EnforceShortestArcWith(FQuat::Identity);
                const FVector Axis=(Bind(Elbow)-Bind(Upper)).GetSafeNormal();
                const double Twist=2.*FMath::Atan2(FVector(Local.X,Local.Y,Local.Z)|Axis,Local.W);
                const double MaxTwist=FMath::DegreesToRadians(68.);
                if (FMath::Abs(Twist)>MaxTwist)
                {
                    const FQuat Correction(Dir(Upper,Elbow),(FMath::Clamp(Twist,-MaxTwist,MaxTwist)-Twist)*Weight);
                    TransformBranch(Pose,Ref,Upper,Correction,Pose[Upper].GetLocation());
                    TransformBranch(Pose,Ref,Elbow,Correction.Inverse(),Pose[Elbow].GetLocation());
                }
            }
            const FVector A=(Bind(Hand)-Bind(Elbow)).GetSafeNormal();
            const FVector Palm=FVector::CrossProduct(A,Bind(Thumb)-Bind(Hand)).GetSafeNormal();
            const FVector Rest=(Bind(Finger)-Bind(Hand)).GetSafeNormal();
            const FVector Normal=Frame(Elbow).RotateVector(Palm);
            const FVector H=Frame(Hand).RotateVector(Rest);
            const double Dev=FMath::Asin(H|Normal)-FMath::Asin(Rest|Palm);
            const double Limit=FMath::DegreesToRadians(19.);
            const double Error=Dev-FMath::Clamp(Dev,-Limit,Limit);
            const FVector Axis=FVector::CrossProduct(H,Normal).GetSafeNormal();
            if (FMath::Abs(Error)>.0001 && !Axis.IsNearlyZero())
            {
                // In the high carry the forearm follows the handle, leaving the
                // barrel upright. On the sights the wrist stays at its IK goal.
                const double Follow=Holding ? 1.-Aim : 0.;
                if (Follow>0.) Rotate(Elbow,FQuat(Axis,Error*Follow));
                Rotate(Hand,FQuat(Axis,-Error));
            }
            // A tap can bring the forearm past flexion during the throw.
            // Rotate the forearm and palm together without adding wrist twist.
            const FVector UpperDir=Dir(Upper,Elbow);
            const FVector LowerDir=Dir(Elbow,Hand);
            const double Bend=FMath::Acos(FMath::Clamp(UpperDir|LowerDir,-1.,1.));
            const double MaxBend=FMath::DegreesToRadians(141.);
            const FVector Hinge=FVector::CrossProduct(LowerDir,UpperDir).GetSafeNormal();
            if (Bend>MaxBend && !Hinge.IsNearlyZero())
                Rotate(Elbow,FQuat(Hinge,Bend-MaxBend));
            // Measure flexion in the palm plane after the elbow correction.
            const FVector Side=FVector::CrossProduct(Palm,A).GetSafeNormal();
            const FQuat Forearm=Frame(Elbow);
            FQuat Rel=(Forearm.Inverse()*Frame(Hand)).GetNormalized();
            const FVector FingerDir=Rel.RotateVector(Rest);
            const double Flex=FMath::Atan2(FingerDir|Side,FingerDir|A)-FMath::Atan2(Rest|Side,Rest|A);
            const double TargetFlex=FMath::Clamp(Flex,FMath::DegreesToRadians(-65.),FMath::DegreesToRadians(71.));
            if (Flex!=TargetFlex)
                Rotate(Hand,FQuat(Forearm.RotateVector(Palm),TargetFlex-Flex));

            // Roll around the current finger direction to keep both measured
            // palm angles fixed. Solve the projected quaternion half-angle.
            Rel=(Forearm.Inverse()*Frame(Hand)).GetNormalized();
            Rel.EnforceShortestArcWith(FQuat::Identity);
            const FVector VectorPart(Rel.X,Rel.Y,Rel.Z);
            const double Projected=VectorPart|A;
            const double Roll=2.*FMath::Atan2(Projected,Rel.W);
            const double MaxRoll=FMath::DegreesToRadians(Reloading && !Holding ? 62. : 89.);
            if (FMath::Abs(Roll)>MaxRoll)
            {
                const double Target=FMath::Tan(.5*FMath::Clamp(Roll,-MaxRoll,MaxRoll));
                const FVector Along=Rel.RotateVector(Rest);
                const double Slope=((Along*Rel.W+FVector::CrossProduct(Along,VectorPart))|A)+Target*(Along|VectorPart);
                const double Delta=FMath::UnwindRadians(2.*FMath::Atan2(Target*Rel.W-Projected,Slope));
                Rotate(Hand,FQuat(Forearm.RotateVector(Along),Delta));
            }
        }
    };

    void Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FReferenceSkeleton& Skin,
        double Weight,double Aim,bool Left,double Floor,bool Grounded=true,bool Reloading=false)
    {
        const int32 Chest=Ref.FindBoneIndex(TEXT("spine_05")),Pelvis=Ref.FindBoneIndex(TEXT("pelvis"));
        const int32 Neck=Ref.FindBoneIndex(TEXT("neck_01")),Head=Ref.FindBoneIndex(TEXT("head"));
        if (Chest<0 || Pelvis<0 || Neck<0 || Head<0 || Pose.Num()!=Ref.GetNum()) return;
        const FRig R{Pose,Ref,Skin,Weight,Reloading};
        const FQuat Basis=R.Frame(Chest);
        // Restore only the missing neck length. The street body's head is
        // approximately 7 cm higher than the driver's, measured from the chest.
        const FVector Up=Basis.GetAxisZ();
        const double Lost=(R.Bind(Head)-R.Bind(Chest)).Z-((Pose[Head].GetLocation()-Pose[Chest].GetLocation())|Up);
        const double Lift=FMath::Clamp(Lost,0.,7.)*Weight;
        TransformBranch(Pose,Ref,Neck,FQuat::Identity,Pose[Neck].GetLocation()+Up*(Lift*.5));
        TransformBranch(Pose,Ref,Head,FQuat::Identity,Pose[Head].GetLocation()+Up*(Lift*.5));
        R.Arm(Ref.FindBoneIndex(TEXT("upperarm_l")),Ref.FindBoneIndex(TEXT("lowerarm_l")),Ref.FindBoneIndex(TEXT("hand_l")),
            Ref.FindBoneIndex(TEXT("middle_01_l")),Ref.FindBoneIndex(TEXT("thumb_01_l")),Basis,Left,Aim);
        R.Arm(Ref.FindBoneIndex(TEXT("upperarm_r")),Ref.FindBoneIndex(TEXT("lowerarm_r")),Ref.FindBoneIndex(TEXT("hand_r")),
            Ref.FindBoneIndex(TEXT("middle_01_r")),Ref.FindBoneIndex(TEXT("thumb_01_r")),Basis,!Left,Aim);
        if (Grounded) ShadyportFootFloor::Keep(Pose,Ref,Floor+1.55*Weight);
        R.Leg(Ref.FindBoneIndex(TEXT("thigh_l")),Ref.FindBoneIndex(TEXT("calf_l")),Ref.FindBoneIndex(TEXT("foot_l")),Ref.FindBoneIndex(TEXT("ball_l")),Pelvis,Floor+.55,Grounded);
        R.Leg(Ref.FindBoneIndex(TEXT("thigh_r")),Ref.FindBoneIndex(TEXT("calf_r")),Ref.FindBoneIndex(TEXT("foot_r")),Ref.FindBoneIndex(TEXT("ball_r")),Pelvis,Floor+.55,Grounded);

    }
}
