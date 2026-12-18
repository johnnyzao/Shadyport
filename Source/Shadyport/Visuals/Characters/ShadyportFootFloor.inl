// Feet never go through the floor (anatomy rule, 1.2 cm skin contact). Included by ShadyportBodyMesh.cpp after Reach.
// The gait clips push off on the toes and a cross-fade between two opposite strides can sink the ball of the foot:
// the toes bend up at the ball until their tip rests on the floor, and a sunk ball lifts the leg by the difference.
namespace ShadyportFootFloor
{
    struct FLegBones { const TCHAR* Thigh; const TCHAR* Calf; const TCHAR* Foot; const TCHAR* Ball; double Side; };

    struct FNoMemory { FVector Point=FVector::ZeroVector; bool bValid=false; };

    inline void Keep(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,double FloorZ)
    {
        static const FLegBones Sides[2]={{TEXT("thigh_l"),TEXT("calf_l"),TEXT("foot_l"),TEXT("ball_l"),1.},
            {TEXT("thigh_r"),TEXT("calf_r"),TEXT("foot_r"),TEXT("ball_r"),-1.}};
        for (int32 I=0;I<2;++I)
        {
            const FLegBones& Leg=Sides[I];
            const int32 Ankle=Ref.FindBoneIndex(Leg.Foot), Ball=Ref.FindBoneIndex(Leg.Ball);
            if (!Pose.IsValidIndex(Ankle) || !Pose.IsValidIndex(Ball)) continue;
            const FTransform BallRef=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ball);
            // The skin under the ball and the toe tip, 8 cm ahead of the ball on the sole, as in the bind pose.
            const double BallHeight=BallRef.GetLocation().Z;
            const FVector Tip=BallRef.InverseTransformPosition(FVector(BallRef.GetLocation().X,BallRef.GetLocation().Y+8.,0.));
            // The back of the heel, 5.6 cm behind the ankle on the sole.
            const FTransform AnkleRef=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ankle);
            const FVector Heel=AnkleRef.InverseTransformPosition(FVector(AnkleRef.GetLocation().X,AnkleRef.GetLocation().Y-5.6,0.));
            // A sunk ball or heel lifts the whole leg; the sole keeps its orientation.
            const double Sunk=FMath::Max(FloorZ+BallHeight-Pose[Ball].GetLocation().Z,FloorZ+.2-Pose[Ankle].TransformPosition(Heel).Z);
            if (Sunk>.05)
            {
                const FQuat Sole=Pose[Ankle].GetRotation();
                const FVector Knee=Pose[Ref.FindBoneIndex(Leg.Calf)].GetLocation()-
                    .5*(Pose[Ref.FindBoneIndex(Leg.Thigh)].GetLocation()+Pose[Ankle].GetLocation());
                const FLimb Limb{Leg.Thigh,Leg.Calf,Leg.Foot,Leg.Side};
                FNoMemory Memory;
                Reach(Pose,Ref,Limb,Pose[Ankle].GetLocation()+FVector(0.,0.,Sunk),Knee,1.f,0.,0.,Memory,0.);
                TransformBranch(Pose,Ref,Ankle,Sole*Pose[Ankle].GetRotation().Inverse(),Pose[Ankle].GetLocation());
            }
            // Toes bend up at the ball, never past 55 degrees.
            const FVector Pivot=Pose[Ball].GetLocation();
            const FVector Reachout=Pose[Ball].TransformPosition(Tip)-Pivot;
            const double Length=Reachout.Size();
            const double Want=FloorZ+.6-Pivot.Z;
            if (Length<1. || Reachout.Z>=Want) continue;
            const FVector Axis=FVector::CrossProduct(Reachout,FVector::UpVector).GetSafeNormal();
            if (Axis.IsNearlyZero()) continue;
            const double Raise=FMath::Asin(FMath::Clamp(Want/Length,-1.,1.))-FMath::Asin(FMath::Clamp(Reachout.Z/Length,-1.,1.));
            TransformBranch(Pose,Ref,Ball,FQuat(Axis,FMath::Clamp(Raise,0.,FMath::DegreesToRadians(55.))),Pivot);
        }
    }
}
