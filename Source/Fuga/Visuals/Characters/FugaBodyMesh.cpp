#include "FugaBodyMesh.h"
#include "AnimationRuntime.h"
#include "Engine/SkeletalMesh.h"
#include "FugaGame.h"
#include "FugaBlockShop.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
    namespace Capture
    {
        #include "FugaMotionData.inl"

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

    // Rounded shoe and outsole in the same bind space as FugaRunnerAppearance::BuildLeg.
    double ShoeClearance(const USkeletalMesh& Mesh,const FTransform& Bind,int32 Toe,const FQuat& Orientation)
    {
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
        Pole=FMath::Lerp(Animated,Pole,FMath::SmoothStep(0.f,.85f,Weight)).GetSafeNormal(UE_SMALL_NUMBER,Pole);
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
}

#include "FugaFacetPose.inl"

void UFugaBodyMesh::BeginStrideBlend()
{
    if (!WasRecentlyRendered() || IsSimulatingPhysics()) return;
    // A quick reversal starts from the visible blend, before procedural IK.
    const auto& Local=GetBoneSpaceTransforms();
    if (!bFrontSlide && PreviousStride.Num()==Local.Num())
    {
        const float Alpha=FMath::SmoothStep(0.f,.15f,BlendAge);
        for (int32 I=0;I<Local.Num();++I) PreviousStride[I].BlendWith(Local[I],Alpha);
    }
    else PreviousStride=Local;
    BlendAge=0.f;
}

void UFugaBodyMesh::UpdateLocomotion(EFugaLowMove Move,bool bCrouched,double Elapsed,float Speed,float DirectionYaw,float StrideYaw,const FVector& GroundVelocity,float Dt)
{
    PoseDelta=Dt;
    BlendAge+=Dt;
    if (BlendAge>=.15f) PreviousStride.Reset();
    const bool bSlide=FugaLocomotion::IsSlide(Move);
    const bool bFlat=FugaLocomotion::IsFlat(Move);
    const bool bDive=Move==EFugaLowMove::Dive;
    if (bSlide || bFlat) bFrontSlide=Move==EFugaLowMove::SlideFront;
    if (!bSlide && SlideWeight<.001f && (bCrouched || CrouchWeight<.001f)) bFrontSlide=false;
    const float Time=float(Elapsed);
    if (bSlide || bDive) ActionAge=FMath::Max(0.f,Time);
    if (bWasFlat && !bFlat) RiseAge=0.f;
    bWasFlat=bFlat;
    RiseAge=FMath::Min(1.f,RiseAge+Dt/.43f);
    const float ForwardSpeed=GroundVelocity.Y;
    const float RunTarget=Move==EFugaLowMove::None && !bCrouched ? FMath::SmoothStep(330.f,620.f,ForwardSpeed) : 0.f;
    RunWeight=FMath::Lerp(RunWeight,RunTarget,1.f-FMath::Exp(-22.f*Dt));
    if (Move==EFugaLowMove::SlideFront) RunWeight=FMath::Min(RunWeight,1.f-FMath::SmoothStep(0.f,.075f,ActionAge));
    RunPhase=FMath::Frac(RunPhase+FMath::Min(2.35f,FMath::Max(0.f,ForwardSpeed)/272.f)*Dt);
    if (Move==EFugaLowMove::Prone)
    {
        const float Travel=ForwardSpeed<-.25f*Speed ? -Speed : Speed;
        CrawlPhase=FMath::Frac(1.f+CrawlPhase+Travel*Dt/86.f);
    }
    // Give lateral plants a short load phase instead of folding both knees on the first tick.
    const float LateralLoad=bSlide && !bFrontSlide ? FMath::SmoothStep(0.f,.09f,Time) : 1.f;
    const float GroundWeight=bDive ? 0.f : bCrouched ? LateralLoad : FMath::SmoothStep(.08f,.48f,FlatWeight);
    const float Drop=bSlide ? FMath::Clamp(float((90.-Capture::Read(Capture::Lower,Time/.175).Hip)/30.),0.f,1.f) : 0.f;
    // The approved frontal slide keeps its own timing. Only lateral entries use the captured drop.
    const float Front=FMath::SmoothStep(0.f,.15f,Time);
    const float Entry=Move==EFugaLowMove::SlideFront ? Front : .7f*Drop+.3f*Front;
    const float SlideTarget=bSlide ? Entry*(1.f-FMath::SmoothStep(.34f,FugaLocomotion::SlideSeconds,Time)) : 0.f;
    const float FlatTarget=bDive ? FMath::SmoothStep(0.f,.19f,Time) : bFlat ? 1.f : 1.f-FMath::SmoothStep(0.f,.55f,RiseAge);
    CrouchWeight=FMath::Lerp(CrouchWeight,GroundWeight,1.f-FMath::Exp(-16.f*Dt));
    SlideWeight=FMath::Lerp(SlideWeight,SlideTarget,1.f-FMath::Exp(-(bSlide ? 21.f : 14.f)*Dt));
    // Give the supporting arm time to push the chest up before the hips rise.
    FlatWeight=FMath::Lerp(FlatWeight,FlatTarget,1.f-FMath::Exp(-(bFlat ? 18.f : 9.f)*Dt));
    if (bSlide) SlideSide=Move==EFugaLowMove::SlideLeft ? 1.f : Move==EFugaLowMove::SlideRight ? -1.f : 0.f;
    const float Lift=bDive ? FMath::SmoothStep(0.f,.14f,Time)*(1.f-FMath::SmoothStep(.14f,.32f,Time)) : 0.f;
    DiveLift=FMath::Lerp(DiveLift,Lift,1.f-FMath::Exp(-28.f*Dt));
    CrawlWeight=FMath::FInterpTo(CrawlWeight,Move==EFugaLowMove::Prone ? FMath::Clamp(Speed/85.f,0.f,1.f) : 0.f,Dt,12.f);
    // Filter the vector as a whole so a reversal shortens the step through zero.
    const FVector Travel=bCrouched && !bFlat && !bSlide
        ? GroundVelocity.GetSafeNormal2D()*FMath::Clamp(Speed/180.f,0.f,1.f) : FVector::ZeroVector;
    StepDirection=FMath::Lerp(StepDirection,Travel,1.f-FMath::Exp(-16.f*Dt));
    // Preserve the phase accumulated before the approved slide, independent of crouch gait.
    FrontCycle=FMath::Fmod(FrontCycle+Speed*Dt*(bFlat ? .076f : .042f),2.f*PI);
    FrontStepWeight=FMath::FInterpTo(FrontStepWeight,FMath::Clamp(Speed/180.f,0.f,1.f),Dt,12.f);
    const float TargetYaw=bDive ? DirectionYaw : (bFlat ? DiveYaw*FMath::Exp(-5.f*Dt) : 0.f);
    DiveYaw=FMath::UnwindDegrees(DiveYaw+FMath::FindDeltaAngleDegrees(DiveYaw,TargetYaw)*FMath::Min(1.f,Dt*16.f));
    LegYaw=FMath::Lerp(LegYaw,StrideYaw,1.f-FMath::Exp(-14.f*Dt));
    if (!Travel.IsZero()) Cycle=FMath::Fmod(Cycle+Speed*Dt*.042f,2.f*PI);
}

float UFugaBodyMesh::ShoulderHeight(float PhysicalEyeHeight) const
{
    const float Standing=FMath::Clamp(PhysicalEyeHeight,158.5f,161.5f);
    const float Crouched=FMath::Lerp(Standing,113.f,CrouchWeight);
    const float Slide=FMath::IsNearlyZero(SlideSide) ? 92.f : 82.f;
    return FMath::Lerp(FMath::Lerp(Crouched,Slide,SlideWeight),51.f,FlatWeight);
}

void UFugaBodyMesh::FinalizeBoneTransform()
{
    if (bFrontSlide || PoseDelta>.1f || (RunWeight<.001f && FMath::Max3(CrouchWeight,SlideWeight,FlatWeight)<.001f))
        for (int I=0;I<2;++I) Knees[I].bValid=Elbows[I].bValid=false;
    const auto* Mesh=GetSkeletalMeshAsset();
    const auto* Runner=Cast<AFugaCharacter>(GetOwner());
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && Runner->OnFootNow() &&
        !IsSimulatingPhysics() && (RunWeight>.001f || RiseAge<1.f || PreviousStride.Num()>0 || FMath::Max3(CrouchWeight,SlideWeight,FlatWeight)>.001f || FMath::Abs(LegYaw)>.15f))
    {
        const FReferenceSkeleton& Ref=Mesh->GetRefSkeleton();
        auto& Pose=GetEditableComponentSpaceTransforms();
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
            const double Ground=double(CrouchWeight)*(1.-SlideWeight)*(1.-FlatWeight);
            const double Sliding=double(SlideWeight)*(1.-FlatWeight);
            const float LowWeight=FMath::Clamp(float(Ground+Sliding+FlatWeight),0.f,1.f);
            const bool bSideSlide=!FMath::IsNearlyZero(SlideSide);
            const auto Run=Capture::Read(Capture::Sprint,RunPhase);
            const auto Launch=Capture::Read(Capture::Launch,ActionAge/.245);
            const auto Crawl=Capture::Read(Capture::Crawl,CrawlPhase);
            const auto Drop=Capture::Read(Capture::Lower,ActionAge/.175);
            const auto Cut=Capture::Read(Capture::Cut,ActionAge/.23);
            const auto Rise=Capture::Read(Capture::Rise,RiseAge);
            const double Sprint=RunWeight*(1.-LowWeight);
            const double Takeoff=DiveLift*FMath::SmoothStep(0.,.09,double(ActionAge))*(1.-FMath::SmoothStep(.16,.315,double(ActionAge)));
            const double Plant=bSideSlide ? Sliding*(1.-FMath::SmoothStep(.09,.26,double(ActionAge))) : 0.;
            const double Push=FMath::SmoothStep(.025f,.4f,RiseAge)*(1.-FMath::SmoothStep(.62f,1.f,RiseAge));
            const double Transfer=CrawlWeight*FMath::Tanh((Crawl.Legs[0].Reach-Crawl.Legs[1].Reach)/20.);
            // Move the pelvis over the supporting leg and compress at double support.
            const double StepWeight=StepDirection.Size2D();
            const double SwingSide=FMath::Cos(Cycle);
            // The residual slide weight can persist into the next gait. Hand over
            // as the new stride loads instead of snapping when the slide expires.
            const double Front=bFrontSlide ? 1.-FMath::SmoothStep(0.,.75,StepWeight) : 0.;
            const FVector CrouchTarget=FVector(0,-12,60)+
                FVector(-3.2*SwingSide,0.,2.*SwingSide*SwingSide-1.)*(StepWeight*(1.-Front));
            const FVector SlideTarget(SlideSide*11,bSideSlide ? -9. : -16.,bSideSlide ? 15. : 48.);
            const FVector FlatTarget(Transfer*3.+Crawl.Sway*CrawlWeight,-17,12.5+(Crawl.Hip-58.)*.6*CrawlWeight);
            const FQuat Facing(FVector::UpVector,FMath::DegreesToRadians(DiveYaw)*FlatWeight);
            Base=FMath::Lerp(Base,FVector(Run.Sway,0,Run.Hip-7.)*Scale,double(RunWeight));
            FVector Target=Base*(1.-Ground-Sliding-FlatWeight)+Scale*Facing.RotateVector(CrouchTarget*Ground+SlideTarget*Sliding+FlatTarget*FlatWeight);
            Target+=Scale*Facing.RotateVector(FVector(Launch.Sway,13.,(Launch.Hip-81.)*.76)*Takeoff);
            Target.X+=Plant*(-SlideSide*Cut.Sway+Drop.Sway*.25)+Rise.Sway*Push;
            Target.Z+=Push*(Rise.Hip-60.)*.38+Plant*(Cut.Hip-91.)*.32;
            const double Pitch=22.*Ground+(bSideSlide ? 4. : -5.)*Sliding+88.*FlatWeight+
                .45*Sprint*Run.Pitch+Takeoff*(Launch.Pitch-88.*FlatWeight)*.44+
                Plant*Cut.Pitch*.35+Push*(Rise.Pitch-45.)*.45;
            const FQuat PitchRotation(FVector::ForwardVector,FMath::DegreesToRadians(-Pitch));
            const FQuat RollRotation(FVector::RightVector,FMath::DegreesToRadians(25.*SlideSide*Sliding+6.*Transfer*FlatWeight-.7*Sprint*Run.ShoulderDelta+Plant*Drop.ShoulderDelta*.35));
            FVector AnimatedFeet[2],AnimatedHands[2];
            FQuat AnimatedSoles[2],AnimatedWrists[2];
            for (int I=0;I<2;++I)
            {
                const int32 Foot=Ref.FindBoneIndex(Legs[I].End),Hand=Ref.FindBoneIndex(Arms[I].End);
                AnimatedFeet[I]=Pose.IsValidIndex(Foot) ? Pose[Foot].GetLocation() : Base;
                AnimatedSoles[I]=Pose.IsValidIndex(Foot) ? Pose[Foot].GetRotation() : FQuat::Identity;
                AnimatedWrists[I]=Pose.IsValidIndex(Hand) ? Pose[Hand].GetRotation() : FQuat::Identity;
                AnimatedHands[I]=Pose.IsValidIndex(Hand) ? Pose[Hand].GetLocation() : Base;
            }
            const double Twist=Run.Twist*Sprint*.45+Takeoff*Launch.Twist*.45+Push*Rise.Twist*.35+
                Plant*SlideSide*Cut.Twist*.4+Crawl.Twist*CrawlWeight*.5;
            const FQuat Torso(FVector::UpVector,FMath::DegreesToRadians(Twist));
            TransformBranch(Pose,Ref,Hips,Facing*Torso*RollRotation*PitchRotation,Target);
            if (FlatWeight>.001f)
            {
                // A staggered standing pose turns into a roll when pitched forward.
                // Unwind at the spine, preserving the independent gaze and crawl shift.
                const int32 Spine=Ref.FindBoneIndex(TEXT("spine_01"));
                const int32 Left=Ref.FindBoneIndex(Arms[0].Upper),Right=Ref.FindBoneIndex(Arms[1].Upper);
                const int32 Neck=Ref.FindBoneIndex(TEXT("neck_01"));
                FQuat Unroll=FQuat::Identity;
                if (Pose.IsValidIndex(Spine) && Pose.IsValidIndex(Left) && Pose.IsValidIndex(Right))
                {
                    const FVector Line=Facing.UnrotateVector(Pose[Left].GetLocation()-Pose[Right].GetLocation());
                    const double Angle=FMath::Atan2(Line.Z,FMath::Max(1.,Line.X));
                    Unroll=FQuat(Facing.RotateVector(FVector::RightVector),
                        (Angle+FMath::DegreesToRadians(5.*Transfer))*FMath::SmoothStep(.3f,1.f,FlatWeight));
                    TransformBranch(Pose,Ref,Spine,Unroll,Pose[Spine].GetLocation());
                }
                if (Pose.IsValidIndex(Neck))
                {
                    const FQuat Look(Facing.RotateVector(FVector::ForwardVector),FMath::DegreesToRadians(84.*FlatWeight));
                    TransformBranch(Pose,Ref,Neck,Look*Unroll.Inverse(),Pose[Neck].GetLocation());
                }
            }

            const double Stride=FMath::Sin(Cycle);
            const FQuat StrideFacing(FVector::UpVector,FMath::DegreesToRadians(LegYaw*(1.f-LowWeight)));
            for (const FLimb& Leg:Legs)
            {
                const int32 Thigh=Ref.FindBoneIndex(Leg.Upper);
                if (Pose.IsValidIndex(Thigh))
                    TransformBranch(Pose,Ref,Thigh,StrideFacing,Target+StrideFacing.RotateVector(Pose[Thigh].GetLocation()-Target));
                const double Drive=FMath::Min(1.,LowWeight+Sprint+Push+Takeoff);
                if (Drive<=.001) continue;
                const double Step=Stride*Leg.Side;
                const bool bLeading=SlideSide*Leg.Side>0;
                const double Swing=FMath::Max(0.,SwingSide*Leg.Side);
                // Limit the inward step so the soles never cross during a strafe.
                const FVector CrouchFoot=FMath::Lerp(
                    FVector(Leg.Side*14.+Step*StepDirection.X*7.,Step*StepDirection.Y*22.,0.),
                    FVector(Leg.Side*14.,-FMath::Sin(FrontCycle)*Leg.Side*19.*FrontStepWeight,0.),Front);
                const double FrontSwing=FMath::Max(0.,-FMath::Cos(FrontCycle)*Leg.Side);
                const double StepLift=FMath::Lerp(Swing*Swing*StepWeight,FrontSwing*FrontSwing*FrontStepWeight,Front);
                const FVector SlideFoot=bSideSlide ? FVector(Leg.Side*13+SlideSide*(bLeading ? 63. : 30.),bLeading ? 17. : -15.,8.)
                    : FVector(Leg.Side*15,-53.+Leg.Side*5.,9.);
                const int I=Leg.Side>0 ? 0 : 1;
                const auto& Stroke=Crawl.Legs[I];
                const auto& Gait=Run.Legs[I];
                const auto& Jump=Launch.Legs[I];
                const auto& Stand=Rise.Legs[I];
                const auto& Brake=Cut.Legs[bLeading ? 0 : 1];
                const FVector ProneFoot(Leg.Side*15.+(Stroke.Knee.X-Leg.Side*20.)*CrawlWeight*.65,
                    -96.+(Stroke.Foot.Y+47.)*CrawlWeight*.82,0.);
                const FVector Foot=Scale*(CrouchFoot*Ground+SlideFoot*Sliding+ProneFoot*FlatWeight)/FMath::Max(.0001f,LowWeight);
                const FVector SlideBend=bSideSlide ? FVector(0,1,.25) : FVector(Leg.Side*.12,1,-1.);
                const FVector Bend=FVector(0,1,0)*Ground+SlideBend*Sliding+FVector(Leg.Side*.85,0,.45)*FlatWeight;
                const FVector Running=StrideFacing.RotateVector(FVector(Gait.Foot.X+Leg.Side*4.,Gait.Foot.Y,Gait.Foot.Z)*Scale);
                FVector Goal=FMath::Lerp(FMath::Lerp(AnimatedFeet[I],Running,double(RunWeight)),Facing.RotateVector(Foot),LowWeight);
                const auto Place=[&](FVector Point,double Amount)
                {
                    Point.Z=0.;
                    Goal=FMath::Lerp(Goal,Facing.RotateVector(Point*Scale),Amount);
                };
                Place(FVector(Jump.Foot.X*.6+Leg.Side*10.,Jump.Foot.Y,0.),Takeoff*.85);
                Place(FVector(SlideSide*Brake.Foot.Y,-Leg.Side*Brake.Foot.X,0.),Plant*.48);
                // The leading foot draws under the chest before the rear knee unloads.
                const double Tuck=FMath::SmoothStep(I==0 ? .0f : .07f,I==0 ? .41f : .48f,RiseAge)*
                    (1.-FMath::SmoothStep(.65f,1.f,RiseAge));
                Place(Stand.Foot,Tuck*.85);
                const int32 Ankle=Ref.FindBoneIndex(Leg.End);
                const int32 Toe=Ref.FindBoneIndex(I==0 ? TEXT("ball_l") : TEXT("ball_r"));
                if (!Pose.IsValidIndex(Ankle) || !Pose.IsValidIndex(Toe)) continue;
                const auto Bind=FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Ankle);
                const double Trail=FlatWeight+(bSideSlide ? 0. : Sliding);
                const double Turn=Leg.Side*(10.+Trail*18.)+SlideSide*Sliding*(bLeading ? -67. : -24.);
                const double RunPitch=FMath::Clamp(Gait.ToePitch+24.,-95.,16.);
                const double FootPitch=FMath::Lerp(FMath::Lerp(-108.*Trail,RunPitch,Sprint),
                    FMath::Clamp(Stand.ToePitch+24.,-95.,0.),Push);
                const FQuat Shoe=Facing*FQuat(FVector::UpVector,FMath::DegreesToRadians(LegYaw*Sprint))*
                    FQuat(FVector::UpVector,FMath::DegreesToRadians(Turn))*
                    FQuat(FVector::ForwardVector,FMath::DegreesToRadians(FMath::Lerp(FootPitch,Jump.ToePitch+22.,Takeoff*.65)));
                const FQuat Rotation=FQuat::Slerp(AnimatedSoles[I],Shoe*Bind.GetRotation(),FMath::SmoothStep(0.,.85,Drive));
                const double Clearance=ShoeClearance(*Mesh,Bind,Toe,Rotation*Bind.GetRotation().Inverse());
                const double Lift=StepLift*9.*Ground*(1.-Push)+FlatWeight*CrawlWeight*FMath::Max(0.,Stroke.Foot.Z-18.)*.6+
                    Takeoff*FMath::Clamp((Jump.Foot.Z-9.)*.55,0.,32.)+(I==0 ? Push*FMath::Max(0.,Stand.Foot.Z-12.)*.55 : 0.)+
                    Plant*FMath::Max(0.,Brake.Foot.Z-10.)*.5;
                Goal.Z=FMath::Max(Clearance,FMath::Lerp(FMath::Lerp(AnimatedFeet[I].Z,Running.Z,double(RunWeight)),Clearance,FMath::Max(double(LowWeight),Push)))+Lift;
                const double Rest=FMath::SmoothStep(.55,1.,double(FlatWeight)+Sliding*(bSideSlide ? 0. : 1.))*(1.-DiveLift);
                const double Load=I==1 ? FMath::Max(Rest,Push*(1.-FMath::SmoothStep(.5f,.77f,RiseAge))) : Rest;
                const FVector RunBend=bFrontSlide ? Gait.Knee.GetSafeNormal() :
                    FVector(.012*Gait.Knee.X,1.,.01*Gait.Knee.Y);
                const FVector Pole=Facing.RotateVector(Bend+FVector(Jump.Knee.X*.006,.8,-.25)*Takeoff+
                    Stand.Knee.GetSafeNormal()*Push*.45)+StrideFacing.RotateVector(RunBend)*Sprint;
                Reach(Pose,Ref,Leg,Goal,Pole,Drive,8.5*Scale,Load,Knees[I],bFrontSlide ? 0. : 590.*PoseDelta);
                TransformBranch(Pose,Ref,Ankle,Rotation*Pose[Ankle].GetRotation().Inverse(),Pose[Ankle].GetLocation());
            }
            const int32 RightHand=Ref.FindBoneIndex(Arms[1].End);
            const FVector Anchor=Pose.IsValidIndex(RightHand) ? Pose[RightHand].GetLocation() : AnimatedHands[1];
            for (const FLimb& Arm:Arms)
            {
                if (FlatWeight<=.001f) { Elbows[Arm.Side>0 ? 0 : 1].bValid=false; continue; }
                const double ReachCycle=Transfer*Arm.Side;
                const int I=Arm.Side>0 ? 0 : 1;
                const int32 Wrist=Ref.FindBoneIndex(Arm.End);
                if (!Pose.IsValidIndex(Wrist)) continue;
                // Keep the relative hand pose from the source clip while the elbows take the load.
                const FVector Hand=FVector(-13.,48.+Transfer*3.+Takeoff*(Launch.Legs[0].Reach+Launch.Legs[1].Reach-20.)*.225,16.+DiveLift*10.)+
                    (AnimatedHands[I]-AnimatedHands[1])/Scale;
                const FVector Carried=Anchor+Facing.RotateVector(AnimatedHands[I]-AnimatedHands[1]);
                const FVector Goal=FMath::Lerp(Carried,Facing.RotateVector(Hand*Scale),FMath::SmoothStep(0.f,.92f,FlatWeight));
                Reach(Pose,Ref,Arm,Goal,Facing.RotateVector(FVector(Arm.Side*.95,-.35,-1.)),FlatWeight,
                    (7.+FMath::Max(0.,ReachCycle)*7.)*Scale,FMath::SmoothStep(.75f,1.f,FlatWeight)*(1.-DiveLift),Elbows[I],440.*PoseDelta,true);
                const FQuat WristRotation=Facing*AnimatedWrists[I];
                TransformBranch(Pose,Ref,Wrist,WristRotation*Pose[Wrist].GetRotation().Inverse(),Pose[Wrist].GetLocation());
            }
            if (bSupported && LowWeight>0.f && Normal.Z>.65)
            {
                const FQuat Tilt=FQuat::FindBetweenNormals(FVector::UpVector,FMath::Lerp(FVector::UpVector,Normal,double(LowWeight)).GetSafeNormal());
                TransformBranch(Pose,Ref,Hips,Tilt,Tilt.RotateVector(Target)+FVector(0,0,FloorZ*LowWeight));
            }
        }
    }
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Runner && Runner->Facet &&
        Runner->OnFootNow() && !Runner->HasCase() && !FFugaBlockShop::EmptyHands(*Runner) && !IsSimulatingPhysics())
        ApplyFacetArms<FBendMemory>(GetEditableComponentSpaceTransforms(),Mesh->GetRefSkeleton(),*Runner,
            RunPhase,RunWeight,FlatWeight,DiveYaw);
    Super::FinalizeBoneTransform();
}

void AFugaCharacter::UpdateLowPose(float Dt)
{
    auto* Body=CastChecked<UFugaBodyMesh>(GetMesh());
    const auto Direction=Body->GetComponentTransform().InverseTransformVectorNoScale(LowMove.Direction);
    const float Yaw=FMath::RadiansToDegrees(FMath::Atan2(-Direction.X,Direction.Y));
    const FVector Velocity=GetVelocity();
    const FVector Local=Body->GetComponentTransform().InverseTransformVectorNoScale(Velocity);
    const float Speed=Velocity.Size2D();
    const float StrideYaw=Speed>85.f && GetCharacterMovement()->IsMovingOnGround()
        ? FMath::Clamp(float(FMath::RadiansToDegrees(FMath::Atan2(-Local.X,FMath::Abs(Local.Y)))),-48.f,48.f) : 0.f;
    Body->UpdateLocomotion(LowMove.Kind,bIsCrouched,Clock()-LowMove.Start,Speed,Yaw,StrideYaw,GetCharacterMovement()->IsMovingOnGround() ? Local : FVector::ZeroVector,Dt);
}
