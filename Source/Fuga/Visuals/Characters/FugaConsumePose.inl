// Runs after locomotion and the facet arms, before the sockets and clothing read the final bones.
// Included by FugaBodyMesh.cpp, which supplies Arms, Reach and TransformBranch.
#include "FugaConsume.h"

namespace
{
    template<class TMemory>
    void ApplyConsumeArms(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const AFugaCharacter& Runner)
    {
        const auto Gesture=FugaConsume::For(Runner.Consuming);
        if (Gesture==FugaConsume::EGesture::None) return;
        const double Now=Runner.Clock();
        const float Weight=FugaConsume::Blend(Runner.ConsumeStart,Runner.ConsumeEnd,Now);
        if (Weight<=0.f) return;
        const auto Hands=FugaConsume::Body(Gesture,FugaConsume::Progress(Runner.ConsumeStart,Runner.ConsumeEnd,Now),
            Now-Runner.ConsumeStart);
        // Bend forward along the spine. A negative turn about X brings the chest over the hands.
        static const FName Chain[]={TEXT("spine_01"),TEXT("spine_03"),TEXT("spine_05")};
        constexpr double Share[]={.3,.35,.35};
        const double Bow=-FMath::DegreesToRadians(double(Hands.Bow*Weight));
        for (int32 I=0;I<UE_ARRAY_COUNT(Chain);++I)
        {
            const int32 Bone=Ref.FindBoneIndex(Chain[I]);
            if (Pose.IsValidIndex(Bone))
                TransformBranch(Pose,Ref,Bone,FQuat(FVector::ForwardVector,Bow*Share[I]),Pose[Bone].GetLocation());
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
            TMemory Memory;
            Reach(Pose,Ref,Arm,Target,FVector(Arm.Side*Left*.32,-.8,-1.2),Weight,7.,0.,Memory,0.,true);
            if (!Pose.IsValidIndex(Middle)) continue;
            const FVector Fingers=Pose[Middle].GetLocation()-Pose[Wrist].GetLocation();
            const FVector Want=Mirror(bRight ? Hands.RightFingers : FVector(-.28,.85,-.35)).GetSafeNormal();
            const FQuat Turn=FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenVectors(Fingers,Want),Weight);
            TransformBranch(Pose,Ref,Wrist,Turn,Pose[Wrist].GetLocation());
        }
    }
}
