// Runs after locomotion and the facet arms, before the sockets and clothing read the final bones.
// Included by ShadyportBodyMesh.cpp, which supplies Arms, Reach and TransformBranch.
#include "ShadyportConsume.h"

namespace
{
    template<class TMemory>
    void ApplyConsumeArms(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const AShadyportCharacter& Runner)
    {
        const auto Gesture=ShadyportConsume::For(Runner.SupplyInHand());
        if (Gesture==ShadyportConsume::EGesture::None) return;
        const double Now=Runner.Clock();
        const float Weight=!Runner.Consuming ? 1.f : ShadyportConsume::Blend(Runner.ConsumeStart,Runner.ConsumeEnd,Now);
        if (Weight<=0.f) return;
        const auto Hands=ShadyportConsume::Body(Gesture,!Runner.Consuming ? .35f : ShadyportConsume::Progress(Runner.ConsumeStart,Runner.ConsumeEnd,Now),
            Runner.Consuming ? Now-Runner.ConsumeStart : .5);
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
            const FVector Goal=Centre+Mirror(bRight ? Hands.Right : Hands.Left);
            const FVector Target=FMath::Lerp(Pose[Wrist].GetLocation(),Goal,double(Weight));
            const FVector Pole=Mirror(bRight ? Hands.RightPole : Hands.LeftPole);
            TMemory Memory;
            Reach(Pose,Ref,Arm,Target,Pole,Weight,7.,0.,Memory,0.,true);
            if (!Pose.IsValidIndex(Middle)) continue;
            const FVector Fingers=Pose[Middle].GetLocation()-Pose[Wrist].GetLocation();
            const FVector Want=Mirror(bRight ? Hands.RightFingers : Hands.LeftFingers).GetSafeNormal();
            const FQuat Turn=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenVectors(Fingers,Want),Weight);
            TransformBranch(Pose,Ref,Wrist,Turn,Pose[Wrist].GetLocation());
            if (bRight && Hands.RightGrip>0.01f)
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
