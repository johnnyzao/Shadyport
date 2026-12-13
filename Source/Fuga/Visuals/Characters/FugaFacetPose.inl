// Runs after locomotion, before the socket and the clothing read the final bones.
namespace
{
    template<class TMemory>
    void ApplyFacetArms(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const AFugaCharacter& Runner,
        double Phase,double Run,double Flat,double Yaw)
    {
        const int32 L=Ref.FindBoneIndex(Arms[0].Upper),R=Ref.FindBoneIndex(Arms[1].Upper);
        if (!Pose.IsValidIndex(L) || !Pose.IsValidIndex(R)) return;
        const FVector Centre=(Pose[L].GetLocation()+Pose[R].GetLocation())*.5;
        const FQuat Facing(FVector::UpVector,FMath::DegreesToRadians(Yaw)*Flat);
        const double Swing=Runner.bComfort ? 0. : Run*FMath::Sin(2.*PI*Phase);
        const double Draw=FMath::SmoothStep(0.,.47,Runner.EquipUntil-Runner.Clock());
        for (const FLimb& Arm:Arms)
        {
            const bool Free=Arm.Side>0;
            const int32 Wrist=Ref.FindBoneIndex(Arm.End);
            const int32 Middle=Ref.FindBoneIndex(Free ? TEXT("middle_01_l") : TEXT("middle_01_r"));
            if (!Pose.IsValidIndex(Wrist) || !Pose.IsValidIndex(Middle)) continue;
            const FVector Offset=Free ? FVector(31.,10.+15.*Swing,-47.+15.*Run+5.*Swing)
                                      : FVector(-42.,27.-10.*Swing-12.*Draw,-24.-6.*Swing-16.*Draw);
            const FVector Raised=Centre+Facing.RotateVector(Offset);
            // Retain the crawl's ground contact and transfer, separating the wrists laterally.
            const FVector Ground=Pose[Wrist].GetLocation();
            const FVector Local=Facing.UnrotateVector(Ground-Centre);
            const FVector Target=FMath::Lerp(Raised,Ground+Facing.RotateVector({Arm.Side*24.-Local.X,0.,0.}),Flat);
            TMemory Memory;
            Reach(Pose,Ref,Arm,Target,Facing.RotateVector({Arm.Side*.32,-.8,-1.2}),1.f,7.,Flat,Memory,0.,true);
            if (!Free)
            {
                // In mesh space +Y faces forward. Keep the silhouette outside the sleeve
                // and let Outside() animate the model around the same socket.
                const FQuat Grip=Runner.GetMesh()->GetSocketTransform(TEXT("HandGrip_R"),RTS_ParentBoneSpace).GetRotation();
                const FQuat Rest=FRotator(32,87,-8).Quaternion();
                const FQuat Display=Facing*FRotator(55.-18.*Flat,139.,-8.).Quaternion();
                const FQuat WristQ=Display*(Grip*Rest).Inverse();
                TransformBranch(Pose,Ref,Wrist,WristQ*Pose[Wrist].GetRotation().Inverse(),Pose[Wrist].GetLocation());
                continue;
            }
            const FVector Palm=Pose[Middle].GetLocation()-Pose[Wrist].GetLocation();
            const FVector Forward=FMath::Lerp(FVector(-.28,.85,-.35),FVector(0,1,0),Flat);
            TransformBranch(Pose,Ref,Wrist,FQuat::FindBetweenVectors(Palm,Facing.RotateVector(Forward)),Pose[Wrist].GetLocation());
        }
    }
}
