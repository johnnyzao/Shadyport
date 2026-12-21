// Runs after locomotion and the facet arms, before the sockets and clothing read the final bones.
// Included by ShadyportBodyMesh.cpp, which supplies Arms, Reach and TransformBranch.
#include "ShadyportConsume.h"
#include "ShadyportPlateMotion.h"
#include "ShadyportCar.h"
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"

namespace
{
    TAutoConsoleVariable<int32> RepairLayers(TEXT("Shadyport.RepairLayers"),
        1,
        TEXT("Repair overlay over GASP: separate brace, tool, torso and gaze curves"));

    // Keep the work plane independent of shoulder rotation. Use only a nearby
    // replicated repair hood in front of this player, never a parked neighbour.
    FVector RepairPlane(const AShadyportCharacter& Runner)
    {
        FVector Offset=FVector::ZeroVector;
        double Best=110.;
        for (TActorIterator<AShadyportCar> It(Runner.GetWorld());It;++It)
        {
            if (!It->bRepairHood) continue;
            const FVector Nose=It->GetActorLocation()+It->GetActorForwardVector()*(It->EngineEnd()*It->CollisionExtent().X);
            const FVector Local=Runner.GetActorTransform().InverseTransformPosition(Nose);
            const double Distance=Local.Size2D();
            if (Local.X<0. || Distance>=Best || Runner.GetActorForwardVector().Dot(It->GetActorForwardVector())*It->EngineEnd()>-.65) continue;
            Best=Distance;
            Offset.Y=FMath::Clamp(Local.X-42.,-2.,3.);
            Offset.Z=FMath::Clamp(Local.Z+Runner.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()-73.+It->RepairHeightOffset(),-2.,7.);
        }
        return Offset;
    }

    // Split the final grip into wrist bend and forearm roll. The two twist
    // bones are siblings of hand_r, so rotating the hand never drives them.
    void SupportRepairWrist(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,int32 Wrist,double Weight,bool bSupportHand=false)
    {
        const int32 Elbow=Ref.GetParentIndex(Wrist);
        if (!Pose.IsValidIndex(Elbow)) return;
        const FVector Axis=(Pose[Wrist].GetLocation()-Pose[Elbow].GetLocation()).GetSafeNormal();
        if (Axis.IsNearlyZero()) return;
        const FQuat Forearm=Pose[Elbow].GetRotation();
        const FQuat Neutral=Forearm*Ref.GetRefBonePose()[Wrist].GetRotation();
        const FQuat Current=Pose[Wrist].GetRotation();
        FQuat Swing,Roll;
        (Current*Neutral.Inverse()).GetNormalized().ToSwingTwist(Axis,Swing,Roll);
        const double Bend=Swing.GetAngle();
        const double Limit=FMath::DegreesToRadians(16.);
        // Keep each third of the axial rotation below 18 degrees.
        Roll.EnforceShortestArcWith(FQuat::Identity);
        const double RollLimit=FMath::DegreesToRadians(51.);
        const bool ClampRoll=!bSupportHand && Roll.GetAngle()>RollLimit;
        if (ClampRoll) Roll=FQuat::Slerp(FQuat::Identity,Roll,RollLimit/Roll.GetAngle());
        if (Bend>Limit || ClampRoll)
        {
            const FQuat Soft=Bend>Limit ? FQuat::Slerp(FQuat::Identity,Swing,Limit/Bend) : Swing;
            const FQuat Goal=FQuat::Slerp(Current,Soft*Roll*Neutral,Weight).GetNormalized();
            TransformBranch(Pose,Ref,Wrist,Goal*Current.Inverse(),Pose[Wrist].GetLocation());
        }
        if (bSupportHand) return;
        static const FName Helpers[]={TEXT("lowerarm_twist_02_r"),TEXT("lowerarm_twist_01_r")};
        for (int32 I=0;I<2;++I)
        {
            const int32 Bone=Ref.FindBoneIndex(Helpers[I]);
            if (!Pose.IsValidIndex(Bone) || Ref.GetParentIndex(Bone)!=Elbow) continue;
            const FQuat Rest=Forearm*Ref.GetRefBonePose()[Bone].GetRotation();
            const FQuat Goal=FQuat::Slerp(FQuat::Identity,Roll,(I+1)/3.)*Rest;
            Pose[Bone].SetRotation(FQuat::Slerp(Pose[Bone].GetRotation(),Goal,Weight).GetNormalized());
        }
    }

    // Power grip. The finger hinges run across the knuckles, not along the
    // wrist bone's local Z (which extended the fingers on the street body).
    void CloseRepairHand(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,
        int32 Wrist,int32 Middle,double Weight,double Seconds)
    {
        const int32 Index=Ref.FindBoneIndex(TEXT("index_01_r")),Little=Ref.FindBoneIndex(TEXT("pinky_01_r"));
        if (!Pose.IsValidIndex(Index) || !Pose.IsValidIndex(Little)) return;
        const FVector Origin=Pose[Wrist].GetLocation();
        const FVector Along=(Pose[Middle].GetLocation()-Origin).GetSafeNormal();
        const FVector Across=FVector::VectorPlaneProject(Pose[Index].GetLocation()-Pose[Little].GetLocation(),Along).GetSafeNormal();
        if (Across.IsNearlyZero()) return;
        // The driver leaves the fist on the little-finger side. Turn the
        // knuckles into the bay, then wind and release at each tool contact.
        static constexpr double Strokes[][2]={{.96,1.28},{1.45,1.78},{3.,3.33},{3.92,4.25},{4.88,5.17}};
        double Torque=0.;
        for (const auto& Stroke:Strokes)
            Torque+=FMath::SmoothStep(Stroke[0],Stroke[1],Seconds)*(1.-FMath::SmoothStep(Stroke[1],Stroke[1]+.17,Seconds));
        const FQuat Roll=FQuat(Along^Across,FMath::DegreesToRadians(38.*Weight))*
            FQuat(Along,FMath::DegreesToRadians(-32.*Weight));
        const FVector Hinge=Roll.RotateVector(-Across);
        const FQuat Turn(Hinge,FMath::DegreesToRadians((Torque-.5)*12.*Weight));
        TransformBranch(Pose,Ref,Wrist,Turn*Roll,Origin);
        // Additional flexion from the naturally curved resting fingers.
        static const struct { FName Bones[3]; double Degrees[3]; } Fingers[]={
            {{TEXT("index_01_r"),TEXT("index_02_r"),TEXT("index_03_r")},{34.,52.,39.}},
            {{TEXT("middle_01_r"),TEXT("middle_02_r"),TEXT("middle_03_r")},{32.,54.,39.}},
            {{TEXT("ring_01_r"),TEXT("ring_02_r"),TEXT("ring_03_r")},{35.,54.,39.}},
            {{TEXT("pinky_01_r"),TEXT("pinky_02_r"),TEXT("pinky_03_r")},{34.,50.,36.}},
            {{TEXT("thumb_01_r"),TEXT("thumb_02_r"),TEXT("thumb_03_r")},{29.,-23.,-19.}}
        };
        for (const auto& Finger:Fingers)
            for (int32 I=0;I<3;++I)
            {
                const int32 Bone=Ref.FindBoneIndex(Finger.Bones[I]);
                if (!Pose.IsValidIndex(Bone)) continue;
                TransformBranch(Pose,Ref,Bone,FQuat(Hinge,FMath::DegreesToRadians(Finger.Degrees[I]*Weight)),Pose[Bone].GetLocation());
            }
    }

    template<class TMemory>
    void ApplyConsumeArms(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const AShadyportCharacter& Runner)
    {
        const auto Gesture=ShadyportConsume::For(Runner.SupplyInHand());
        if (Gesture==ShadyportConsume::EGesture::None) return;
        const double Now=Runner.Clock();
        const float Weight=!Runner.Consuming ? 1.f : ShadyportConsume::HandBlend(Runner.Consuming,Runner.ConsumeStart,Runner.ConsumeEnd,Now);
        // Return the gaze towards the centre before the weapon carry takes over.
        if (Gesture==ShadyportConsume::EGesture::Repair && Runner.Consuming && ShadyportConsume::RepairGASP())
        {
            const double Release=FMath::SmoothStep(.94,.985,double(ShadyportConsume::HandProgress(Runner.Consuming,Runner.ConsumeStart,Runner.ConsumeEnd,Now)));
            const int32 Neck=Ref.FindBoneIndex(TEXT("neck_01"));
            if (Release>0. && Pose.IsValidIndex(Neck))
                TransformBranch(Pose,Ref,Neck,FQuat(FVector::UpVector,FMath::DegreesToRadians(17.*Release)),Pose[Neck].GetLocation());
        }
        if (Weight<=0.f) return;
        auto Hands=ShadyportConsume::Body(Gesture,!Runner.Consuming ? .35f : ShadyportConsume::HandProgress(Runner.Consuming,Runner.ConsumeStart,Runner.ConsumeEnd,Now),
            Runner.Consuming ? Now-Runner.ConsumeStart : .5);
        const bool Layered=Gesture==ShadyportConsume::EGesture::Repair && Runner.Consuming && !Runner.bIsCrouched &&
            ShadyportConsume::RepairGASP() && RepairLayers.GetValueOnGameThread()!=0;
        const double Time=Layered ? 6.*ShadyportConsume::HandProgress(Runner.Consuming,Runner.ConsumeStart,Runner.ConsumeEnd,Now) : 0.;
        const auto Ramp=[Time](double A,double B){ return FMath::SmoothStep(A,B,Time); };
        const double Brace=Ramp(.42,.94)*(1.-Ramp(4.78,5.16));
        const double Work=Ramp(.72,.98)*(1.-Ramp(5.18,5.55));
        const double Transfer=Ramp(3.33,3.83);
        const FVector Plane=Layered ? RepairPlane(Runner) : FVector::ZeroVector;
        if (Layered)
        {
            // Eyes lead the change of fastener. Unload the chest as the tool lifts.
            // Lift the chin while leaning over the engine, keeping it off the upper chest.
            Hands.HeadPitch-=13.*Work;
            Hands.HeadYaw+=Work*(6.-11.*Ramp(3.12,3.52));
            Hands.Bow-=Work*(3.*4.*Transfer*(1.-Transfer)+.28*Plane.Z);
            Hands.Twist=FMath::Lerp(double(Hands.Twist),22.-6.*Transfer,.36*Work*(1.-Transfer));
        }
        const bool Arc=Gesture==ShadyportConsume::EGesture::Plate && ShadyportConsume::PlateB();
        if ((Arc || (Gesture==ShadyportConsume::EGesture::Repair && ShadyportConsume::RepairGASP())) &&
            Runner.Consuming && !Runner.bIsCrouched && (!Arc || Runner.GetVelocity().IsNearlyZero()))
        {
            FVector Shift=Arc ? FVector(0.,0.,-.1*Hands.Bow*Weight) : ShadyportConsume::RepairShift(ShadyportConsume::HandProgress(Runner.Consuming,Runner.ConsumeStart,Runner.ConsumeEnd,Now))*Weight;
            // Limit the squat on the staggered stance, especially the rear ankle.
            if (!Arc) Shift.Z*=.24;
            const int32 Hip=Ref.FindBoneIndex(TEXT("pelvis"));
            if (Hip>0 && !Shift.IsNearlyZero())
            {
                for (int32 I=Hip;I<Pose.Num();++I)
                    if (I==Hip || Ref.BoneIsChildOf(I,Hip)) Pose[I].AddToTranslation(Shift);
                for (const FLimb& Leg:Legs)
                {
                    const int32 End=Ref.FindBoneIndex(Leg.End);
                    if (!Pose.IsValidIndex(End)) continue;
                    const FTransform Foot=Pose[End];
                    TMemory Knee;
                    Reach(Pose,Ref,Leg,Foot.GetLocation()-Shift,FVector(.2*Leg.Side,1.,0.),1.f,0.,0.,Knee,0.);
                    TransformBranch(Pose,Ref,End,Foot.GetRotation()*Pose[End].GetRotation().Inverse(),Pose[End].GetLocation());
                }
            }
        }
        // Bend forward, then twist along the spine. A negative turn about the shoulder line brings the chest
        // over the hands. The bow follows the chest the stance has already turned, and the whole bow goes in
        // before any twist: a bow about X on a turned chest would roll the shoulders and lift one of them out
        // of the hand's reach.
        static const FName Chain[]={TEXT("spine_01"),TEXT("spine_03"),TEXT("spine_05")};
        constexpr double Share[]={.3,.35,.35};
        const double Bow=-FMath::DegreesToRadians(double(Hands.Bow*Weight));
        const double Twist=-FMath::DegreesToRadians(double(Hands.Twist*Weight));
        FVector Across=FVector::ForwardVector;
        {
            const int32 Ul=Ref.FindBoneIndex(Arms[0].Upper),Ur=Ref.FindBoneIndex(Arms[1].Upper);
            if (Pose.IsValidIndex(Ul) && Pose.IsValidIndex(Ur))
            {
                const FVector Line=(Pose[Ul].GetLocation()-Pose[Ur].GetLocation()).GetSafeNormal2D();
                if (!Line.IsNearlyZero()) Across=Line.X>=0. ? Line : -Line;
            }
        }
        for (const bool bTurn:{false,true})
            for (int32 I=0;I<UE_ARRAY_COUNT(Chain);++I)
            {
                const int32 Bone=Ref.FindBoneIndex(Chain[I]);
                if (Pose.IsValidIndex(Bone))
                    TransformBranch(Pose,Ref,Bone,bTurn ? FQuat(FVector::UpVector,Twist*Share[I]) : FQuat(Across,Bow*Share[I]),
                        Pose[Bone].GetLocation());
            }
        if (Arc)
        {
            // Protract and elevate the collar before solving either arm.
            for (const bool Right:{false,true})
            {
                const int32 Bone=Ref.FindBoneIndex(Right ? TEXT("clavicle_r") : TEXT("clavicle_l"));
                const int32 Upper=Ref.FindBoneIndex(Arms[Right ? 1 : 0].Upper);
                if (!Pose.IsValidIndex(Bone) || !Pose.IsValidIndex(Upper)) continue;
                const FVector Pivot=Pose[Bone].GetLocation();
                const FVector Line=Pose[Upper].GetLocation()-Pivot;
                const FVector Delta=FVector(0.,Right ? .18 : .14,Right ? .15 : .12)*Hands.Bow*Weight;
                TransformBranch(Pose,Ref,Bone,FQuat::FindBetweenVectors(Line,Line+Delta),Pivot);
            }
        }
        // Glance down toward the chest during two-handed plate insertion.
        if (!FMath::IsNearlyZero(Hands.HeadPitch) || !FMath::IsNearlyZero(Hands.HeadYaw))
        {
            static const FName HeadChain[]={TEXT("neck_01"),TEXT("head")};
            constexpr double HeadShare[]={.45,.55};
            const double Pitch=-FMath::DegreesToRadians(double(Hands.HeadPitch*Weight));
            const double Yaw=-FMath::DegreesToRadians(double(Hands.HeadYaw*Weight));
            for (int32 I=0;I<UE_ARRAY_COUNT(HeadChain);++I)
            {
                const int32 Bone=Ref.FindBoneIndex(HeadChain[I]);
                if (Pose.IsValidIndex(Bone))
                {
                    const FQuat Rot=(FQuat(FVector::UpVector,Yaw*HeadShare[I])*
                        FQuat(FVector::ForwardVector,Pitch*HeadShare[I])).GetNormalized();
                    TransformBranch(Pose,Ref,Bone,Rot,Pose[Bone].GetLocation());
                }
            }
        }
        const int32 L=Ref.FindBoneIndex(Arms[0].Upper),R=Ref.FindBoneIndex(Arms[1].Upper);
        if (!Pose.IsValidIndex(L) || !Pose.IsValidIndex(R)) return;
        const FVector Centre=(Pose[L].GetLocation()+Pose[R].GetLocation())*.5;
        // Read the runner's left from the shoulders instead of assuming the mesh handedness.
        const double Left=Pose[L].GetLocation().X>=Pose[R].GetLocation().X ? 1. : -1.;
        const auto Mirror=[Left](FVector V){ V.X*=Left; return V; };
        for (const FLimb& Arm:Arms)
        {
            const bool bRight=Arm.Side<0;
            const int32 Wrist=Ref.FindBoneIndex(Arm.End);
            const int32 Middle=Ref.FindBoneIndex(bRight ? TEXT("middle_01_r") : TEXT("middle_01_l"));
            if (!Pose.IsValidIndex(Wrist)) continue;
            FVector Goal=Centre+Mirror(bRight ? Hands.Right : Hands.Left);
            FVector Pole=Mirror(bRight ? Hands.RightPole : Hands.LeftPole);
            if (Layered)
            {
                // Arm masks act before IK. Preserve the authored tool pickup,
                // regrip, last check and the independent wrist torque below.
                const double Lift=4.*Transfer*(1.-Transfer);
                const FVector Tool=FMath::Lerp(FVector(-16.,46.,95.),FVector(-13.,46.,96.),Transfer)+FVector(0,0,8.*Lift);
                const FVector Anchor=bRight ? Tool : FVector(26.,43.,89.);
                Goal=FMath::Lerp(Goal,Mirror(Anchor+Plane),bRight ? .72*Work*(1.-Ramp(4.62,5.05)) : Brace);
            }
            const FVector Target=FMath::Lerp(Pose[Wrist].GetLocation(),Goal,double(Weight));
            TMemory Memory;
            Reach(Pose,Ref,Arm,Target,Pole,Weight,7.,0.,Memory,0.,true);
            if (!Pose.IsValidIndex(Middle)) continue;
            const FVector Fingers=Pose[Middle].GetLocation()-Pose[Wrist].GetLocation();
            const FVector Want=Mirror(bRight ? Hands.RightFingers : Hands.LeftFingers).GetSafeNormal();
            const FQuat Turn=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenVectors(Fingers,Want),Weight);
            if (bRight && Gesture==ShadyportConsume::EGesture::Repair && ShadyportConsume::RepairGASP())
            {
                const FQuat Neutral=Pose[Ref.GetParentIndex(Wrist)].GetRotation()*Ref.GetRefBonePose()[Wrist].GetRotation();
                const FQuat Current=Pose[Wrist].GetRotation();
                const FQuat Grip=FQuat::Slerp(Turn*Current,Neutral,.32*Weight);
                TransformBranch(Pose,Ref,Wrist,Grip*Current.Inverse(),Pose[Wrist].GetLocation());
            }
            else TransformBranch(Pose,Ref,Wrist,Turn,Pose[Wrist].GetLocation());
            if (bRight && Gesture==ShadyportConsume::EGesture::Repair)
            {
                const double Seconds=Runner.Consuming ? 6.*ShadyportConsume::HandProgress(Runner.Consuming,Runner.ConsumeStart,Runner.ConsumeEnd,Now) : 0.;
                CloseRepairHand(Pose,Ref,Wrist,Middle,Weight,Seconds);
                SupportRepairWrist(Pose,Ref,Wrist,Weight);
            }
            // The vest keeps both wrists close to the forearm's own line.
            else if (Gesture==ShadyportConsume::EGesture::Vest) SupportRepairWrist(Pose,Ref,Wrist,Weight,true);
            else if (Arc)
            {
                // Both hands use their own metacarpal plane, including thumb opposition.
                static const FName Digits[2][5][3]={
                    {{TEXT("index_01_l"),TEXT("index_02_l"),TEXT("index_03_l")},
                     {TEXT("middle_01_l"),TEXT("middle_02_l"),TEXT("middle_03_l")},
                     {TEXT("ring_01_l"),TEXT("ring_02_l"),TEXT("ring_03_l")},
                     {TEXT("pinky_01_l"),TEXT("pinky_02_l"),TEXT("pinky_03_l")},
                     {TEXT("thumb_01_l"),TEXT("thumb_02_l"),TEXT("thumb_03_l")}},
                    {{TEXT("index_01_r"),TEXT("index_02_r"),TEXT("index_03_r")},
                     {TEXT("middle_01_r"),TEXT("middle_02_r"),TEXT("middle_03_r")},
                     {TEXT("ring_01_r"),TEXT("ring_02_r"),TEXT("ring_03_r")},
                     {TEXT("pinky_01_r"),TEXT("pinky_02_r"),TEXT("pinky_03_r")},
                     {TEXT("thumb_01_r"),TEXT("thumb_02_r"),TEXT("thumb_03_r")}}};
                static constexpr double Curl[][3]={{34.,52.,39.},{32.,54.,39.},{35.,54.,39.},{34.,50.,36.},{29.,-23.,-19.}};
                const auto& Bones=Digits[bRight ? 1 : 0];
                const int32 Index=Ref.FindBoneIndex(Bones[0][0]),Little=Ref.FindBoneIndex(Bones[3][0]);
                if (!Pose.IsValidIndex(Index) || !Pose.IsValidIndex(Little)) continue;
                const FVector Along=(Pose[Middle].GetLocation()-Pose[Wrist].GetLocation()).GetSafeNormal();
                const FVector Hinge=FVector::VectorPlaneProject(Pose[Little].GetLocation()-Pose[Index].GetLocation(),Along).GetSafeNormal()*(bRight ? 1. : -1.);
                if (Hinge.IsNearlyZero()) continue;
                const double Grip=Weight*(bRight ? Hands.RightGrip : .52);
                for (int32 Digit=0;Digit<5;++Digit)
                    for (int32 Joint=0;Joint<3;++Joint)
                    {
                        const int32 Bone=Ref.FindBoneIndex(Bones[Digit][Joint]);
                        if (Pose.IsValidIndex(Bone))
                            TransformBranch(Pose,Ref,Bone,FQuat(Hinge,FMath::DegreesToRadians(Curl[Digit][Joint]*Grip)),Pose[Bone].GetLocation());
                    }
            }
            else if (bRight && Hands.RightGrip>0.01f)
            {
                static const FName CurlBones[]={
                    TEXT("index_01_r"),TEXT("index_02_r"),TEXT("middle_01_r"),TEXT("middle_02_r"),
                    TEXT("ring_01_r"),TEXT("ring_02_r"),TEXT("pinky_01_r"),TEXT("pinky_02_r")
                };
                const double Curl=FMath::DegreesToRadians(double(Hands.RightGrip*Weight*55.f));
                const FVector PalmAxis=Pose[Wrist].GetRotation().GetAxisZ();
                for (const FName& FNameBone : CurlBones)
                {
                    const int32 FB=Ref.FindBoneIndex(FNameBone);
                    if (Pose.IsValidIndex(FB))
                        TransformBranch(Pose,Ref,FB,FQuat(PalmAxis,Curl),Pose[FB].GetLocation());
                }
            }
        }
    }
}
