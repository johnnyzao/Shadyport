#include "ShadyportSkinClearance.h"
#include "ShadyportSkinSample.h"
#include "ShadyportStreet.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkinWeightVertexBuffer.h"

namespace
{
    // Skin contact allowed by the rule, and a little room so the check never sits on the edge.
    constexpr double Contact=1.2, Room=.4;
    // Capsules count at 80 % of the measured radius, as in Tests/skin.py.
    constexpr double Capsule=.8;
    // The crouch walk folds the chest over the arms: the free arm needs far more than 12 degrees.
    constexpr double MaxPush=28.;

    double SegmentDistance(const FVector& P,const FVector& A,const FVector& B)
    {
        return FMath::PointDistToSegment(P,A,B);
    }
    // The approved motion was judged on Raven. Hush's loose shirt measures as a thick arm and a wide chest, which held
    // his arms out by up to MaxPush, so he takes her measures and keeps the same poses. Centimetres; each slice is
    // relative to its spine bone: bone, height, depth centre, half width, half depth.
    constexpr double SharedUpper=5.1, SharedFore=2.7, SharedHand=3.1, SharedThigh=9.7, SharedSlice=4.86;
    constexpr struct { int32 Bone; double Z,Y,A,B; } SharedBands[]={
        {0,-9.6,1.5,1.0,9.3},{0,-4.7,-0.2,4.1,10.8},{0,0.1,-0.3,6.2,11.8},{1,-1.0,-0.1,10.0,11.8},
        {2,-3.1,-0.3,14.6,11.0},{2,1.7,0.4,13.7,10.2},{3,-1.4,0.3,11.7,8.3},{3,3.4,0.3,11.1,9.1},
        {4,-0.7,1.7,11.9,10.0},{4,4.1,1.2,13.3,11.2},{5,-3.0,2.8,14.3,12.0},{5,1.9,2.2,12.9,11.8},
        {5,6.7,0.5,11.9,9.9},{5,11.6,-1.1,12.1,7.4}};
}

void FShadyportSkinClearance::Build(const USkeletalMeshComponent& Worn,const FReferenceSkeleton& Ref)
{
    const USkeletalMesh* Mesh=Worn.GetSkeletalMeshAsset();
    Source=Mesh;
    LeadRef=&Ref;
    bReady=false;
    Bands.Reset();
    static const TCHAR* const Spine[]={TEXT("pelvis"),TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_03"),TEXT("spine_04"),TEXT("spine_05")};
    // Raven's own body is new and keeps the measures that the motion was approved with.
    if (!Mesh || (Mesh->GetFName()!=ShadyportStreet::HushMeshName && Mesh->GetFName()!=ShadyportStreet::RavenMeshName)) return;
    TArray<FVector3f> Unused;
    Shape=0;
    ShadyportSkinSample::Bind(Worn,Unused,&Shape);
    UpperRadius=SharedUpper; ForeRadius=SharedFore; HandRadius=SharedHand; ThighRadius=SharedThigh;
    for (const auto& Slice : SharedBands)
    {
        FBand Band;
        Band.Bone=Ref.FindBoneIndex(Spine[Slice.Bone]);
        if (Band.Bone==INDEX_NONE) continue;
        Band.H=SharedSlice; Band.Z=Slice.Z; Band.Y0=Slice.Y; Band.A=Slice.A; Band.B=Slice.B;
        Band.Rest.SetRotation(FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Band.Bone).GetRotation());
        Bands.Add(Band);
    }
    bReady=Bands.Num()==int32(UE_ARRAY_COUNT(SharedBands));
    UE_LOG(LogTemp,Log,TEXT("SKIN_CLEARANCE %s ready=%d shared bands=%d"),*Mesh->GetName(),bReady,Bands.Num());
}

double FShadyportSkinClearance::Outside(const FVector& Point,TArrayView<const FTransform> Pose) const
{
    double Best=UE_BIG_NUMBER;
    for (const FBand& Band : Bands)
    {
        if (!Pose.IsValidIndex(Band.Bone)) continue;
        // Back to this band's rest, where the slice was measured.
        const FVector P=Band.Rest.TransformPosition(Pose[Band.Bone].InverseTransformPosition(Point));
        if (FMath::Abs(P.Z-Band.Z)>Band.H*.5) continue;
        const double E=FMath::Sqrt(FMath::Square((P.X-Band.X0)/Band.A)+FMath::Square((P.Y-Band.Y0)/Band.B));
        Best=FMath::Min(Best,(E-1.)*FMath::Min(Band.A,Band.B));
    }
    return Best;
}

void FShadyportSkinClearance::Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const USkeletalMeshComponent* Worn,
    const double (&Weight)[2],double Dt)
{
    if (!Worn || !Worn->GetSkeletalMeshAsset()) return;
    // Rebuild when the body changes: another mesh or another morph.
    uint32 Now=0;
    if (GFrameCounter%30==0 || Source.Get()!=Worn->GetSkeletalMeshAsset())
    {
        TArray<FVector3f> Probe;
        ShadyportSkinSample::Bind(*Worn,Probe,&Now);
    }
    else Now=Shape;
    if (Source.Get()!=Worn->GetSkeletalMeshAsset() || LeadRef!=&Ref || Now!=Shape) Build(*Worn,Ref);
    if (!bReady) return;
    static const TCHAR* const Names[2][5]={
        {TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l"),TEXT("middle_02_l"),TEXT("thigh_l")},
        {TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r"),TEXT("middle_02_r"),TEXT("thigh_r")}};
    const int32 Left=Ref.FindBoneIndex(Names[0][0]), Right=Ref.FindBoneIndex(Names[1][0]);
    if (!Pose.IsValidIndex(Left) || !Pose.IsValidIndex(Right)) return;
    // Raise the arm sideways in the chest's own frame.
    const FVector Lateral=FVector::VectorPlaneProject(Pose[Left].GetLocation()-Pose[Right].GetLocation(),FVector::UpVector).GetSafeNormal();
    const FVector Forward=(FVector::UpVector^Lateral).GetSafeNormal();
    if (Forward.IsNearlyZero()) return;
    const double ThighNeed=FMath::Max(Capsule*ThighRadius+HandRadius,ThighRadius+Capsule*HandRadius)-Contact+Room;
    const double ForeThighNeed=FMath::Max(Capsule*ThighRadius+ForeRadius,ThighRadius+Capsule*ForeRadius)-Contact+Room;
    for (int32 Side=0;Side<2;++Side)
    {
        int32 J[5];
        bool bValid=true;
        for (int32 K=0;K<5;++K) bValid&=Pose.IsValidIndex(J[K]=Ref.FindBoneIndex(Names[Side][K]));
        const int32 Calf=Ref.FindBoneIndex(Side ? TEXT("calf_r") : TEXT("calf_l"));
        if (!bValid || !Pose.IsValidIndex(Calf) || Weight[Side]<=0.) { Push[Side]=0.; continue; }
        const FVector Shoulder=Pose[J[0]].GetLocation(), Elbow=Pose[J[1]].GetLocation(), Wrist=Pose[J[2]].GetLocation(), Palm=Pose[J[3]].GetLocation();
        const FVector Hip=Pose[J[4]].GetLocation(), Knee=Pose[Calf].GetLocation();
        const double Sign=Side==0 ? -1. : 1.;
        // How deep the arm still sinks (cm, 0 when clear) once raised by this angle.
        const auto Sink=[&](double Degrees)
        {
            const FQuat Turn(Forward,FMath::DegreesToRadians(Sign*Degrees));
            const auto Moved=[&](const FVector& P){ return Shoulder+Turn.RotateVector(P-Shoulder); };
            double Worst=0.;
            for (int32 K=0;K<=8;++K)
            {
                const double T=K/8.;
                // The upper arm meets the chest at the shoulder by nature: start a third of the way down.
                if (T>=.35) Worst=FMath::Max(Worst,Capsule*UpperRadius-Contact+Room-Outside(Moved(FMath::Lerp(Shoulder,Elbow,T)),Pose));
                const FVector Arm=Moved(FMath::Lerp(Elbow,Wrist,T));
                Worst=FMath::Max(Worst,Capsule*ForeRadius-Contact+Room-Outside(Arm,Pose));
                Worst=FMath::Max(Worst,ForeThighNeed-SegmentDistance(Arm,Hip,Knee));
                const FVector Hand=Moved(FMath::Lerp(Wrist,Palm,T));
                Worst=FMath::Max(Worst,Capsule*HandRadius-Contact+Room-Outside(Hand,Pose));
                Worst=FMath::Max(Worst,ThighNeed-SegmentDistance(Hand,Hip,Knee));
            }
            return Worst;
        };
        const auto Clear=[&](double Degrees){ return Sink(Degrees)<=0.; };
        double Need=0.;
        const double Start=Sink(0.);
        if (Start>0.)
        {
            // The least raise that clears the arm; when nothing within reach clears it (a hand resting on the
            // folded thigh), the raise that sinks it least, and only if that is a real gain.
            double Best=Start, BestAt=0.;
            for (Need=1.;Need<=MaxPush;Need+=1.)
            {
                const double Depth=Sink(Need);
                if (Depth<=0.) break;
                if (Depth<Best-.05) { Best=Depth; BestAt=Need; }
            }
            if (Need>MaxPush) Need=Start-Best>1. ? BestAt : 0.;
            // Refine the last degree, so the arm does not step from one whole degree to the next.
            else
            {
                double Low=Need-1., High=Need;
                for (int32 I=0;I<4;++I) { const double Mid=.5*(Low+High); (Clear(Mid) ? High : Low)=Mid; }
                Need=High;
            }
        }
        // Eased both ways, out quicker than back in, so the hand never ticks or twists on the edge.
        const double Rate=Need>Push[Side] ? 120. : 45.;
        Push[Side]=FMath::FInterpConstantTo(Push[Side],Need,Dt,Rate);

        const double Angle=Push[Side]*Weight[Side];
        if (Angle<.01) continue;
        const FQuat Turn(Forward,FMath::DegreesToRadians(Sign*Angle));
        for (int32 Bone=J[0];Bone<Pose.Num();++Bone)
            if (Bone==J[0] || Ref.BoneIsChildOf(Bone,J[0]))
            {
                Pose[Bone].SetLocation(Shoulder+Turn.RotateVector(Pose[Bone].GetLocation()-Shoulder));
                Pose[Bone].SetRotation((Turn*Pose[Bone].GetRotation()).GetNormalized());
            }
        // The hand keeps its own orientation: the arm moves out, the grip on the weapon does not roll.
        const FVector Held=Pose[J[2]].GetLocation();
        const FQuat Back=Turn.Inverse();
        for (int32 Bone=J[2];Bone<Pose.Num();++Bone)
            if (Bone==J[2] || Ref.BoneIsChildOf(Bone,J[2]))
            {
                Pose[Bone].SetLocation(Held+Back.RotateVector(Pose[Bone].GetLocation()-Held));
                Pose[Bone].SetRotation((Back*Pose[Bone].GetRotation()).GetNormalized());
            }
    }
}
