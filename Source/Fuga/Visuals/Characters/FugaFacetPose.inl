// Runs after locomotion, before the socket and the clothing read the final bones.
namespace
{
    template<class TMemory>
    void ApplyFacetArms(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const AFugaCharacter& Runner,
        double Phase,double Run)
    {
        const int32 L=Ref.FindBoneIndex(Arms[0].Upper),R=Ref.FindBoneIndex(Arms[1].Upper);
        if (!Pose.IsValidIndex(L) || !Pose.IsValidIndex(R)) return;
        const FVector Centre=(Pose[L].GetLocation()+Pose[R].GetLocation())*.5;
        const double Swing=Runner.bComfort ? 0. : Run*FMath::Sin(2.*PI*Phase);
        const double Draw=FMath::SmoothStep(0.,.47,Runner.EquipUntil-Runner.Clock());
        for (const FLimb& Arm:Arms)
        {
            const bool Free=Arm.Side>0;
            const int32 Wrist=Ref.FindBoneIndex(Arm.End);
            const int32 Middle=Ref.FindBoneIndex(Free ? TEXT("middle_01_l") : TEXT("middle_01_r"));
            if (!Pose.IsValidIndex(Wrist) || !Pose.IsValidIndex(Middle)) continue;
            const FVector Offset=Free ? FVector(28.,31.+11.*Swing,-33.+9.*Run+5.*Swing)
                                      : FVector(-29.,39.-8.*Swing-13.*Draw,-19.-4.*Swing-17.*Draw);
            const FVector Target=Centre+Offset;
            TMemory Memory;
            Reach(Pose,Ref,Arm,Target,FVector(Arm.Side*.16,-.45,-1.35),1.f,7.,0.,Memory,0.,true);
            if (!Free)
            {
                // In mesh space +Y faces forward. Keep the silhouette outside the sleeve
                // and let Outside() animate the model around the same socket.
                const FTransform Grip=Runner.GetMesh()->GetSocketTransform(TEXT("HandGrip_R"),RTS_ParentBoneSpace);
                const FQuat Rest=FRotator(32,87,-8).Quaternion();
                const FQuat Display=FRotator(59.-4.*Swing,141.,14.).Quaternion();
                const FQuat WristQ=Display*(Grip.GetRotation()*Rest).Inverse();
                TransformBranch(Pose,Ref,Wrist,WristQ*Pose[Wrist].GetRotation().Inverse(),Pose[Wrist].GetLocation());
                // Some outfits bind the entire mitten to middle_01. Others expose four digit chains.
                static const FName Fingers[][3]={
                    {TEXT("index_01_r"),TEXT("index_02_r"),TEXT("index_03_r")},{TEXT("middle_01_r"),TEXT("middle_02_r"),TEXT("middle_03_r")},
                    {TEXT("ring_01_r"),TEXT("ring_02_r"),TEXT("ring_03_r")},{TEXT("pinky_01_r"),TEXT("pinky_02_r"),TEXT("pinky_03_r")}};
                const FVector Finger=(Pose[Middle].GetLocation()-Pose[Wrist].GetLocation()).GetSafeNormal();
                const FVector Socket=Pose[Wrist].TransformPosition(Grip.GetLocation());
                const FVector Fold=FVector::VectorPlaneProject(Socket-Pose[Middle].GetLocation(),Finger).GetSafeNormal();
                if (Fold.IsNearlyZero() || Finger.IsNearlyZero()) continue;
                // Resolve from the animated phalanges, so a partially closed source clip
                // cannot double the curl when the locomotion sequence changes.
                for (const auto& Chain:Fingers)
                {
                    const int32 Base=Ref.FindBoneIndex(Chain[0]),Joint=Ref.FindBoneIndex(Chain[1]);
                    if (!Pose.IsValidIndex(Base) || !Pose.IsValidIndex(Joint)) continue;
                    const FVector Proximal=Pose[Joint].GetLocation()-Pose[Base].GetLocation();
                    if (Proximal.IsNearlyZero()) continue;
                    TransformBranch(Pose,Ref,Base,FQuat::FindBetweenVectors(Proximal,Fold+Finger*.18),Pose[Base].GetLocation());
                    const int32 Tip=Ref.FindBoneIndex(Chain[2]);
                    if (!Pose.IsValidIndex(Tip)) continue;
                    const FVector Distal=Pose[Tip].GetLocation()-Pose[Joint].GetLocation();
                    if (!Distal.IsNearlyZero())
                        TransformBranch(Pose,Ref,Joint,FQuat::FindBetweenVectors(Distal,Fold*.25-Finger),Pose[Joint].GetLocation());
                }
                continue;
            }
            const FVector Palm=Pose[Middle].GetLocation()-Pose[Wrist].GetLocation();
            const FVector Forward=FVector(-.22,.91,-.16+.15*Run);
            TransformBranch(Pose,Ref,Wrist,FQuat::FindBetweenVectors(Palm,Forward),Pose[Wrist].GetLocation());
        }
    }
}
