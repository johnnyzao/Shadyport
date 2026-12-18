#include "ShadyportViewArms.h"
#include "ShadyportEstaleiro.h"
#include "Components/StaticMeshComponent.h"
#include "AnimationRuntime.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Engine/StaticMesh.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"

namespace
{
    // Where the support hand holds each model, in the model's own space (X along the barrel, Z up).
    // X is the palm's place along the handguard; Yaw turns the fingers from the barrel towards the far
    // side; Roll tilts the palm from straight below towards the near side. The handguard section at X is
    // a rounded box with centre (Y, Z) and half sizes A, B.
    struct FSupportGrip { double X, Yaw, Roll, Y, Z, A, B, Swing; };
    bool Grip(int32 Design,FSupportGrip& Out)
    {
        static const FSupportGrip Grips[]={{21.,20.,10.,0.,6.52,3.3,3.48,30.}};
        if (Design<0 || Design>=UE_ARRAY_COUNT(Grips)) return false;
        Out=Grips[Design];
#if !UE_BUILD_SHIPPING
        // -SupportGrip="X Yaw Roll Y Z A B Swing" overrides the table while tuning.
        FString Text;
        if (FParse::Value(FCommandLine::Get(),TEXT("SupportGrip="),Text,false))
        {
            TArray<FString> Parts;
            Text.TrimQuotes().ParseIntoArrayWS(Parts);
            double* Fields[]={&Out.X,&Out.Yaw,&Out.Roll,&Out.Y,&Out.Z,&Out.A,&Out.B,&Out.Swing};
            for (int32 I=0;I<Parts.Num() && I<UE_ARRAY_COUNT(Fields);++I) *Fields[I]=FCString::Atod(*Parts[I]);
        }
#endif
        return true;
    }

    // Skin radius of each finger and of the palm, measured from the bones (cm).
    constexpr double FingerSkin=.95, ThumbSkin=1.05, PalmSkin=1.7;

    // Distance outside the handguard's rounded box (negative inside), in model space.
    double Outside(const FSupportGrip& G,const FVector& P,double Skin)
    {
        const double A=G.A+Skin, B=G.B+Skin;
        const double U=FMath::Abs(P.Y-G.Y)/A, V=FMath::Abs(P.Z-G.Z)/B;
        const double R=FMath::Pow(FMath::Pow(U,4.)+FMath::Pow(V,4.),.25);
        return (R-1.)*FMath::Min(A,B);
    }

    void TurnBranch(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,int32 Root,const FQuat& Rotation)
    {
        const FVector Origin=Pose[Root].GetLocation();
        for (int32 Bone=Root;Bone<Pose.Num();++Bone)
        {
            if (Bone!=Root && !Ref.BoneIsChildOf(Bone,Root)) continue;
            auto& T=Pose[Bone];
            T.SetLocation(Origin+Rotation.RotateVector(T.GetLocation()-Origin));
            T.SetRotation((Rotation*T.GetRotation()).GetNormalized());
        }
    }

    // The elbow for a wrist at Target, kept on the side the clip bent it.
    FVector Knee(TConstArrayView<FTransform> Pose,int32 Top,int32 Mid,int32 End,const FVector& Target,double Swing,FVector& Reached)
    {
        const FVector Origin=Pose[Top].GetLocation();
        const FVector Elbow=Pose[Mid].GetLocation(), Wrist=Pose[End].GetLocation();
        const double A=(Elbow-Origin).Size(), B=(Wrist-Elbow).Size();
        const FVector Goal=Target-Origin;
        const double Length=FMath::Clamp(Goal.Size(),FMath::Abs(A-B)+.1,A+B-.05);
        const FVector Axis=Goal.GetSafeNormal();
        FVector Pole=FVector::VectorPlaneProject(Elbow-Origin,Axis).GetSafeNormal();
        if (Pole.IsNearlyZero()) Pole=FVector::VectorPlaneProject(-FVector::UpVector,Axis).GetSafeNormal();
        Pole=FQuat(Axis,FMath::DegreesToRadians(Swing)).RotateVector(Pole);
        const double Along=(A*A-B*B+Length*Length)/(2.*Length);
        Reached=Origin+Axis*Length;
        return Origin+Axis*Along+Pole*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
    }
    // Two bones from the shoulder to Target.
    void Reach(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,int32 Top,int32 Mid,int32 End,const FVector& Target,double Swing)
    {
        FVector Reached;
        const FVector Origin=Pose[Top].GetLocation(), Elbow=Pose[Mid].GetLocation();
        const FVector Bend=Knee(Pose,Top,Mid,End,Target,Swing,Reached);
        TurnBranch(Pose,Ref,Top,FQuat::FindBetweenNormals((Elbow-Origin).GetSafeNormal(),(Bend-Origin).GetSafeNormal()));
        const FVector NowWrist=Pose[End].GetLocation();
        TurnBranch(Pose,Ref,Mid,FQuat::FindBetweenNormals((NowWrist-Bend).GetSafeNormal(),(Reached-Bend).GetSafeNormal()));
    }

#if !UE_BUILD_SHIPPING
    // Signed distance from P to the model's surface (negative inside), from its nearest triangle.
    struct FSurface
    {
        TArray<FVector> Corners;
        double Sign=1.;
        explicit FSurface(const FMeshDescription& Desc)
        {
            FStaticMeshConstAttributes Attr(Desc);
            const auto Positions=Attr.GetVertexPositions();
            for (const FTriangleID T : Desc.Triangles().GetElementIDs())
                for (const FVertexID V : Desc.GetTriangleVertices(T)) Corners.Add(FVector(Positions[V]));
            FBox Box(Corners);
            Sign=1.;
            Sign=Distance(Box.GetCenter()+FVector(0,0,Box.GetExtent().Z+20.))<0. ? -1. : 1.;
        }
        double Distance(const FVector& P) const
        {
            double Best=DBL_MAX, Signed=0.;
            for (int32 I=0;I+2<Corners.Num();I+=3)
            {
                const FVector& A=Corners[I]; const FVector& B=Corners[I+1]; const FVector& C=Corners[I+2];
                const FVector Q=FMath::ClosestPointOnTriangleToPoint(P,A,B,C);
                const double D=FVector::DistSquared(P,Q);
                if (D<Best-1e-6)
                {
                    Best=D;
                    const FVector N=FVector::CrossProduct(B-A,C-A).GetSafeNormal();
                    Signed=FMath::Sqrt(D)*(FVector::DotProduct(P-Q,N)>=0. ? 1. : -1.)*Sign;
                }
            }
            return Signed;
        }
    };
#endif

    struct FChain { int32 Bones[3]; };

    // Forearm turn (prono-supination): the palm's angle about the forearm, from the elbow's bend plane,
    // relative to the same angle in the reference pose. Positive turns the palm up (supination) for the left arm.
    double ForearmTurn(TConstArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,int32 Top,int32 Mid,int32 Hand,int32 Index,int32 Pinky)
    {
        const auto Angle=[&](const FVector& Shoulder,const FVector& Elbow,const FVector& Wrist,const FVector& Knuckles,const FVector& Across)
        {
            const FVector U=(Wrist-Elbow).GetSafeNormal();
            const FVector Hinge=FVector::CrossProduct(Elbow-Shoulder,Wrist-Elbow).GetSafeNormal();
            const FVector Palm=FVector::VectorPlaneProject(-FVector::CrossProduct((Knuckles-Wrist).GetSafeNormal(),Across.GetSafeNormal()),U).GetSafeNormal();
            return FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(U,FVector::CrossProduct(Hinge,Palm)),FVector::DotProduct(Hinge,Palm)));
        };
        const auto At=[&](int32 I){ return FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,I).GetLocation(); };
        const double Now=Angle(Pose[Top].GetLocation(),Pose[Mid].GetLocation(),Pose[Hand].GetLocation(),
            .5*(Pose[Index].GetLocation()+Pose[Pinky].GetLocation()),Pose[Index].GetLocation()-Pose[Pinky].GetLocation());
        const double Rest=Angle(At(Top),At(Mid),At(Hand),.5*(At(Index)+At(Pinky)),At(Index)-At(Pinky));
        return FRotator::NormalizeAxis(Now-Rest);
    }

#if !UE_BUILD_SHIPPING
    // -ArmsProbe: once per design, the weapon's cross-sections along the barrel and the left arm in model space.
    void Probe(const UStaticMesh& Mesh,const FReferenceSkeleton& Ref,TConstArrayView<FTransform> Pose,const FTransform& Weapon,int32 Design,const TCHAR* Stage)
    {
        static int32 Sliced=0;
        const FMeshDescription* Desc=(Sliced&(1<<Design)) ? nullptr : Mesh.GetMeshDescription(0);
        if (Desc)
        {
            Sliced|=1<<Design;
            FStaticMeshConstAttributes Attr(*Desc);
            const auto Positions=Attr.GetVertexPositions();
            FBox Box(ForceInit);
            for (const FVertexID V : Desc->Vertices().GetElementIDs()) Box+=FVector(Positions[V]);
            UE_LOG(LogTemp,Display,TEXT("ARMS_PROBE d=%d box=%s"),Design,*Box.ToString());
            FString Obj;
            if (FParse::Value(FCommandLine::Get(),TEXT("ArmsObj="),Obj))
            {
                FString Text;
                TMap<FVertexID,int32> Index;
                for (const FVertexID V : Desc->Vertices().GetElementIDs())
                {
                    Index.Add(V,Index.Num()+1);
                    const FVector P(Positions[V]);
                    Text+=FString::Printf(TEXT("v %.4f %.4f %.4f\n"),P.X,P.Y,P.Z);
                }
                for (const FTriangleID T : Desc->Triangles().GetElementIDs())
                {
                    const auto Corners=Desc->GetTriangleVertices(T);
                    Text+=FString::Printf(TEXT("f %d %d %d\n"),Index[Corners[0]],Index[Corners[1]],Index[Corners[2]]);
                }
                FFileHelper::SaveStringToFile(Text,*FString::Printf(TEXT("%s_d%d.obj"),*Obj,Design));
            }
            for (double X=FMath::FloorToDouble(Box.Min.X);X<Box.Max.X;X+=2.)
            {
                FBox2D S(ForceInit);
                int32 N=0;
                for (const FVertexID V : Desc->Vertices().GetElementIDs())
                {
                    const FVector P(Positions[V]);
                    if (P.X>=X && P.X<X+2.) { S+=FVector2D(P.Y,P.Z); ++N; }
                }
                if (N) UE_LOG(LogTemp,Display,TEXT("ARMS_SLICE d=%d x=%.0f y=[%.2f %.2f] z=[%.2f %.2f] n=%d"),Design,X,S.Min.X,S.Max.X,S.Min.Y,S.Max.Y,N);
            }
        }
        for (int32 I=0;I<Ref.GetNum();++I)
        {
            const FString Name=Ref.GetBoneName(I).ToString();
            if (!Name.EndsWith(TEXT("_l")) && !Name.EndsWith(TEXT("_r"))) continue;
            if (Name.Contains(TEXT("thigh")) || Name.Contains(TEXT("calf")) || Name.Contains(TEXT("foot")) || Name.Contains(TEXT("ball"))) continue;
            const FTransform Local=Pose[I].GetRelativeTransform(Weapon);
            UE_LOG(LogTemp,Display,TEXT("ARMS_BONE %s d=%d %s p=%s x=%s z=%s"),Stage,Design,*Name,*Local.GetLocation().ToString(),
                *Local.GetUnitAxis(EAxis::X).ToString(),*Local.GetUnitAxis(EAxis::Z).ToString());
        }
    }
#endif
}

void UShadyportViewArms::FinalizeBoneTransform()
{
    const auto* Mesh=GetSkeletalMeshAsset();
    auto* Model=Held.Get();
    FSupportGrip G;
    if (bNeedToFlipSpaceBaseBuffers && IsInGameThread() && Mesh && Model && Model->GetStaticMesh() &&
        Support>0.f && Grip(Design,G))
    {
        const auto& Ref=Mesh->GetRefSkeleton();
        auto& Pose=GetEditableComponentSpaceTransforms();
        const USkeletalMeshSocket* Socket=Mesh->FindSocket(TEXT("HandGrip_R"));
        const auto Find=[&](const TCHAR* Name){ return Ref.FindBoneIndex(Name); };
        const int32 Bone=Socket ? Ref.FindBoneIndex(Socket->BoneName) : INDEX_NONE;
        const int32 Top=Find(TEXT("upperarm_l")), Mid=Find(TEXT("lowerarm_l")), Hand=Find(TEXT("hand_l"));
        static const TCHAR* Names[5][3]={
            {TEXT("thumb_01_l"),TEXT("thumb_02_l"),TEXT("thumb_03_l")},
            {TEXT("index_01_l"),TEXT("index_02_l"),TEXT("index_03_l")},
            {TEXT("middle_01_l"),TEXT("middle_02_l"),TEXT("middle_03_l")},
            {TEXT("ring_01_l"),TEXT("ring_02_l"),TEXT("ring_03_l")},
            {TEXT("pinky_01_l"),TEXT("pinky_02_l"),TEXT("pinky_03_l")}};
        FChain Fingers[5];
        bool bFound=Pose.IsValidIndex(Bone) && Pose.IsValidIndex(Top) && Pose.IsValidIndex(Mid) && Pose.IsValidIndex(Hand);
        for (int32 F=0;F<5;++F)
            for (int32 J=0;J<3;++J)
            {
                Fingers[F].Bones[J]=Find(Names[F][J]);
                bFound&=Pose.IsValidIndex(Fingers[F].Bones[J]);
            }
        if (bFound)
        {
            const FTransform Weapon=Estaleiro::ModelGrip(Design)*Socket->GetSocketLocalTransform()*Pose[Bone];
#if !UE_BUILD_SHIPPING
            static const bool bProbe=FParse::Param(FCommandLine::Get(),TEXT("ArmsProbe"));
            static int32 Probed=0;
            if (bProbe && Support>.99f && !(Probed&(1<<Design)))
            {
                Probe(*Model->GetStaticMesh(),Ref,Pose,Weapon,Design,TEXT("clip"));
                UE_LOG(LogTemp,Display,TEXT("ARMS_TURN clip d=%d forearm=%.1f"),Design,
                    ForearmTurn(Pose,Ref,Top,Mid,Hand,Fingers[1].Bones[0],Fingers[4].Bones[0]));
            }
            static const bool bRaw=FParse::Param(FCommandLine::Get(),TEXT("SupportRaw"));
            if (!bRaw)
#endif
            {
            const double W=FMath::SmoothStep(0.,1.,double(Support));
            const TArray<FTransform> Before(Pose);
            // The hand's own axes, read from its bones: towards the knuckles and out of the palm.
            const FVector Wrist=Pose[Hand].GetLocation();
            const FVector Knuckles=Pose[Fingers[2].Bones[0]].GetLocation();
            const FVector Along=(Knuckles-Wrist).GetSafeNormal();
            const FVector Across=(Pose[Fingers[1].Bones[0]].GetLocation()-Pose[Fingers[4].Bones[0]].GetLocation()).GetSafeNormal();
            const FVector Palm=-FVector::CrossProduct(Along,Across).GetSafeNormal();
            const FQuat HandRot=Pose[Hand].GetRotation();
            const FQuat LocalBasis=FRotationMatrix::MakeFromXZ(HandRot.UnrotateVector(Along),HandRot.UnrotateVector(Palm)).ToQuat();
            // The wanted frame: fingers across the guard towards the far side, palm up against its underside.
            const double Roll=FMath::DegreesToRadians(G.Roll), Yaw=FMath::DegreesToRadians(G.Yaw);
            const FVector Into(0.,FMath::Sin(Roll),FMath::Cos(Roll));
            // The palm's centre touches the guard where a line from the guard's centre against the palm leaves it.
            const FVector PalmLocal=HandRot.UnrotateVector(Wrist+(Knuckles-Wrist)*.55+Palm*PalmSkin-Wrist);
            const FVector Centre(G.X,G.Y,G.Z);
            double In=0., Out=G.A+G.B+2.;
            for (int32 Step=0;Step<24;++Step)
            {
                const double M=.5*(In+Out);
                (Outside(G,Centre-Into*M,0.)<0. ? In : Out)=M;
            }
            const FVector Contact=Centre-Into*(Out+.1);
            // The fingers point where the forearm leads, turned by Yaw towards the far side: the wrist bends up or
            // down but hardly sideways. The forearm depends on where the hand goes, so settle both together.
            FVector Fore=FVector::VectorPlaneProject(FVector(1.,0.,0.),Into).GetSafeNormal();
            FQuat NewHand=HandRot;
            FVector Target=Wrist;
            for (int32 Pass=0;Pass<5;++Pass)
            {
                const FQuat Wanted=FRotationMatrix::MakeFromXZ(Weapon.TransformVectorNoScale(Fore),Weapon.TransformVectorNoScale(Into)).ToQuat();
                NewHand=(Wanted*LocalBasis.Inverse()).GetNormalized();
                Target=Weapon.TransformPosition(Contact)-NewHand.RotateVector(PalmLocal);
                FVector Reached;
                const FVector Bend=Knee(Pose,Top,Mid,Hand,Target,G.Swing,Reached);
                const FVector Arm=Weapon.InverseTransformVectorNoScale(Reached-Bend).GetSafeNormal();
                const FVector Lead=FVector::VectorPlaneProject(Arm,Into).GetSafeNormal();
                if (!Lead.IsNearlyZero()) Fore=FQuat(Into,Yaw).RotateVector(Lead);
            }
            Reach(Pose,Ref,Top,Mid,Hand,FMath::Lerp(Wrist,Target,W),G.Swing*W);
            TurnBranch(Pose,Ref,Hand,FQuat::Slerp(FQuat::Identity,NewHand*Pose[Hand].GetRotation().Inverse(),W).GetNormalized());
            // Share the wrist's turn about the forearm with the twist bones, so the wrist keeps its width.
            {
                const FVector Axis=(Pose[Hand].GetLocation()-Pose[Mid].GetLocation()).GetSafeNormal();
                const auto& Bind=Ref.GetRefBonePose();
                const FQuat Rest=Pose[Mid].GetRotation()*FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Mid).GetRotation().Inverse()*
                    FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Hand).GetRotation();
                FQuat Swing,Twist;
                (Pose[Hand].GetRotation()*Rest.Inverse()).GetNormalized().ToSwingTwist(Axis,Swing,Twist);
                for (int32 I=0;I<Ref.GetNum();++I)
                {
                    if (Ref.GetParentIndex(I)!=Mid || !Ref.GetBoneName(I).ToString().Contains(TEXT("twist"))) continue;
                    const double Share=FMath::Clamp((Pose[I].GetLocation()-Pose[Mid].GetLocation()).Size()/
                        FMath::Max(1.,(Pose[Hand].GetLocation()-Pose[Mid].GetLocation()).Size()),0.,1.);
                    const FQuat Plain=Pose[Mid].GetRotation()*Bind[I].GetRotation();
                    Pose[I].SetRotation((FQuat::Slerp(FQuat::Identity,Twist,Share)*Plain).GetNormalized());
                }
            }
            // Fingers: laid straight along the hand, then each joint bends towards the palm until its segment
            // rests on the guard. The thumb runs forward along the near side.
            const FTransform ToModel=Weapon.Inverse();
            const FVector PalmNow=NewHand.RotateVector(HandRot.UnrotateVector(Palm));
            const FVector AlongNow=NewHand.RotateVector(HandRot.UnrotateVector(Along));
            const FVector Bend=FVector::CrossProduct(AlongNow,PalmNow).GetSafeNormal();
            const auto Tip=[&](const auto& C){ return Pose[C[2]].GetLocation()+(Pose[C[2]].GetLocation()-Pose[C[1]].GetLocation())*.8; };
            for (int32 F=1;F<5;++F)
            {
                const auto& C=Fingers[F].Bones;
                for (int32 J=0;J<3;++J)
                {
                    const FVector Joint=Pose[C[J]].GetLocation();
                    const FVector Next=J<2 ? Pose[C[J+1]].GetLocation() : Tip(C);
                    TurnBranch(Pose,Ref,C[J],FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals((Next-Joint).GetSafeNormal(),AlongNow),W));
                }
                for (int32 J=0;J<3;++J)
                {
                    const FVector Joint=Pose[C[J]].GetLocation();
                    const FVector Next=J<2 ? Pose[C[J+1]].GetLocation() : Tip(C);
                    const FVector Dir=(Next-Joint).GetSafeNormal();
                    const double Length=(Next-Joint).Size();
                    const auto Gap=[&](double Angle)
                    {
                        const FVector D=FQuat(Bend,FMath::DegreesToRadians(Angle)).RotateVector(Dir);
                        return FMath::Min(Outside(G,ToModel.TransformPosition(Joint+D*Length),FingerSkin),
                            Outside(G,ToModel.TransformPosition(Joint+D*Length*.5),FingerSkin));
                    };
                    // Joint limits: knuckle 90, middle 110, last 80 degrees.
                    const double Limit=J==0 ? 90. : J==1 ? 110. : 80.;
                    double Lo=-10., Hi=Limit, Angle;
                    double Step=Lo;
                    while (Step+2.<=Hi && Gap(Step+2.)>.05) Step+=2.;
                    if (Gap(Lo)<0.) Angle=Lo;
                    else if (Step+2.>Hi)
                    {
                        // No contact within the joint's range: close to where the segment comes nearest the guard.
                        Angle=Lo;
                        for (double Try=Lo;Try<=Hi;Try+=2.) if (Gap(Try)<Gap(Angle)) Angle=Try;
                    }
                    else
                    {
                        // The first contact while closing.
                        Lo=Step; Hi=Step+2.;
                        for (int32 I=0;I<12;++I)
                        {
                            const double M=.5*(Lo+Hi);
                            (Gap(M)>.05 ? Lo : Hi)=M;
                        }
                        Angle=Lo;
                    }
                    TurnBranch(Pose,Ref,C[J],FQuat(Bend,FMath::DegreesToRadians(Angle*W)));
                }
            }
            {
                const auto& C=Fingers[0].Bones;
                const FVector Base=ToModel.TransformPosition(Pose[C[0]].GetLocation());
                // Forward along the side at the guard's mid height, a little outside its surface, well past the thumb's
                // length so every joint lines up behind the base.
                const FVector Side(Base.X+12.,G.Y-G.A-ThumbSkin-.15,G.Z-.1*G.B);
                const FVector Goal=Weapon.TransformPosition(Side);
                for (int32 J=0;J<3;++J)
                {
                    const FVector Joint=Pose[C[J]].GetLocation();
                    const FQuat Aim=FQuat::FindBetweenNormals((Tip(C)-Joint).GetSafeNormal(),(Goal-Joint).GetSafeNormal());
                    // The base aims the thumb and the two joints above it straighten behind it.
                    TurnBranch(Pose,Ref,C[J],FQuat::Slerp(FQuat::Identity,Aim,W));
                }
            }
#if !UE_BUILD_SHIPPING
            if (bProbe && Support>.99f && !(Probed&(1<<Design)))
            {
                Probed|=1<<Design;
                Probe(*Model->GetStaticMesh(),Ref,Pose,Weapon,Design,TEXT("grip"));
                const FVector Upper=Pose[Mid].GetLocation()-Pose[Top].GetLocation(), Lower=Pose[Hand].GetLocation()-Pose[Mid].GetLocation();
                const double Elbow=FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(Upper.GetSafeNormal(),Lower.GetSafeNormal())));
                const FVector HandAlong=(Pose[Fingers[2].Bones[0]].GetLocation()-Pose[Hand].GetLocation()).GetSafeNormal();
                const double Wrist2=FMath::RadiansToDegrees(FMath::Acos(FVector::DotProduct(HandAlong,Lower.GetSafeNormal())));
                double Worst=1e9;
                for (int32 F=0;F<5;++F) for (int32 J=0;J<4;++J)
                {
                    const FVector At=ToModel.TransformPosition(J<3 ? Pose[Fingers[F].Bones[J]].GetLocation() : Tip(Fingers[F].Bones));
                    const double Clear=Outside(G,At,F==0 ? ThumbSkin : FingerSkin);
                    Worst=FMath::Min(Worst,Clear);
                    UE_LOG(LogTemp,Display,TEXT("ARMS_CLEAR d=%d %s%s %.2f at %s"),Design,Names[F][FMath::Min(J,2)],J==3 ? TEXT("_tip") : TEXT(""),Clear,*At.ToString());
                }
                if (const FMeshDescription* Desc=Model->GetStaticMesh()->GetMeshDescription(0))
                {
                    // Skin against the real model: finger joints, segment middles and tips, palm, wrist and forearm.
                    const FSurface Surface(*Desc);
                    double Deepest=DBL_MAX;
                    FString Where;
                    const auto Check=[&](const FString& Name,const FVector& At,double Skin)
                    {
                        const double D=Surface.Distance(ToModel.TransformPosition(At))-Skin;
                        if (D<Deepest) { Deepest=D; Where=Name; }
                        if (D<.3) UE_LOG(LogTemp,Display,TEXT("ARMS_MESH d=%d %s %.2f"),Design,*Name,D);
                    };
                    for (int32 F=0;F<5;++F)
                    {
                        const auto& C=Fingers[F].Bones;
                        const double Skin=F==0 ? ThumbSkin : FingerSkin;
                        for (int32 J=0;J<3;++J)
                        {
                            const FVector A=Pose[C[J]].GetLocation(), B=J<2 ? Pose[C[J+1]].GetLocation() : Tip(C);
                            for (int32 K=0;K<4;++K) Check(FString::Printf(TEXT("%s+%d"),Names[F][J],K),FMath::Lerp(A,B,K/4.),Skin*(1.-.12*K/4.));
                        }
                        Check(FString(Names[F][2])+TEXT("_tip"),Tip(C),Skin*.85);
                    }
                    const FVector HandAt=Pose[Hand].GetLocation();
                    for (int32 K=0;K<=4;++K) Check(FString::Printf(TEXT("palm+%d"),K),FMath::Lerp(HandAt,Pose[Fingers[2].Bones[0]].GetLocation(),K/4.)+PalmNow*.2,PalmSkin);
                    for (int32 K=0;K<=6;++K) Check(FString::Printf(TEXT("forearm+%d"),K),FMath::Lerp(Pose[Mid].GetLocation(),HandAt,K/6.),FMath::Lerp(3.6,2.4,K/6.));
                    UE_LOG(LogTemp,Display,TEXT("ARMS_MESH d=%d deepest %.2f at %s"),Design,Deepest,*Where);
                }
                {
                    const FVector PalmAt=ToModel.TransformPosition(Pose[Hand].GetLocation()+NewHand.RotateVector(PalmLocal));
                    UE_LOG(LogTemp,Display,TEXT("ARMS_CLEAR d=%d palm %.2f at %s wrist at %s"),Design,Outside(G,PalmAt,0.),*PalmAt.ToString(),
                        *ToModel.TransformPosition(Pose[Hand].GetLocation()).ToString());
                    // Wrist angles from the hand's rest on the forearm: flexion, deviation and forearm turn.
                    const FQuat Rest=Pose[Mid].GetRotation()*FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Mid).GetRotation().Inverse()*
                        FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Hand).GetRotation();
                    const FVector Axis=(Pose[Hand].GetLocation()-Pose[Mid].GetLocation()).GetSafeNormal();
                    FQuat Swing,Twist;
                    (Pose[Hand].GetRotation()*Rest.Inverse()).GetNormalized().ToSwingTwist(Axis,Swing,Twist);
                    const FVector Turn=Swing.ToRotationVector();
                    const FVector RestAcross=Rest.RotateVector(HandRot.UnrotateVector(Across)), RestPalm=Rest.RotateVector(HandRot.UnrotateVector(Palm));
                    UE_LOG(LogTemp,Display,TEXT("ARMS_TURN grip d=%d forearm=%.1f"),Design,
                        ForearmTurn(Pose,Ref,Top,Mid,Hand,Fingers[1].Bones[0],Fingers[4].Bones[0]));
                    UE_LOG(LogTemp,Display,TEXT("ARMS_WRIST d=%d flex=%.1f deviation=%.1f turn=%.1f"),Design,
                        FMath::RadiansToDegrees(FVector::DotProduct(Turn,RestAcross)),FMath::RadiansToDegrees(FVector::DotProduct(Turn,RestPalm)),
                        FMath::RadiansToDegrees(Twist.GetTwistAngle(Axis)));
                }
                UE_LOG(LogTemp,Display,TEXT("ARMS_GRIP d=%d elbow=%.1f wrist=%.1f finger_clearance=%.2f moved=%.1f miss=%.2f"),Design,Elbow,Wrist2,Worst,
                    (Pose[Hand].GetLocation()-Before[Hand].GetLocation()).Size(),(Pose[Hand].GetLocation()-Target).Size());
            }
#endif
            }
#if !UE_BUILD_SHIPPING
            // -ArmsTurn="pitch yaw roll": shows the arms and the weapon turned in front of the lens, to inspect the grip.
            static FString TurnText;
            static const bool bTurn=FParse::Value(FCommandLine::Get(),TEXT("ArmsTurn="),TurnText,false);
            if (bTurn)
            {
                TArray<FString> Parts;
                TurnText.TrimQuotes().ParseIntoArrayWS(Parts);
                const FRotator Turn(Parts.Num()>0 ? FCString::Atod(*Parts[0]) : 0.,Parts.Num()>1 ? FCString::Atod(*Parts[1]) : 0.,
                    Parts.Num()>2 ? FCString::Atod(*Parts[2]) : 0.);
                const double Away=Parts.Num()>3 ? FCString::Atod(*Parts[3]) : 38.;
                const FTransform ToLens=GetRelativeTransform();
                const FVector Pivot=ToLens.TransformPosition(Weapon.TransformPosition(FVector(G.X-4.,G.Y,G.Z)));
                const FTransform Move=FTransform(-Pivot)*FTransform(Turn.Quaternion())*FTransform(FVector(Away,0.,0.));
                for (auto& T : Pose) T=T*ToLens*Move*ToLens.Inverse();
            }
#endif
        }
    }
    Super::FinalizeBoneTransform();
}
