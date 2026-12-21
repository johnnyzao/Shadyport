#include "ShadyportBodyMesh.h"
#include "ShadyportCashCadence.h"
#include "ShadyportSupportGrip.h"
#include "Components/StaticMeshComponent.h"
#include "ShadyportSoles.h"
#include "ShadyportGesture10.inl"
#include "AnimationRuntime.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/Skeleton.h"
#include "ShadyportCharacter.h"
#include "ShadyportReloadView.h"
#include "Components/StaticMeshComponent.h"
#include "ShadyportShipyard.h"
#include "ShadyportCar.h"
#include "ShadyportPassengerPose.h"
#include "ShadyportBlockShop.h"
#include "ShadyportImpactRules.h"
#include "ShadyportRiseClip.h"
#include "ShadyportSnortClip.h"
#include "ShadyportMedkit.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"

namespace
{
    namespace Capture
    {
        #include "ShadyportMotionData.inl"

        // BVH axes converted to mesh space, tenths of cm and tenths of degrees.
        struct FTrack
        {
            double Hip, Sway, Pitch, Twist, ShoulderDelta;
            struct FLeg
            {
                FVector Foot;
                double ToePitch;
                FVector Knee;
                double Reach;
            } Legs[2];
        };

        template<int N>
        FTrack Read(const int16 (&Clip)[N][21],double Phase)
        {
            const double Frame=FMath::Clamp(Phase,0.,1.)*(N-1);
            const int32 A=FMath::Min(N-2,FMath::FloorToInt(Frame));
            const auto V=[&](int I){return FMath::Lerp(double(Clip[A][I]),double(Clip[A+1][I]),Frame-A)*.1;};
            const auto Leg=[&](int I)
            {
                return FTrack::FLeg{{V(I),V(I+1),V(I+2)},V(I+3),{V(I+4),V(I+5),V(I+6)},V(I+7)};
            };
            return {V(0),V(1),V(2),V(3),V(4),{Leg(5),Leg(13)}};
        }
    }

    struct FLimb
    {
        FName Upper, Lower, End;
        double Side;
    };

    const FLimb Legs[]={
        {TEXT("thigh_l"),TEXT("calf_l"),TEXT("foot_l"),1.},
        {TEXT("thigh_r"),TEXT("calf_r"),TEXT("foot_r"),-1.}
    };
    const FLimb Arms[]={
        {TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l"),1.},
        {TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),-1.}
    };

    // Weapon held low in the right hand, posed in Clay Graph on the Humanoit body (output/anim-clay).
    // The forearm leaves the pistol grip below the bore and on the inner side of the stock, as when
    // shooting, so the stock stays outside the forearm; the muzzle points down across the right shin.
    // Weapon is the mesh rotation in component space, Hand the wrist beside the pelvis, Bend the elbow.
    struct FCarry { FRotator Weapon; FVector Hand; FVector Bend; };
    const FCarry Carry{{-86.,90.,0.},{-31.5,4.7,2.3},{.155,-.965,-.212}};
    // Peak arm swing at full stride, in degrees about the shoulder.
    constexpr double CarrySwingDegrees=20.;

    // Right fingers closed round the pistol grip, the index along the frame: rotation of each finger
    // bone relative to hand_r, in component space.
    struct FGripFinger { const TCHAR* Bone; FQuat Rotation; };
    const FGripFinger GripFingers[]={
        {TEXT("index_01_r"),FQuat(-0.01763,-0.02686,-0.20833,0.97753)},
        {TEXT("index_02_r"),FQuat(-0.02017,0.03403,-0.54427,0.83798)},
        {TEXT("index_03_r"),FQuat(0.03222,-0.07491,0.75168,-0.65447)},
        {TEXT("middle_01_r"),FQuat(0.00275,-0.18432,0.73374,-0.65395)},
        {TEXT("middle_02_r"),FQuat(0.09251,-0.28011,0.95304,0.06847)},
        {TEXT("middle_03_r"),FQuat(0.13574,-0.28147,0.82209,0.47594)},
        {TEXT("ring_01_r"),FQuat(0.10443,0.14229,-0.68350,0.70829)},
        {TEXT("ring_02_r"),FQuat(-0.04192,-0.30705,0.94808,-0.07150)},
        {TEXT("ring_03_r"),FQuat(0.01275,-0.34969,0.88813,0.29796)},
        {TEXT("pinky_01_r"),FQuat(0.21308,0.09926,-0.67709,0.69735)},
        {TEXT("pinky_02_r"),FQuat(-0.14186,-0.31931,0.93548,-0.05279)},
        {TEXT("pinky_03_r"),FQuat(-0.07898,-0.38237,0.87820,0.27625)},
        {TEXT("thumb_01_r"),FQuat(-0.53253,0.30192,-0.09124,0.78545)},
        {TEXT("thumb_02_r"),FQuat(-0.57594,0.01732,-0.55622,0.59884)},
        {TEXT("thumb_03_r"),FQuat(0.45867,0.17360,0.80629,-0.33074)}};

    void TransformBranch(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,int32 Root,
        const FQuat& Rotation,const FVector& Target)
    {
        const FVector Origin=Pose[Root].GetLocation();
        for (int32 Bone=Root;Bone<Pose.Num();++Bone)
        {
            if (Bone!=Root && !Ref.BoneIsChildOf(Bone,Root)) continue;
            auto& Transform=Pose[Bone];
            Transform.SetLocation(Target+Rotation.RotateVector(Transform.GetLocation()-Origin));
            Transform.SetRotation((Rotation*Transform.GetRotation()).GetNormalized());
        }
    }

    // Desportiva 04. In mesh space +Y faces the road and +X is the driver's left.
    // Recline before aligning the face with the replicated seat anchor.
    void ReclineDriver(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref)
    {
        static const FName Chain[]={TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_03"),
            TEXT("neck_01"),TEXT("neck_02")};
        constexpr double Degrees[]={4.,4.,4.,-6.6,-5.4};
        int32 Bones[UE_ARRAY_COUNT(Chain)];
        for (int32 I=0;I<UE_ARRAY_COUNT(Chain);++I)
        {
            Bones[I]=Ref.FindBoneIndex(Chain[I]);
            if (!Pose.IsValidIndex(Bones[I])) return;
        }
        for (int32 I=0;I<UE_ARRAY_COUNT(Chain);++I)
            TransformBranch(Pose,Ref,Bones[I],FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Degrees[I])),
                Pose[Bones[I]].GetLocation());
    }

    // Preserve the toe curls while orienting the shoe.
    void OrientDriverShoe(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,
        const FLimb& Limb,FName TipName,FVector Direction)
    {
        const int32 Joint=Ref.FindBoneIndex(Limb.End), Tip=Ref.FindBoneIndex(TipName), Lower=Ref.FindBoneIndex(Limb.Lower);
        if (!Pose.IsValidIndex(Joint) || !Pose.IsValidIndex(Tip) || !Pose.IsValidIndex(Lower)) return;
        const FVector Origin=Pose[Joint].GetLocation();
        const FVector Current=(Pose[Tip].GetLocation()-Origin).GetSafeNormal();
        const FVector Axis=(Origin-Pose[Lower].GetLocation()).GetSafeNormal();
        Direction.Normalize();
        if (Axis.IsNearlyZero() || Current.IsNearlyZero()) return;
        const double Angle=FMath::Acos(FVector::DotProduct(Axis,Direction));
        // The reference shoe points 68.5 degrees away from the shin.

        const double Limit=FMath::Clamp(Angle,FMath::DegreesToRadians(48.5),
            FMath::DegreesToRadians(118.5));
        if (Angle!=Limit)
        {
            const FVector Normal=FVector::CrossProduct(Axis,Direction).GetSafeNormal();
            if (Normal.IsNearlyZero()) return;
            Direction=FQuat(Normal,Limit).RotateVector(Axis);
        }
        TransformBranch(Pose,Ref,Joint,FQuat::FindBetweenNormals(Current,Direction),Origin);
    }

    // MM_Idle leans forward and to one side. Keep the approved hip offset
    // under the face while leaving the head orientation and spine length intact.
    void CentreDriver(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,
        const FVector& Face,const FVector& Pelvis,double Scale,bool bRider)
    {
        const int32 Back=Ref.FindBoneIndex(TEXT("spine_01")), Neck=Ref.FindBoneIndex(TEXT("neck_01"));
        if (!Pose.IsValidIndex(Back) || !Pose.IsValidIndex(Neck)) return;
        const FVector Current=Pose[Neck].GetLocation()-Pose[Back].GetLocation();
        FVector Target=Current+Pelvis-Face+FVector(0,bRider ? 25.5 : -7.*Scale,0);
        const double HeightSq=Current.SizeSquared()-Target.SizeSquared2D();
        if (HeightSq<=0.) return;
        Target.Z=FMath::Sqrt(HeightSq);
        const FQuat Turn=FQuat::FindBetweenVectors(Current,Target);
        if (Turn.GetAngle()>FMath::DegreesToRadians(bRider ? 35. : 16.)) return;
        TransformBranch(Pose,Ref,Back,Turn,Pose[Back].GetLocation());
        TransformBranch(Pose,Ref,Neck,Turn.Inverse(),Pose[Neck].GetLocation());
    }

    // Additive rider layer in mesh space (+X left, +Y forward). The saddle,
    // handles and pegs stay in bike space while the chest follows the bend.
    struct FRiderLift
    {
        double Height=0., Pull=0., Catch=0., Impact=0.;
    };

    void LayerRider(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,int32 Hips,
                    const AShadyportCar& Bike,double Scale,const FRiderLift& Lift)
    {
        const double Pace=FMath::SmoothStep(180.,2450.,double(Bike.Speed));
        const double Bank=FMath::Clamp(double(Bike.RiderBank()),-50.,50.);
        const double Load=FMath::Clamp(-double(Bike.RiderPitch())/1.5,-1.,1.);
        // Follow the filtered chassis roll, including the return through centre.
        const double Deep=FMath::SmoothStep(30.,48.,FMath::Abs(Bank));
        const double Side=Bank/(44.+6.*Deep);
        const bool Touring=Bike.FleetIndex()==8;
        const double Fast=FMath::SmoothStep(1350.,2900.,double(Bike.Speed));
        const double Fold=Fast*(Touring ? 10. : 8.)*(1.-.24*FMath::Max(0.,Load));
        const double Tuck=(Touring ? 9. : 6.)*Pace+3.*Load;
        const double Inside=((Touring ? 5. : 3.8)+2.5*Deep)*Side;
        const double Look=Side*(10.-2.*Deep);
        // The frame already pitches 24 degrees. Slide back during lift, follow the
        // tank with the chest and flex the upper body as the front settles.
        const double Brace=(Touring ? 7. : 6.)*Lift.Height*(1.-.65*Fast)
            -3.*Lift.Pull+3.*Lift.Catch+2.6*Lift.Impact;
        const double Balance=.52*Brace;
        const double Shift=(Touring ? 3.8 : 3.2)*Lift.Height+1.6*Lift.Pull;
        // Hinge over the saddle before solving the four fixed contact points.
        const FQuat Hinge=FQuat(FVector::RightVector,FMath::DegreesToRadians(-Side*(2.+2.*Deep)))*
            FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-Fold-.48*Brace));
        TransformBranch(Pose,Ref,Hips,Hinge,
            Pose[Hips].GetLocation()+FVector(-Side*(3.4+2.7*Deep),Load*.9-.16*Fold-Shift,-.6*Deep-.1*Fold-1.1*Lift.Catch-1.25*Lift.Impact)*Scale);
        const auto Rotate=[&](FName Name,double Tilt,double Roll,double Yaw)
        {
            const int32 Joint=Ref.FindBoneIndex(Name);
            if (!Pose.IsValidIndex(Joint)) return;
            const FQuat Delta=FQuat(FVector::UpVector,FMath::DegreesToRadians(Yaw))*
                FQuat(FVector::RightVector,FMath::DegreesToRadians(-Roll))*
                FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-Tilt));
            TransformBranch(Pose,Ref,Joint,Delta,Pose[Joint].GetLocation());
        };
        // Follow the moving outer grip with the shoulder girdle, keeping the hips planted.
        const auto* Bar=Bike.RiderBar();
        const double Steer=Bar ? Bar->GetRelativeRotation().Yaw : 0.;
        const double ReachTurn=Steer*FMath::SmoothStep(2.,16.,FMath::Abs(Steer));
        const double ReachFold=.008*ReachTurn*ReachTurn;
        Rotate(TEXT("spine_01"),16.+Tuck*.32+ReachFold+.32*Balance,Inside*.3-.32*ReachTurn,.10*ReachTurn);
        Rotate(TEXT("spine_03"),Tuck*.38+.38*Balance,Inside*.4-.17*ReachTurn,Look*.12+.22*ReachTurn);
        Rotate(TEXT("spine_05"),Tuck*.30+.30*Balance,Inside*.3,Look*.18+.21*ReachTurn);
        // Keep the horizon readable without exceeding the neck bend budget.
        const double Sight=20.*Lift.Height-Brace;
        const double Counter=-Side*(5.6-2.6*Deep);
        Rotate(TEXT("neck_01"),-Tuck*.49-4.-13.6+.55*Sight,Counter*.55+.25*ReachTurn,Look*.38-.17*ReachTurn);
        Rotate(TEXT("head"),-Tuck*.36-.28*Fold+.45*Sight,Counter*.45+.18*ReachTurn,Look*.32-.12*ReachTurn);
    }

    struct FWheelGrip
    {
        FVector Contact,Out,Normal,Up;
        double TubeRadius,ElbowWidth;
        bool bHandlebar=false;
        double SteerDegrees=0.;
    };

    FWheelGrip WheelGrip(int32 Model,double Input,double Side,double Pitch,double Speed,const UStaticMeshComponent* Bar)
    {
        const auto Fit=ShadyportDrivingPose::Fit(Model);
        if (ShadyportDrivingPose::IsRider(Model))
        {
            // Firm 04: place the heel of the palm above the rubber in sleeve coordinates.
            const FVector Root(Side*25.07,50.6-Fit.X,AShadyportCharacter::SeatMeshHeight+39.24-Fit.Z);
            const FVector Across=FVector(-Side*20.01,7.935,.345).GetSafeNormal();
            const FVector Ahead=FVector::VectorPlaneProject(FVector(Side*.36734,.92861,-.05233),Across).GetSafeNormal();
            const FVector Up=(Ahead^Across)*Side;
            const double Tilt=FMath::DegreesToRadians(8.95);
            const FVector Wrist=-Across*12.85-Ahead*8.15+Up*(3.68+8.15*FMath::Sin(Tilt));
            const FVector Forward=FQuat(Across,Side*Tilt).RotateVector(Ahead);
            const FVector Outside=(Forward^Across).GetSafeNormal()*Side;
            // Rotate the wrist and closed glove around the actual tube, never the palm centre.
            // Negative mesh X is the throttle hand. Pitch is already damped on both peers.
            const double Drive=FMath::Clamp(Pitch/.55,-1.,1.);
            // Roll both palms around the sleeve as the shoulders lower over the tank.
            const double Tuck=FMath::SmoothStep(1350.,2900.,Speed);
            // Ease off the throttle roll when the right grip comes back under braking.
            const double Close=Bar ? FMath::SmoothStep(4.,17.,Bar->GetRelativeRotation().Yaw) : 0.;
            const double Throttle=Drive<0. ? Drive*(1.-.86*Close) : Drive;
            const double Twist=(Side<0. ? 8.*Throttle : -2.*FMath::Min(0.,Drive))
                -Side*(Model==8 ? 15. : 10.)*Tuck;
            const FQuat Roll(Across,FMath::DegreesToRadians(Twist));
            if (Bar)
            {
                const FVector Pivot(0,Bar->GetRelativeLocation().X-Fit.X,Root.Z);
                const FQuat Turn=Bar->GetRelativeRotation().Quaternion();
                // Let the inside wrist pivot around the sleeve as the elbow opens.
                const double Yaw=Bar->GetRelativeRotation().Yaw;
                const double Inside=FMath::SmoothStep(4.,20.,-Side*Yaw);
                const FVector Sleeve=-Across*(12.85+1.4*Inside);
                const FQuat Relax(FVector::UpVector,FMath::DegreesToRadians(Side*9.*Inside));
                const FQuat Hand=Turn*Relax*Roll;
                return {Pivot+Turn.RotateVector(Root-Pivot+Sleeve)+Hand.RotateVector(Wrist+Across*12.85),
                    Hand.RotateVector(Outside),Hand.RotateVector(Forward),Hand.RotateVector(Across),
                    Fit.TubeRadius,0.,true,Bar->GetRelativeRotation().Yaw};
            }
            return {Root+Roll.RotateVector(Wrist),Roll.RotateVector(Outside),
                Roll.RotateVector(Forward),Across,Fit.TubeRadius,0.,true};
        }
        const double Tilt=FMath::DegreesToRadians(ShadyportDrivingPose::WheelTilt(Model));
        const FVector Axle(FMath::Cos(Tilt),0,FMath::Sin(Tilt));
        // Grip above the spoke junctions, at symmetric points on the rim.
        const FQuat Turn=ShadyportDrivingPose::WheelRotation(Model,Input)*
            FQuat(Axle,FMath::DegreesToRadians(-16.*Side));
        const auto Rotate=[&](FVector Local)
        {
            const FVector Car=Turn.RotateVector(Local);
            return FVector(-Car.Y,Car.X,Car.Z);
        };
        // The face and the wheel share the same chassis Y. Convert the rim
        // centre once, then rotate the two grip radii about its axle.
        const FVector Centre(0,Fit.RimX-Fit.X,AShadyportCharacter::SeatMeshHeight+Fit.RimZ-Fit.Z);
        const FVector Out=Rotate(FVector(0,-Side,0));
        return {Centre+Out*ShadyportDrivingPose::Radius(Model),Out,
            Rotate(FVector(FMath::Cos(Tilt),0,FMath::Sin(Tilt))),
            Rotate(FVector(-FMath::Sin(Tilt),0,FMath::Cos(Tilt))),Fit.TubeRadius,Model==7 ? 19. : 24.};
    }

    void CloseWheelGrip(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,
        int32 I,const FVector& Forward,const FVector& Across,const FVector& In)
    {
        // Absolute phalanx directions in the palm plane. The short fifth
        // finger curls earlier, the thumb opposes the other four from inside.
        static const struct FDigit { FName Bones[2][3]; double Curl[3]; } Digits[]={
            {{{TEXT("index_01_l"),TEXT("index_02_l"),TEXT("index_03_l")},
              {TEXT("index_01_r"),TEXT("index_02_r"),TEXT("index_03_r")}}, {67.,148.,198.}},
            {{{TEXT("middle_01_l"),TEXT("middle_02_l"),TEXT("middle_03_l")},
              {TEXT("middle_01_r"),TEXT("middle_02_r"),TEXT("middle_03_r")}}, {71.,153.,203.}},
            {{{TEXT("ring_01_l"),TEXT("ring_02_l"),TEXT("ring_03_l")},
              {TEXT("ring_01_r"),TEXT("ring_02_r"),TEXT("ring_03_r")}}, {64.,145.,195.}},
            {{{TEXT("pinky_01_l"),TEXT("pinky_02_l"),TEXT("pinky_03_l")},
              {TEXT("pinky_01_r"),TEXT("pinky_02_r"),TEXT("pinky_03_r")}}, {51.,130.,185.}}
        };
        const auto Align=[&](int32 Bone,const FVector& Dir)
        {
            if (!Pose.IsValidIndex(Bone)) return;
            const FVector Axis=Pose[Bone].GetRotation().GetAxisX()*Arms[I].Side;
            TransformBranch(Pose,Ref,Bone,FQuat::FindBetweenNormals(Axis,Dir),Pose[Bone].GetLocation());
        };
        for (const auto& Digit:Digits)
            for (int32 J=0;J<3;++J)
            {
                const double Angle=FMath::DegreesToRadians(Digit.Curl[J]);
                Align(Ref.FindBoneIndex(Digit.Bones[I][J]),Forward*FMath::Cos(Angle)+In*FMath::Sin(Angle));
            }
        Align(Ref.FindBoneIndex(I==0 ? TEXT("thumb_01_l") : TEXT("thumb_01_r")),
            (Forward*.61+Across*.48+In*.63).GetSafeNormal());
        Align(Ref.FindBoneIndex(I==0 ? TEXT("thumb_02_l") : TEXT("thumb_02_r")),
            (Forward*.74-Across*.12+In*.66).GetSafeNormal());
        Align(Ref.FindBoneIndex(I==0 ? TEXT("thumb_03_l") : TEXT("thumb_03_r")),
            (Forward*.94-Across*.30+In*.15).GetSafeNormal());
    }

    // Gesture 07. The capture script uses Python Rotator(roll, pitch, yaw).
    void ApplyGesture07(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,
        double Idle,double IdlePhase,double Run,double Stride)
    {
        static const FName Bones[]={TEXT("spine_03"),TEXT("spine_05"),TEXT("neck_01"),
            TEXT("clavicle_l"),TEXT("clavicle_r")};
        constexpr double Delay[]={0.,.35,.7,1.,1.};
        for (int32 I=0;I<UE_ARRAY_COUNT(Bones);++I)
        {
            const int32 Index=Ref.FindBoneIndex(Bones[I]);
            if (!Pose.IsValidIndex(Index)) continue;
            const double IdleWave=2.*UE_DOUBLE_PI*(IdlePhase-.10*Delay[I]);
            const double RunWave=2.*UE_DOUBLE_PI*(Stride-.25*Delay[I]);
            const double Turn=Idle*3.*FMath::Sin(IdleWave)+Run*18.*FMath::Sin(RunWave);
            const double Sway=Idle*FMath::Cos(IdleWave)+Run*3.*FMath::Cos(RunWave);
            const double Lean=Idle*6.*(1.+.45*FMath::Sin(2.*IdleWave))+Run*5.*(1.+.45*FMath::Sin(2.*RunWave));
            const FRotator Offsets[]={{Sway,Lean,Turn},{-.25*Sway,.4*Lean,.32*Turn},
                {-.65*Sway,-Lean,-.78*Turn},{-.4*Turn,Sway,0.},{.4*Turn,-Sway,0.}};
            const FQuat Bone=Pose[Index].GetRotation();
            TransformBranch(Pose,Ref,Index,Bone*Offsets[I].Quaternion()*Bone.Inverse(),Pose[Index].GetLocation());
        }
    }

    // Rounded shoe and outsole in the same bind space as ShadyportRunnerAppearance::BuildLeg.
    double ShoeClearance(const USkeletalMesh& Mesh,const FTransform& Bind,int32 Toe,const FQuat& Orientation)
    {
        if (Mesh.GetFName()==TEXT("SK_Driver"))
        {
            const FVector Up=Orientation.UnrotateVector(FVector::UpVector);
            double Support=-DBL_MAX;
            for (const FVector& Point:ShadyportSoles::ForFoot(Bind.GetLocation().X>0 ? 0 : 1))
                Support=FMath::Max(Support,FVector::DotProduct(Up,Bind.GetLocation()-Point));
            return Support;
        }
        const auto Bounds=Mesh.GetImportedBounds();
        const double Scale=FMath::Clamp(Bounds.BoxExtent.Z/91.,.86,1.15);
        const FVector Ball=FAnimationRuntime::GetComponentSpaceTransformRefPose(Mesh.GetRefSkeleton(),Toe).GetLocation();
        FVector Offset=(Ball-Bind.GetLocation())*.63;
        Offset.Z=Bounds.Origin.Z-Bounds.BoxExtent.Z-Bind.GetLocation().Z;
        const FVector Up=Orientation.UnrotateVector(FVector::UpVector);
        const auto Bottom=[&](double Height,FVector Extent)
        {
            return Scale*(FVector::DotProduct(Up.GetAbs(),Extent)-Height*Up.Z)-FVector::DotProduct(Up,Offset);
        };
        return FMath::Max(Bottom(6.6,{6.55,12.75,5.7}),Bottom(2.,{6.9,13.2,1.95}));
    }

    template<class TMemory>
    void Reach(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FLimb& Limb,
        const FVector& Target,const FVector& Bend,float Weight,double SupportZ,double Contact,TMemory& History,double MaxTravel,bool bArm=false)
    {
        const int32 Top=Ref.FindBoneIndex(Limb.Upper), Mid=Ref.FindBoneIndex(Limb.Lower), End=Ref.FindBoneIndex(Limb.End);
        if (Top<0 || Mid<0 || End<0 || End>=Pose.Num() || Weight<=0) return;
        const FVector Origin=Pose[Top].GetLocation();
        const FVector Upper=Pose[Mid].GetLocation()-Origin;
        const FVector Lower=Pose[End].GetLocation()-Pose[Mid].GetLocation();
        const double A=Upper.Size(), B=Lower.Size();
        const FVector Goal=Target-Origin;
        const double Length=Goal.Size();
        if (A<1. || B<1. || Length<1.) return;
        const FVector Axis=Goal/Length;
        FVector Pole=FVector::VectorPlaneProject(Bend,Axis).GetSafeNormal();
        if (Pole.IsNearlyZero()) Pole=FVector::VectorPlaneProject(Upper,Axis).GetSafeNormal();
        if (Pole.IsNearlyZero()) return;

        const double Distance=FMath::Clamp(Length,FMath::Abs(A-B)+.02,A+B-.02);
        const double Along=(A*A-B*B+Distance*Distance)/(2.*Distance);
        // The middle joint can move on a circle without stretching either segment.
        // Start on the animated side of that circle, then load the contact on landing.
        const FVector Animated=FVector::VectorPlaneProject(Upper,Axis).GetSafeNormal();
        // Turn about the limb from the animated bend towards the pole. A straight blend of two nearly opposite
        // directions passes through zero and flips the elbow half a turn in one frame.
        if (!Animated.IsNearlyZero())
        {
            const double Turn=FMath::Atan2(FVector::DotProduct(Axis,FVector::CrossProduct(Animated,Pole)),FVector::DotProduct(Animated,Pole));
            Pole=FQuat(Axis,Turn*FMath::SmoothStep(0.,.85,double(Weight))).RotateVector(Animated);
        }
        const double Radius=FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
        const FVector Centre=Origin+Axis*Along;
        const FVector Vertical=FVector::VectorPlaneProject(FVector::UpVector,Axis);
        const double Span=Vertical.Size()*Radius;
        if (Span>.01)
        {
            const FVector Up=Vertical.GetSafeNormal();
            const FVector Across=FVector::CrossProduct(Axis,Up);
            const double Height=FVector::DotProduct(Pole,Up);
            const double Rest=FMath::Clamp((SupportZ-Centre.Z)/Span,-1.,1.);
            const double Z=FMath::Lerp(Height,Rest,Contact);
            // The same wrist height admits two elbow locations. Keep the outside solution
            // under load instead of switching across the chest when the pole crosses zero.
            const double Sign=FVector::DotProduct(Across,Pole)>=0. ? 1. : -1.;
            const double Side=bArm && Contact>.01 ? Limb.Side : Sign;
            Pole=Up*Z+Across*(Side*FMath::Sqrt(FMath::Max(0.,1.-Z*Z)));
        }
        // Follow the bend around the reachable circle. This leaves the end effector and
        // both bone lengths intact, including while pushing up from the floor.
        if (History.bValid && Radius>1. && MaxTravel>0.)
        {
            const FVector Previous=FVector::VectorPlaneProject(History.Point-Centre,Axis).GetSafeNormal();
            if (!Previous.IsNearlyZero())
            {
                const double Angle=FMath::Atan2(FVector::DotProduct(Axis,FVector::CrossProduct(Previous,Pole)),
                    FVector::DotProduct(Previous,Pole));
                const double Limit=MaxTravel/Radius;
                if (FMath::Abs(Angle)>Limit)
                    Pole=FQuat(Axis,FMath::Clamp(Angle,-Limit,Limit)).RotateVector(Previous);
            }
        }
        const FVector Knee=Centre+Pole*Radius;
        History.Point=Knee;
        History.bValid=MaxTravel>0.;
        TransformBranch(Pose,Ref,Top,FQuat::FindBetweenVectors(Upper,Knee-Origin),Origin);
        const FVector Calf=Pose[End].GetLocation()-Pose[Mid].GetLocation();
        TransformBranch(Pose,Ref,Mid,FQuat::FindBetweenVectors(Calf,Origin+Axis*Distance-Knee),Pose[Mid].GetLocation());
    }

    void AlignSeatedPalm(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,int32 I,
        FVector Forward,FVector Across,const FVector* RimOutside=nullptr)
    {
        const auto& Arm=Arms[I];
        const int32 Wrist=Ref.FindBoneIndex(Arm.End),Elbow=Ref.FindBoneIndex(Arm.Lower);
        const int32 Shoulder=Ref.FindBoneIndex(Arm.Upper);
        if (!Pose.IsValidIndex(Wrist) || !Pose.IsValidIndex(Elbow) || !Pose.IsValidIndex(Shoulder)) return;
        const int32 Middle=Ref.FindBoneIndex(I==0 ? TEXT("middle_01_l") : TEXT("middle_01_r"));
        const int32 Index=Ref.FindBoneIndex(I==0 ? TEXT("index_01_l") : TEXT("index_01_r"));
        const int32 Pinky=Ref.FindBoneIndex(I==0 ? TEXT("pinky_01_l") : TEXT("pinky_01_r"));
        if (!Pose.IsValidIndex(Middle) || !Pose.IsValidIndex(Index) || !Pose.IsValidIndex(Pinky)) return;
        const FVector Origin=Pose[Wrist].GetLocation();
        const FVector Aim=Pose[Middle].GetLocation()-Origin;
        const FVector Span=Pose[Index].GetLocation()-Pose[Pinky].GetLocation();
        const FQuat Palm=FRotationMatrix::MakeFromXY(Aim,Span).ToQuat();
        const FVector Axis=(Origin-Pose[Elbow].GetLocation()).GetSafeNormal();
        const FVector Neutral=FVector::VectorPlaneProject(Pose[Shoulder].GetLocation()-Pose[Elbow].GetLocation(),Axis).GetSafeNormal();
        const FVector Thumb=FVector::VectorPlaneProject(Across,Axis).GetSafeNormal();
        if (!RimOutside)
        {
            // Keep the fingers along the thigh, with the thumb towards
            // the other knee. Limit lateral deviation relative to the arm.
            const double Deviation=FMath::Asin(FMath::Clamp(Forward|Thumb,-1.,1.));
            const FVector Sagittal=FVector::VectorPlaneProject(Forward,Thumb).GetSafeNormal();
            const double Bend=FMath::Atan2(Thumb|(Axis^Sagittal),Axis|Sagittal);
            const double SideAngle=FMath::Clamp(Deviation,-FMath::DegreesToRadians(24.),FMath::DegreesToRadians(24.));
            const FVector Pitch=FQuat(Thumb,FMath::Clamp(Bend,-1.15,1.15)).RotateVector(Axis);
            Forward=Pitch*FMath::Cos(SideAngle)+Thumb*FMath::Sin(SideAngle);
            Across=Thumb;
        }
        const double Roll=FMath::Atan2(Axis|(Neutral^Thumb),Neutral|Thumb);
        const double MaxRoll=FMath::DegreesToRadians(95.);
        const FQuat Limit(Axis,FMath::Clamp(Roll,-MaxRoll,MaxRoll)-Roll);
        Forward=Limit.RotateVector(Forward);
        Across=Limit.RotateVector(Across);
        const FQuat Desired=FRotationMatrix::MakeFromXY(Forward,Across).ToQuat();
        const FQuat Rotate=(Desired*Palm.Inverse()).GetNormalized();
        // The twist bones are siblings of the wrist, one and two thirds
        // down the forearm. Share only axial roll, never the wrist bend.
        const FVector Before=FVector::VectorPlaneProject(Palm.GetAxisY(),Axis).GetSafeNormal();
        const FVector After=Limit.RotateVector(Thumb);
        const double Twist=FMath::Clamp(FMath::Atan2(Axis|(Before^After),Before|After),-MaxRoll,MaxRoll);
        static const FName Twists[2][2]={
            {TEXT("lowerarm_twist_02_l"),TEXT("lowerarm_twist_01_l")},
            {TEXT("lowerarm_twist_02_r"),TEXT("lowerarm_twist_01_r")}};
        for (int32 J=0;J<2;++J)
        {
            const int32 Bone=Ref.FindBoneIndex(Twists[I][J]);
            if (Pose.IsValidIndex(Bone))
                TransformBranch(Pose,Ref,Bone,FQuat(Axis,Twist*(J+1)/3.),Pose[Bone].GetLocation());
        }
        TransformBranch(Pose,Ref,Wrist,Rotate,Origin);
        if (RimOutside) CloseWheelGrip(Pose,Ref,I,Forward,Across,Limit.RotateVector(-*RimOutside));
    }

    template<class TMemory>
    void HoldWheel(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,int32 I,
        const FWheelGrip& Grip,double Scale,const FRiderLift& Action)
    {
        const auto& Arm=Arms[I];
        const int32 Wrist=Ref.FindBoneIndex(Arm.End),Elbow=Ref.FindBoneIndex(Arm.Lower);
        const int32 Collar=Ref.FindBoneIndex(I==0 ? TEXT("clavicle_l") : TEXT("clavicle_r"));
        const int32 Shoulder=Ref.FindBoneIndex(Arm.Upper);
        if (!Pose.IsValidIndex(Wrist) || !Pose.IsValidIndex(Elbow) || !Pose.IsValidIndex(Shoulder)) return;
        // The standing idle pulls one shoulder back. Protract the collar
        // towards the wheel and let it rise slightly with the higher hand.
        if (Pose.IsValidIndex(Collar))
        {
            const FVector Pivot=Pose[Collar].GetLocation();
            const FVector Rest=Pose[Shoulder].GetLocation()-Pivot;
            FVector Lift(Arm.Side,.29,-.10+.15*Grip.Out.Z);
            if (Grip.bHandlebar)
            {
                Lift.Y+=.10*Action.Pull-.12*Action.Height-.14*Action.Catch;
                Lift.Z-=.07*Action.Catch;
                Lift=FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-16.)).RotateVector(Lift);
                Lift=FQuat(FVector::UpVector,FMath::DegreesToRadians(.72*Grip.SteerDegrees)).RotateVector(Lift);
            }
            TransformBranch(Pose,Ref,Collar,FQuat::FindBetweenVectors(Rest,Lift),Pivot);
        }
        if (Grip.bHandlebar)
        {
            // The saddle shifts with bank, but the grip must stay fixed in bike space.
            const FVector A=Pose[Shoulder].GetLocation(),E=Pose[Elbow].GetLocation();
            const double Upper=(E-A).Size(),Lower=(Pose[Wrist].GetLocation()-E).Size();
            const FVector Delta=Grip.Contact-A;
            const double Distance=FMath::Max(Delta.Size(),.01);
            const FVector Axis=Delta/Distance;
            const double Along=(Upper*Upper-Lower*Lower+Distance*Distance)/(2.*Distance);
            const double Radius=FMath::Sqrt(FMath::Max(0.,Upper*Upper-Along*Along));
            // Follow the approved forearm direction on the reachable elbow circle.
            // Keep the outside solution and limit side bend during banking.
            const FVector Rest=Arm.Side>0. ? FVector(-9.35,-25.55,1.57) : FVector(8.99,-25.51,3.35);
            const FQuat Follow(FVector::UpVector,FMath::DegreesToRadians(.8*Grip.SteerDegrees));
            const double Inside=FMath::SmoothStep(3.,19.,-Arm.Side*Grip.SteerDegrees);
            // Keep the glove on its sleeve and steer the elbow around the reachable circle.
            const double Flare=1.8*Action.Height+1.6*Action.Catch;
            const FVector Open=Follow.RotateVector(Rest)+FVector(Arm.Side*(16.*Inside+Flare),0.,2.*Action.Pull-2.*Action.Catch);
            const FVector Preferred=FVector::VectorPlaneProject(Open,Axis).GetSafeNormal();
            FVector Pole=Preferred;
            const FVector CentreToWrist=Delta-Axis*Along;
            const double Limit=Lower*FMath::Sin(FMath::DegreesToRadians(10.+4.*Inside));
            const double SideBend=(CentreToWrist-Pole*Radius)|Grip.Up;
            const FVector Lateral=FVector::VectorPlaneProject(Grip.Up,Axis);
            const double Span=Radius*Lateral.Size();
            if (FMath::Abs(SideBend)>Limit && Span>.001)
            {
                const FVector Unit=Lateral.GetSafeNormal();
                const double U=FMath::Clamp(((CentreToWrist|Grip.Up)-FMath::Sign(SideBend)*Limit)/Span,-1.,1.);
                Pole=Unit*U+FVector::VectorPlaneProject(Preferred,Unit).GetSafeNormal()*FMath::Sqrt(1.-U*U);
            }
            TMemory Memory;
            Reach(Pose,Ref,Arm,Grip.Contact,Pole,1.f,0.,0.,Memory,0.,true);
            AlignSeatedPalm(Pose,Ref,I,Grip.Normal,Grip.Up,&Grip.Out);
            return;
        }
        // Oppose the thumb around the tube. Rotate the palm into the rim
        // rather than forcing the elbow to compensate for the wheel tilt.
        const double Wrap=FMath::DegreesToRadians(12.);
        const FVector Normal=Grip.Normal*FMath::Cos(Wrap)-Grip.Out*FMath::Sin(Wrap);
        const FVector Outside=Grip.Out*FMath::Cos(Wrap)+Grip.Normal*FMath::Sin(Wrap);
        const FVector OriginArm=Pose[Shoulder].GetLocation();
        const double UpperLength=FVector::Distance(OriginArm,Pose[Elbow].GetLocation());
        const double LowerLength=FVector::Distance(Pose[Wrist].GetLocation(),Pose[Elbow].GetLocation());
        const FVector Lateral(Arm.Side,0.,0.);
        FVector Target,Pole;
        FVector Forward=Normal,Across=Grip.Up;
        // Solve for the wrist behind the knuckles, then pitch the palm
        // along the rim to keep radial/ulnar deviation within 25 degrees.
        double Pitch=FMath::DegreesToRadians(8.);
        for (int32 Pass=0;Pass<5;++Pass)
        {
            Forward=Normal*FMath::Cos(Pitch)+Grip.Up*FMath::Sin(Pitch);
            Across=Grip.Up*FMath::Cos(Pitch)-Normal*FMath::Sin(Pitch);
            Target=Grip.Contact+Outside*(Grip.TubeRadius+2.7*Scale)-Forward*(7.7*Scale);
            // Intersect the elbow's reachable circle with a lateral plane
            // inside the door. Choose the lower branch, away from the glass.
            const FVector Goal=Target-OriginArm;
            const double H=FMath::Clamp(Goal.Size(),FMath::Abs(UpperLength-LowerLength)+.02,UpperLength+LowerLength-.02);
            const FVector D=Goal.GetSafeNormal();
            const double Along=(UpperLength*UpperLength-LowerLength*LowerLength+H*H)/(2.*H);
            const FVector Centre=OriginArm+D*Along;
            const double Arc=FMath::Sqrt(FMath::Max(0.,UpperLength*UpperLength-Along*Along));
            const FVector Horizontal=FVector::VectorPlaneProject(Lateral,D);
            const FVector SideAxis=Horizontal.GetSafeNormal();
            const FVector Lower=FVector::VectorPlaneProject(FVector::VectorPlaneProject(-FVector::UpVector,D),SideAxis).GetSafeNormal();
            const double U=FMath::Clamp((Grip.ElbowWidth-(Centre|Lateral))/FMath::Max(.01,Arc*Horizontal.Size()),-.95,.95);
            Pole=SideAxis*U+Lower*FMath::Sqrt(1.-U*U);
            const FVector Forearm=Target-(Centre+Pole*Arc);
            const double Angle=FMath::Atan2(Forearm|Grip.Up,Forearm|Normal);
            Pitch=FMath::Min(FMath::DegreesToRadians(68.),
                Angle-FMath::Clamp(Angle,-FMath::DegreesToRadians(18.),FMath::DegreesToRadians(18.)));
        }
        TMemory Memory;
        Reach(Pose,Ref,Arm,Target,Pole,1.f,0.,0.,Memory,0.,true);
        AlignSeatedPalm(Pose,Ref,I,Forward,Across,&Outside);
    }
}

#include "ShadyportFootFloor.inl"
#include "ShadyportConsumePose.inl"
#include "ShadyportDownPose.inl"
#include "ShadyportDownRules.h"
#include "ShadyportTradeRules.h"
#include "ShadyportConsume.h"
#include "ShadyportDownClip.inl"

namespace
{
    struct FDownRig
    {
        TArray<FTransform> Bind;
        ShadyportDownPose::FBones Bones;
        double Scale=1.;
    };

    const FDownRig* DownRig(const USkeletalMesh* Mesh)
    {
        if (!Mesh) return nullptr;
        static TMap<FObjectKey,FDownRig> Cache;
        FDownRig* Rig=Cache.Find(FObjectKey(Mesh));
        if (!Rig)
        {
            Rig=&Cache.Add(FObjectKey(Mesh));
            const auto& Ref=Mesh->GetRefSkeleton();
            Rig->Bones=ShadyportDownPose::Find(Ref);
            ShadyportDownPose::BindPose(Ref,Rig->Bind);
            if (Rig->Bones.bValid)
                Rig->Scale=FMath::Clamp(Ref.GetRefBonePose()[Rig->Bones.Pelvis].GetTranslation().Size()/91.,.85,1.15);
        }
        return Rig->Bones.bValid ? Rig : nullptr;
    }

    FVector BodyPoint(const USkeletalMeshComponent& Body,double Turned,const FVector& World)
    {
        return FQuat(FVector::UpVector,FMath::DegreesToRadians(-Turned)).RotateVector(Body.GetComponentTransform().InverseTransformPosition(World));
    }
}

namespace
{
    // State of the Downed clips (ShadyportDownClip) that the body keeps between frames. Held here,
    // keyed by component, so the class layout stays as it is.
    struct FDownClipState
    {
        double RiseLength=0.;         // The patient's stand-up clip, 0 when none
        bool bRiseHelped=false;       // With the squad mate's hand (levantar) or alone (erguer)
        double DownTurned=0.;         // The body's turn while it lay on the floor
        double HelpRiseStart=-100.;   // The helper's stand-up beside the patient
        FTransform PatientFrame;      // World frame of the patient's body, held for the helper's stand-up
        double ReviveAt=-1.;          // Helper: the revive clip's time last frame, -1 when not reviving
        float Still=1.f;              // 1 standing still, 0 walking: the stand-up clips give way to the legs
        double Owns=0.;               // How much a clip owns the body; the eyes follow its head
    };

    FDownClipState& ClipState(const UShadyportBodyMesh* Body)
    {
        static TMap<FObjectKey,FDownClipState> States;
        return States.FindOrAdd(FObjectKey(Body));
    }

    // World frame of a body as the clips see it: +Y front, +X its left, floor at Z=0.
    FTransform BodyFrame(const USkeletalMeshComponent& Mesh,double Turned)
    {
        return FTransform(FQuat(FVector::UpVector,FMath::DegreesToRadians(Turned)))*Mesh.GetComponentTransform();
    }

    FTransform PatientFrameOf(const AShadyportCharacter& Patient)
    {
        const auto* Mesh=Cast<UShadyportBodyMesh>(Patient.GetMesh());
        return Mesh ? BodyFrame(*Mesh,Mesh->ShownTurn()) : Patient.GetActorTransform();
    }

    // The helper's frame in the study: beside the patient's right shoulder, facing them.
    FTransform HelperFrame(const FTransform& Patient)
    {
        using namespace ShadyportDownClip;
        return FTransform(FQuat(FVector::UpVector,FMath::DegreesToRadians(HelperYaw)),HelperPlace)*Patient;
    }
}

// Flattened by a car (ShadyportImpact::RunOver), from the hit until back on their feet.
// The knockdown always takes priority.
static bool CarFloored(const AShadyportCharacter& Runner)
{
    return !Runner.Downed() && Runner.Tumbling();
}

void UShadyportBodyMesh::UpdateDown(const AShadyportCharacter& Runner,const FVector& Velocity,float Dt)
{
    using namespace ShadyportDownPose;
    const double Now=Runner.Clock();
    const bool bDown=Runner.Downed();
    // ACharacter::OnStartCrouch/OnEndCrouch write the mesh offset without refreshing the transform.
    // A runner knocked or revived standing still would keep the old offset, 33 cm into the floor,
    // until it next moved. Refresh it while the knock owns the body.
    if ((bDown || bDownSeen || IsRising(Now)) && GetAttachParent() &&
        !GetComponentTransform().Equals(GetRelativeTransform()*GetAttachParent()->GetSocketTransform(GetAttachSocketName()),.05))
        UpdateComponentToWorld();
    if (bDown && !bDownSeen)
    {
        // DownAt is the server's clock; a late joiner or a long hitch skips straight to the rest pose.
        FallStart=Runner.DownAt>0. && Now-Runner.DownAt<FallSeconds ? FMath::Min(Now,Runner.DownAt) : Now-10.;
        bSnapFall=LastFinal.Num()>0 && Now-FallStart<FallSeconds;
        if (bSnapFall) DownSnap=LastFinal;
        RiseStart=-100;
    }
    else if (!bDown && bDownSeen)
    {
        // Revived: the study's helped stand-up. Alone after the syringe: Self-rise.
        FDownClipState& St=ClipState(this);
        St.bRiseHelped=HelpWeight>.3f;
        St.RiseLength=ShadyportDownClip::Seconds(St.bRiseHelped ? ShadyportDownClip::EClip::HelpedRise : ShadyportDownClip::EClip::Rise);
        bSnapRise=!Runner.Out() && !Runner.Ride && St.RiseLength>0.;
        RiseStart=bSnapRise ? Now : -100.;
    }
    if (Runner.Out() || Runner.Ride) RiseStart=-100;
    bDownSeen=bDown;
    const double Speed=Velocity.Size2D();
    CrawlMove=FMath::FInterpTo(CrawlMove,bDown ? float(FMath::SmoothStep(8.,70.,Speed)) : 0.f,Dt,8.f);
    if (bDown && Speed>5.)
    {
        CrawlTravel=FMath::Lerp(CrawlTravel,Velocity.GetSafeNormal2D(),1.-FMath::Exp(-10.*Dt)).GetSafeNormal2D(UE_SMALL_NUMBER,FVector(0,1,0));
        CrawlCycle=FMath::Frac(CrawlCycle+float(Speed*Dt/ShadyportDownClip::CrawlStride));
    }
    const auto* Patient=Runner.Patient.Get();
    const bool bRevive=Runner.OnFootNow() && Patient && Patient->Downed() &&
        FVector::Dist(Patient->GetActorLocation(),Runner.GetActorLocation())<ShadyportDown::ReviveKeep+60.;
    ReviveWeight=FMath::FInterpConstantTo(ReviveWeight,bRevive ? 1.f : 0.f,Dt,bRevive ? 1.f/.35f : 1.f/.4f);
    ReviveKneel=FMath::FInterpTo(ReviveKneel,1.f-float(FMath::SmoothStep(80.,200.,Speed)),Dt,6.f);
    const bool bHelp=bDown && Runner.Rescuer && Now>=Runner.RescueStart && Now<Runner.RescueEnd+.05;
    HelpWeight=FMath::FInterpConstantTo(HelpWeight,bHelp ? 1.f : 0.f,Dt,1.f/.4f);
    FDownClipState& St=ClipState(this);
    St.Still=FMath::FInterpConstantTo(St.Still,Speed<40. ? 1.f : 0.f,Dt,4.f);
    if (bRevive)
    {
        St.ReviveAt=Now-Patient->RescueStart;
        St.PatientFrame=PatientFrameOf(*Patient);
    }
    else
    {
        // The revive ran to its end: help the squad mate up, holding their hand.
        if (St.ReviveAt>=ShadyportDown::ReviveSeconds-.25 && !Runner.Downed()) St.HelpRiseStart=Now;
        St.ReviveAt=-1.;
    }
}

bool UShadyportBodyMesh::ShowsOwnBody() const
{
    return ClipState(this).Owns>.5;
}

bool UShadyportBodyMesh::IsRising(double Now) const
{
    const FDownClipState& St=ClipState(this);
    return Now-RiseStart<FMath::Max(RiseSecondsVisual,St.RiseLength) ||
        Now-St.HelpRiseStart<ShadyportDownClip::Seconds(ShadyportDownClip::EClip::HelpRise);
}

FVector UShadyportBodyMesh::DownEyeAhead() const
{
    const FDownClipState& St=ClipState(this);
    const FDownRig* Rig=DownRig(GetSkeletalMeshAsset());
    const AActor* Owner=GetOwner();
    if (St.Owns<=0. || !Rig || !Owner || LastFinal.Num()!=Rig->Bind.Num()) return FVector::ZeroVector;
    const FVector Head=Owner->GetActorTransform().InverseTransformPosition(GetComponentTransform().TransformPosition(LastFinal[Rig->Bones.Head].GetLocation()));
    return FVector(Head.X,Head.Y,0.)*St.Owns;
}

float UShadyportBodyMesh::DownEye(const AShadyportCharacter& Runner,float Standing) const
{
    // Knocked, standing up or reviving: the eyes ride with the clip's head, just above the head bone.
    const FDownClipState& St=ClipState(this);
    const FDownRig* Rig=DownRig(GetSkeletalMeshAsset());
    if (CarFloored(Runner))
    {
        // Run over: down to the knockdown's eye height at once, back up with the stand-up clip.
        namespace RunOver=ShadyportImpact::RunOver;
        const double Now=Runner.Clock(), Since=Now-Runner.TumbleAt, Up=Since-RunOver::FallSeconds-RunOver::GroundSeconds;
        return float(Up<0. ? FMath::Lerp(double(Standing),74.,RunOver::Flat(Since))
            : FMath::Lerp(74.,double(Standing),FMath::SmoothStep(0.,1.,Up/RunOver::RiseSeconds)));
    }
    if (!Rig || LastFinal.Num()!=Rig->Bind.Num()) return Runner.Downed() ? 40.f : -1.f;
    const double Own=Runner.Downed() ? 1. : St.Owns;
    if (Own<=0.) return -1.f;
    return float(FMath::Lerp(double(Standing),LastFinal[Rig->Bones.Head].GetLocation().Z+7.,Own));
}

void UShadyportBodyMesh::BuildDown(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const AShadyportCharacter& Runner,double Turned)
{
    // The approved Downed study, clip for clip (ShadyportDownClip), in the body frame.
    using namespace ShadyportDownClip;
    const USkeletalMesh* Mesh=GetSkeletalMeshAsset();
    if (!Mesh) return;
    const double Now=Runner.Clock(), Fall=Now-FallStart, Drop=Seconds(EClip::Fall);
    FMix Body, Part;
    // Lying still: breathing and looking around, from where the fall settles.
    if (!Sample(*Mesh,EClip::Downed,FMath::Max(0.,Fall-Drop),true,Body)) return;
    const double Move=FMath::SmoothStep(0.,1.,double(CrawlMove));
    if (Move>0.)
    {
        // The four crawls of the study, mixed by the travel in the body frame (+Y front, +X left).
        // One cycle carries the body CrawlStride, so the forearms and knees do not slide.
        const double Ways[4]={FMath::Max(0.,CrawlTravel.Y),FMath::Max(0.,-CrawlTravel.Y),FMath::Max(0.,CrawlTravel.X),FMath::Max(0.,-CrawlTravel.X)};
        static const EClip Clips[4]={EClip::Forward,EClip::Backward,EClip::Left,EClip::Right};
        const double At=double(CrawlCycle)*Seconds(EClip::Forward);
        FMix Crawl;
        double Sum=0.;
        for (int32 I=0;I<4;++I)
            if (Ways[I]>1e-3 && Sample(*Mesh,Clips[I],At,true,Part))
            {
                Sum+=Ways[I];
                Mix(Crawl,Part,Ways[I]/Sum);
            }
        Mix(Body,Crawl,Move);
    }
    // Revived: the patient's half of the study's revive, on the revive's own clock.
    const double Help=FMath::SmoothStep(0.,1.,double(HelpWeight));
    if (Help>0. && Sample(*Mesh,EClip::RevivePatient,Now-Runner.RescueStart,false,Part)) Mix(Body,Part,Help);
    // The syringe, stretched over the use.
    if (Runner.Consuming==ShadyportTrade::Syringe && Now<Runner.ConsumeEnd && Now>=Runner.ConsumeStart)
    {
        const double Weight=ShadyportConsume::Blend(Runner.ConsumeStart,Runner.ConsumeEnd,Now);
        const EClip Injection=SyringeClip();
        const double At=ShadyportConsume::Progress(Runner.ConsumeStart,Runner.ConsumeEnd,Now)*Seconds(Injection);
        if (Weight>0. && Sample(*Mesh,Injection,At,false,Part)) Mix(Body,Part,Weight);
    }
    // The fall, handing over to lying still over its last quarter second.
    if (Fall<Drop && Sample(*Mesh,EClip::Fall,Fall,false,Part)) Mix(Body,Part,1.-FMath::SmoothStep(Drop-.25,Drop,Fall));
    Apply(*Mesh,Body,Pose,1.);
}

void UShadyportBodyMesh::FinishDown(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const AShadyportCharacter& Runner,double Turned)
{
    using namespace ShadyportDownClip;
    const USkeletalMesh* Mesh=GetSkeletalMeshAsset();
    FDownClipState& St=ClipState(this);
    St.Owns=0.;
    if (!Mesh) return;
    const double Now=Runner.Clock();
    FMix Clip;
    if (Runner.Downed())
    {
        St.Owns=1.;
        St.DownTurned=Turned;
        // From the live pose into the fall over its first fifth of a second.
        const double T=Now-FallStart;
        if (bSnapFall && T<.2 && DownSnap.Num()==Pose.Num()) ShadyportDownPose::Blend(Pose,DownSnap,Ref,FMath::SmoothStep(0.,1.,T/.2));
        return;
    }
    // Standing back up where the body lay, then handing over to the standing layers. Walking off
    // hands over at once.
    const double Rise=Now-RiseStart;
    if (bSnapRise && Rise>=0. && Rise<St.RiseLength)
    {
        const double Weight=(1.-FMath::SmoothStep(St.RiseLength-.3,St.RiseLength,Rise))*St.Still;
        const FTransform Turn(FQuat(FVector::UpVector,FMath::DegreesToRadians(St.DownTurned)));
        if (Sample(*Mesh,St.bRiseHelped ? EClip::HelpedRise : EClip::Rise,Rise,false,Clip) && Apply(*Mesh,Clip,Pose,Weight,Turn))
            St.Owns=Weight;
        return;
    }
    // Reviving a squad mate: kneeling at the patient's shoulder as in the study, on the patient's clock.
    const auto* Patient=Runner.Patient.Get();
    if (ReviveWeight>0.f && Patient)
    {
        const double Weight=FMath::SmoothStep(0.,1.,double(ReviveKneelWeight()));
        const FTransform Place=HelperFrame(PatientFrameOf(*Patient))*GetComponentTransform().Inverse();
        if (Sample(*Mesh,EClip::ReviveHelper,Now-Patient->RescueStart,false,Clip) && Apply(*Mesh,Clip,Pose,Weight,Place))
            St.Owns=Weight;
        return;
    }
    // The revive done: pulling the squad mate up by the hand, where the patient lay.
    const double Help=Now-St.HelpRiseStart, Length=Seconds(EClip::HelpRise);
    if (Help>=0. && Help<Length)
    {
        const double Weight=(1.-FMath::SmoothStep(Length-.3,Length,Help))*St.Still;
        const FTransform Place=HelperFrame(St.PatientFrame)*GetComponentTransform().Inverse();
        if (Sample(*Mesh,EClip::HelpRise,Help,false,Clip) && Apply(*Mesh,Clip,Pose,Weight,Place))
            St.Owns=Weight;
    }
}

namespace
{
    // The stock sighting clips blade the chest fifty degrees, which folds the trigger arm across the
    // neck. Posed in Clay Graph on this skeleton: open the chest towards the target and leave the
    // hands, the weapon and the eyes exactly where the sights need them.
    template<class TMemory>
    void SquareChest(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,double Keep,double Weight)
    {
        static const FName Chain[]={TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_03"),TEXT("spine_04"),TEXT("spine_05")};
        constexpr double Share[]={.15,.20,.25,.20,.20};
        const int32 Chest=Ref.FindBoneIndex(Chain[4]), Neck=Ref.FindBoneIndex(TEXT("neck_01"));
        if (!Pose.IsValidIndex(Chest) || !Pose.IsValidIndex(Neck)) return;
        const FVector Front=(Pose[Chest].GetRotation()*FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Chest).GetRotation().Inverse())
            .RotateVector(FVector::RightVector);
        const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(-Front.X,Front.Y));
        const double Turn=FMath::Max(0.,FMath::Abs(Yaw)-Keep)*FMath::Sign(Yaw)*Weight;
        if (FMath::Abs(Turn)<.01) return;
        FTransform Hands[2];
        FVector Elbows[2];
        for (int32 I=0;I<2;++I)
        {
            const int32 Top=Ref.FindBoneIndex(Arms[I].Upper), Mid=Ref.FindBoneIndex(Arms[I].Lower), End=Ref.FindBoneIndex(Arms[I].End);
            if (!Pose.IsValidIndex(Top) || !Pose.IsValidIndex(Mid) || !Pose.IsValidIndex(End)) return;
            Hands[I]=Pose[End];
            Elbows[I]=Pose[Mid].GetLocation()-(Pose[Top].GetLocation()+Pose[End].GetLocation())*.5-FVector(0,0,.25*FMath::Abs(Turn));
        }
        const double Radians=FMath::DegreesToRadians(Turn);
        for (int32 I=0;I<UE_ARRAY_COUNT(Chain);++I)
        {
            const int32 Bone=Ref.FindBoneIndex(Chain[I]);
            TransformBranch(Pose,Ref,Bone,FQuat(FVector::UpVector,-Radians*Share[I]),Pose[Bone].GetLocation());
        }
        TransformBranch(Pose,Ref,Neck,FQuat(FVector::UpVector,Radians),Pose[Neck].GetLocation());
        for (int32 I=0;I<2;++I)
        {
            const int32 End=Ref.FindBoneIndex(Arms[I].End);
            TMemory Memory;
            Reach(Pose,Ref,Arms[I],Hands[I].GetLocation(),Elbows[I],1.f,0.,0.,Memory,0.,true);
            TransformBranch(Pose,Ref,End,Hands[I].GetRotation()*Pose[End].GetRotation().Inverse(),Pose[End].GetLocation());
        }
    }

    // A collar rises and swings about thirty degrees from rest before the sleeve tears from the chest.
    // Share the excess with the arm and keep the hand, and whatever it holds, exactly where it was.
    template<class TMemory>
    void EaseCollars(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref)
    {
        static const FName Collars[]={TEXT("clavicle_l"),TEXT("clavicle_r")};
        const int32 Chest=Ref.FindBoneIndex(TEXT("spine_05"));
        if (!Pose.IsValidIndex(Chest)) return;
        const FQuat BindChest=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Chest).GetRotation();
        for (int32 I=0;I<2;++I)
        {
            const int32 Collar=Ref.FindBoneIndex(Collars[I]), Top=Ref.FindBoneIndex(Arms[I].Upper);
            const int32 Mid=Ref.FindBoneIndex(Arms[I].Lower), End=Ref.FindBoneIndex(Arms[I].End);
            if (!Pose.IsValidIndex(Collar) || !Pose.IsValidIndex(Top) || !Pose.IsValidIndex(Mid) || !Pose.IsValidIndex(End)) continue;
            const FVector Rest=(Pose[Chest].GetRotation()*BindChest.Inverse()).RotateVector(
                FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Top).GetLocation()-
                FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Collar).GetLocation()).GetSafeNormal();
            const FVector Live=(Pose[Top].GetLocation()-Pose[Collar].GetLocation()).GetSafeNormal();
            const double Angle=FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(Rest,Live),-1.,1.)));
            // Untouched up to 12 degrees, then eased towards 24 without a visible stop.
            constexpr double Free=12., Span=12.;
            if (Angle<=Free) continue;
            const double Kept=Free+Span*(1.-FMath::Exp(-(Angle-Free)/Span));
            const FQuat Back=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(Live,Rest),1.-Kept/Angle);
            const FTransform Hand=Pose[End];
            const FVector Wrist=Hand.GetLocation();
            const FVector Elbow=Pose[Mid].GetLocation()-(Pose[Top].GetLocation()+Wrist)*.5;
            TransformBranch(Pose,Ref,Collar,Back,Pose[Collar].GetLocation());
            TMemory Memory;
            Reach(Pose,Ref,Arms[I],Wrist,Elbow,1.f,0.,0.,Memory,0.,true);
            TransformBranch(Pose,Ref,End,Hand.GetRotation()*Pose[End].GetRotation().Inverse(),Pose[End].GetLocation());
        }
    }
}

// Carry (approved 2026-12-18): every weapon is carried up in the right hand beside the head,
// over the GASP or Gesture 11 gait. The old one-hand carry at the side and the low and high ready studies were
// retired the same day.
#if !UE_BUILD_SHIPPING
#include "ShadyportCarryStudy.h"
#endif
#include "ShadyportCarryLimits.inl"
namespace ShadyportReady
{
#if !UE_BUILD_SHIPPING
    TAutoConsoleVariable<int32> CVarLowTorso(TEXT("Shadyport.LowTorso"),1,TEXT("Crouched, shots raise only the arms. Set to 0 to compare with the torso rising."));
    TAutoConsoleVariable<float> CVarUp(TEXT("Shadyport.CarryUp"),84.f,TEXT("Degrees the carried weapon points above the horizon, held up in the right hand beside the head."));
#endif
    double UpDegrees()
    {
#if UE_BUILD_SHIPPING
        return 84.;
#else
        return FMath::Clamp(double(CVarUp.GetValueOnAnyThread()),0.,88.);
#endif
    }

    // Drawing and holstering the KA-47: with the hand at the hip the forearm ran along the stock and through it.
    // The wrist turns the butt away from the arm, on the weapon's own axes, and the hand keeps its grip.
    void ClearStock(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,double Weight,double Stride,int32 GripBone,const FQuat& Hold)
    {
        const int32 Hand=Ref.FindBoneIndex(Arms[1].End);
        if (Weight<=.001 || !Pose.IsValidIndex(Hand) || !Pose.IsValidIndex(GripBone)) return;
        const FQuat Weapon=Pose[GripBone].GetRotation()*Hold;
        const FQuat Turn=FQuat(FVector::RightVector,FMath::DegreesToRadians(36.)*Weight)*
            FQuat(FVector::UpVector,FMath::DegreesToRadians(FMath::Lerp(24.,32.,Stride))*Weight);
        TransformBranch(Pose,Ref,Hand,Weapon*Turn*Weapon.Inverse(),Pose[Hand].GetLocation());
    }

    // The up carry: the weapon stands up in the right hand beside the head, muzzle to the sky,
    // grip at shoulder height and the elbow down. The left arm keeps the gait's swing. It is laid over the
    // sight pose and the draw gesture, with a weight that falls as the sights come up.
    void ApplyUp(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,double Weight,int32 GripBone,const FQuat& Hold,int32 Design)
    {
        if (Weight<=.001) return;
        // The KA-47's stock is long: the elbow opens away from it, and the barrel leans a little further forward
        // so the wrist stays inside its range.
        const bool bLongStock=Design==4;
        const int32 Shoulder[2]={Ref.FindBoneIndex(Arms[0].Upper),Ref.FindBoneIndex(Arms[1].Upper)};
        const int32 Elbow=Ref.FindBoneIndex(Arms[1].Lower), Hand=Ref.FindBoneIndex(Arms[1].End);
        if (!Pose.IsValidIndex(Shoulder[0]) || !Pose.IsValidIndex(Shoulder[1]) || !Pose.IsValidIndex(Elbow) ||
            !Pose.IsValidIndex(Hand) || !Pose.IsValidIndex(GripBone)) return;
        // Component space: +Y faces the runner's front, X is lateral (left) and Z is up.
        const FVector Right=Pose[Shoulder[1]].GetLocation();
        const FVector Across=(Pose[Shoulder[0]].GetLocation()-Right).GetSafeNormal();
        if (Across.IsNearlyZero()) return;
        const FVector Forward=FVector::CrossProduct(FVector::UpVector,Across).GetSafeNormal();
        // The weapon: barrel to the sky with a slight forward lean, its top towards the runner's back.
        const double Elevation=FMath::DegreesToRadians(UpDegrees()-(bLongStock ? 10. : 0.));
        const FVector Barrel=(Forward*FMath::Cos(Elevation)+FVector::UpVector*FMath::Sin(Elevation)).GetSafeNormal();
        const FVector Top=FVector::VectorPlaneProject(-Forward,Barrel).GetSafeNormal();
        const FQuat Weapon=FRotationMatrix::MakeFromXZ(Barrel,Top).ToQuat();
        // The grip bone carries the weapon through Hold, so the bone turns to Weapon * Hold^-1.
        const FQuat GripGoal=(Weapon*Hold.Inverse()).GetNormalized();
        const FQuat Delta=GripGoal*Pose[GripBone].GetRotation().Inverse();
        const FQuat HandGoal=(Delta*Pose[Hand].GetRotation()).GetNormalized();
        // Grip just in front of the shoulder and a little outside it, at collar height.
        const FVector Goal=Right+Forward*27.-Across*6.-FVector::UpVector*8.;
        const FVector Target=FMath::Lerp(Pose[Hand].GetLocation(),Goal,Weight);
        const FVector Bend=-FVector::UpVector-Across*(bLongStock ? .85 : .35);
        struct { FVector Point=FVector::ZeroVector; bool bValid=false; } Memory;
        // Fade the elbow pole with the grip so the stride owns the bend at release.
        Reach(Pose,Ref,Arms[1],Target,Bend,float(Weight),0.,0.,Memory,0.,true);
        const FQuat Turn=FQuat::Slerp(Pose[Hand].GetRotation(),HandGoal,Weight).GetNormalized();
        TransformBranch(Pose,Ref,Hand,Turn*Pose[Hand].GetRotation().Inverse(),Pose[Hand].GetLocation());
    }
}

void UShadyportBodyMesh::SetCarry(bool bCarry,bool bThrowing,float Dt)
{
    LowHold=FMath::FInterpConstantTo(LowHold,bThrowing ? 0.f : 1.f,Dt,1.f/.2f);
    CarryWeight=FMath::FInterpConstantTo(CarryWeight,bCarry ? 1.f : 0.f,Dt,1.f/.16f);
}

void UShadyportBodyMesh::UpdateFacing(float ActorYaw,float Dt)
{
    const auto* Runner=Cast<AShadyportCharacter>(GetOwner());
    const double Turn=bFacingReady ? FRotator::NormalizeAxis(ActorYaw-LastActorYaw) : 0.;
    LastActorYaw=ActorYaw;
    // Aim and fire keep the body locked to the view. A jump this large is a spawn or a teleport.
    bStrafing=ShootTarget>0.f || (Runner && Runner->bUseControllerRotationYaw && Runner->IsLocallyControlled());
    if (Runner && (Runner->PreparingThrow() || Runner->HoldingThrow() || Runner->WindingUp() ||
        (Runner->ThrowPoseAge()>=0. && Runner->ThrowPoseAge()<.36)))
    {
        bStrafing=true;
        Facing=FacingSpeed=0.;
    }
    if (!bFacingReady || IsSimulatingPhysics() || Dt>.1f || FMath::Abs(Turn)>100.)
    {
        bFacingReady=true;
        Facing=FacingSpeed=0.;
        return;
    }
    if (!bStrafing) Facing=FRotator::NormalizeAxis(Facing-Turn);
    // Critically damped and integrated exactly, so the turn reads the same at any frame rate.
    const double Omega=bStrafing ? 34. : 20.;
    const double Decay=FMath::Exp(-Omega*Dt), Push=FacingSpeed+Omega*Facing;
    Facing=(Facing+Push*Dt)*Decay;
    FacingSpeed=(FacingSpeed-Omega*Push*Dt)*Decay;
    if (FMath::Abs(Facing)<.01 && FMath::Abs(FacingSpeed)<.5) Facing=FacingSpeed=0.;
}

void UShadyportBodyMesh::BeginStrideBlend()
{
    if (!WasRecentlyRendered() || IsSimulatingPhysics()) return;
    // A quick reversal starts from the visible blend, before procedural IK.
    const auto& Local=GetBoneSpaceTransforms();
    if (PreviousStride.Num()==Local.Num())
    {
        const float Alpha=FMath::SmoothStep(0.f,.15f,BlendAge);
        for (int32 I=0;I<Local.Num();++I) PreviousStride[I].BlendWith(Local[I],Alpha);
    }
    else PreviousStride=Local;
    BlendAge=0.f;
}

void UShadyportBodyMesh::UpdateLocomotion(bool bCrouched,float Speed,float StrideYaw,const FVector& GroundVelocity,float Dt)
{
    PoseDelta=Dt;
    const int32 Clip=Motion.Clip();
    const bool bStride=Clip==Gesture11::Run || Clip==Gesture11::Sprint || Clip==Gesture11::RunBack;
    // Fade through the 160 ms gait transition. Low poses keep their own authored layer.
    CarryStride=bCrouched ? 0.f :
        FMath::FInterpConstantTo(CarryStride,bStride ? 1.f : 0.f,Dt,6.25f);
    BlendAge+=Dt;
    if (BlendAge>=.15f) PreviousStride.Reset();
    const float ForwardSpeed=GroundVelocity.Y;
    const float RunTarget=!bCrouched ? FMath::SmoothStep(330.f,470.f,ForwardSpeed) : 0.f;
    RunWeight=FMath::Lerp(RunWeight,RunTarget,1.f-FMath::Exp(-22.f*Dt));
    RunPhase=FMath::Frac(RunPhase+FMath::Min(2.35f,FMath::Max(0.f,ForwardSpeed)/272.f)*Dt);
    const float GroundWeight=bCrouched ? 1.f : 0.f;
    CrouchWeight=FMath::Lerp(CrouchWeight,GroundWeight,1.f-FMath::Exp(-16.f*Dt));
    CrouchUpperRaw=FMath::FInterpConstantTo(CrouchUpperRaw,GroundWeight,Dt,1.f/.3f);
    CrouchUpper=FMath::SmoothStep(0.f,1.f,CrouchUpperRaw);
    // A mirrored (left-handed) body reverses lateral motion afterwards; feed it reversed so it reads the right way.
    const float Lateral=MirrorWeight>.5f ? -1.f : 1.f;
    // Filter the vector as a whole so a reversal shortens the step through zero.
    const FVector Travel=bCrouched
        ? FVector(GroundVelocity.X*Lateral,GroundVelocity.Y,GroundVelocity.Z).GetSafeNormal2D()*FMath::Clamp(Speed/180.f,0.f,1.f) : FVector::ZeroVector;
    StepDirection=FMath::Lerp(StepDirection,Travel,1.f-FMath::Exp(-16.f*Dt));
    LegYaw=FMath::Lerp(LegYaw,StrideYaw*Lateral,1.f-FMath::Exp(-14.f*Dt));
    if (!Travel.IsZero()) Cycle=FMath::Fmod(Cycle+Speed*Dt*.042f,2.f*PI);
}

float UShadyportBodyMesh::ShoulderHeight() const
{
    // Feet-relative. Crouching lowers the held weapon by 21 cm, so the camera drops the same and keeps its height over it.
    constexpr float Standing=92.f+68.f, Crouched=Standing-21.f;
    return FMath::Lerp(Standing,Crouched,CrouchWeight);
}

void UShadyportBodyMesh::SetAim(float Pitch,float Weight,const FQuat& Grip,float Dt,bool bInstant)
{
    Pitch=FMath::Clamp(FRotator::NormalizeAxis(Pitch),-85.f,85.f);
    // Remote pitch arrives quantised. Locally the barrel must match the view on the shot frame.
    AimPitch=bInstant ? Pitch : FMath::FInterpTo(AimPitch,Pitch,Dt,22.f);
    AimWeight=FMath::FInterpTo(AimWeight,FMath::Clamp(Weight,0.f,1.f),Dt,11.f);
    if (AimWeight<.001f) AimWeight=0;
    AimGrip=Grip;
}

void UShadyportBodyMesh::SetUpCarry(bool bWant,float Dt)
{
    // Linear ramp read through a smoothstep: the hold leaves and settles without the exponential snap.
    UpLinear=FMath::FInterpConstantTo(UpLinear,bWant ? 1.f : 0.f,Dt,bWant ? 1.f/.28f : 1.f/.2f);
}

bool UShadyportBodyMesh::ClosingPump() const
{
    return ShotPump.At>=0. || (!Load.bOn && Load.Ended>=0. && Load.Tick-Load.Ended<ShadyportPump::Return+(Load.bStroke ? ShadyportPump::Stroke : 0.));
}

void UShadyportBodyMesh::UpdateLoad(const AShadyportCharacter& Runner)
{
    using namespace ShadyportPump;
    const double Now=Runner.Clock(), Length=ShadyportFps::ReloadSeconds(Design);
    const double Dt=FMath::Clamp(Now-Load.Tick,0.,.1);
    if (Runner.DesignIndex()!=Design || Runner.Utility || Runner.HasCase() || !Runner.OnFootNow() || Runner.Downed() ||
        Runner.ShowConsumeGesture() || (HandGesture.Model!=INDEX_NONE && HandGesture.Model!=Design))
    {
        Load={};
        return;
    }
    Load.Tick=Now;
    Load.Body=FMath::Lerp(ShadyportReload::Running(Runner.ReloadUntil,Now,Design) && ShootTarget<.5f ? 1. : 0.,Load.Body,FMath::Exp(-Dt/.06));
    if (ShadyportReload::Running(Runner.ReloadUntil,Now,Design))
    {
        // Only the owner and the server know the count. The others are told that more shells follow.
        const bool bKnown=Runner.HasAuthority() || Runner.IsLocallyControlled();
        const double Start=Runner.ReloadUntil-Length;
        if (!Load.bOn) { Load.Fore=Load.Ended>=0. ? Load.Fore : ShootWeight; Load.bEmpty=bKnown ? Runner.Ammo()==0 : Runner.bReloadChain; Load.Shells=0; Load.Arm.Reset(); }
        if (!Load.bOn || FMath::Abs(Start-Load.Start)>.5*Length)
        {
            if (Load.bOn) { ++Load.Shells; Load.bEmpty=true; }
            Load.From=Load.Hand;
            Load.StartWeight=Load.Weight;
            Load.bFalling=false;
            // Another player's clock can run behind the server's. The shell then starts as it arrives, not at a time still to come.
            Load.Lag=FMath::Max(0.,Start-Now);
        }
        Load.bOn=true;
        Load.Ended=-1.;
        Load.Start=Start;
        Load.Until=Runner.ReloadUntil;
        Load.Phase=FMath::Clamp((Now+Load.Lag-Start)/Length,0.,1.);
        // The free hand is by the belt already. From the fore-end it has further to go.
        Load.Weight=FMath::Lerp(Load.StartWeight,1.,FMath::SmoothStep(0.,.38,Load.Phase));
        Load.Back=FMath::Max(0.,Load.Back-Dt*60.);
        Load.bShell=ShellShown(Load.Phase);
        return;
    }
    if (Load.bOn)
    {
        const bool bWhole=Now+Load.Lag>=Load.Until-(Runner.HasAuthority() || Runner.IsLocallyControlled() ? .03 : .1);
        Load.bOn=false;
        Load.Ended=Now-Dt;
        Load.EndWeight=Load.Weight;
        Load.bStroke=bWhole && Load.bEmpty;
        bLoadCued=false;
        Load.Stroke=1.;
        // Cut short, the hand runs on a little instead of stopping dead.
        if (bWhole) Load.Speed=FVector::ZeroVector;
        // Cut short: the shell still between the fingers falls.
        Load.bFalling=!bWhole && Load.bShell && Load.Phase<.5*(AtGate+Seated) && HeldModel.IsValid();
        if (Load.bFalling) Load.Drop=Load.Shell*HeldModel->GetComponentTransform();
        Load.bShell=Load.bFalling;
    }
    if (Load.Ended<0.) return;
    Load.Fore=FMath::Min(1.,Load.Fore+Dt/.12);
    const double Since=Now-Load.Ended, Closed=Return+(Load.bStroke ? Stroke : 0.);
    Load.Weight=Load.EndWeight*(Load.Speed.IsZero() ? 1.-FMath::SmoothStep(0.,Return,Since) : FMath::Max(0.,1.-Since/Return));
    constexpr double Run=.045;
    Load.Hand.AddToTranslation(Load.Speed*Run*(FMath::Exp(-FMath::Max(0.,Since-Dt)/Run)-FMath::Exp(-Since/Run)));
    // A shot does not wait for the pump.
    if (ShootRecoil>0.f || !Load.bStroke) Load.Stroke=FMath::Max(0.,Load.Stroke-Dt/.06);
    Load.Back=Load.bStroke ? ShadyportPump::Back(Since)*Load.Stroke : 0.;
    if (Load.bStroke && Load.Stroke>=1. && !bLoadCued && Since>=Cue(Return,Stroke))
    {
        bLoadCued=true;
        PumpCue=1;
    }
    if (Load.bFalling) { if (Since>.55) Load.bFalling=Load.bShell=false; }
    else if (Since>=Closed) Load={};
}

void UShadyportBodyMesh::UpdateShotPump(const AShadyportCharacter& Runner)
{
    using namespace ShadyportPump;
    // The owner and the server keep the time of the shot, the others the time it reached them.
    const double Now=Runner.Clock(), Shot=FMath::Max(Now-Runner.ShotAge(),Runner.RemoteAt), Dt=FMath::Clamp(Now-ShotPump.Tick,0.,.1);
    ShotPump.Tick=Now;
    if (Runner.DesignIndex()!=Design || Runner.Utility || Runner.HasCase() || !Runner.OnFootNow() || Runner.Downed() ||
        Runner.ShowConsumeGesture() || (HandGesture.Model!=INDEX_NONE && HandGesture.Model!=Design))
    {
        // A shot from another weapon never works this one.
        ShotPump.At=-1.;
        ShotPump.Back=0.;
        ShotPump.Seen=Shot;
        PumpCue=-1;
        return;
    }
    if (Shot>ShotPump.Seen+.001)
    {
        ShotPump.Seen=Shot;
        ShotPump.At=Shot;
        ShotPump.bCued=false;
        PumpCue=-1;
    }
    if (Load.bOn)
    {
        // The reload came first: its closing stroke is this shot's.
        if (ShotPump.At>=0.) Load.bEmpty=true;
        ShotPump.At=-1.;
        ShotPump.Back=FMath::Max(0.,ShotPump.Back-Dt*60.);
        PumpCue=-1;
        return;
    }
    if (ShotPump.At>=0. && Now-ShotPump.At>=ShotWait+ShotStroke) ShotPump.At=-1.;
    ShotPump.Back=ShotPump.At>=0. ? ShadyportPump::Back(Now-ShotPump.At,ShotWait,ShotStroke) : 0.;
    if (ShotPump.At>=0. && !ShotPump.bCued && Now-ShotPump.At>=Cue(ShotWait,ShotStroke))
    {
        ShotPump.bCued=true;
        PumpCue=1;
    }
}

void UShadyportBodyMesh::SetShellParts(UStaticMeshComponent* Fore,UStaticMeshComponent* Hull,UStaticMeshComponent* Head)
{
    ForeEnd=Fore;
    ShellHull=Hull;
    ShellHead=Head;
}

bool UShadyportBodyMesh::SetMagParts(UStaticMeshComponent* Piece,UStaticMeshComponent* Style,const FTransform& Bind)
{
    MagPiece=Piece;
    MagStyle=Style;
    MagBind=Bind;
    return Magazine.bOn;
}

void UShadyportBodyMesh::UpdateMag(const AShadyportCharacter& Runner)
{
    const double Now=Runner.Clock(), Dt=FMath::Clamp(Now-Magazine.Tick,0.,.1);
    Magazine.Tick=Now;
    if (!Runner.OnFootNow() || Runner.Downed() || Runner.HasCase() || Runner.ShowConsumeGesture()) { Magazine={}; return; }
    if (Runner.DesignIndex()==ShadyportMag::Design && !Runner.Utility && Runner.ReloadUntil>Now)
    {
        Magazine.bOn=true;
        Magazine.Until=Runner.ReloadUntil;
        Magazine.Phase=FMath::Clamp(1.-(Runner.ReloadUntil-Now)/ShadyportFps::ReloadSeconds(ShadyportMag::Design),0.,1.);
        Magazine.Weight=ShadyportMag::Hand(Magazine.Phase);
        return;
    }
    // Cut short: the hand leaves from where it was instead of jumping to the next pose.
    Magazine.bOn=false;
    Magazine.Weight=FMath::Max(0.,Magazine.Weight-Dt/.18);
}

void UShadyportBodyMesh::PlaceShell()
{
    if (auto* Fore=ForeEnd.Get())
    {
        Fore->SetRelativeTransform(FTransform(FVector(-PumpBack(),0.,0.)));
        if (Fore->bHiddenInGame) Fore->SetHiddenInGame(false);
    }
    auto* Hull=ShellHull.Get();
    auto* Head=ShellHead.Get();
    if (!Hull || !Head) return;
    if (Hull->bHiddenInGame==Load.bShell) Hull->SetHiddenInGame(!Load.bShell);
    if (Head->bHiddenInGame==Load.bShell) Head->SetHiddenInGame(!Load.bShell);
    if (!Load.bShell) return;
    // The basic cylinder stands on Z. The brass closes the rear of the hull, slightly wider.
    static const FQuat Lie=FQuat::FindBetweenNormals(FVector::UpVector,FVector::ForwardVector);
    const FTransform Red(Lie,FVector::ZeroVector,FVector(.021,.021,.055)), Brass(Lie,FVector(-2.6,0.,0.),FVector(.0235,.0235,.017));
    if (!Load.bFalling)
    {
        Hull->SetRelativeTransform(Red*Load.Shell);
        Head->SetRelativeTransform(Brass*Load.Shell);
        return;
    }
    const double Fall=Load.Tick-Load.Ended;
    FTransform At=Load.Drop;
    At.AddToTranslation(FVector(0.,0.,-490.*Fall*Fall));
    At.SetRotation(At.GetRotation()*FRotator(-Fall*260.,0.,Fall*90.).Quaternion());
    Hull->SetWorldTransform(Red*At);
    Head->SetWorldTransform(Brass*At);
}

void UShadyportBodyMesh::SetShootPose(const UAnimSequence* Clip,float Weight,float Recoil,float Dt)
{
    ShootClip=Clip;
    const float Target=Clip ? FMath::Clamp(Weight,0.f,1.f) : 0.f;
    const int32 Mode=Motion.Clip()==Gesture11::StartStop
        ? (Motion.Seconds()<2.98 ? Gesture11::Walk : Gesture11::Idle) : Motion.Clip();
    ShootTarget=Target;
    // The shells go in with the weapon at the shoulder, as when it fires, until the hand is back on the fore-end.
    const auto* Loader=Cast<AShadyportCharacter>(GetOwner());
    const bool bShells=Loader && Loader->DesignIndex()==ShadyportPump::Design && !Loader->Utility && !Loader->HasCase() && Loader->OnFootNow() &&
        (ShadyportReload::Running(Loader->ReloadUntil,Loader->Clock(),ShadyportPump::Design) || ClosingPump());
    const float Raised=Clip && bShells ? 1.f : Target;
    FreeArm.Tick(Mode,Raised,Dt,Motion.Stride());
    // The world rig shares one reversible 215 ms envelope across the chest,
    // both shoulders and both hands.
    if (HandGesture.Initialized) ShootWeight=float(FreeArm.Focus);
    else
    {
        // A shot raises it at once. A reload takes the time the hand needs to reach the belt, and starts from rest.
        if (Raised>Target)
        {
            if (Load.Rise<=0.) Load.RiseFrom=ShootWeight;
            Load.Rise=FMath::Min(1.,Load.Rise+double(Dt)/.25);
            ShootWeight=float(FMath::Lerp(Load.RiseFrom,1.,FMath::SmoothStep(0.,1.,Load.Rise)));
        }
        else
        {
            Load.Rise=0.;
            ShootWeight=FMath::FInterpTo(ShootWeight,Target,Dt,Target>ShootWeight ? 20.f : 7.f);
        }
        if (ShootWeight<.001f) ShootWeight=0;
    }
    ShootRecoil=Recoil;
}

bool UShadyportBodyMesh::SampleShootPose(const FReferenceSkeleton& Ref)
{
    const UAnimSequence* Clip=ShootClip.Get();
    const int32 Root=Ref.FindBoneIndex(TEXT("spine_01"));
    if (!Clip || Root==INDEX_NONE) return false;
    if (CachedShootClip.Get()!=Clip || ShootLocal.Num()!=Ref.GetNum())
    {
        // Sample the first frame once per clip. Bones are matched by name so the
        // shared mannequin clips also drive bodies built on a compatible skeleton.
        CachedShootClip=Clip;
        const USkeleton* Source=Clip->GetSkeleton();
        if (!Source) return false;
        const FReferenceSkeleton& ClipRef=Source->GetReferenceSkeleton();
        const FAnimExtractContext Start(0.0);
        ShootLocal.SetNum(Ref.GetNum());
        ShootTracked.Init(false,Ref.GetNum());
        TArray<FQuat> Component;
        Component.SetNum(Ref.GetNum());
        for (int32 Bone=0;Bone<Ref.GetNum();++Bone)
        {
            ShootLocal[Bone]=Ref.GetRefBonePose()[Bone].GetRotation();
            const int32 ClipBone=ClipRef.FindBoneIndex(Ref.GetBoneName(Bone));
            if (ClipBone!=INDEX_NONE)
            {
                FTransform Local;
                Clip->GetBoneTransform(Local,FSkeletonPoseBoneIndex(ClipBone),Start,false);
                ShootLocal[Bone]=Local.GetRotation();
                ShootTracked[Bone]=true;
            }
            const int32 Parent=Ref.GetParentIndex(Bone);
            Component[Bone]=Parent==INDEX_NONE ? ShootLocal[Bone] : Component[Parent]*ShootLocal[Bone];
        }
        ShootRoot=Component[Root];
    }
    return true;
}

// The right fingers close round the grip as they do at the sights. The gait clips leave that hand open.
void UShadyportBodyMesh::CloseGrip(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,double Weight)
{
    if (Weight<=.001 || Pose.Num()!=Ref.GetNum() || !SampleShootPose(Ref)) return;
    for (const TCHAR* Finger:{TEXT("thumb"),TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky")})
        for (const TCHAR* Joint:{TEXT("metacarpal"),TEXT("01"),TEXT("02"),TEXT("03")})
        {
            const int32 Bone=Ref.FindBoneIndex(*FString::Printf(TEXT("%s_%s_r"),Finger,Joint));
            if (!Pose.IsValidIndex(Bone) || !ShootTracked[Bone]) continue;
            const FQuat Parent=Pose[Ref.GetParentIndex(Bone)].GetRotation(), Now=Pose[Bone].GetRotation();
            const FQuat Wanted=Parent*FQuat::Slerp(Parent.Inverse()*Now,ShootLocal[Bone],Weight);
            TransformBranch(Pose,Ref,Bone,(Wanted*Now.Inverse()).GetNormalized(),Pose[Bone].GetLocation());
        }
}

void UShadyportBodyMesh::ApplyShootPose(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref)
{
    const int32 Root=Ref.FindBoneIndex(TEXT("spine_01"));
    if (!Pose.IsValidIndex(Root) || Pose.Num()!=Ref.GetNum() || !SampleShootPose(Ref)) return;
    const float W=ShootWeight;
    // Keep each bone's current offset from its parent and change only the rotations, so
    // bone lengths stay those of the body. The torso ignores the stride's pelvis twist.
    TArray<FTransform,TInlineAllocator<96>> Local;
    Local.SetNum(Pose.Num());
    for (int32 Bone=Root+1;Bone<Pose.Num();++Bone)
        if (Ref.BoneIsChildOf(Bone,Root)) Local[Bone]=Pose[Bone].GetRelativeTransform(Pose[Ref.GetParentIndex(Bone)]);
    Pose[Root].SetRotation(FQuat::Slerp(Pose[Root].GetRotation(),ShootRoot,W).GetNormalized());
    for (int32 Bone=Root+1;Bone<Pose.Num();++Bone)
    {
        if (!Ref.BoneIsChildOf(Bone,Root)) continue;
        FTransform Part=Local[Bone];
        if (ShootTracked[Bone]) Part.SetRotation(FQuat::Slerp(Part.GetRotation(),ShootLocal[Bone],W).GetNormalized());
        Pose[Bone]=Part*Pose[Ref.GetParentIndex(Bone)];
    }
}

// Keeps the head inside what a neck allows over the chest, measured from the reference pose like Tests/amplitudes.py.
// With the chest leaning, the sighted head would otherwise bend it past its range. X is lateral, Y forward, Z up.
static FQuat NeckRange(const FReferenceSkeleton& Ref,int32 Chest,int32 Head,const FQuat& ChestNow,const FQuat& HeadNow)
{
    const auto Bind=[&Ref](int32 Bone)
    {
        FQuat Turn=FQuat::Identity;
        for (;Bone!=INDEX_NONE;Bone=Ref.GetParentIndex(Bone)) Turn=Ref.GetRefBonePose()[Bone].GetRotation()*Turn;
        return Turn.GetNormalized();
    };
    const FQuat ChestTurn=ChestNow*Bind(Chest).Inverse(), HeadBind=Bind(Head);
    const FQuat Bend=ChestTurn.Inverse()*HeadNow*HeadBind.Inverse();
    const FVector Face=Bend.RotateVector(FVector::RightVector);
    const double Pitch=FMath::Asin(FMath::Clamp(-Face.Z,-1.,1.));
    const double Roll=FMath::Atan2(Bend.RotateVector(FVector::ForwardVector).Z,Bend.RotateVector(FVector::UpVector).Z);
    const double Up=FMath::DegreesToRadians(58.), Down=FMath::DegreesToRadians(48.), Side=FMath::DegreesToRadians(38.);
    if (Pitch>=-Up && Pitch<=Down && FMath::Abs(Roll)<=Side) return HeadNow;
    const FQuat Kept=FQuat(FVector::UpVector,-FMath::Atan2(Face.X,Face.Y))*
        FQuat(FVector::ForwardVector,-FMath::Clamp(Pitch,-Up,Down))*FQuat(FVector::RightVector,-FMath::Clamp(Roll,-Side,Side));
    return (ChestTurn*Kept*HeadBind).GetNormalized();
}

// Crouched, a shot or a reload moves only the arms: the spine and the neck keep the crouch, so the head and its
// hit area do not rise with every trigger pull. The hold comes over whole from the standing pose and keeps its place
// beside the head, so the barrel stays on the view.
void UShadyportBodyMesh::KeepLowTorso(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,TArrayView<const FTransform> Rest,double Weight) const
{
    static const FName Chain[]={TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_03"),TEXT("spine_04"),TEXT("spine_05"),TEXT("neck_01"),TEXT("neck_02")};
    const int32 Head=Ref.FindBoneIndex(TEXT("head"));
    if (Weight<=.001 || Rest.Num()!=Pose.Num() || !Pose.IsValidIndex(Head)) return;
    const FTransform Sighted=Pose[Head];
    FTransform Hands[2];
    FVector Elbows[2], Shoulders[2];
    for (int32 I=0;I<2;++I)
    {
        const int32 Top=Ref.FindBoneIndex(Arms[I].Upper), Mid=Ref.FindBoneIndex(Arms[I].Lower), End=Ref.FindBoneIndex(Arms[I].End);
        if (!Pose.IsValidIndex(Top) || !Pose.IsValidIndex(Mid) || !Pose.IsValidIndex(End)) return;
        Hands[I]=Pose[End];
        Shoulders[I]=Pose[Top].GetLocation();
        Elbows[I]=Pose[Mid].GetLocation()-Pose[End].GetLocation();
    }
    for (const FName Name:Chain)
    {
        const int32 Bone=Ref.FindBoneIndex(Name);
        if (!Pose.IsValidIndex(Bone)) continue;
        const FQuat Now=Pose[Bone].GetRotation();
        TransformBranch(Pose,Ref,Bone,(FQuat::Slerp(Now,Rest[Bone].GetRotation(),Weight)*Now.Inverse()).GetNormalized(),Pose[Bone].GetLocation());
    }
    // The eyes stay on the sights, as far as the neck allows.
    const int32 Chest=Ref.FindBoneIndex(TEXT("spine_05"));
    if (!Pose.IsValidIndex(Chest)) return;
    const FQuat Look=NeckRange(Ref,Chest,Head,Pose[Chest].GetRotation(),Sighted.GetRotation());
    TransformBranch(Pose,Ref,Head,(Look*Pose[Head].GetRotation().Inverse()).GetNormalized(),Pose[Head].GetLocation());
    FVector Shift=Pose[Head].GetLocation()-Sighted.GetLocation();
    // The crouch pushes the head ahead of the shoulders and turns the chest while strafing. Bring the weapon back
    // with the shoulder that stays furthest behind, so both hands still reach their grips.
    for (int32 I=0;I<2;++I)
    {
        const FVector Moved=Pose[Ref.FindBoneIndex(Arms[I].Upper)].GetLocation()-Shoulders[I];
        Shift.Y=FMath::Min(Shift.Y,Moved.Y);
        Shift.Z=FMath::Min(Shift.Z,Moved.Z);
    }
    for (int32 I=0;I<2;++I)
    {
        const int32 End=Ref.FindBoneIndex(Arms[I].End);
        FBendMemory Bend;
        // Aim the elbow at where the forearm lies straight behind the approved wrist.
        const FVector Goal=Hands[I].GetLocation()+Shift;
        const FVector Pole=Goal+Elbows[I]-Pose[Ref.FindBoneIndex(Arms[I].Upper)].GetLocation();
        Reach(Pose,Ref,Arms[I],Goal,Pole,1.f,0.,0.,Bend,0.,true);
        TransformBranch(Pose,Ref,End,(Hands[I].GetRotation()*Pose[End].GetRotation().Inverse()).GetNormalized(),Pose[End].GetLocation());
    }
}

void UShadyportBodyMesh::SetHandMirror(float Target,float Dt,bool bInstant)
{
    Target=FMath::Clamp(Target,0.f,1.f);
    // Same pace as the camera's shoulder swap, so the weapon changes hands while the lens crosses.
    MirrorLinear=bInstant ? Target : FMath::FInterpConstantTo(MirrorLinear,Target,Dt,1.f/.18f);
    MirrorWeight=FMath::SmoothStep(0.f,1.f,MirrorLinear);
}

void UShadyportBodyMesh::BuildMirror(const FReferenceSkeleton& Ref)
{
    MirrorMesh=GetSkeletalMeshAsset();
    const int32 Count=Ref.GetNum();
    // The whole body from the pelvis down and up changes sides; only the root stays.
    MirrorHips=Ref.FindBoneIndex(TEXT("pelvis"));
    MirrorSpine=MirrorHips;
    MirrorPartner.SetNum(Count);
    MirrorFix.SetNum(Count);
    MirrorUpper.Init(false,Count);
    TArray<FTransform> Bind;
    Bind.SetNum(Count);
    for (int32 Bone=0;Bone<Count;++Bone)
    {
        const int32 Parent=Ref.GetParentIndex(Bone);
        Bind[Bone]=Parent==INDEX_NONE ? Ref.GetRefBonePose()[Bone] : Ref.GetRefBonePose()[Bone]*Bind[Parent];
        MirrorUpper[Bone]=MirrorSpine!=INDEX_NONE && (Bone==MirrorSpine || Ref.BoneIsChildOf(Bone,MirrorSpine));
    }
    // Component space: X is lateral, so the body's plane of symmetry is X=0.
    const FMatrix Flip=FScaleMatrix(FVector(-1,1,1));
    for (int32 Bone=0;Bone<Count;++Bone)
    {
        int32 Partner=Bone;
        FString Name=Ref.GetBoneName(Bone).ToString();
        if (Name.Len()>2 && Name[Name.Len()-2]==TEXT('_'))
        {
            TCHAR& End=Name[Name.Len()-1];
            const TCHAR Swap=End==TEXT('l') ? TEXT('r') : End==TEXT('r') ? TEXT('l') : End==TEXT('L') ? TEXT('R') : End==TEXT('R') ? TEXT('L') : 0;
            if (Swap)
            {
                End=Swap;
                const int32 Found=Ref.FindBoneIndex(FName(*Name));
                if (Found!=INDEX_NONE && MirrorUpper[Found]==MirrorUpper[Bone]) Partner=Found;
            }
        }
        MirrorPartner[Bone]=Partner;
        // Fix * Bind(partner) * Flip == Bind(bone): the bind pose mirrors onto itself.
        MirrorFix[Bone]=Bind[Bone].ToMatrixWithScale()*Flip*Bind[Partner].ToMatrixWithScale().Inverse();
    }
    // HandGrip_R is a socket on the current bodies and a bone on older rigs.
    static const FName GripName(TEXT("HandGrip_R"));
    const USkeletalMeshSocket* Socket=MirrorMesh.Get() ? MirrorMesh->FindSocket(GripName) : nullptr;
    GripBone=Ref.FindBoneIndex(Socket ? Socket->BoneName : GripName);
    GripRight=Socket ? Socket->GetSocketLocalTransform() : FTransform::Identity;
    GripPartner=GripBone!=INDEX_NONE ? MirrorPartner[GripBone] : INDEX_NONE;
    if (GripBone!=INDEX_NONE && GripPartner!=GripBone)
    {
        // Socket to left hand, still reflected. PlaceHeldModel turns the model about its own side axis.
        GripLeft=GripRight.ToMatrixWithScale()*Bind[GripBone].ToMatrixWithScale()*Flip*Bind[GripPartner].ToMatrixWithScale().Inverse();
    }
}

void UShadyportBodyMesh::ApplyMirror(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref)
{
    if (MirrorMesh.Get()!=GetSkeletalMeshAsset() || MirrorPartner.Num()!=Ref.GetNum()) BuildMirror(Ref);
    if (!Pose.IsValidIndex(MirrorHips) || !Pose.IsValidIndex(MirrorSpine) || Pose.Num()!=Ref.GetNum()) return;
    // Mirror across the runner's own plane: the rifle stance's hip turn becomes the left-handed one.
    // UpdateLocomotion already reversed the lateral inputs, so strafes still read the right way.
    const FMatrix Flip=FScaleMatrix(FVector(-1,1,1));
    TArray<FTransform,TInlineAllocator<128>> Original,Mirrored;
    Original.SetNum(Pose.Num());
    Mirrored.SetNum(Pose.Num());
    for (int32 Bone=MirrorSpine;Bone<Pose.Num();++Bone)
    {
        if (!MirrorUpper[Bone]) continue;
        Original[Bone]=Pose[Bone];
        Mirrored[Bone]=FTransform(MirrorFix[Bone]*Pose[MirrorPartner[Bone]].ToMatrixWithScale()*Flip);
    }
    // Blend local transforms so the limbs keep their length while the hands cross.
    const float W=MirrorWeight;
    for (int32 Bone=MirrorSpine;Bone<Pose.Num();++Bone)
    {
        if (!MirrorUpper[Bone]) continue;
        const int32 Parent=Ref.GetParentIndex(Bone);
        const bool bInside=MirrorUpper[Parent];
        FTransform Local=Mirrored[Bone].GetRelativeTransform(bInside ? Mirrored[Parent] : Pose[Parent]);
        if (W<1.f)
        {
            FTransform Mixed;
            Mixed.Blend(Original[Bone].GetRelativeTransform(bInside ? Original[Parent] : Pose[Parent]),Local,W);
            Local=Mixed;
        }
        Pose[Bone]=Local*Pose[Parent];
        Pose[Bone].NormalizeRotation();
    }
}

void UShadyportBodyMesh::PlaceHeldModel(TArrayView<const FTransform> Pose,const FReferenceSkeleton& Ref)
{
    USceneComponent* Model=HeldModel.Get();
    if (!Model || Model->GetAttachParent()!=this || Model->GetAttachSocketName()!=NAME_None) return;
    if (MirrorMesh.Get()!=GetSkeletalMeshAsset() || MirrorPartner.Num()!=Ref.GetNum()) BuildMirror(Ref);
    if (!Pose.IsValidIndex(GripBone)) return;
    FTransform Hold=HeldGrip*GripRight*Pose[GripBone];
    if (MirrorWeight>0.f && Pose.IsValidIndex(GripPartner) && GripPartner!=GripBone)
    {
        // The model is not reflected: it turns about its own side axis (local Y), like a
        // left-handed shooter holding the same weapon. Barrel and top keep their mirrored directions.
        const FMatrix Side=FScaleMatrix(FVector(1,-1,1));
        FTransform Left(Side*HeldGrip.ToMatrixWithScale()*GripLeft);
        Left.NormalizeRotation();
        FTransform Mixed;
        Mixed.Blend(Hold,Left*Pose[GripPartner],MirrorWeight);
        Hold=Mixed;
    }
    Hold.SetScale3D(Model->GetRelativeScale3D());
    Model->SetRelativeTransform(Hold);
}

void UShadyportBodyMesh::ApplyAim(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,float Weight) const
{
    // HandGrip_R is a socket on the current bodies and a bone on older rigs.
    static const FName GripName(TEXT("HandGrip_R"));
    const USkeletalMeshSocket* Socket=GetSkeletalMeshAsset() ? GetSkeletalMeshAsset()->FindSocket(GripName) : nullptr;
    const int32 Grip=Ref.FindBoneIndex(Socket ? Socket->BoneName : GripName);
    if (!Pose.IsValidIndex(Grip)) return;
    const FQuat Hold=Socket ? Socket->GetSocketLocalTransform().GetRotation()*AimGrip : AimGrip;
    // Component space: +Y faces the runner's front, X is lateral and Z is up.
    const FVector Barrel=(Pose[Grip].GetRotation()*Hold).RotateVector(FVector::ForwardVector).GetSafeNormal();
    if (Barrel.Y<.2) return;
    // Correct the lateral bias of the held pose before mirroring. Move both
    // arm chains together, leaving the head, camera and damage volumes alone.
    const double Blend=FMath::SmoothStep(.35,1.,double(ShootWeight))*AimWeight*Weight;
    const double Yaw=FMath::Clamp(FMath::Atan2(Barrel.X,Barrel.Y),
        -FMath::DegreesToRadians(10.),FMath::DegreesToRadians(10.))*Blend;
    const FQuat Align(FVector::UpVector,Yaw);
    if (FMath::Abs(Yaw)>.0001)
    {
        static const FName Collars[]={TEXT("clavicle_l"),TEXT("clavicle_r")};
        for (const FName Collar : Collars)
        {
            const int32 Joint=Ref.FindBoneIndex(Collar);
            if (Pose.IsValidIndex(Joint)) TransformBranch(Pose,Ref,Joint,Align,Pose[Joint].GetLocation());
        }
    }
    const double Lateral=FMath::Clamp(Align.RotateVector(Barrel).X,-.95,.95);
    const double Plane=FMath::Sqrt(1.-Lateral*Lateral);
    const double Rise=FMath::Clamp(FMath::Sin(FMath::DegreesToRadians(double(AimPitch))),-Plane,Plane);
    // A turn about X changes only the elevation inside the sagittal plane.
    const double Current=FMath::Atan2(Barrel.Z,Align.RotateVector(Barrel).Y);
    const double Target=FMath::Atan2(Rise,FMath::Sqrt(FMath::Max(0.,Plane*Plane-Rise*Rise)));
    const double Correction=FMath::Clamp(Target-Current,-FMath::DegreesToRadians(82.),FMath::DegreesToRadians(82.))*AimWeight*Weight;
    // The chest kicks up briefly after each shot, on top of the aim correction below.
    const int32 Chest=Ref.FindBoneIndex(TEXT("spine_05"));
    if (ShootRecoil>0.f && Pose.IsValidIndex(Chest))
        TransformBranch(Pose,Ref,Chest,FQuat(FVector::ForwardVector,FMath::DegreesToRadians(3.2*ShootRecoil*AimWeight)),
            Pose[Chest].GetLocation());
    if (FMath::Abs(Correction)<1.e-4) return;
    // Spread the bend along the spine. The shares sum to one, so the barrel ends on the view pitch.
    static const FName Chain[]={TEXT("spine_01"),TEXT("spine_03"),TEXT("spine_05")};
    constexpr double Share[]={.22,.36,.42};
    double Left=Correction;
    for (int32 I=0;I<UE_ARRAY_COUNT(Chain);++I)
    {
        const int32 Bone=Ref.FindBoneIndex(Chain[I]);
        if (!Pose.IsValidIndex(Bone)) continue;
        const double Turn=I+1<UE_ARRAY_COUNT(Chain) ? Correction*Share[I] : Left;
        Left-=Turn;
        TransformBranch(Pose,Ref,Bone,FQuat(FVector::ForwardVector,Turn),Pose[Bone].GetLocation());
    }
}

void UShadyportBodyMesh::DrawIn(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref) const
{
    const FLimb& Arm=Arms[1];
    const int32 Wrist=Ref.FindBoneIndex(Arm.End);
    if (!Pose.IsValidIndex(Wrist)) return;
    // Measured along the sight: the hand comes back first, then the muzzle rises until the rest of the weapon fits.
    const double Pitch=FMath::DegreesToRadians(double(AimPitch));
    const FVector Sight(0.,FMath::Cos(Pitch),FMath::Sin(Pitch));
    const FVector From=Pose[Wrist].GetLocation();
    const double Hand=From.Y;
    const double Length=FMath::Max(12.,double(SightBarrel));
    const double Back=FMath::Clamp(Hand+Length-SightRoom,0.,FMath::Max(0.,Hand-22.));
    const double Fit=FMath::Clamp((SightRoom-(Hand-Back))/Length,0.,1.);
    const double Rise=FMath::Clamp(FMath::Acos(Fit),0.,FMath::Max(0.,FMath::DegreesToRadians(78.)-FMath::Max(0.,Pitch)));
    const double W=FMath::SmoothStep(0.,1.,double(ShootWeight))*AimWeight;
    if (W*(Back+Rise)<1.e-3) return;
    const double Raised=FMath::Sin(Rise);
    // Lower and further out as the muzzle rises, so the stock passes beside the ribs and the sight stays clear.
    const FVector Goal=From-Sight*Back+FVector(Arm.Side*7.,0.,-9.)*Raised;
    const FQuat Held=FQuat(FVector::ForwardVector,Rise*W)*Pose[Wrist].GetRotation();
    FBendMemory Bend;
    // A pistol has no handguard to find again: the free hand keeps its place on the grip.
    const FLimb& Free=Arms[0];
    const int32 Palm=Ref.FindBoneIndex(Free.End);
    const auto* Runner=Cast<AShadyportCharacter>(GetOwner());
    const bool bCup=Pose.IsValidIndex(Palm) && Runner && !ShadyportSupportGrip::HasHandguard(Runner->DesignIndex());
    const FTransform Cup=bCup ? Pose[Palm].GetRelativeTransform(Pose[Wrist]) : FTransform::Identity;
    Reach(Pose,Ref,Arm,FMath::Lerp(From,Goal,W),FVector(Arm.Side,-.35,-.8),float(W),0.,0.,Bend,0.,true);
    TransformBranch(Pose,Ref,Wrist,(Held*Pose[Wrist].GetRotation().Inverse()).GetNormalized(),Pose[Wrist].GetLocation());
    if (bCup)
    {
        const FTransform Place=Cup*Pose[Wrist];
        FBendMemory Other;
        Reach(Pose,Ref,Free,Place.GetLocation(),FVector(Free.Side,-.35,-.8),float(W),0.,0.,Other,0.,true);
        const FQuat Turn=FQuat::Slerp(Pose[Palm].GetRotation(),Place.GetRotation(),W).GetNormalized();
        TransformBranch(Pose,Ref,Palm,(Turn*Pose[Palm].GetRotation().Inverse()).GetNormalized(),Pose[Palm].GetLocation());
    }
}

void UShadyportBodyMesh::TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* TickFunction)
{
    // An occluded proxy can receive the replicated pose without refreshing its hand socket.
    // Keep the normal visibility budget outside the hold and its release frame.
    const auto* Runner=Cast<AShadyportCharacter>(GetOwner());
    // The closed cabin can occlude the driver for many frames (especially
    // the Wharf). The steering IK must still run on both network peers.
    const bool bDriving=Runner && Runner->Ride;
    if (Runner && Runner->DesignIndex()==ShadyportPump::Design && !Runner->Utility && !Runner->HasCase() && Runner->OnFootNow() &&
        ShadyportReload::Running(Runner->ReloadUntil,Runner->Clock(),ShadyportPump::Design))
        if (auto* Node=GetSingleNodeInstance())
            if (const auto* Clip=Cast<UAnimSequence>(Node->GetCurrentAsset()); Clip && Clip!=ReloadJog.Get())
            {
                // The shells are loaded by the hand alone. The shared clip would change a magazine in half a second.
                double Hold=.02;
#if !UE_BUILD_SHIPPING
                static double Tuned=-1.;
                static const bool bTuned=FParse::Value(FCommandLine::Get(),TEXT("ShellClip="),Tuned);
                if (bTuned) Hold=Tuned;
#endif
                SetPlayRate(0.f);
                SetPosition(float(Hold*Clip->GetPlayLength()),false);
            }
    // The fork moves in PostPhysics. Solve both arms after it on driver and observer.
    AActor* Bike=bDriving && Runner->RideSeat==0 && Runner->Ride->IsMotorcycle() ? Runner->Ride.Get() : nullptr;
    if (Bike!=RiderTickSource.Get())
    {
        if (auto* Previous=RiderTickSource.Get()) RemoveTickPrerequisiteActor(Previous);
        RiderTickSource=Bike;
        RiderSupport=RiderLiftLag=RiderCompression=0.f;
        if (Bike) AddTickPrerequisiteActor(Bike);
    }
    if (Bike)
    {
        const auto& Ride=*Runner->Ride;
        const double Speed=FMath::Abs(double(Ride.Speed));
        // A short body response delay separates the pull from the landing on both peers.
        RiderLiftLag=FMath::Lerp(RiderLiftLag,Ride.WheelieAlpha(),1.f-FMath::Exp(-10.f*DeltaTime));
        // Follow replicated fork travel with a slower release. The grip solver
        // bends the elbows as the shoulders move towards the anchored hands.
        // A rear-first landing loads the seat before the rider braces on
        // the bars. Extended wheels must not contribute to the impact.
        const float FrontLoad=FMath::Max(0.f,Ride.WheelStroke(0));
        const float RearLoad=FMath::Max(0.f,Ride.WheelStroke(1));
        const float Compression=FMath::SmoothStep(.35f,4.4f,FMath::Max(FrontLoad,.72f*RearLoad));
        const float Response=Compression>RiderCompression ? 26.f : 12.f;
        RiderCompression=FMath::Lerp(RiderCompression,Compression,1.f-FMath::Exp(-Response*DeltaTime));
        if (RiderLiftLag<.0001f) RiderLiftLag=0.f;
        // Start reaching just before rest. Retract rapidly on launch, including reverse.
        const float Goal=Ride.IsAirborne() || Ride.WheelieAlpha()>.001f ? 0.f :
            float(1.-FMath::SmoothStep(4.,105.,Speed));
        RiderSupport=FMath::FInterpConstantTo(RiderSupport,Goal,DeltaTime,Goal>RiderSupport ? 3.8f : 5.f);
    }
    // Behind the scope the own body is hidden, but its weapon still sets where the tracer starts.
    const bool bScoped=Runner && bOwnerNoSee && Runner->IsLocallyControlled();
    const bool bRefresh=bDriving || bScoped || (Runner && Runner->GetLocalRole()==ROLE_SimulatedProxy && Runner->TuckBlend>0.f);
    if (bRefresh || bWasTuckedProxy)
    {
        bWasTuckedProxy=bRefresh;
        TGuardValue<EVisibilityBasedAnimTickOption> Refresh(VisibilityBasedAnimTickOption,
            EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones);
        Super::TickComponent(DeltaTime,TickType,TickFunction);
        return;
    }
    Super::TickComponent(DeltaTime,TickType,TickFunction);
}

void UShadyportBodyMesh::FinalizeBoneTransform()
{
    if (PoseDelta>.1f || (RunWeight<.001f && CrouchWeight<.001f))
        for (int I=0;I<2;++I) Knees[I].bValid=false;
    const auto* Mesh=GetSkeletalMeshAsset();
    const auto* Runner=Cast<AShadyportCharacter>(GetOwner());
    FTransform CashCentre;
    float CashHeight=0.f, CashWeight=0.f;
    const bool bCash=bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner &&
        Runner->OnFootNow() && !Runner->Downed() && !CarFloored(*Runner) && !IsSimulatingPhysics() &&
        Runner->CashGrip(CashCentre,CashHeight,CashWeight);
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && Runner->Ride &&
        !Runner->Out() && !IsSimulatingPhysics())
    {
        const auto& Ref=Mesh->GetRefSkeleton();
        auto& Pose=GetEditableComponentSpaceTransforms();
        const int32 Hips=Ref.FindBoneIndex(TEXT("pelvis")), HeadIndex=Ref.FindBoneIndex(TEXT("head"));
        if (Pose.IsValidIndex(Hips) && Pose.IsValidIndex(HeadIndex))
        {
            const bool bDriver=Runner->RideSeat==0 && ShadyportDrivingPose::HasProfile(Runner->Ride->FleetIndex());
            const bool bRider=bDriver && ShadyportDrivingPose::IsRider(Runner->Ride->FleetIndex());
            const int32 Model=Runner->Ride->FleetIndex();
            const bool bPassenger=ShadyportPassengerPose::HasSeat(Model,Runner->RideSeat);
            const bool bRear=bPassenger && Runner->RideSeat==2;
            // Use the current motion bank's neutral take only. Never feed an
            // interrupted run or jump to seated IK, or restart the gait clock.
            if (bRider && Motion.Clip()==Gesture11::Idle && Motion.Sample(*Mesh))
                Motion.ApplyUpper(Ref,Pose,.32);
            if ((bDriver || bPassenger) && !bRider) ReclineDriver(Pose,Ref);
            const auto Fit=(bDriver || bPassenger) ? ShadyportPassengerPose::Fit(Model,Runner->RideSeat) : ShadyportDrivingPose::FFit{};
            // Centre the visible face on the same seat anchor used by the server, including on idle frames.
            const auto Bind=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,HeadIndex);
            const auto SeatMeshBounds=Mesh->GetImportedBounds();
            const double Scale=FMath::Clamp(SeatMeshBounds.BoxExtent.Z/91.,.86,1.15);
            FVector Face=Bind.GetLocation();
            Face.Z=SeatMeshBounds.Origin.Z+SeatMeshBounds.BoxExtent.Z-11.2*Scale;
            const FVector LocalFace=Bind.InverseTransformPosition(Face);
            if (bDriver || bPassenger) CentreDriver(Pose,Ref,Pose[HeadIndex].TransformPosition(LocalFace),Pose[Hips].GetLocation(),Scale,bRider);
            const FVector Offset=FVector(0,0,AShadyportCharacter::SeatMeshHeight)-
                Pose[HeadIndex].TransformPosition(LocalFace);
            const FVector Base=Pose[Hips].GetLocation()+Offset;
            TransformBranch(Pose,Ref,Hips,FQuat::Identity,Base);
            const double Height=bRider ? Runner->Ride->WheelieAlpha() : 0.;
            const double Transfer=bRider ? Height-RiderLiftLag : 0.;
            const FRiderLift RiderLift{Height,FMath::SmoothStep(0.,.15,Transfer),FMath::SmoothStep(0.,.19,-Transfer)*FMath::SmoothStep(0.,.42,Height),bRider ? double(RiderCompression) : 0.};
            const double Plant=bRider ? FMath::SmoothStep(0.,1.,double(RiderSupport)) : 0.;
            if (bRider)
            {
                LayerRider(Pose,Ref,Hips,*Runner->Ride,Scale,RiderLift);
                // Settle onto the narrow part of the saddle so the legs reach without stretching.
                if (Plant>0.)
                    TransformBranch(Pose,Ref,Hips,FQuat::Identity,Pose[Hips].GetLocation()+FVector(0,1.8,-5.2)*Plant);
            }
            // Base is the unshifted saddle anchor. The lateral hip shift must
            // never move the boot targets or feed back into the handlebar IK.
            for (int32 I=0;I<2;++I)
            {
                FBendMemory Memory;
                const double Side=Legs[I].Side;
                const FVector Foot=(bPassenger || bDriver) ? FVector(Side*(bRider ? 25. : bRear ? 8. : 14.),Fit.FootForward,Fit.FootHeight) : FVector(Side*14.,69.,-9.)*Scale;
                FVector TargetFoot=Base+Foot;
                FQuat GroundShoe=FQuat::Identity;
                const int32 Ankle=Ref.FindBoneIndex(Legs[I].End);
                const int32 Toe=Ref.FindBoneIndex(I==0 ? TEXT("ball_l") : TEXT("ball_r"));
                const bool Grounding=Plant>0. && Pose.IsValidIndex(Ankle) && Pose.IsValidIndex(Toe);
                if (Grounding)
                {
                    const auto BindFoot=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ankle);
                    const FQuat Shoe=FQuat(FVector::UpVector,FMath::DegreesToRadians(-Side*9.))*
                        FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-44.));
                    GroundShoe=Shoe*BindFoot.GetRotation();
                    const auto& Frame=GetComponentTransform();
                    FVector Landing(Side*28.,Base.Y+6.,AShadyportCharacter::SeatMeshHeight-Fit.Z-73.);
                    // Probe beneath the forefoot in mesh space, excluding the bike and rider.
                    const FVector Probe=Frame.TransformPosition(Landing+FVector(Side*3.,9.,0.));
                    FCollisionQueryParams Query(SCENE_QUERY_STAT(RiderSupport),false,Runner);
                    Query.AddIgnoredActor(Runner->Ride.Get());
                    FHitResult Hit;
                    if (GetWorld()->LineTraceSingleByChannel(Hit,Probe+FVector(0,0,20.),Probe-FVector(0,0,20.),ECC_WorldStatic,Query)
                        && Hit.ImpactNormal.Z>.65)
                        Landing.Z=Frame.InverseTransformPosition(Hit.ImpactPoint).Z;
                    Landing.Z+=ShoeClearance(*Mesh,BindFoot,Toe,Shoe);
                    TargetFoot=FMath::Lerp(TargetFoot,Landing,Plant);
                    TargetFoot.X+=Side*5.*4.*Plant*(1.-Plant);
                }
                Reach(Pose,Ref,Legs[I],TargetFoot,bRider ? FVector(Side*.37,1.,0.) : FVector(bRear ? 0. : Side*.36,1,1),1.f,0.,0.,Memory,0.);
                if (!bDriver)
                {
                    // Rest each wrist beside its thigh. Follow the actual knee
                    // height instead of using a fixed point above the seat.
                    const int32 Knee=Ref.FindBoneIndex(Legs[I].Lower);
                    if (Pose.IsValidIndex(Knee))
                    {
                        const FVector Thigh=Pose[Knee].GetLocation()-Base;
                        const FVector Rest=Base+FVector(Side*(bRear ? 14. : 17.)*Scale,
                            Thigh.Y*.56,Thigh.Z*.56+14.*Scale);
                        FBendMemory ArmMemory;
                        Reach(Pose,Ref,Arms[I],Rest,FVector(Side*.43,-.45,-1.),1.f,0.,0.,ArmMemory,0.,true);
                        AlignSeatedPalm(Pose,Ref,I,Thigh.GetSafeNormal(),FVector(-Side,0.,0.));
                    }
                }
                if (bDriver || bPassenger)
                {
                    if (bRider)
                    {
                        // Keep the ankle neutral relative to the IK calf on the peg.
                        const int32 Boot=Ref.FindBoneIndex(Legs[I].End);
                        if (Pose.IsValidIndex(Boot) && Pose.IsValidIndex(Ref.GetParentIndex(Boot)))
                        {
                            const FQuat Rest=Pose[Ref.GetParentIndex(Boot)].GetRotation()*Ref.GetRefBonePose()[Boot].GetRotation();
                            const FQuat BootPose=Grounding ? FQuat::Slerp(Rest,GroundShoe,Plant).GetNormalized() : Rest;
                            TransformBranch(Pose,Ref,Boot,BootPose*Pose[Boot].GetRotation().Inverse(),Pose[Boot].GetLocation());
                        }
                    }
                    else OrientDriverShoe(Pose,Ref,Legs[I],I==0 ? TEXT("ball_l") : TEXT("ball_r"),FVector(Side*.06,.99,.432));
                    if (bDriver) HoldWheel<FBendMemory>(Pose,Ref,I,WheelGrip(Runner->Ride->FleetIndex(),Runner->Ride->SteeringPose(),Side,Runner->Ride->RiderPitch(),Runner->Ride->Speed,Runner->Ride->RiderBar()),Scale,RiderLift);
                }
            }
        }
    }
    double DrumCarry=0.;
    bool bSampled=false;
    // Let the crouched gait drive the free arm until the shooting pose takes over.
    const bool LowCarry=Motion.CrouchStudy() && ShootClip.Get() && Runner &&
        !Runner->ShowConsumeGesture() && !Runner->HasCase();
    // The crouched torso stays with the gait through shots and reloads as well (KeepLowTorso). Throws still rise.
    float LowTorsoShare=LowCarry ? FMath::SmoothStep(0.f,1.f,LowHold) : 0.f;
#if !UE_BUILD_SHIPPING
    if (!ShadyportReady::CVarLowTorso.GetValueOnAnyThread()) LowTorsoShare=0.f;
#endif
    const float LowRest=LowCarry ? CrouchUpper*(1.f-ShootWeight*(1.f-LowTorsoShare)) : 0.f;
    const double Upper=!bMotionFree && Runner ? FMath::SmoothStep(0.,1.,double(CarryWeight))*
        (1.-Runner->TuckBlend)*(1.-FMath::Min(1.f,CrouchUpper-LowRest)) : 0.;
    // Reloading keeps the approved Gesture 11 stride: the legs and pelvis walk, the reload clip keeps the torso.
    // The compact jog below is only the fallback when the stride is not sampled.
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && Runner->OnFootNow() && !IsSimulatingPhysics())
    {
        const auto* Movement=Runner->GetCharacterMovement();
        const double GroundOffset=Movement->IsMovingOnGround() ? -FMath::Clamp(double(Movement->CurrentFloor.GetDistanceToFloor()),0.,4.) : 0.;
        auto& Animated=GetEditableComponentSpaceTransforms();
        bSampled=Motion.Apply(*Mesh,Animated,bMotionFree,GroundOffset);
        // No backwards crouch was authored. Keep the approved lift and redirect the swing.
        if (bSampled && Motion.BackwardLow>0. && Motion.Clip()==Gesture11::LowWalk)
        {
            const auto& Ref=Mesh->GetRefSkeleton();
            for (const FLimb& Leg:Legs)
            {
                const int32 Foot=Ref.FindBoneIndex(Leg.End);
                const FVector Ankle=Animated[Foot].GetLocation();
                FVector Goal=Ankle;
                Goal.Y*=1.-2.*Motion.BackwardLow;
                const FQuat Before=Animated[Foot].GetRotation();
                FBendMemory Bend;
                Reach(Animated,Ref,Leg,Goal,FVector(Leg.Side*.32,1,0),1.f,0.,0.,Bend,0.);
                TransformBranch(Animated,Ref,Foot,Before*Animated[Foot].GetRotation().Inverse(),Animated[Foot].GetLocation());
            }
        }
        if (bSampled && Movement->IsMovingOnGround()) ShadyportFootFloor::Keep(Animated,Mesh->GetRefSkeleton(),GroundOffset);
    }
    if (!bSampled && bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && Runner->OnFootNow() &&
        !IsSimulatingPhysics() && (JogWeight>0.f || RunWeight>.001f || PreviousStride.Num()>0 || CrouchWeight>.001f || FMath::Abs(LegYaw)>.15f))
    {
        const FReferenceSkeleton& Ref=Mesh->GetRefSkeleton();
        auto& Pose=GetEditableComponentSpaceTransforms();
        // Replace only leg rotations before the existing sprint and floor correction.
        const UAnimSequence* Jog=ReloadJog.Get();
        if (JogWeight>0.f && Jog && Jog->GetSkeleton() && Pose.Num()==Ref.GetNum())
        {
            const auto& Source=Jog->GetSkeleton()->GetReferenceSkeleton();
            const FAnimExtractContext Sample(double(JogTime),false);
            for (const FLimb& Leg:Legs)
            {
                for (FName Name:{Leg.Upper,Leg.Lower,Leg.End})
                {
                    const int32 Bone=Ref.FindBoneIndex(Name);
                    const int32 Track=Source.FindBoneIndex(Name);
                    if (Bone==INDEX_NONE || Track==INDEX_NONE) continue;
                    FTransform Local;
                    Jog->GetBoneTransform(Local,FSkeletonPoseBoneIndex(Track),Sample,false);
                    const FQuat Target=Pose[Ref.GetParentIndex(Bone)].GetRotation()*Local.GetRotation();
                    const FQuat Current=Pose[Bone].GetRotation();
                    const FQuat Delta=FQuat::Slerp(Current,Target,JogWeight)*Current.Inverse();
                    TransformBranch(Pose,Ref,Bone,Delta,Pose[Bone].GetLocation());
                }
            }
        }
        if (!PreviousStride.IsEmpty() && PreviousStride.Num()==Pose.Num() && Pose.Num()==Ref.GetNum())
        {
            // Recover local rotations before blending so the limbs keep their length.
            const float Alpha=FMath::SmoothStep(0.f,.15f,BlendAge);
            for (int32 I=Pose.Num()-1;I>0;--I)
            {
                const FTransform Local=Pose[I].GetRelativeTransform(Pose[Ref.GetParentIndex(I)]);
                Pose[I].Blend(PreviousStride[I],Local,Alpha);
            }
            for (int32 I=1;I<Pose.Num();++I) Pose[I]*=Pose[Ref.GetParentIndex(I)];
        }
        const int32 Hips=Ref.FindBoneIndex(TEXT("pelvis"));
        if (Pose.IsValidIndex(Hips))
        {
            // These are in-place poses. The character component supplies all displacement and collision.
            const auto& Floor=Runner->GetCharacterMovement()->CurrentFloor;
            const bool bSupported=Floor.IsWalkableFloor() && Runner->GetCharacterMovement()->IsMovingOnGround();
            const FVector Normal=bSupported ? GetComponentTransform().InverseTransformVectorNoScale(Floor.HitResult.ImpactNormal) : FVector::UpVector;
            const double FloorZ=bSupported ? -FMath::Clamp(double(Floor.GetDistanceToFloor()),0.,4.) : 0.;
            FVector Base=Pose[Hips].GetLocation();
            const double Scale=FMath::Clamp(Ref.GetRefBonePose()[Hips].GetTranslation().Size()/91.,.85,1.15);
            const double Ground=double(CrouchWeight);
            const float LowWeight=FMath::Clamp(float(Ground),0.f,1.f);
            const auto Run=Capture::Read(Capture::Sprint,RunPhase);
            const double Sprint=RunWeight*(1.-LowWeight);
            // Move the pelvis over the supporting leg and compress at double support.
            const double StepWeight=StepDirection.Size2D();
            const double SwingSide=FMath::Cos(Cycle);
            const FVector CrouchTarget=FVector(0,-12,60)+
                FVector(-3.2*SwingSide,0.,2.*SwingSide*SwingSide-1.)*StepWeight;
            Base=FMath::Lerp(Base,FVector(Run.Sway,0,Run.Hip-7.)*Scale,double(RunWeight));
            FVector Target=Base*(1.-Ground)+Scale*CrouchTarget*Ground;
            const double Pitch=22.*Ground+.45*Sprint*Run.Pitch;
            const FQuat PitchRotation(FVector::ForwardVector,FMath::DegreesToRadians(-Pitch));
            const FQuat RollRotation(FVector::RightVector,FMath::DegreesToRadians(-.7*Sprint*Run.ShoulderDelta));
            FVector AnimatedFeet[2];
            FQuat AnimatedSoles[2];
            for (int I=0;I<2;++I)
            {
                const int32 Foot=Ref.FindBoneIndex(Legs[I].End);
                AnimatedFeet[I]=Pose.IsValidIndex(Foot) ? Pose[Foot].GetLocation() : Base;
                AnimatedSoles[I]=Pose.IsValidIndex(Foot) ? Pose[Foot].GetRotation() : FQuat::Identity;
            }
            const double Twist=Run.Twist*Sprint*.45;
            const FQuat Torso(FVector::UpVector,FMath::DegreesToRadians(Twist));
            TransformBranch(Pose,Ref,Hips,Torso*RollRotation*PitchRotation,Target);

            const double Stride=FMath::Sin(Cycle);
            const FQuat StrideFacing(FVector::UpVector,FMath::DegreesToRadians(LegYaw*(1.f-LowWeight)));
            for (const FLimb& Leg:Legs)
            {
                const int32 Thigh=Ref.FindBoneIndex(Leg.Upper);
                if (Pose.IsValidIndex(Thigh))
                    TransformBranch(Pose,Ref,Thigh,StrideFacing,Target+StrideFacing.RotateVector(Pose[Thigh].GetLocation()-Target));
                const double Drive=FMath::Min(1.,LowWeight+Sprint);
                if (Drive<=.001) continue;
                const double Step=Stride*Leg.Side;
                const double Swing=FMath::Max(0.,SwingSide*Leg.Side);
                // Limit the inward step so the soles never cross during a strafe.
                const FVector CrouchFoot=
                    FVector(Leg.Side*14.+Step*StepDirection.X*7.,Step*StepDirection.Y*22.,0.);
                const double StepLift=Swing*Swing*StepWeight;
                const int I=Leg.Side>0 ? 0 : 1;
                const auto& Gait=Run.Legs[I];
                const FVector Foot=Scale*CrouchFoot;
                const FVector Bend=FVector(0,1,0)*Ground;
                const FVector Running=StrideFacing.RotateVector(FVector(Gait.Foot.X+Leg.Side*4.,Gait.Foot.Y,Gait.Foot.Z)*Scale);
                FVector Goal=FMath::Lerp(FMath::Lerp(AnimatedFeet[I],Running,double(RunWeight)),Foot,LowWeight);
                const int32 Ankle=Ref.FindBoneIndex(Leg.End);
                const int32 Toe=Ref.FindBoneIndex(I==0 ? TEXT("ball_l") : TEXT("ball_r"));
                if (!Pose.IsValidIndex(Ankle) || !Pose.IsValidIndex(Toe)) continue;
                const auto Bind=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ankle);
                const double Turn=Leg.Side*10.;
                const double RunPitch=FMath::Clamp(Gait.ToePitch+24.,-95.,16.);
                const double FootPitch=RunPitch*Sprint;
                const FQuat Shoe=FQuat(FVector::UpVector,FMath::DegreesToRadians(LegYaw*Sprint))*
                    FQuat(FVector::UpVector,FMath::DegreesToRadians(Turn))*
                    FQuat(FVector::ForwardVector,FMath::DegreesToRadians(FootPitch));
                const FQuat Rotation=FQuat::Slerp(AnimatedSoles[I],Shoe*Bind.GetRotation(),FMath::SmoothStep(0.,.85,Drive));
                const double Clearance=ShoeClearance(*Mesh,Bind,Toe,Rotation*Bind.GetRotation().Inverse());
                const double Lift=StepLift*9.*Ground;
                Goal.Z=FMath::Max(Clearance,FMath::Lerp(FMath::Lerp(AnimatedFeet[I].Z,Running.Z,double(RunWeight)),Clearance,double(LowWeight)))+Lift;
                const FVector RunBend=
                    FVector(.012*Gait.Knee.X,1.,.01*Gait.Knee.Y);
                const FVector Pole=Bend+StrideFacing.RotateVector(RunBend)*Sprint;
                Reach(Pose,Ref,Leg,Goal,Pole,Drive,8.5*Scale,0.,Knees[I],590.*PoseDelta);
                TransformBranch(Pose,Ref,Ankle,Rotation*Pose[Ankle].GetRotation().Inverse(),Pose[Ankle].GetLocation());
            }
            if (bSupported && LowWeight>0.f && Normal.Z>.65)
            {
                const FQuat Tilt=FQuat::FindBetweenNormals(FVector::UpVector,FMath::Lerp(FVector::UpVector,Normal,double(LowWeight)).GetSafeNormal());
                TransformBranch(Pose,Ref,Hips,Tilt,Tilt.RotateVector(Target)+FVector(0,0,FloorZ*LowWeight));
            }
            if (bSupported) ShadyportFootFloor::Keep(Pose,Ref,FloorZ);
        }
    }
    if (!(bSampled && bMotionFree) && bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner &&
        Runner->OnFootNow() && !IsSimulatingPhysics())
    {
        if (Upper>0. && (bSampled || Motion.Sample(*Mesh)))
            Motion.ApplyUpper(Mesh->GetRefSkeleton(),GetEditableComponentSpaceTransforms(),Upper);
        // The eyes still follow the view while the weapon hangs.
        const int32 Neck=Mesh->GetRefSkeleton().FindBoneIndex(TEXT("neck_01"));
        const double LowTorso=double(LowTorsoShare)*CrouchUpper*(Runner ? 1.-Runner->TuckBlend : 0.);
        const double Look=FMath::Clamp(.45*AimPitch,-28.,28.)*Upper*(1.-ShootWeight*(1.-LowTorso))*AimWeight;
        if (Neck!=INDEX_NONE && FMath::Abs(Look)>.01)
            TransformBranch(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),Neck,
                FQuat(FVector::ForwardVector,FMath::DegreesToRadians(Look)),GetEditableComponentSpaceTransforms()[Neck].GetLocation());
        // What is left of the old torso layers while the gait owns the chest.
        const double Legacy=1.-Upper;
        // Carry: the up carry replaces the old one-hand carry, the free left arm and the old collar sway. It is laid
        // over the draw and holster gesture further down, so it rides the gesture's own clock.
        const double Carried=ShootClip.Get() ? 0. : 1.;
        // Third person only since 2026-12-18: the own body is always seen.
        const float UpHold=ShootClip.Get() && !Runner->ShowConsumeGesture() && !Runner->HasCase()
            ? float(FMath::SmoothStep(0.,1.,double(UpLinear)))*(1.f-Runner->TuckBlend)*
                (LowCarry ? 1.f : 1.f-CrouchUpper) : 0.f;
        TArray<FTransform> LowRestPose;
        // A reload takes the torso from the gait, so the crouched one is sampled whole instead of read from the pose.
        if (LowTorso>0. && bSampled && (ShootWeight>0.f || CarryWeight<1.f))
        {
            LowRestPose=GetEditableComponentSpaceTransforms();
            Motion.ApplyUpper(Mesh->GetRefSkeleton(),LowRestPose,1.);
        }
        if (ShootWeight>0.f) ApplyShootPose(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton());
        // Third person only since 2026-12-18: every body, the owner's included, is seen from outside.
        const bool bOutside=true;
        // The shot takes the chest back from the gait as the sights come up.
        if (bOutside && AimWeight>0.f)
            SquareChest<FBendMemory>(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),AimChest,
                FMath::Lerp(1.-Upper,1.,double(ShootWeight))*AimWeight);
        // A carried item used to run a second, independent sprint clock on top of Eco.
        // Derive the arm phase from the actual feet, including the blend into the stride.
        const bool bCarryRun=bSampled && bOutside && !HandGesture.Active() && CarryStride>0.;
        if (bOutside && !Runner->ShowConsumeGesture() && !Runner->HasCase() &&
            Runner->GetCharacterMovement()->IsMovingOnGround())
        {
            const double Weight=Legacy*Carried*(1.-ShootWeight)*(1.-Runner->TuckBlend)*
                (1.-CrouchUpper);
            const double Idle=Weight*(1.-RunWeight)*(1.-FMath::SmoothStep(0.,110.,Runner->GetVelocity().Size2D()));
            const double LegacyRun=bCarryRun ? 0. : Weight*RunWeight;
            if (Idle+LegacyRun>.001)
                ApplyGesture07(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),
                    Idle,GetWorld()->GetTimeSeconds()/1.4,LegacyRun,RunPhase);
        }
        const float Posture=bOutside && !Runner->ShowConsumeGesture() && !Runner->HasCase()
            ? AimWeight*(1.f-Runner->TuckBlend)*(1.f-CrouchUpper) : 0.f;
        if (Posture>.001f)
        {
            auto& Pose=GetEditableComponentSpaceTransforms();
            const auto& Ref=Mesh->GetRefSkeleton();
            // Lean into the hold before the existing pitch correction. Both
            // hands stay in the model's authored grip as the chest moves.
            static const FName Spine(TEXT("spine_01"));
            const int32 Root=Ref.FindBoneIndex(Spine);
            if (Pose.IsValidIndex(Root) && ShootWeight>0.f)
                TransformBranch(Pose,Ref,Root,FQuat(FVector::ForwardVector,
                    FMath::DegreesToRadians(-6.*Posture*ShootWeight)),Pose[Root].GetLocation());
        }
        // A lowered weapon is not on the line of fire: correct the pitch only as the sights come up.
        if (AimWeight>0.f) ApplyAim(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),float(FMath::Lerp(1.,double(ShootWeight),Upper)));
        if (LowRestPose.Num()) KeepLowTorso(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),LowRestPose,LowTorso);
        // Loading shells: the shoulder of the free hand drops with it to the belt, the weapon gives as each shell is
        // pushed home and the eyes go down to the gate. Nothing moves while aiming. The left shoulder mirrors it later.
        if (const double Live=Load.Body*ShootWeight; Live>.001)
        {
            auto& Pose=GetEditableComponentSpaceTransforms();
            const auto& Ref=Mesh->GetRefSkeleton();
            const int32 Ribs=Ref.FindBoneIndex(TEXT("spine_03")), Nape=Ref.FindBoneIndex(TEXT("neck_01"));
            const FQuat Turn(FVector::UpVector,FMath::DegreesToRadians(LastTurned));
            const double Reach=Load.bOn ? ShadyportPump::Pouch(Load.Phase) : 0.;
            const double Push=Load.bOn ? FMath::SmoothStep(ShadyportPump::AtGate-.06,.5*(ShadyportPump::AtGate+ShadyportPump::Seated),Load.Phase)*
                (1.-FMath::SmoothStep(.5*(ShadyportPump::AtGate+ShadyportPump::Seated),1.,Load.Phase)) : 0.;
            const auto Tilt=[&](const FVector& Axis,double Degrees){ return FQuat(Turn.RotateVector(Axis),FMath::DegreesToRadians(Degrees*Live)); };
            if (Pose.IsValidIndex(Ribs))
                TransformBranch(Pose,Ref,Ribs,Tilt(FVector::RightVector,4.*Reach)*Tilt(FVector::ForwardVector,1.6*Push-1.5*Reach),Pose[Ribs].GetLocation());
            // The head stays level and looks down.
            if (Pose.IsValidIndex(Nape))
                TransformBranch(Pose,Ref,Nape,Tilt(FVector::RightVector,-3.*Reach)*Tilt(FVector::ForwardVector,-9.),Pose[Nape].GetLocation());
        }
        // The same hand target is used at rest and in motion. Only the pump
        // and torso lean follow the stride. Keep the waist contact unmodified.
        // How much of the empty-handed idle the carry uses. Standing still, drawing or not, the free left arm
        // and both collars stay in the idle clip: the walking pose of the free arm turned the left hand palm
        // out at the end of every draw. Eased, so the first step never snaps from one pose to the other.
        {
            const double Goal=bOutside ? (1.-double(RunWeight))*(1.-double(CarryStride)) : 0.;
            const double Dt=GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.;
            CarryStill=Dt>0. && Dt<.25 ? FMath::Lerp(CarryStill,Goal,1.-FMath::Exp(-Dt/.25)) : Goal;
        }
        float HoldWeight=Posture;
        if (HandGesture.Active() && bOutside && !Runner->ShowConsumeGesture() && !Runner->HasCase())
        {
            const double Speed=Runner->GetVelocity().Size2D();
            ShadyportGesture10::Apply(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),HandGesture,Speed,
                GetPosition()/.6,RunPhase,Speed>=330. && RunWeight>.1f,GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.);
            HoldWeight=float(FMath::SmoothStep(6.,14.,HandGesture.Sample()))*
                (1.f-Runner->TuckBlend)*(1.f-CrouchUpper);
        }
        // The next gesture starts from the speed it finds, not from where the last one left the mix.
        else HandGesture.Still.bReady=HandGesture.Fast.bReady=HandGesture.RunClock.bReady=false;
        // The up carry over the gesture: the holster lowers the weapon out of the up hold as the clip runs back, and
        // the draw lifts it from the holster straight into it, so neither passes through the low carry.
        const double UpGesture=!HandGesture.Active() ? 1. : HandGesture.Model==INDEX_NONE ? 0. :
            FMath::SmoothStep(.62,1.,HandGesture.Time/HandGesture.Gesture());
        // Full before the weapon shows at 36% of the gesture, gone where the up hold has the arm. Holstering drops
        // the hold faster than the clip, so it counts the hold itself.
        const double Clear=HandGesture.Moving && HandGesture.Model==4 && !Runner->ShowConsumeGesture() && !Runner->HasCase()
            ? FMath::SmoothStep(.1,.32,HandGesture.Time/HandGesture.Gesture())*(1.-FMath::SmoothStep(0.,1.,double(UpLinear))*UpGesture)*
                (1.-Runner->TuckBlend) : 0.;
        if (UpHold*UpGesture>.001 || Clear>.001)
        {
            auto& Pose=GetEditableComponentSpaceTransforms();
            const auto& Ref=Mesh->GetRefSkeleton();
            static const FName GripName(TEXT("HandGrip_R"));
            const USkeletalMeshSocket* Socket=Mesh->FindSocket(GripName);
            const int32 Grip=Ref.FindBoneIndex(Socket ? Socket->BoneName : GripName);
            const FQuat Sight=Socket ? Socket->GetSocketLocalTransform().GetRotation()*AimGrip : AimGrip;
#if !UE_BUILD_SHIPPING
            if (bSampled && ShadyportCarryLayers::WeightFor(Runner)>.001 &&
                Runner->GetCharacterMovement()->IsMovingOnGround() && ShootRecoil==0.f)
                Motion.LayerCarry(Ref,Pose,UpHold*UpGesture*(1.-CrouchUpper)*(1.-FMath::SmoothStep(0.,1.,double(ShootWeight))));
#endif
            // Raising the sights eases out of the up hold on the same curve the shot pose eases in.
            ShadyportReady::ApplyUp(Pose,Ref,UpHold*UpGesture*(1.-FMath::SmoothStep(0.,1.,double(ShootWeight))),Grip,Sight,Runner->DesignIndex());
            ShadyportReady::ClearStock(Pose,Ref,Clear,FMath::Max(double(RunWeight),double(CarryStride)),Grip,Sight);
        }
        // Apply the weapon's sampled finger rotations before mirroring the hand.
        // Leave the authored socket transform unchanged for both shoulders.
        if (ShootClip.Get() && !Runner->Utility && !Runner->ShowConsumeGesture() && !Runner->HasCase())
        {
            const bool Drum=(HandGesture.Active() ? HandGesture.Model : int32(Runner->DesignIndex()))==ShadyportDrum::Design;
            if (Drum && Runner->ReloadUntil<=Runner->Clock()) DrumCarry=UpGesture;
            if (!Drum || DrumCarry>0.)
                CloseGrip(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),UpGesture);
        }
        const float Swing=HoldWeight*(1.f-ShootWeight)*float(Carried);
        if (Swing<=.001f || ShootRecoil!=0.f) CarryElbow.bValid=false;
        if (Swing>.001f && ShootRecoil==0.f)
        {
            auto& Pose=GetEditableComponentSpaceTransforms();
            const auto& Ref=Mesh->GetRefSkeleton();
            const int32 Pelvis=Ref.FindBoneIndex(TEXT("pelvis"));
            const int32 Spine=Ref.FindBoneIndex(TEXT("spine_01"));
            if (Pose.IsValidIndex(Pelvis) && Pose.IsValidIndex(Spine))
            {
                const FVector Base=Pose[Pelvis].GetLocation();
                // The carry was posed on a square stance. Follow the hips when the stance turns, so the hand
                // stays beside the thigh instead of drifting in front of the body.
                FQuat Stance=FQuat::Identity;
                {
                    const int32 ThighL=Ref.FindBoneIndex(Legs[0].Upper), ThighR=Ref.FindBoneIndex(Legs[1].Upper);
                    if (Pose.IsValidIndex(ThighL) && Pose.IsValidIndex(ThighR))
                    {
                        const FVector Hips=(Pose[ThighL].GetLocation()-Pose[ThighR].GetLocation()).GetSafeNormal2D();
                        const FVector Bind=(FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,ThighL).GetLocation()-
                            FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,ThighR).GetLocation()).GetSafeNormal2D();
                        // Eased, so the idle sway of the hips does not twist the hand on the weapon.
                        if (!Hips.IsNearlyZero() && !Bind.IsNearlyZero())
                        {
                            const double Raw=FMath::RadiansToDegrees(FMath::Atan2(Bind.X*Hips.Y-Bind.Y*Hips.X,Bind.X*Hips.X+Bind.Y*Hips.Y));
                            const double Dt=GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.;
                            CarryStanceYaw=Dt>0. && Dt<.25 ? FMath::Lerp(CarryStanceYaw,Raw,1.-FMath::Exp(-Dt/.3)) : Raw;
                            Stance=FQuat(FVector::UpVector,FMath::DegreesToRadians(CarryStanceYaw));
                        }
                    }
                }
                double Pump=0.;
                if (bCarryRun)
                {
                    const int32 L=Ref.FindBoneIndex(Legs[0].End), R=Ref.FindBoneIndex(Legs[1].End);
                    if (Pose.IsValidIndex(L) && Pose.IsValidIndex(R))
                    {
                        const double Stride=(Pose[R].GetLocation().Y-Pose[L].GetLocation().Y)/82.;
                        Pump=FMath::SmoothStep(0.,1.,double(CarryStride))*FMath::Sin(UE_HALF_PI*FMath::Clamp(Stride,-1.,1.));
                    }
                }
                else
                {
                    const auto Gait=Capture::Read(Capture::Sprint,RunPhase);
                    const double Drive=FMath::Clamp((Gait.Legs[1].Foot.Y-Gait.Legs[0].Foot.Y)/78.,-1.,1.);
                    Pump=RunWeight*Drive*(1.38-.38*Drive*Drive);
                }
                const FQuat Lean=FQuat(FVector::UpVector,FMath::DegreesToRadians((bCarryRun ? 5. : 10.)*Pump*Swing*Legacy))*
                    FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-10.*RunWeight*Swing*Legacy));
                TransformBranch(Pose,Ref,Spine,Lean,Pose[Spine].GetLocation());
                // Standing still with the weapon is the empty-handed idle: only the right arm changes, holding the
                // weapon low. Walking and running keep the carry below.
                const double Still=CarryStill;
                // Carrying keeps both collars at their bind angle on the chest, as with empty hands. The weight
                // hangs from the right hand; neither shoulder drops nor rolls back behind the torso.
                for (const TCHAR* Name : {TEXT("clavicle_l"),TEXT("clavicle_r")})
                {
                    const int32 Collar=Ref.FindBoneIndex(Name), Parent=Collar>0 ? Ref.GetParentIndex(Collar) : INDEX_NONE;
                    if (!Pose.IsValidIndex(Collar) || !Pose.IsValidIndex(Parent)) continue;
                    const FQuat Bind=Pose[Parent].GetRotation()*Ref.GetRefBonePose()[Collar].GetRotation();
                    const FQuat Now=Pose[Collar].GetRotation();
                    const FQuat Target=FQuat::Slerp(Now,Bind,double(Swing)*(1.-Still)).GetNormalized();
                    TransformBranch(Pose,Ref,Collar,Target*Now.Inverse(),Pose[Collar].GetLocation());
                }
                for (const auto& Arm : Arms)
                {
                    const int32 Wrist=Ref.FindBoneIndex(Arm.End);
                    if (!Pose.IsValidIndex(Wrist)) continue;
                    if (Arm.Side>0) continue;
                    const FVector Goal=Base+Stance.RotateVector(Carry.Hand);
                    const FQuat Before=Pose[Wrist].GetRotation();
                    Reach(Pose,Ref,Arm,FMath::Lerp(Pose[Wrist].GetLocation(),Goal,double(Swing)),
                        Stance.RotateVector(Carry.Bend),Swing,0.,0.,CarryElbow,260.*PoseDelta,true);
                    {
                        const FQuat Socket=GetSocketTransform(TEXT("HandGrip_R"),RTS_ParentBoneSpace).GetRotation();
                        const FQuat Down=Stance*Carry.Weapon.Quaternion()*(Socket*AimGrip).Inverse();
                        const FQuat Grip=FQuat::Slerp(Before,Down,Swing).GetNormalized();
                        TransformBranch(Pose,Ref,Wrist,Grip*Pose[Wrist].GetRotation().Inverse(),Pose[Wrist].GetLocation());
                    }
                    for (const FGripFinger& Finger : GripFingers)
                    {
                        const int32 Bone=Ref.FindBoneIndex(Finger.Bone);
                        if (!Pose.IsValidIndex(Bone)) continue;
                        const FQuat Now=Pose[Bone].GetRotation();
                        const FQuat Closed=FQuat::Slerp(Now,Pose[Wrist].GetRotation()*Finger.Rotation,Swing).GetNormalized();
                        TransformBranch(Pose,Ref,Bone,Closed*Now.Inverse(),Pose[Bone].GetLocation());
                    }
                    // Open the fist around the MK4-A grip without passing through it, fitted against the weapon mesh:
                    // degrees about each chain's curl axis at the 01, 02 and 03 joints, then a sideways swing at 01.
                    static const struct { const TCHAR* Chain[4]; double Angle[4]; } GripOpen[]={
                        {{TEXT("index_metacarpal_r"),TEXT("index_01_r"),TEXT("index_02_r"),TEXT("index_03_r")},{0.,4.,0.,6.}},
                        {{TEXT("middle_metacarpal_r"),TEXT("middle_01_r"),TEXT("middle_02_r"),TEXT("middle_03_r")},{-35.,-35.,0.,0.}},
                        {{TEXT("ring_metacarpal_r"),TEXT("ring_01_r"),TEXT("ring_02_r"),TEXT("ring_03_r")},{-24.,-8.,-14.,0.}},
                        {{TEXT("pinky_metacarpal_r"),TEXT("pinky_01_r"),TEXT("pinky_02_r"),TEXT("pinky_03_r")},{-25.,-15.,-14.,0.}},
                        {{TEXT("hand_r"),TEXT("thumb_01_r"),TEXT("thumb_02_r"),TEXT("thumb_03_r")},{-20.,-1.,0.,-20.}}};
                    for (const auto& Finger : GripOpen)
                    {
                        int32 J[4];
                        bool bValid=true;
                        for (int32 K=0;K<4;++K) bValid&=Pose.IsValidIndex(J[K]=Ref.FindBoneIndex(Finger.Chain[K]));
                        if (!bValid) continue;
                        const FVector A=Pose[J[2]].GetLocation()-Pose[J[1]].GetLocation(), B=Pose[J[3]].GetLocation()-Pose[J[2]].GetLocation();
                        const FVector Curl=(A^B).GetSafeNormal(), Side=A.GetSafeNormal()^Curl;
                        if (Curl.IsNearlyZero()) continue;
                        for (int32 K=0;K<3;++K)
                        {
                            FQuat Turn(Curl,FMath::DegreesToRadians(Finger.Angle[K]*Swing));
                            if (K==0) Turn=FQuat(Side,FMath::DegreesToRadians(Finger.Angle[3]*Swing))*Turn;
                            TransformBranch(Pose,Ref,J[K+1],Turn,Pose[J[K+1]].GetLocation());
                        }
                    }
                    // The arm swings from the shoulder and the weapon follows the hand, never the other way
                    // round: the forearm keeps its place beside the stock while the muzzle sways with the stride.
                    const int32 Shoulder=Ref.FindBoneIndex(Arm.Upper);
                    if (Pose.IsValidIndex(Shoulder))
                    {
                        const double Breath=1.2*FMath::Sin(GetWorld()->GetTimeSeconds()*2.*UE_DOUBLE_PI/3.6)*(1.-RunWeight);
                        const double Angle=(-CarrySwingDegrees*Pump+Breath)*Swing;
                        TransformBranch(Pose,Ref,Shoulder,FQuat(Stance.RotateVector(FVector::ForwardVector),FMath::DegreesToRadians(Angle)),
                            Pose[Shoulder].GetLocation());
                    }
                }
            }
        }
        if (bOutside && !Runner->ShowConsumeGesture() && !Runner->HasCase() && HandGesture.Model!=INDEX_NONE)
        {
            const double Draw=FMath::SmoothStep(.65,1.,HandGesture.Time/HandGesture.Gesture());
            FreeArm.Apply(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),
                Draw*(1.-FreeArm.Focus)*Posture*(1.-CarryStill)*Carried);
        }
        if (SightRoom<SightReach && ShootWeight>0.f && !Runner->ShowConsumeGesture() && !Runner->HasCase())
            DrawIn(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton());
        if (Runner->TuckBlend>0.f)
        {
            auto& Pose=GetEditableComponentSpaceTransforms();
            const auto& Ref=Mesh->GetRefSkeleton();
            // Fold across the chest before mirroring. The support hand follows the final weapon transform.
            const FLimb& Arm=Arms[1];
            const int32 Wrist=Ref.FindBoneIndex(Arm.End);
            const int32 Hip=Ref.FindBoneIndex(TEXT("pelvis"));
            if (Pose.IsValidIndex(Wrist) && Pose.IsValidIndex(Hip))
            {
                const double Tuck=FMath::SmoothStep(0.,1.,double(Runner->TuckBlend));
                const bool TwoHands=ShadyportSupportGrip::HasHandguard(Runner->DesignIndex());
                if (!TwoHands) FreeArm.Apply(Pose,Ref,Tuck);
                // Let the legs drive a small counter-swing without transferring
                // the entire pelvis rotation to the chest or the line of sight.
                const double Drive=FMath::SmoothStep(0.,320.,Runner->GetVelocity().Size2D());
                const double Phase=Motion.Stride()*2.*UE_DOUBLE_PI;
                const double Sway=Drive*FMath::Sin(Phase);
                const double Lean=FMath::DegreesToRadians(-4.-8.*Drive-(9.-6.*Drive)*CrouchUpper);
                const FQuat ChestTurn=FQuat(FVector::UpVector,.054*Sway)*FQuat(FVector::ForwardVector,Lean);
                const auto Settle=[&](const TCHAR* Name,const FQuat& FacingDelta,double Amount)
                {
                    const int32 Bone=Ref.FindBoneIndex(Name);
                    if (!Pose.IsValidIndex(Bone)) return;
                    const FQuat Bind=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Bone).GetRotation();
                    const FQuat Delta=FacingDelta*Bind*Pose[Bone].GetRotation().Inverse();
                    TransformBranch(Pose,Ref,Bone,FQuat::Slerp(FQuat::Identity,Delta,Amount*Tuck).GetNormalized(),
                        Pose[Bone].GetLocation());
                };
                Settle(TEXT("spine_01"),ChestTurn,.68);
                Settle(TEXT("spine_03"),ChestTurn,.56);
                Settle(TEXT("spine_05"),ChestTurn,.50);
                Settle(TEXT("clavicle_l"),ChestTurn,.74);
                Settle(TEXT("clavicle_r"),ChestTurn,.74);
                Settle(TEXT("neck_01"),FQuat::Identity,.72);
                Settle(TEXT("head"),FQuat::Identity,.72);
                const double Arc=4.*Tuck*(1.-Tuck);
                const FVector Offset=TwoHands ? FVector(-15.+1.4*Sway,23.+.65*Drive,35.+.85*Drive*FMath::Cos(2.*Phase))+
                    FVector(0.,3.+4.*Drive,11.+7.*Arc)*CrouchUpper
                    : Carry.Hand+FVector(-3.,4.,14.)*CrouchUpper;
                const FVector Goal=Pose[Hip].GetLocation()+Offset;
                const FQuat Socket=GetSocketTransform(TEXT("HandGrip_R"),RTS_ParentBoneSpace).GetRotation();
                const FRotator Fold=TwoHands ? FRotator(-36.+5.*CrouchUpper,2.+2.*Sway,35.) : Carry.Weapon;
                const FQuat Down=Fold.Quaternion()*(Socket*AimGrip).Inverse();
                const FQuat Grip=FQuat::Slerp(Pose[Wrist].GetRotation(),Down,Tuck).GetNormalized();
                FBendMemory Bend;
                Reach(Pose,Ref,Arm,FMath::Lerp(Pose[Wrist].GetLocation(),Goal,Tuck),
                    TwoHands ? FVector(-1.,-.3,-.48) : Carry.Bend,float(Tuck),0.,0.,Bend,0.,true);
                TransformBranch(Pose,Ref,Wrist,Grip*Pose[Wrist].GetRotation().Inverse(),Pose[Wrist].GetLocation());
            }
        }
        if (bOutside) EaseCollars<FBendMemory>(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton());
    }
    // Mesh space faces +Y. Solve before mirroring so the prop follows the throwing wrist.
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner &&
        (Runner->ThrowPull>0.f || Runner->ThrowSwing>0.f) && Runner->OnFootNow() &&
        !Runner->HasCase() && !Runner->ShowConsumeGesture() && !IsSimulatingPhysics())
    {
        auto& Bones=GetEditableComponentSpaceTransforms();
        const auto& Skeleton=Mesh->GetRefSkeleton();
        const int32 Chest=Skeleton.FindBoneIndex(TEXT("spine_03"));
        const int32 Shoulder=Skeleton.FindBoneIndex(Arms[1].Upper);
        const int32 Wrist=Skeleton.FindBoneIndex(Arms[1].End);
        if (Bones.IsValidIndex(Chest) && Bones.IsValidIndex(Shoulder) && Bones.IsValidIndex(Wrist))
        {
            const double Back=FMath::SmoothStep(0.,1.,double(Runner->ThrowPull));
            const double Forward=Runner->ThrowSwing;
            const double Weight=FMath::Min(1.,Back+Forward);
            const FQuat Twist(FVector::UpVector,FMath::DegreesToRadians(10.*Back-9.*Forward));
            TransformBranch(Bones,Skeleton,Chest,Twist,Bones[Chest].GetLocation());
            const int32 Collar=Skeleton.FindBoneIndex(TEXT("clavicle_r"));
            if (Bones.IsValidIndex(Collar))
            {
                const FQuat Lift(FVector::RightVector,FMath::DegreesToRadians(12.*Back+6.*Forward));
                const FQuat Lead(FVector::UpVector,FMath::DegreesToRadians(6.*Back-10.*Forward));
                TransformBranch(Bones,Skeleton,Collar,Lead*Lift,Bones[Collar].GetLocation());
            }
            const FVector PivotPoint=Bones[Shoulder].GetLocation();
            const double Sweep=Forward/Weight;
            FVector Arc=FMath::Lerp(FVector(-20,-20,32),FVector(-4,54,10),Sweep);
            Arc.Z+=24.*4.*Sweep*(1.-Sweep);
            const FVector Pole(-1.,.28*Back,-.45-.5*Forward);
            FBendMemory ArmBend;
            // Take the hand around the outside of the shoulder instead of folding
            // the elbow through the straight chord from the carry to the wind-up.
            FVector Offset=FMath::Lerp(Bones[Wrist].GetLocation()-PivotPoint,Arc,Weight);
            Offset.X-=18.*4.*Weight*(1.-Weight);
            if (Offset.SizeSquared()<21.*21.) Offset=Offset.GetSafeNormal()*21.;
            const FVector Target=PivotPoint+Offset;
            Reach(Bones,Skeleton,Arms[1],Target,
                Pole,float(Weight),0.,0.,ArmBend,0.,true);
        }
    }
    // Left shoulder: the torso, arms and head take the mirrored hold, after every procedural layer above.
    if (!(bSampled && bMotionFree) && bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && MirrorWeight>0.f &&
        Runner->OnFootNow() && !IsSimulatingPhysics())
        ApplyMirror(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton());
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && Runner->ShowConsumeGesture() &&
        Runner->OnFootNow() && !IsSimulatingPhysics())
    {
        // Cocaine: the recorded Back of the hand upper body over the run (ShadyportSnortClip).
        // Held but not used yet, it waits with the bag out, as at 0.8 s of the study.
        const bool bSnort=ShadyportConsume::For(Runner->SupplyInHand())==ShadyportConsume::EGesture::Snort;
        const double Snort=ShadyportSnortClip::Seconds();
        const double At=Runner->Consuming ? Snort*ShadyportConsume::HandProgress(Runner->Consuming,Runner->ConsumeStart,Runner->ConsumeEnd,Runner->Clock()) : .8;
        const auto Use=ShadyportConsume::For(Runner->SupplyInHand());
        const bool bRecorded=(Use==ShadyportConsume::EGesture::Kit || Use==ShadyportConsume::EGesture::Plate || Use==ShadyportConsume::EGesture::Eat) &&
            ShadyportMedkit::Apply(*Mesh,GetEditableComponentSpaceTransforms(),
                Use==ShadyportConsume::EGesture::Plate ? ShadyportMedkit::EAction::Plate :
                    Use==ShadyportConsume::EGesture::Eat ? ShadyportMedkit::EAction::Pills : ShadyportMedkit::EAction::Kit,
                ShadyportConsume::HandProgress(Runner->Consuming,Runner->ConsumeStart,Runner->ConsumeEnd,Runner->Clock()),Runner->GetVelocity().Size2D());
        if (!bRecorded && (!bSnort || !ShadyportSnortClip::Apply(*Mesh,GetEditableComponentSpaceTransforms(),At,1.)))
            ApplyConsumeArms<FBendMemory>(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),*Runner);
    }
    // A clip that starts or ends in one frame (the end of a reload, a weapon swap, a new crouch clip) would
    // snap the body. Ease from the last pose shown into the new one instead, in each bone's parent space.
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && Runner->OnFootNow() && !IsSimulatingPhysics() && !Runner->Downed())
    {
        auto& Pose=GetEditableComponentSpaceTransforms();
        const auto& Ref=Mesh->GetRefSkeleton();
        const double Dt=GetWorld()->GetDeltaSeconds();
        if (PoseBlendAge<PoseBlendTime && PoseBlendFrom.Num()==Pose.Num() && Pose.Num()==Ref.GetNum())
        {
            PoseBlendAge+=Dt;
            const double Alpha=FMath::SmoothStep(0.,1.,FMath::Clamp(PoseBlendAge/PoseBlendTime,0.,1.));
            TArray<FTransform,TInlineAllocator<128>> Local;
            Local.SetNum(Pose.Num());
            // Only the upper body: the legs and pelvis keep the locomotion, so the feet never slide.
            static const FName Waist(TEXT("spine_01"));
            const int32 Spine=Ref.FindBoneIndex(Waist);
            for (int32 I=0;I<Pose.Num();++I)
            {
                const int32 Parent=Ref.GetParentIndex(I);
                if (Spine!=INDEX_NONE && I!=Spine && !Ref.BoneIsChildOf(I,Spine))
                {
                    Local[I]=Parent>=0 ? Pose[I].GetRelativeTransform(Pose[Parent]) : Pose[I];
                    continue;
                }
                const FTransform Now=Parent>=0 ? Pose[I].GetRelativeTransform(Pose[Parent]) : Pose[I];
                const FTransform From=Parent>=0 ? PoseBlendFrom[I].GetRelativeTransform(PoseBlendFrom[Parent]) : PoseBlendFrom[I];
                Local[I].SetRotation(FQuat::Slerp(From.GetRotation(),Now.GetRotation(),Alpha).GetNormalized());
                Local[I].SetTranslation(FMath::Lerp(From.GetTranslation(),Now.GetTranslation(),Alpha));
                Local[I].SetScale3D(Now.GetScale3D());
            }
            for (int32 I=0;I<Pose.Num();++I)
            {
                const int32 Parent=Ref.GetParentIndex(I);
                Pose[I]=Parent>=0 ? Local[I]*Pose[Parent] : Local[I];
            }
        }
        if (bPoseBlendQueued && PoseBlendLast.Num()==Pose.Num())
        {
            // Start from what was on screen last frame, before this frame's new clip.
            PoseBlendFrom=PoseBlendLast;
            PoseBlendAge=0.;
            // The upper body starts from last frame, expressed on this frame's pelvis.
            static const FName Waist(TEXT("spine_01"));
            const int32 Spine=Ref.FindBoneIndex(Waist);
            for (int32 I=0;I<Pose.Num();++I)
            {
                if (Spine==INDEX_NONE || (I!=Spine && !Ref.BoneIsChildOf(I,Spine))) continue;
                const int32 Parent=Ref.GetParentIndex(I);
                Pose[I]=PoseBlendFrom[I].GetRelativeTransform(PoseBlendFrom[Parent])*Pose[Parent];
            }
        }
        bPoseBlendQueued=false;
        PoseBlendLast=Pose;
    }
    // No arm sinks into the visible body's own trunk, hips or thighs (AGENTS.md anatomy rule, Tests/skin.py).
    // Hands on the weapon at the sight or in another hold keep the pose those layers placed.
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && Runner->OnFootNow() && !IsSimulatingPhysics() &&
        !Runner->Downed() && !CarFloored(*Runner) && !Runner->HasCase())
    {
        const bool Using=Runner->ShowConsumeGesture();
        const bool Study=ShadyportConsume::RepairGASP();
        const bool Repair=Study && Using && Runner->Consuming &&
            ShadyportConsume::For(Runner->SupplyInHand())==ShadyportConsume::EGesture::Repair;
        // The hands are still at the thighs at the start and end. Hand off the
        // skin solver to the tool IK only once the elbows have cleared the ribs.
        const double GestureWeight=Repair ? ShadyportConsume::HandBlend(Runner->Consuming,Runner->ConsumeStart,Runner->ConsumeEnd,Runner->Clock()) : (Using ? 1. : 0.);
        const double Rest=1.-FMath::SmoothStep(.35,.85,GestureWeight);
        if (GestureWeight<1.)
        {
            const USkeletalMeshComponent* Worn=nullptr;
            for (const USceneComponent* Child : GetAttachChildren())
                if (const auto* Part=Cast<USkeletalMeshComponent>(Child); Part && Part->ComponentHasTag(TEXT("ShadyportStreet"))) Worn=Part;
            // AimWeight only says the weapon is ready in hand; the sight hold is ShootWeight.
            // The left-shoulder carry (MirrorWeight) is no exception: its free arm sinks the same way.
            const double Free=Rest*(1.-ShootWeight*(1.-Runner->TuckBlend));
            const double Weight[2]={Free,Free};
            SkinClearance.Apply(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),Worn,Weight,GetWorld()->GetDeltaSeconds());
            if (Runner->TuckBlend>0.f && Worn && Worn->GetSkeletalMeshAsset())
            {
                const auto& Ref=Mesh->GetRefSkeleton();
                const int32 Chest=Ref.FindBoneIndex(TEXT("spine_05"));
                auto& Bones=GetEditableComponentSpaceTransforms();
                if (Bones.IsValidIndex(Chest))
                {
                    // The released hand needs the same conservative roll cap as a magazine change.
                    const ShadyportCarryLimits::FRig Limits{Bones,Ref,Worn->GetSkeletalMeshAsset()->GetRefSkeleton(),
                        FMath::SmoothStep(0.,.5,double(Runner->TuckBlend)),true};
                    const FQuat Basis=Limits.Frame(Chest);
                    for (const auto& Arm : Arms)
                    {
                        const bool Left=Arm.Side>0;
                        const bool Holding=Left==(MirrorWeight>.5f);
                        const bool Braced=Holding && ShadyportSupportGrip::HasHandguard(Runner->DesignIndex());
                        const int32 Elbow=Ref.FindBoneIndex(Arm.Lower), Hand=Ref.FindBoneIndex(Arm.End);
                        const int32 Finger=Ref.FindBoneIndex(Left ? TEXT("middle_01_l") : TEXT("middle_01_r"));
                        const int32 Thumb=Ref.FindBoneIndex(Left ? TEXT("thumb_01_l") : TEXT("thumb_01_r"));
                        if (Braced && Elbow>=0 && Hand>=0)
                            ShadyportSupportGrip::AlignRoll(Bones,Ref,Elbow,Hand,!Left,65.,Limits.Weight);
                        Limits.Arm(Ref.FindBoneIndex(Arm.Upper),Elbow,Hand,Finger,Thumb,Basis,Holding,0.);
                    }
                }
            }
            // The outgoing weapon pose can still bend the wrist after the repair IK during the blend.
            if (Repair)
            {
                const auto& Skeleton=Mesh->GetRefSkeleton();
                const int32 RepairHand=Skeleton.FindBoneIndex(TEXT("hand_r"));
                if (RepairHand>0) SupportRepairWrist(GetEditableComponentSpaceTransforms(),Skeleton,RepairHand,1.);
                const int32 BraceHand=Skeleton.FindBoneIndex(TEXT("hand_l"));
                if (BraceHand>0 && Runner->PerspectiveOptions.PreferredSide()<0.f)
                    SupportRepairWrist(GetEditableComponentSpaceTransforms(),Skeleton,BraceHand,Rest,true);
            }
        }
    }
    // The actor may have turned since the last update. Hold the eased heading, not the offset.
    const double Turned=Runner && bFacingReady && !bStrafing ? FRotator::NormalizeAxis(VisibleYaw()-Runner->GetActorRotation().Yaw) : Facing;
    if (bNeedToFlipSpaceBaseBuffers) LastTurned=0.;
    const bool bDownPose=bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && Runner->Downed() && !IsSimulatingPhysics();
    if (bDownPose) BuildDown(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),*Runner,Turned);
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && CarFloored(*Runner) && !IsSimulatingPhysics())
    {
        // Run over (ShadyportImpact::RunOver): flat at once in the first frame of the study's
        // Self-rise, held on the ground, then the whole clip. It hands back to the
        // standing layers over its last quarter second.
        using namespace ShadyportImpact::RunOver;
        const double Since=Runner->Clock()-Runner->TumbleAt, Up=Since-FallSeconds-GroundSeconds;
        const double Weight=Up<0. ? Flat(Since) : 1.-FMath::SmoothStep(RiseSeconds-.25,RiseSeconds,Up);
        ShadyportRiseClip::Apply(*Mesh,GetEditableComponentSpaceTransforms(),FMath::Max(0.,Up),Weight);
    }
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && Turned!=0. &&
        (Runner->OnFootNow() || bDownPose || CarFloored(*Runner)) && !IsSimulatingPhysics())
    {
        // Every layer above works in the body's own frame. Turn the finished pose as one piece.
        const FQuat Turn(FVector::UpVector,FMath::DegreesToRadians(Turned));
        LastTurned=Turned;
        for (FTransform& Bone:GetEditableComponentSpaceTransforms())
        {
            Bone.SetLocation(Turn.RotateVector(Bone.GetLocation()));
            Bone.SetRotation((Turn*Bone.GetRotation()).GetNormalized());
        }
    }
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && !Runner->Out() && !Runner->Ride && !IsSimulatingPhysics())
    {
        // Knock blend, revive kneel and the stand-up work on the finished, turned pose.
        FinishDown(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),*Runner,Turned);
        LastFinal=GetEditableComponentSpaceTransforms();
    }
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh)
        PlaceHeldModel(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton());
    // Evaluate the final component pose, after mirroring and the weapon layers.
    // The sighted chest stays on target. Turn the lower body about the pelvis,
    // leaving a small amount of lead; unarmed, correct only excess spine motion.
    // The support hand takes the MK4-A's, the AWX's, the KA-47's, the MX7's, the GR-12's and the VX-9's handguard when the sights come up.
    // The R-880's fetches each shell, thumbs it in and goes back to the fore-end (UpdateLoad).
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Runner)
    {
        UpdateLoad(*Runner);
        UpdateShotPump(*Runner);
        UpdateMag(*Runner);
    }
    // The GR-12's support hand takes the drum out and in, and works the charging handle when it was empty.
    // That is only known to the player who holds it, and the handle is out of reach from the left shoulder.
    const bool bDrum=Runner && Runner->DesignIndex()==ShadyportDrum::Design && Runner->ReloadUntil>Runner->Clock() && !Runner->HasCase() && !Runner->Utility;
    const double DrumPhase=bDrum ? 1.-(Runner->ReloadUntil-Runner->Clock())/ShadyportFps::ReloadSeconds(Runner->DesignIndex()) : 1.;
    const bool bDrumEmpty=bDrum && Runner->IsLocallyControlled() && !Runner->IsBot() && Runner->Ammo()==0;
    const float RestWeight=(bDrum ? 1.f : FMath::Max3(ShootWeight,float(Load.Weight),Runner ? Runner->TuckBlend : 0.f));
    // The AWX's takes the magazine out and in, then holds the fore-end while the right hand works the bolt (UpdateMag).
    const bool bMag=Magazine.bOn || Magazine.Weight>0.;
    const float SupportWeight=bMag ? 1.f : RestWeight;
    // The arm is solved whole on a small part in the hand and mixed joint by joint with the one it comes from, so the wrist
    // stays within its range on the way. Pole is where the elbow goes at the weapon (last three) and by the belt, by Down.
    // Settle may change the joints it comes from.
    const auto CarryPart=[&](TArray<FTransform>& Pose,const FReferenceSkeleton& Ref,const FTransform& Part,int32 PartGrip,const FVector& PalmAt,
        const double (&Pole)[6],double Down,double Share,bool bRight,TFunctionRef<void(TArray<FQuat>&)> Settle)
    {
        const auto& Arm=Arms[bRight ? 1 : 0];
        const int32 Top=Ref.FindBoneIndex(Arm.Upper);
        if (!Pose.IsValidIndex(Top) || !Pose.IsValidIndex(Ref.GetParentIndex(Top))) return;
        TArray<int32,TInlineAllocator<48>> Branch;
        for (int32 Bone=Top;Bone<Pose.Num();++Bone) if (Bone==Top || Ref.BoneIsChildOf(Bone,Top)) Branch.Add(Bone);
        const auto Locals=[&](TArray<FQuat>& Out)
        {
            Out.Reset(Branch.Num());
            for (int32 Bone:Branch) Out.Add((Pose[Ref.GetParentIndex(Bone)].GetRotation().Inverse()*Pose[Bone].GetRotation()).GetNormalized());
        };
        TArray<FVector,TInlineAllocator<48>> Lengths;
        for (int32 Bone:Branch) Lengths.Add(Pose[Ref.GetParentIndex(Bone)].InverseTransformPosition(Pose[Bone].GetLocation()));
        TArray<FQuat> From;
        if (Share<1.)
        {
            Locals(From);
            Settle(From);
        }
        {
            const FQuat Turn(FVector::UpVector,FMath::DegreesToRadians(LastTurned));
            const FVector Side=Turn.RotateVector(FMath::Lerp(FVector(Arm.Side*Pole[3],Pole[4],Pole[5]),FVector(Arm.Side*Pole[0],Pole[1],Pole[2]),Down));
            FBendMemory Bend;
            Reach(Pose,Ref,Arm,Part.TransformPosition(PalmAt),Side.GetSafeNormal(),1.f,0.,0.,Bend,0.,true);
        }
        ShadyportSupportGrip::Apply(Pose,Ref,Part,PartGrip,1.,bRight);
        if (Share>=1.) return;
        TArray<FQuat> To;
        Locals(To);
        for (int32 I=0;I<Branch.Num();++I)
        {
            const int32 Bone=Branch[I], Parent=Ref.GetParentIndex(Bone);
            // Only the rotations are mixed. The lengths are the body's own.
            Pose[Bone].SetRotation((Pose[Parent].GetRotation()*FQuat::Slerp(From[I],To[I],Share)).GetNormalized());
            if (Bone!=Top) Pose[Bone].SetLocation(Pose[Parent].TransformPosition(Lengths[I]));
        }
    };
#if !UE_BUILD_SHIPPING
    const auto TuneShells=[](const TCHAR* Name,double* Values,int32 Count)
    {
        FString Text;
        TArray<FString> Parts;
        if (!FParse::Value(FCommandLine::Get(),Name,Text,false)) return false;
        Text.TrimQuotes().ParseIntoArrayWS(Parts);
        for (int32 I=0;I<Count && I<Parts.Num();++I) Values[I]=FCString::Atod(*Parts[I]);
        return true;
    };
#endif
    const auto SupportArm=[&](TArray<FTransform>& Pose,const FReferenceSkeleton& Ref,FTransform Weapon,double Weight,bool bRight)
    {
        auto* Held=HeldModel.Get();
        if (bDrum)
        {
            const double OnDrum=ShadyportDrum::Hand(DrumPhase,bDrumEmpty,bDrumEmpty && !bRight), OnHandle=bRight ? 0. : ShadyportDrum::HandleHand(DrumPhase,bDrumEmpty);
            ShadyportSupportGrip::Apply(Pose,Ref,Weapon,ShadyportDrum::Design,Weight*ShootWeight*(1.-FMath::Max(OnDrum,OnHandle)),bRight);
            ShadyportSupportGrip::Apply(Pose,Ref,ShadyportDrum::Pose(DrumPhase,bDrumEmpty)*Weapon,ShadyportSupportGrip::Drum,Weight*OnDrum,bRight,0.,6.);
            ShadyportSupportGrip::Apply(Pose,Ref,Weapon,ShadyportSupportGrip::DrumHandle,Weight*OnHandle,bRight,ShadyportDrum::Handle(DrumPhase),6.);
            return;
        }
        if (!HandlingShells() || !Held)
        {
            const double Tuck=FMath::SmoothStep(0.,1.,double(Runner->TuckBlend));
            if (Tuck>0.)
            {
                // Seed the support elbow outside the ribs instead of inheriting the running arm's swing.
                const auto& Arm=Arms[bRight ? 1 : 0];
                const int32 Wrist=Ref.FindBoneIndex(Arm.End), Hip=Ref.FindBoneIndex(TEXT("pelvis"));
                if (Pose.IsValidIndex(Wrist) && Pose.IsValidIndex(Hip))
                {
                    FBendMemory Bend;
                    // The whole pose has already turned. Keep the left support targets
                    // in the same frame as the rifle when reversing a lateral step.
                    const FQuat SupportTurn(FVector::UpVector,FMath::DegreesToRadians(bRight ? 0. : LastTurned));
                    const FVector Seed=Pose[Hip].GetLocation()+SupportTurn.RotateVector(FVector(Arm.Side*24.,27.,20.+CrouchUpper*6.));
                    // Clear the outside of the bent knee before closing the support hand.
                    // Use the same path in reverse when the obstruction clears.
                    const double Raise=Runner->TuckBlend;
                    const double Outside=CrouchUpper*FMath::SmoothStep(0.,.10,Raise)*(1.-FMath::SmoothStep(.13,.41,Raise));
                    const FVector Way=FMath::Lerp(Pose[Wrist].GetLocation(),Seed,Tuck)+SupportTurn.RotateVector(FVector(Arm.Side*8.,-2.,1.5))*Outside;
                    Reach(Pose,Ref,Arm,Way,
                        SupportTurn.RotateVector(FVector(Arm.Side,-.55,-.25)),float(FMath::Max(Tuck,.001*Outside)),0.,0.,Bend,0.,true);
                }
            }
            // Slide towards the rear of the rail as the near knee rises.
            const double Back=Runner->DesignIndex()==0 ? 4.5*CrouchUpper*Tuck : PumpBack();
            ShadyportSupportGrip::Apply(Pose,Ref,Weapon,Runner->DesignIndex(),Weight,bRight,Back,0.,0.,nullptr,Tuck);
            if (Tuck>0.)
            {
                for (const USceneComponent* Child:GetAttachChildren())
                {
                    const auto* Worn=Cast<USkeletalMeshComponent>(Child);
                    if (!Worn || !Worn->ComponentHasTag(TEXT("ShadyportStreet")) || !Worn->GetSkeletalMeshAsset()) continue;
                    const ShadyportCarryLimits::FRig Limits{Pose,Ref,Worn->GetSkeletalMeshAsset()->GetRefSkeleton(),Tuck,false};
                    const auto& Arm=Arms[bRight ? 1 : 0];
                    const int32 Chest=Ref.FindBoneIndex(TEXT("spine_05"));
                    if (Chest>=0) Limits.Arm(Ref.FindBoneIndex(Arm.Upper),Ref.FindBoneIndex(Arm.Lower),Ref.FindBoneIndex(Arm.End),
                        Ref.FindBoneIndex(bRight ? TEXT("middle_01_r") : TEXT("middle_01_l")),
                        Ref.FindBoneIndex(bRight ? TEXT("thumb_01_r") : TEXT("thumb_01_l")),Limits.Frame(Chest),false,0.);
                    break;
                }
            }
            return;
        }
        const double Share=RestWeight>0.f ? Weight/RestWeight : 0.;
        if (Load.Weight<1.) ShadyportSupportGrip::Apply(Pose,Ref,Weapon,Runner->DesignIndex(),Share*ShootWeight*Load.Fore,bRight,PumpBack());
        if (Load.Weight<=0.) return;
        if (const int32 Hips=Ref.FindBoneIndex(TEXT("pelvis")); Load.bOn && Pose.IsValidIndex(Hips))
        {
            // The pouch hangs from the belt, ahead of the hip on the side of the free hand: lateral, forward, up, the pitch and the roll.
            // The nose points where the fingers do, so the shell never turns inside the hand.
            // There the palm faces the thigh, and it turns up on the way to the gate.
            double Spot[5]={17.,15.,9.,-50.,70.};
#if !UE_BUILD_SHIPPING
            static double Tuned[5]={};
            static const bool bTuned=TuneShells(TEXT("ShellPouch="),Tuned,5);
            if (bTuned) for (int32 I=0;I<5;++I) Spot[I]=Tuned[I];
#endif
            const double Out=bRight ? -1. : 1.;
            const FQuat Turn(FVector::UpVector,FMath::DegreesToRadians(LastTurned));
            const FTransform Pouch(Turn*FRotator(Spot[3],90.,Out*Spot[4]).Quaternion(),
                Pose[Hips].GetLocation()+Turn.RotateVector(FVector(Out*Spot[0],Spot[1],Spot[2])));
            const FTransform Gate=ShadyportPump::Gate(Load.Phase)*Weapon;
            // The first shell goes straight for the pouch. The next ones leave from the gate.
            const double Down=!Load.Shells && Load.Phase<ShadyportPump::Leave ? 1. : ShadyportPump::Pouch(Load.Phase);
            FTransform Goal(FQuat::Slerp(Gate.GetRotation(),Pouch.GetRotation(),Down).GetNormalized(),
                FMath::Lerp(Gate.GetLocation(),Pouch.GetLocation(),Down)+Turn.RotateVector(FVector(Out*5.,2.,-3.))*(4.*Down*(1.-Down)));
            Load.Down=Down;
            const FVector Before=Load.Hand.GetLocation();
            Load.Hand=Goal.GetRelativeTransform(Weapon);
            // A new shell starts where the hand was, wherever the last one left it.
            if (const double Settle=FMath::SmoothStep(0.,.3,Load.Phase); Load.StartWeight>0. && Settle<1.)
                Load.Hand.Blend(FTransform(Load.From),FTransform(Load.Hand),Settle);
            if (PoseDelta>0.f) Load.Speed=(Load.Hand.GetLocation()-Before)/PoseDelta;
            Load.Shell=Load.Phase<ShadyportPump::AtGate ? Load.Hand : ShadyportPump::Shell(Load.Phase);
        }
        // The elbow goes back and out by the belt, clear of the backpack, and stays outside the belly at the gate.
        // The grip keeps that side.
        double Pole[6]={1.,-.7,.1, 1.2,.1,-.6};
#if !UE_BUILD_SHIPPING
        static double Bent[6]={};
        static const bool bBent=TuneShells(TEXT("ShellElbow="),Bent,6);
        if (bBent) for (int32 I=0;I<6;++I) Pole[I]=Bent[I];
#endif
        CarryPart(Pose,Ref,Load.Hand*Weapon,ShadyportSupportGrip::Shell,FVector(-11.,0.,-4.),Pole,Load.Down,
            FMath::SmoothStep(0.,1.,Share*Load.Weight),bRight,[&](TArray<FQuat>& From)
            {
                // The first shell leaves from the arm as the reload found it.
                if (!Load.bOn || Load.Shells || Load.StartWeight>0.) return;
                if (Load.Arm.IsEmpty()) { Load.Arm=From; Load.bArmRight=bRight; }
                // A running arm keeps some of its swing instead of freezing at once.
                if (const double Settled=FMath::SmoothStep(0.,.2,Load.Phase); Load.bArmRight==bRight && Load.Arm.Num()==From.Num())
                    for (int32 I=0;I<From.Num();++I) From[I]=FQuat::Slerp(From[I],Load.Arm[I],Settled);
            });
    };
    // The AWX's magazine in the support hand, over whatever that hand was doing.
    const auto MagArm=[&](TArray<FTransform>& Pose,const FReferenceSkeleton& Ref,const FTransform& Weapon,double Weight,bool bRight)
    {
        using namespace ShadyportMag;
        const double T=Magazine.Phase;
        // From the magazine the left hand goes straight to the fore-end. The right one goes to the bolt instead.
        if (Magazine.bOn && !bRight && T>.5*(Take+Release))
            ShadyportSupportGrip::Apply(Pose,Ref,Weapon,Design,Weight*(1.-FMath::SmoothStep(.95,1.,T)),false);
        const int32 Hips=Ref.FindBoneIndex(TEXT("pelvis"));
        // It leaves the magazine only for the bolt, so it never drops in between.
        const double Bolt=bRight && Magazine.bOn ? ShadyportBolt::Hand(T,true) : 0.;
        const double Held=Bolt>0. ? (T<.85 ? 1. : 0.) : Magazine.Weight;
        if (!Pose.IsValidIndex(Hips)) return;
        const FQuat Turn(FVector::UpVector,FMath::DegreesToRadians(LastTurned));
        const double Out=bRight ? -1. : 1., Down=ShadyportMag::Pouch(T);
        // By the belt: lateral, forward and up from the hips, the pitch and roll of the hand and the turn of the magazine in it.
        // The rifle is not held as a mirror image over the left shoulder, so the right elbow hangs lower.
        double Spot[6]={17.,15.,9.,-50.,120.,20.}, Pole[6]={1.2,-.7,0., 2.,bRight ? -1.2 : -.8,bRight ? -1. : -.2};
#if !UE_BUILD_SHIPPING
        static double Tuned[6]={}, Bent[6]={};
        static const bool bTuned=TuneShells(TEXT("MagPouch="),Tuned,6), bBent=TuneShells(TEXT("MagElbow="),Bent,6);
        for (int32 I=0;I<6;++I)
        {
            if (bTuned) Spot[I]=Tuned[I];
            if (bBent) Pole[I]=Bent[I];
        }
#endif
        if (Magazine.bOn)
        {
            const FTransform Belt(Turn*FRotator(Spot[3],90.,Out*Spot[4]).Quaternion()*FQuat(FVector::UpVector,FMath::DegreesToRadians(-Out*Spot[5])),
                Pose[Hips].GetLocation()+Turn.RotateVector(FVector(Out*Spot[0],Spot[1],Spot[2])));
            const FTransform At=Well(T)*Weapon;
            // It comes up from the belt outside the weapon and under the well.
            const FTransform Goal(FQuat::Slerp(At.GetRotation(),Belt.GetRotation(),Down).GetNormalized(),
                FMath::Lerp(At.GetLocation(),Belt.GetLocation(),Down)+Turn.RotateVector(FVector(Out*5.,2.,-3.))*(4.*Down*(1.-Down)));
            Magazine.Part=Goal.GetRelativeTransform(Weapon);
            Magazine.Last=Goal;
        }
        if (Held>0. && Bolt<1.)
            CarryPart(Pose,Ref,Magazine.Last,ShadyportSupportGrip::Mag,FVector(-9.,0.,-8.),Pole,Down,
                FMath::Clamp(Weight*Held,0.,1.),bRight,[](TArray<FQuat>&){});
        if (Bolt>0.)
        {
            double Knob[6]={1.,0.,0., 1.6,-.3,-.6};
#if !UE_BUILD_SHIPPING
            static double Turned[6]={};
            static const bool bTurned=TuneShells(TEXT("KnobElbow="),Turned,6);
            if (bTurned) for (int32 I=0;I<6;++I) Knob[I]=Turned[I];
#endif
            const FTransform Lever=ShadyportBolt::At(T);
            CarryPart(Pose,Ref,FTransform(Lever.GetRotation(),Lever.TransformPosition(ShadyportBolt::Knob))*Weapon,ShadyportSupportGrip::Handle,
                FVector(-8.,5.,-2.),Knob,0.,FMath::Clamp(Weight*Bolt,0.,1.),bRight,[](TArray<FQuat>&){});
        }
    };
    const auto PumpArm=[&](TArray<FTransform>& Pose,const FReferenceSkeleton& Ref,const FTransform& Weapon,double Weight,bool bRight)
    {
        // Weight comes with SupportWeight in it.
        if (!bMag) { SupportArm(Pose,Ref,Weapon,Weight,bRight); return; }
        const double Share=SupportWeight>0.f ? Weight/SupportWeight : 0.;
        if (RestWeight>0.f && ShadyportSupportGrip::HasHandguard(Runner->DesignIndex())) SupportArm(Pose,Ref,Weapon,RestWeight*Share,bRight);
        MagArm(Pose,Ref,Weapon,Weight,bRight);
    };
    // GR-12: its stock is taller and wider than the others, so the head goes up 10 degrees and leans 11 away from it.
    // Side is 1 with the weapon on the right shoulder and -1 on the left.
    const auto ClearCheek=[&](TArray<FTransform>& Pose,const FReferenceSkeleton& Ref,const FQuat& Weapon,double Side)
    {
        const int32 Neck=Runner->DesignIndex()==ShadyportDrum::Design && !Runner->Utility ? Ref.FindBoneIndex(TEXT("neck_01")) : INDEX_NONE;
        if (!Pose.IsValidIndex(Neck)) return;
        const double Weight=ShootWeight*(Side>0. ? 1.-MirrorWeight : double(MirrorWeight));
        const FQuat Up(Weapon.GetRightVector(),FMath::DegreesToRadians(-10.*Weight)), Away(Weapon.GetForwardVector(),FMath::DegreesToRadians(11.*Side*Weight));
        TransformBranch(Pose,Ref,Neck,Away*Up,Pose[Neck].GetLocation());
        const int32 Head=Ref.FindBoneIndex(TEXT("head")), Chest=Ref.FindBoneIndex(TEXT("spine_05"));
        if (CrouchUpper<=.001f || !Pose.IsValidIndex(Head) || !Pose.IsValidIndex(Chest)) return;
        const FQuat Now=Pose[Head].GetRotation(), Look=NeckRange(Ref,Chest,Head,Pose[Chest].GetRotation(),Now);
        TransformBranch(Pose,Ref,Head,(Look*Now.Inverse()).GetNormalized(),Pose[Head].GetLocation());
    };
    // Its grip is also thicker than the shared fist: the fingers of the hand that holds it open by a share of their bend.
    const auto EaseFist=[&](TArray<FTransform>& Pose,const FReferenceSkeleton& Ref,bool bRight)
    {
        if (Runner->DesignIndex()!=ShadyportDrum::Design || Runner->Utility) return;
        static FVector2D Open(.45,.5);
#if !UE_BUILD_SHIPPING
        static const bool bTuned=FParse::Value(FCommandLine::Get(),TEXT("FistReload="),Open.X) | FParse::Value(FCommandLine::Get(),TEXT("FistAim="),Open.Y);
#endif
        // The shared clip keeps its fist for a moment after the reload.
        constexpr double Linger=.35;
        if (bDrum) FistDone=Runner->Clock();
        const double Hold=bDrum ? FMath::SmoothStep(0.,.1,DrumPhase) : FistDone>=0. ? 1.-FMath::SmoothStep(.5*Linger,Linger,Runner->Clock()-FistDone) : 0.;
        // Keep the wider grip through locomotion. The reload owns the fingers until release.
        const double GripPose=FMath::Max(double(ShootWeight),DrumCarry*(1.-Hold));
        const double Share=FMath::Max(Open.X*Hold,Open.Y*GripPose)*(bRight ? 1.-MirrorWeight : double(MirrorWeight));
        if (Share<=0.) return;
        for (const TCHAR* Finger:{TEXT("thumb"),TEXT("middle"),TEXT("ring"),TEXT("pinky")})
            for (int32 Joint=1;Joint<4;++Joint)
            {
                const int32 Bone=Ref.FindBoneIndex(*FString::Printf(TEXT("%s_0%d_%s"),Finger,Joint,bRight ? TEXT("r") : TEXT("l")));
                if (!Pose.IsValidIndex(Bone)) continue;
                const FQuat Parent=Pose[Ref.GetParentIndex(Bone)].GetRotation(), Now=Pose[Bone].GetRotation();
                const FQuat Wanted=Parent*FQuat::Slerp(Parent.Inverse()*Now,Ref.GetRefBonePose()[Bone].GetRotation(),Share);
                TransformBranch(Pose,Ref,Bone,(Wanted*Now.Inverse()).GetNormalized(),Pose[Bone].GetLocation());
            }
    };
    const int32 PreviousRestGrip=RestGripDesign;
    if (bNeedToFlipSpaceBaseBuffers) RestGripDesign=INDEX_NONE;
    const bool bSupportGrip=Runner && (bMag || ShadyportSupportGrip::HasHandguard(Runner->DesignIndex()));
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && bSupportGrip && SupportWeight>0.f &&
        MirrorWeight<1.f && Runner->OnFootNow() && !Runner->Downed() && !IsSimulatingPhysics())
    {
        // Raised weapon: the left hand closes round the handguard, as in the camera arms (ShadyportSupportGrip).
        // Only the pistols keep the clip's hand.
        static const FName GripName(TEXT("HandGrip_R"));
        const FReferenceSkeleton& Ref=Mesh->GetRefSkeleton();
        const USkeletalMeshSocket* Socket=Mesh->FindSocket(GripName);
        const int32 Grip=Ref.FindBoneIndex(Socket ? Socket->BoneName : GripName);
        auto& Pose=GetEditableComponentSpaceTransforms();
        if (Pose.IsValidIndex(Grip))
        {
            const FTransform Weapon=HeldGrip*(Socket ? Socket->GetSocketLocalTransform() : FTransform::Identity)*Pose[Grip];
            PumpArm(Pose,Ref,Weapon,SupportWeight*(1.f-MirrorWeight),false);
            ClearCheek(Pose,Ref,Weapon.GetRotation(),1.);
            // Track the support arm in weapon space through stops and direction changes.
            const bool Resting=Runner->GetVelocity().SizeSquared2D()<4. && (CrouchUpper<.001f || CrouchUpper>.999f);
            if (Runner->TuckBlend>=.999f && MirrorWeight<=.001f && SupportWeight>=.999f &&
                PoseDelta>0.f && PoseDelta<.1f && !bDrum && !bMag && !LoadingShells())
            {
                const int32 Chain[]={Ref.FindBoneIndex(Arms[0].Upper),Ref.FindBoneIndex(Arms[0].Lower),Ref.FindBoneIndex(Arms[0].End)};
                if (Pose.IsValidIndex(Chain[0]) && Pose.IsValidIndex(Chain[1]) && Pose.IsValidIndex(Chain[2]))
                {
                    RestGripDesign=Runner->DesignIndex();
                    const FQuat Frame=Weapon.GetRotation();
                    const FQuat Raw[]={Pose[Chain[0]].GetRotation(),Pose[Chain[1]].GetRotation(),Pose[Chain[2]].GetRotation()};
                    for (int32 I=0;I<3;++I)
                    {
                        FQuat Local=(Frame.Inverse()*Raw[I]).GetNormalized();
                        if (PreviousRestGrip==RestGripDesign && I==0 && !Resting)
                        {
                            // Limit only the axial twist inherited from a change of gait.
                            // Undo it below the elbow to preserve both IK targets exactly.
                            const FVector Axis=(Pose[Chain[1]].GetLocation()-Pose[Chain[0]].GetLocation()).GetSafeNormal();
                            FQuat Swing,Twist;
                            (Frame*RestGripRotation[0]*Raw[0].Inverse()).GetNormalized().ToSwingTwist(Axis,Swing,Twist);
                            const double Angle=Twist.AngularDistance(FQuat::Identity);
                            const double Limit=FMath::DegreesToRadians(300.)*PoseDelta;
                            if (Angle>Limit)
                            {
                                const FQuat Fix=FQuat::Slerp(FQuat::Identity,Twist,1.-Limit/Angle).GetNormalized();
                                TransformBranch(Pose,Ref,Chain[0],Fix,Pose[Chain[0]].GetLocation());
                                TransformBranch(Pose,Ref,Chain[1],Fix.Inverse(),Pose[Chain[1]].GetLocation());
                                Local=(Frame.Inverse()*Pose[Chain[0]].GetRotation()).GetNormalized();
                            }
                        }
                        else if (PreviousRestGrip==RestGripDesign && Resting)
                        {
                            const double Angle=RestGripRotation[I].AngularDistance(Local);
                            const double Alpha=FMath::Min(1.-FMath::Exp(-28.*PoseDelta),
                                FMath::DegreesToRadians(90.)*PoseDelta/FMath::Max(Angle,1.e-6));
                            Local=FQuat::Slerp(RestGripRotation[I],Local,Alpha).GetNormalized();
                            const int32 Bone=Chain[I];
                            TransformBranch(Pose,Ref,Bone,(Frame*Local*Pose[Bone].GetRotation().Inverse()).GetNormalized(),
                                Pose[Bone].GetLocation());
                        }
                        RestGripRotation[I]=Local;
                    }
                }
            }
        }
    }
    // On the left shoulder the right hand is the support one, and closes round the model where it was placed.
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && bSupportGrip && SupportWeight*MirrorWeight>0.f &&
        Runner->OnFootNow() && !Runner->Downed() && !IsSimulatingPhysics())
    {
        if (const auto* Held=HeldModel.Get(); Held && Held->GetAttachParent()==this && Held->GetAttachSocketName()==NAME_None)
        {
            PumpArm(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),Held->GetRelativeTransform(),SupportWeight*MirrorWeight,true);
            ClearCheek(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),Held->GetRelativeTransform().GetRotation(),-1.);
        }
    }
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && Runner->OnFootNow() && !Runner->Downed() &&
        !Runner->HasCase() && !IsSimulatingPhysics())
        for (const bool bRight:{true,false}) EaseFist(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),bRight);
#if !UE_BUILD_SHIPPING
    if (bSampled && Runner && ShootClip.Get() && !Runner->Downed() && !Runner->ShowConsumeGesture() &&
        !Runner->HasCase() && !CarFloored(*Runner) &&
        (Runner->GetCharacterMovement()->IsMovingOnGround() || Runner->GetCharacterMovement()->IsFalling()))
    {
        // Joint limits remain active through the draw and flight. Only the ground
        // contact solver needs support beneath the feet.
        const double Weight=ShadyportCarryLayers::WeightFor(Runner)*
            (1.-CrouchUpper)*(1.-Runner->TuckBlend);
        if (Weight>.001)
        {
            for (const USceneComponent* Child:GetAttachChildren())
            {
                const auto* Worn=Cast<USkeletalMeshComponent>(Child);
                if (!Worn || !Worn->ComponentHasTag(TEXT("ShadyportStreet")) || !Worn->GetSkeletalMeshAsset()) continue;
                auto& Bones=GetEditableComponentSpaceTransforms();
                const auto* Movement=Runner->GetCharacterMovement();
                bool HasSupport=Movement->IsMovingOnGround();
                double Floor=HasSupport ? -FMath::Clamp(double(Movement->CurrentFloor.GetDistanceToFloor()),0.,4.) : 0.;
                // On spawn or just before landing the capsule can still be in flight
                // while the animation already puts the toes below a nearby surface.
                if (!HasSupport && Movement->Velocity.Z<=0.)
                {
                    const FVector Start=GetComponentLocation();
                    FHitResult Hit;
                    FCollisionQueryParams Query(SCENE_QUERY_STAT(CarryFootSupport),false,Runner);
                    if (GetWorld()->LineTraceSingleByChannel(Hit,Start+FVector(0,0,10.),Start-FVector(0,0,16.),
                        ECC_WorldStatic,Query) && Movement->IsWalkable(Hit))
                    {
                        Floor=GetComponentTransform().InverseTransformPosition(Hit.ImpactPoint).Z;
                        HasSupport=true;
                    }
                }
                const bool InitialHold=HandGesture.Model==0 && !HandGesture.Moving && UpLinear<.25 && !Runner->Utility && Movement->IsFalling();
                const bool StowingRifle=HandGesture.Moving && HandGesture.Model==0 && HandGesture.Model!=Runner->DesignIndex() && !Runner->Utility;
                if (InitialHold || StowingRifle)
                {
                    const int32 ArmBone=Mesh->GetRefSkeleton().FindBoneIndex(TEXT("upperarm_r"));
                    if (ArmBone>=0 && MirrorWeight<1.f)
                    {
                        const FVector Pivot=Bones[ArmBone].GetLocation();
                        const double Out=.06*Weight*(1.-MirrorWeight)*(InitialHold ? 1. : 1.-FMath::SmoothStep(0.,.16,HandGesture.Entry));
                        TransformBranch(Bones,Mesh->GetRefSkeleton(),ArmBone,FQuat(FVector::YAxisVector,Out),Pivot);
                    }
                }
                if (HandGesture.Moving && HandGesture.Model==4 && !Runner->Utility)
                {
                    const double Phase=HandGesture.Time/HandGesture.Gesture();
                    const double Clearance=FMath::SmoothStep(.16,.34,Phase)*(1.-FMath::SmoothStep(.54,.77,Phase));
                    const int32 CarryUpperBone=Mesh->GetRefSkeleton().FindBoneIndex(MirrorWeight>.5f ? TEXT("upperarm_l") : TEXT("upperarm_r"));
                    if (CarryUpperBone>=0 && Clearance>0.)
                        TransformBranch(Bones,Mesh->GetRefSkeleton(),CarryUpperBone,FQuat(FVector::YAxisVector,
                            (MirrorWeight>.5f ? -.12 : .12)*Weight*Clearance),Bones[CarryUpperBone].GetLocation());
                }
                double Lean=0.;
                // Bring both palms to the exchange before interpolating sockets.
                // Keep the forearms on opposite sides and leave the gait untouched.
                if (MirrorWeight>0.f && MirrorWeight<1.f && HandGesture.Model==4 && !Runner->Utility && HeldModel.IsValid())
                {
                    const auto& Skeleton=Mesh->GetRefSkeleton();
                    const int32 Chest=Skeleton.FindBoneIndex(TEXT("spine_05"));
                    const int32 HeadBone=Skeleton.FindBoneIndex(TEXT("head"));
                    if (HeadBone>=0 && Chest>=0)
                        Lean=FMath::SmoothStep(10.,23.,Bones[HeadBone].GetLocation().Y-Bones[Chest].GetLocation().Y);
                    const double Transfer=FMath::SmoothStep(0.,.275,double(MirrorWeight))*
                        FMath::SmoothStep(0.,.275,1.-MirrorWeight)*Weight;
                    for (int32 I=0;I<2 && Chest>=0;++I)
                    {
                        const int32 Wrist=Skeleton.FindBoneIndex(Arms[I].End);
                        const int32 Finger=Skeleton.FindBoneIndex(I==0 ? TEXT("middle_01_l") : TEXT("middle_01_r"));
                        if (Wrist<0 || Finger<0) continue;
                        const double Side=I==0 ? 1. : -1.;
                        const FVector Palm=FMath::Lerp(Bones[Wrist].GetLocation(),Bones[Finger].GetLocation(),.64);
                        // Approach the barrel from outside until the stock is clear of the right palm.
                        const double Outside=I==0 ? 7.5*(1.-FMath::SmoothStep(.47,.73,double(MirrorWeight))) : 0.;
                        // Pass below the face while the landing clip folds the torso forward.
                        const double Follow=FMath::SmoothStep(.59,.72,double(MirrorWeight));
                        const FVector Goal=Bones[Chest].GetLocation()+FVector(
                            Side*(9.-2.*Lean)+Outside*(1.-.75*Lean),40.+Side*5.+4.*Follow+6.*Lean,-4.+Side*5.-6.*Lean);
                        const FQuat Orientation=Bones[Wrist].GetRotation();
                        FBendMemory Bend;
                        Reach(Bones,Skeleton,Arms[I],Bones[Wrist].GetLocation()+(Goal-Palm)*Transfer,
                            FVector(Side*1.6,-.15,-.7),float(Transfer),0.,0.,Bend,0.,true);
                        TransformBranch(Bones,Skeleton,Wrist,Orientation*Bones[Wrist].GetRotation().Inverse(),Bones[Wrist].GetLocation());
                    }
                }
                ShadyportCarryLimits::Apply(Bones,Mesh->GetRefSkeleton(),Worn->GetSkeletalMeshAsset()->GetRefSkeleton(),
                    Weight,ShootWeight,MirrorWeight>.5f,Floor,HasSupport,ShadyportReload::Running(Runner->ReloadUntil,Runner->Clock(),Runner->DesignIndex()));
                PlaceHeldModel(Bones,Mesh->GetRefSkeleton());
                break;
            }
        }
    }
#endif
    // R-880: the hand that holds it goes from the shared grip to the wrist of the stock. The model stays where it was placed.
    if (FTransform Stock; bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && !Runner->Utility &&
        Shipyard::StockGrip(HandGesture.Model==INDEX_NONE ? Runner->DesignIndex() : HandGesture.Model,Stock) &&
        Runner->OnFootNow() && !Runner->Downed() && !Runner->HasCase() && !Runner->ShowConsumeGesture() && !IsSimulatingPhysics())
    {
        const auto* Held=HeldModel.Get();
        auto& Pose=GetEditableComponentSpaceTransforms();
        if (Held && Held->GetVisibleFlag() && Held->GetAttachParent()==this && Held->GetAttachSocketName()==NAME_None && Pose.IsValidIndex(GripBone))
        {
            if (MirrorWeight<1.f)
                ShadyportSupportGrip::Stock(Pose,Mesh->GetRefSkeleton(),Held->GetRelativeTransform(),Stock*GripRight*Pose[GripBone],1.-MirrorWeight,true);
            if (MirrorWeight>0.f && Pose.IsValidIndex(GripPartner))
            {
                FTransform Left(FScaleMatrix(FVector(1,-1,1))*Stock.ToMatrixWithScale()*GripLeft);
                Left.NormalizeRotation();
                ShadyportSupportGrip::Stock(Pose,Mesh->GetRefSkeleton(),Held->GetRelativeTransform(),Left*Pose[GripPartner],MirrorWeight,false);
            }
        }
    }
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Runner && LoadingShells()) PlaceShell();
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Magazine.bOn && MagPiece.IsValid())
    {
        // Seated it belongs to the weapon again.
        const FTransform At=FTransform(-ShadyportMag::Centre)*(Magazine.Phase<ShadyportMag::Seated ? Magazine.Part : ShadyportMag::Well(1.));
        MagPiece->SetRelativeTransform(At);
        if (MagStyle.IsValid()) MagStyle->SetRelativeTransform(MagBind*At);
    }
    // AWX: once the magazine is in, the right hand works the bolt while the model stays where it was held.
    // Over the left shoulder it is the free hand, and goes there from the magazine (MagArm).
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && Runner->DesignIndex()==ShadyportBolt::Design &&
        Runner->ReloadUntil>Runner->Clock() && Runner->OnFootNow() && !Runner->Downed() && !Runner->HasCase() && !IsSimulatingPhysics())
    {
        const double Phase=1.-(Runner->ReloadUntil-Runner->Clock())/ShadyportFps::ReloadSeconds(Runner->DesignIndex());
        const double Weight=ShadyportBolt::Hand(Phase)*(1.-MirrorWeight);
        const auto* Held=HeldModel.Get();
        auto& Pose=GetEditableComponentSpaceTransforms();
        if (Weight>0. && Held && Held->GetAttachParent()==this && Held->GetAttachSocketName()==NAME_None && Pose.IsValidIndex(GripBone))
        {
            const FTransform Bolt=ShadyportBolt::At(Phase);
            const double Lift=FMath::RadiansToDegrees(Bolt.GetRotation().GetAngle());
            ShadyportSupportGrip::Bolt(Pose,Mesh->GetRefSkeleton(),Held->GetRelativeTransform(),HeldGrip*GripRight*Pose[GripBone],
                Bolt.TransformPosition(ShadyportBolt::Knob),50.+.5*Lift,Weight);
        }
    }
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && !bDownPose &&
        Runner->OnFootNow() && !IsSimulatingPhysics() && (Runner->Utility ||
        (Runner->ThrowPoseAge()>=0. && Runner->ThrowPoseAge()<.45)))
    {
        auto& Pose=GetEditableComponentSpaceTransforms();
        const auto& Ref=Mesh->GetRefSkeleton();
        const int32 Hips=Ref.FindBoneIndex(TEXT("pelvis")),BackRoot=Ref.FindBoneIndex(TEXT("spine_01"));
        const int32 Top=Ref.FindBoneIndex(TEXT("spine_05"));
        if (Hips>0 && BackRoot>Hips && Top>BackRoot && Pose.Num()==Ref.GetNum())
        {
            const ShadyportCarryLimits::FRig Rig{Pose,Ref,Ref,1.};
            const FQuat Base=Rig.Frame(Hips);
            const FVector Heading=Base.UnrotateVector(Rig.Frame(Top).GetAxisY());
            const double TwistAngle=FMath::Atan2(Heading.X,Heading.Y);
            Rig.Rotate(BackRoot,FQuat(Base.GetAxisZ(),TwistAngle-FMath::Clamp(TwistAngle,-.67,.67)));
            const double Floor=-FMath::Clamp(double(Runner->GetCharacterMovement()->CurrentFloor.GetDistanceToFloor()),0.,4.);
            ShadyportCarryLimits::Apply(Pose,Ref,Ref,1.,0.,MirrorWeight>.5f,Floor);
            const FQuat ThrowChest=Rig.Frame(Top);
            const int32 ThrowNeck=Ref.FindBoneIndex(TEXT("neck_01"));
            const int32 ThrowHead=Ref.FindBoneIndex(TEXT("head"));
            if (ThrowNeck>Top && ThrowHead>ThrowNeck)
            {
                // Keep the underside of the chin above the collar as the torso leans.
                const FVector NeckUp=ThrowChest.GetAxisZ();
                const double Height=(Pose[ThrowHead].GetLocation()-Pose[Top].GetLocation())|NeckUp;
                const double Lift=FMath::Clamp(23.-Height,0.,1.65);
                TransformBranch(Pose,Ref,ThrowNeck,FQuat::Identity,Pose[ThrowNeck].GetLocation()+NeckUp*Lift);
            }
            for (int32 I=0;I<2;++I)
            {
                const int32 Collar=Ref.FindBoneIndex(I ? TEXT("clavicle_r") : TEXT("clavicle_l"));
                const int32 Arm=Ref.FindBoneIndex(Arms[I].Upper),Bend=Ref.FindBoneIndex(Arms[I].Lower);
                const int32 Hand=Ref.FindBoneIndex(Arms[I].End);
                if (Collar<0 || Arm<0 || Bend<0 || Hand<0) continue;
                // The compact carry normally closes both hands on one grip.
                // Give the free hand its own path and keep low elbows outside the ribs.
                const FQuat ChestFrame=Rig.Frame(Top);
                const double SideSign=I ? -1. : 1.;
                const int32 ThighId=Ref.FindBoneIndex(I ? TEXT("thigh_r") : TEXT("thigh_l"));
                const int32 ShinId=Ref.FindBoneIndex(I ? TEXT("calf_r") : TEXT("calf_l"));
                if (ThighId>0 && ShinId>ThighId)
                {
                    // Correct crossover only when the knees converge in the pelvis frame.
                    const double Separation=SideSign*((Pose[ShinId].GetLocation()-Pose[Hips].GetLocation())|Base.GetAxisX());
                    const double Widen=FMath::Clamp((10.5-Separation)/42.,0.,.068);
                    if (Widen>0.) Rig.Rotate(ThighId,FQuat(Base.GetAxisY(),-SideSign*Widen));
                }
                const FVector Outward=ChestFrame.GetAxisX()*SideSign;
                const FVector ShoulderPoint=Pose[Arm].GetLocation();
                const FVector ArmVector=Pose[Bend].GetLocation()-ShoulderPoint;
                const FVector HandVector=Pose[Hand].GetLocation()-ShoulderPoint;
                const double Low=FMath::SmoothStep(0.,20.,-(ArmVector|ChestFrame.GetAxisZ()));
                const bool FreeHand=(I==0)==(MirrorWeight<.5f);
                const double Gap=FMath::Clamp(8.5-(ArmVector|Outward),0.,13.)*Low;
                const double WristSide=(Pose[Hand].GetLocation()-Pose[Top].GetLocation())|Outward;
                const double Open=FreeHand ?
                    FMath::Clamp(14.-WristSide,0.,16.) : 0.;
                if (Gap>0. || Open>0.)
                {
                    const FVector Lever=Open>Gap*1.6 ? HandVector : ArmVector;
                    Rig.Rotate(Arm,FQuat::FindBetweenVectors(Lever,Lever+Outward*(Open>Gap*1.6 ? Open : Gap)));
                }
                if (FreeHand)
                {
                    const int32 OtherHand=Ref.FindBoneIndex(Arms[1-I].End);
                    if (OtherHand>=0)
                    {
                        const FVector DeltaHand=Pose[Hand].GetLocation()-Pose[OtherHand].GetLocation();
                        const double Extra=FMath::Clamp(21.-DeltaHand.Size(),0.,15.);
                        const FVector Lever=Pose[Hand].GetLocation()-ShoulderPoint;
                        if (Extra>0.) Rig.Rotate(Arm,FQuat::FindBetweenVectors(Lever,Lever+Outward*Extra));
                    }
                }
                // In recovery the free wrist crosses the belt when the player
                // strafes. Steer the whole arm outside it, leaving the grip and
                // the release frame untouched. Ease out before the next draw.
                const double RecoveryAge=Runner->ThrowPoseAge();
                if (!Runner->Utility && FreeHand && RecoveryAge>0. && RecoveryAge<.45)
                {
                    const FVector WristDelta=Pose[Hand].GetLocation()-Pose[Top].GetLocation();
                    const double Drop=FMath::SmoothStep(13.,26.,-(WristDelta|ChestFrame.GetAxisZ()));
                    const double Recovery=FMath::SmoothStep(0.,.10,RecoveryAge)*(1.-FMath::SmoothStep(.39,.45,RecoveryAge));
                    const double Clearance=FMath::Clamp(22.-(WristDelta|Outward),0.,8.)*Drop*Recovery;
                    const FVector Lever=Pose[Hand].GetLocation()-ShoulderPoint;
                    if (Clearance>0.) Rig.Rotate(Arm,FQuat::FindBetweenVectors(Lever,Lever+Outward*Clearance));
                }
                const FVector UpperArmDir=Rig.Dir(Arm,Bend),Lower=Rig.Dir(Bend,Hand);
                const double Flexion=FMath::Acos(UpperArmDir|Lower);
                if (Flexion>FMath::DegreesToRadians(143.))
                    Rig.Rotate(Bend,FQuat((Lower^UpperArmDir).GetSafeNormal(),Flexion-FMath::DegreesToRadians(143.)));
                // Distribute axial rotation without moving the elbow or losing the grip.
                FQuat Rel=(Rig.Frame(Collar).Inverse()*Rig.Frame(Arm)).GetNormalized();
                Rel.EnforceShortestArcWith(FQuat::Identity);
                const FVector Axis=(Rig.Bind(Bend)-Rig.Bind(Arm)).GetSafeNormal();
                const double Roll=2.*FMath::Atan2(FVector(Rel.X,Rel.Y,Rel.Z)|Axis,Rel.W);
                const FQuat Fix(Rig.Dir(Arm,Bend),FMath::Clamp(Roll,-1.16,1.16)-Roll);
                Rig.Rotate(Arm,Fix);
                Rig.Rotate(Bend,Fix.Inverse());
                const FQuat Palm=Rig.Frame(Hand), Forearm=Rig.Frame(Bend);
                const double Turn=Palm.AngularDistance(Forearm);
                if (Turn>1.10)
                    Rig.Rotate(Hand,FQuat::Slerp(Forearm,Palm,1.10/Turn)*Palm.Inverse());
            }
            if (Runner->Utility) PlaceHeldModel(Pose,Ref);
        }
    }
    if (bCash)
    {
        const double T=ShadyportCashCadence::Phase(*Runner);
        auto& Animated=GetEditableComponentSpaceTransforms();
        const auto& Ref=Mesh->GetRefSkeleton();
        if (T>=0.)
        {
            const double Floor=-FMath::Clamp(double(Runner->GetCharacterMovement()->CurrentFloor.GetDistanceToFloor()),0.,4.);
            const FVector Spot=ShadyportCashCadence::Spot(*Runner);
            const bool bMirror=ShadyportCashCadence::Mirrored(*Runner);
            const int32 Holding=Ref.FindBoneIndex(Arms[bMirror ? 0 : 1].End);
            auto* Held=HeldModel.Get();
            const bool bPlaced=Held && Held->GetAttachParent()==this && Held->GetAttachSocketName()==NAME_None && Animated.IsValidIndex(Holding);
            const FTransform Model=bPlaced ? Held->GetRelativeTransform().GetRelativeTransform(Animated[Holding]) : FTransform::Identity;
            ShadyportCashCadence::Apply(Animated,Ref,T,Floor,Spot,bMirror);
            // Already placed by the layers above: it goes with the hand that holds it.
            if (bPlaced)
            {
                const FTransform Moved=Model*Animated[Holding];
                Held->SetRelativeLocationAndRotation(Moved.GetLocation(),Moved.GetRotation());
            }
            // The stack starts at its real place on the table. Only the free arm follows that offset,
            // keeping the recorded elbow pole and hand rotation.
            const double Contact=ShadyportCashCadence::Follow(T);
            const FLimb& Arm=Arms[bMirror ? 1 : 0];
            const int32 Wrist=Ref.FindBoneIndex(Arm.End),Elbow=Ref.FindBoneIndex(Arm.Lower);
            const int32 Shoulder=Ref.FindBoneIndex(Arm.Upper);
            if (Contact>0. && Animated.IsValidIndex(Wrist) && Animated.IsValidIndex(Elbow) && Animated.IsValidIndex(Shoulder))
            {
                const FVector Shift=GetComponentTransform().InverseTransformPosition(CashCentre.GetLocation())
                    -ShadyportCashCadence::Bundle(T,Spot,bMirror).GetLocation()-FVector(0,0,Floor);
                const FVector Target=Animated[Wrist].GetLocation()+Shift*Contact;
                const FQuat Grip=Animated[Wrist].GetRotation();
                const FVector Pole=Animated[Elbow].GetLocation()-Animated[Shoulder].GetLocation();
                FBendMemory Bend;
                Reach(Animated,Ref,Arm,Target,Pole,1.f,0.,0.,Bend,0.,true);
                TransformBranch(Animated,Ref,Wrist,Grip*Animated[Wrist].GetRotation().Inverse(),Animated[Wrist].GetLocation());
                // Protract the shoulder for the far row without stretching the forearm.
                const FVector Residual=(Target-Animated[Wrist].GetLocation()).GetClampedToMaxSize(5.);
                for (int32 I=0;I<Animated.Num();++I)
                    if (I==Shoulder || Ref.BoneIsChildOf(I,Shoulder)) Animated[I].AddToTranslation(Residual);
            }
        }
    }
    Super::FinalizeBoneTransform();
}

void AShadyportCharacter::UpdateLowPose(float Dt)
{
    auto* Body=CastChecked<UShadyportBodyMesh>(GetMesh());
    const FVector Velocity=GetVelocity();
    Body->UpdateFacing(GetActorRotation().Yaw,Dt);
    const double Facing=GetActorRotation().Yaw+Body->FacingOffset();
    const FVector Local=FRotator(0,-Body->FacingOffset(),0).RotateVector(Body->GetComponentTransform().InverseTransformVectorNoScale(Velocity));
    const float Speed=Velocity.Size2D();
    const float StrideYaw=Speed>85.f && GetCharacterMovement()->IsMovingOnGround()
        ? FMath::Clamp(float(FMath::RadiansToDegrees(FMath::Atan2(-Local.X,FMath::Abs(Local.Y)))),-48.f,48.f) : 0.f;
    // Keep the jog clock running independently of the one-shot upper body clip.
    auto* Jog=Motions.IsValidIndex(5) ? Motions[5].Get() : nullptr;
    Body->ReloadJog=Jog;
    const bool bMovingReload=ShadyportReload::Running(ReloadUntil,Clock(),DesignIndex()) && !bIsCrouched && GetCharacterMovement()->IsMovingOnGround();
    Body->JogWeight=bMovingReload ? FMath::SmoothStep(5.f,85.f,Speed) : 0.f;
    if (Jog && Jog->GetPlayLength()>0.f)
    {
        if (LastPose==1 || LastPose==5) Body->JogTime=Body->GetPosition();
        else if (Body->JogWeight>0.f)
            Body->JogTime=FMath::Fmod(Body->JogTime+Dt*FMath::Clamp(Speed/450.f,.35f,1.85f),float(Jog->GetPlayLength()));
    }
    // Free hands are never mirrored, so their gait keeps its own side.
    Body->Motion.Update(*this,Dt,
        {Facing,Body->IsStrafing(),Body->HandMirror()>.5f && !Body->bMotionFree,Body->bMotionFree});
    Body->UpdateDown(*this,GetCharacterMovement()->IsMovingOnGround() ? Local : FVector::ZeroVector,Dt);
    Body->UpdateLocomotion(bIsCrouched,Speed,StrideYaw,GetCharacterMovement()->IsMovingOnGround() ? Local : FVector::ZeroVector,Dt);
}
