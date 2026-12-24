#include "ShadyportSupportGrip.h"
#include "AnimationRuntime.h"
#include "Misc/CommandLine.h"

// The support grip first written for the camera arms (removed with the first person view on 18 Dec 2026),
// kept for the body seen from outside: the palm under the handguard, the fingers round its far side and
// the thumb along the near side.
namespace
{
    // Where the support hand holds each model, in the model's own space (X along the barrel, Z up).
    // X is the palm's place along the handguard; Yaw turns the fingers from the barrel towards the far
    // side; Roll tilts the palm from straight below towards the near side. The handguard section at X is
    // a rounded box with centre (Y, Z) and half sizes A, B. Gap keeps the palm that far from it.
    // Fixed counts Yaw from the part itself and not from the forearm, for a part that travels in the hand.
    struct FSupportGrip { double X, Yaw, Roll, Y, Z, A, B, Swing, Power=4., Gap=.1; FVector Thumb=FVector::ZeroVector; bool bFixed=false; };
    bool Grip(int32 Design,FSupportGrip& Out)
    {
        // MK4-A (final M4: quad rail X 26..40, Y +-3.7, Z 9.8..17.3), AWX (stock X 29..40, Y +-3.1,
        // Z 3.3..9.9, behind the bipod), KA-47 and VX-9 (handguard Y +-3, Z 8.8..14.5, ahead of the hand stop)
        // GR-12 (handguard X 25..47, Y +-3.4, Z 6.5..16.5, held from the side: the drum is
        // 20 cm wide and the forearm only clears it on the outside)
        // R-880 (fore-end X 32.4..50.4, Y +-3.53, Z -3.4..3)
        // and MX7 (handguard X 12..21, Y +-3.14, Z 3.75..10) hold the handguard;
        // an empty entry (A=0) leaves the support hand free.
        static const FSupportGrip Grips[]={{33.3,2.,10.,.09,13.52,3.7,3.76,30.},{},{35.5,20.,10.,0.,-.2,3.53,3.2,30.},
            {33.,6.,10.,0.,6.6,3.1,3.3,30.},
            {31.,3.,10.,0.,5.52,3.01,3.1,30.},{17.,-10.,10.,0.,6.85,3.14,3.1,30.},{36.,20.,60.,0.,11.45,3.4,5.,0.},
            {35.,3.,10.,0.,11.65,2.97,2.87,30.},
            // Not weapons: the GR-12's drum (a cylinder, hence Power 2) and its charging handle, for the reload.
            {19.,0.,80.,0.,-2.75,10.1,9.9,20.,2.},{32.,0.,90.,-4.,14.,2.2,1.2,40.},
            // The R-880's shell lies along the fingers with the thumb behind the brass, ready to push.
            {-8.,2.,20.,0.,0.,1.1,1.1,20.,2.,2.5,FVector(-3.6,-.8,.7)},
            // The AWX's magazine, 3.8 cm wide and 6.6 tall: low enough for the fingertips to stay under the stock.
            {-3.,32.,0.,0.,0.,1.9,3.3,0.,4.,2.3,FVector(4.,-3.,-2.),true},
            // Its bolt's knob, from the outside.
            {0.,10.,90.,0.,0.,1.,1.,0.,2.,1.,FVector(.5,-1.5,1.5)},
            // Between shots the fist closes round the lever's stem, X along it (ShadyportBolt::Stem): right shoulder and left.
            {-1.2,22.,197.,0.,0.,.8,.8,0.,2.,1.51,FVector(-.85,-3.82,.22)},
            {-1.51,-60.8,63.3,0.,0.,.8,.8,0.,2.,2.,FVector(.28,.44,1.78),true}};
        if (Design<0 || Design>=UE_ARRAY_COUNT(Grips) || Grips[Design].A<=0) return false;
        Out=Grips[Design];
#if !UE_BUILD_SHIPPING
        // -SupportGrip="X Yaw Roll Y Z A B Swing Power Gap ThumbX ThumbY ThumbZ" overrides the table while tuning.
        FString Text;
        if (FParse::Value(FCommandLine::Get(),Design==ShadyportSupportGrip::Drum ? TEXT("DrumGrip=") :
            Design==ShadyportSupportGrip::DrumHandle ? TEXT("HandleGrip=") :
            Design==ShadyportSupportGrip::Shell ? TEXT("ShellGrip=") : Design==ShadyportSupportGrip::Mag ? TEXT("MagGrip=") : Design==ShadyportSupportGrip::Handle ? TEXT("KnobGrip=") :
            Design==ShadyportSupportGrip::KnobRight ? TEXT("ShotGrip=") : Design==ShadyportSupportGrip::KnobLeft ? TEXT("ShotGripLeft=") : TEXT("SupportGrip="),Text,false))
        {
            TArray<FString> Parts;
            Text.TrimQuotes().ParseIntoArrayWS(Parts);
            double* Fields[]={&Out.X,&Out.Yaw,&Out.Roll,&Out.Y,&Out.Z,&Out.A,&Out.B,&Out.Swing,&Out.Power,&Out.Gap,&Out.Thumb.X,&Out.Thumb.Y,&Out.Thumb.Z};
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
        const double R=FMath::Pow(FMath::Pow(U,G.Power)+FMath::Pow(V,G.Power),1./G.Power);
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

    // Share the wrist's turn about the forearm with the twist bones, so the wrist keeps its width.
    void ShareTwist(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,int32 Mid,int32 Hand)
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

    struct FChain { int32 Bones[3]; };

    void Close(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,int32 Top,int32 Mid,int32 Hand,
        const FChain (&Fingers)[5],const FTransform& Weapon,const FSupportGrip& G,double W,bool bRight,double Away,double Lift,double Shrug,double* Miss)
    {
        // The right hand mirrors the left one across the model's XZ plane; the model itself is not reflected.
        const double Side=bRight ? -1. : 1.;
        // The hand's own axes, read from its bones: towards the knuckles and out of the palm.
        const FVector Wrist=Pose[Hand].GetLocation();
        const FVector Knuckles=Pose[Fingers[2].Bones[0]].GetLocation();
        const FVector Along=(Knuckles-Wrist).GetSafeNormal();
        const FVector Across=(Pose[Fingers[1].Bones[0]].GetLocation()-Pose[Fingers[4].Bones[0]].GetLocation()).GetSafeNormal();
        const FVector Palm=FVector::CrossProduct(Along,Across).GetSafeNormal()*-Side;
        const FQuat HandRot=Pose[Hand].GetRotation();
        const FQuat LocalBasis=FRotationMatrix::MakeFromXZ(HandRot.UnrotateVector(Along),HandRot.UnrotateVector(Palm)).ToQuat();
        // The wanted frame: fingers across the guard towards the far side, palm up against its underside.
        const double Roll=FMath::DegreesToRadians(G.Roll), Yaw=FMath::DegreesToRadians(G.Yaw*Side);
        const FVector Into(0.,Side*FMath::Sin(Roll),FMath::Cos(Roll));
        // The palm's centre touches the guard where a line from the guard's centre against the palm leaves it.
        const FVector PalmLocal=HandRot.UnrotateVector(Wrist+(Knuckles-Wrist)*.55+Palm*PalmSkin-Wrist);
        const FVector Centre(G.X,G.Y,G.Z);
        double In=0., Out=G.A+G.B+2.;
        for (int32 Step=0;Step<24;++Step)
        {
            const double M=.5*(In+Out);
            (Outside(G,Centre-Into*M,0.)<0. ? In : Out)=M;
        }
        const FVector Contact=Centre-Into*(Out+G.Gap);
        // The fingers point where the forearm leads, turned by Yaw towards the far side: the wrist bends up or
        // down but hardly sideways. The forearm depends on where the hand goes, so settle both together.
        FVector Fore=FVector::VectorPlaneProject(FVector(1.,0.,0.),Into).GetSafeNormal();
        if (G.bFixed) Fore=FQuat(Into,Yaw).RotateVector(Fore);
        FQuat NewHand=HandRot;
        FVector Target=Wrist;
        for (int32 Pass=0;Pass<5;++Pass)
        {
            const FQuat Wanted=FRotationMatrix::MakeFromXZ(Weapon.TransformVectorNoScale(Fore),Weapon.TransformVectorNoScale(Into)).ToQuat();
            NewHand=(Wanted*LocalBasis.Inverse()).GetNormalized();
            Target=Weapon.TransformPosition(Contact)-NewHand.RotateVector(PalmLocal);
            FVector Reached;
            const FVector Bend=Knee(Pose,Top,Mid,Hand,Target,G.Swing*Side,Reached);
            const FVector Arm=Weapon.InverseTransformVectorNoScale(Reached-Bend).GetSafeNormal();
            const FVector Lead=FVector::VectorPlaneProject(Arm,Into).GetSafeNormal();
            if (!Lead.IsNearlyZero() && !G.bFixed) Fore=FQuat(Into,Yaw).RotateVector(Lead);
        }
        const FVector Way=FMath::Lerp(Wrist,Target,W)+Weapon.TransformVectorNoScale(FVector(0.,-Side,0.))*(4.*Away*W*(1.-W));
        // Out of reach: the collarbone brings the shoulder forward, up to Shrug degrees.
        const int32 Collar=Ref.GetParentIndex(Top);
        if (Shrug>0. && Pose.IsValidIndex(Collar))
        {
            const FVector Root=Pose[Collar].GetLocation(), Lever=Pose[Top].GetLocation()-Root;
            const double Arm=.985*((Pose[Mid].GetLocation()-Pose[Top].GetLocation()).Size()+(Pose[Hand].GetLocation()-Pose[Mid].GetLocation()).Size());
            const FVector Turn=FVector::CrossProduct(Lever,Way-Root).GetSafeNormal();
            double Angle=0.;
            while (Angle<Shrug && (Root+FQuat(Turn,FMath::DegreesToRadians(Angle)).RotateVector(Lever)-Way).Size()>Arm) Angle+=.25;
            if (Angle>0.) TurnBranch(Pose,Ref,Collar,FQuat(Turn,FMath::DegreesToRadians(Angle)));
            if (Miss)
            {
                const FVector Barrel=Weapon.TransformVectorNoScale(FVector(W,0.,0.)), Gap=Way-Pose[Top].GetLocation();
                for (*Miss=0.;*Miss<8. && (Gap-Barrel**Miss).Size()>Arm;) *Miss+=.05;
            }
        }
        Reach(Pose,Ref,Top,Mid,Hand,Way,G.Swing*Side*W);
        // The whole arm turns about the line from shoulder to wrist: the wrist stays and the forearm twists less.
        if (Lift!=0.) TurnBranch(Pose,Ref,Top,FQuat((Pose[Hand].GetLocation()-Pose[Top].GetLocation()).GetSafeNormal(),FMath::DegreesToRadians(Lift*Side*W)));
        TurnBranch(Pose,Ref,Hand,FQuat::Slerp(FQuat::Identity,NewHand*Pose[Hand].GetRotation().Inverse(),W).GetNormalized());
        ShareTwist(Pose,Ref,Mid,Hand);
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
                // On a small part the knuckle stops when any of the straight finger touches it: the joints above only close.
                const bool bWhole=J==0 && !G.Thumb.IsZero();
                const FVector Next=J<2 && !bWhole ? Pose[C[J+1]].GetLocation() : Tip(C);
                const FVector Dir=(Next-Joint).GetSafeNormal();
                const double Length=(Next-Joint).Size();
                const auto Gap=[&](double Angle)
                {
                    const FVector D=FQuat(Bend,FMath::DegreesToRadians(Angle)).RotateVector(Dir);
                    double Near=FMath::Min(Outside(G,ToModel.TransformPosition(Joint+D*Length),FingerSkin),
                        Outside(G,ToModel.TransformPosition(Joint+D*Length*.5),FingerSkin));
                    if (bWhole) for (double Part:{.35,.65,.8}) Near=FMath::Min(Near,Outside(G,ToModel.TransformPosition(Joint+D*Length*Part),FingerSkin));
                    return Near;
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
            const FVector Ahead(Base.X+12.,G.Y-Side*(G.A+ThumbSkin+.15),G.Z-.1*G.B);
            // Or the pad on a given point of a small part.
            const FVector Goal=Weapon.TransformPosition(G.Thumb.IsZero() ? Ahead : FVector(G.Thumb.X,Side*G.Thumb.Y,G.Thumb.Z));
            for (int32 J=0;J<3;++J)
            {
                const FVector Joint=Pose[C[J]].GetLocation();
                const FQuat Aim=FQuat::FindBetweenNormals((Tip(C)-Joint).GetSafeNormal(),(Goal-Joint).GetSafeNormal());
                // The base aims the thumb and the two joints above it straighten behind it.
                TurnBranch(Pose,Ref,C[J],FQuat::Slerp(FQuat::Identity,Aim,W));
            }
        }
    }
}

void ShadyportSupportGrip::LongGun(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FTransform& Weapon,
    int32 Design,double Weight,bool bRight,bool bRaven)
{
    // Degrees in the model frame, measured against the visible fingers after
    // the stock and drum poses. Mirror the turn, never the weapon mesh.
    const double Side=bRight ? -1. : 1.;
    const FVector Up=Weapon.TransformVectorNoScale(FVector(0,0,Side));
    const FVector Across=Weapon.TransformVectorNoScale(FVector(0,1,0));
    const auto Fit=[&](const TCHAR* Name,double Yaw,double Pitch=0.,bool bSupport=false)
    {
        if (Yaw==0. && Pitch==0.) return;
        const int32 Bone=Ref.FindBoneIndex(*(FString(Name)+(bRight!=bSupport ? TEXT("_l") : TEXT("_r"))));
        if (!Pose.IsValidIndex(Bone)) return;
        const FQuat Delta=FQuat(Up,FMath::DegreesToRadians(Yaw*Weight))*FQuat(Across,FMath::DegreesToRadians(Pitch*Weight));
        TurnBranch(Pose,Ref,Bone,Delta);
    };
    switch (Design)
    {
    case 0: // MK4-A
        if (!bRaven) Fit(TEXT("index_01"),0.,6.);
        Fit(TEXT("thumb_01"),-8.);
        Fit(TEXT("middle_01"),bRaven ? 16. : 28.);
        Fit(TEXT("ring_01"),bRaven ? 12. : 20.);
        break;
    case 2: // R-880
        Fit(TEXT("middle_01"),bRaven ? 0. : 12.);
        break;
    case 3: // AWX
        // The stock flares behind the grip and the bipod projects below the
        // fore-end. Keep both wrists clear without displacing the barrel.
        for (const bool Support:{false,true})
        {
            const auto Find=[&](const TCHAR* Name)
            {
                return Ref.FindBoneIndex(*(FString(Name)+(bRight!=Support ? TEXT("_l") : TEXT("_r"))));
            };
            const int32 Top=Find(TEXT("upperarm")), Mid=Find(TEXT("lowerarm")), Hand=Find(TEXT("hand"));
            if (!Pose.IsValidIndex(Top) || !Pose.IsValidIndex(Mid) || !Pose.IsValidIndex(Hand)) continue;
            const FVector Offset=Support ? FVector(0.,-.5*Side,bRaven ? -.5 : -1.1) : FVector(0.,Side*(bRaven ? 1. : 1.6),0.);
            const FQuat Rotation=Pose[Hand].GetRotation();
            Reach(Pose,Ref,Top,Mid,Hand,Pose[Hand].GetLocation()+Weapon.TransformVectorNoScale(Offset)*Weight,0.);
            TurnBranch(Pose,Ref,Hand,(Rotation*Pose[Hand].GetRotation().Inverse()).GetNormalized());
            ShareTwist(Pose,Ref,Mid,Hand);
        }
        Fit(TEXT("thumb_01"),28.,bRaven ? 0. : -8.);
        Fit(TEXT("middle_01"),bRaven ? 16. : 28.);
        Fit(TEXT("ring_metacarpal"),bRaven ? 0. : 6.);
        Fit(TEXT("ring_01"),16.,bRaven ? 0. : 8.);
        if (!bRaven)
        {
            Fit(TEXT("pinky_metacarpal"),12.);
            Fit(TEXT("pinky_01"),-4.,8.);
            Fit(TEXT("thumb_01"),-24.,8.,true);
        }
        break;
    case 4: // KA-47
        Fit(TEXT("thumb_01"),-8.);
        Fit(TEXT("middle_01"),bRaven ? 8. : 20.);
        Fit(TEXT("ring_01"),bRaven ? 0. : 12.);
        break;
    case 5: // MX7
        if (bRaven) Fit(TEXT("middle_01"),20.);
        if (!bRaven)
        {
            Fit(TEXT("thumb_01"),-4.);
            Fit(TEXT("middle_metacarpal"),12.);
            Fit(TEXT("middle_01"),28.);
            Fit(TEXT("ring_metacarpal"),6.);
            Fit(TEXT("pinky_metacarpal"),6.);
        }
        Fit(TEXT("ring_01"),28.);
        Fit(TEXT("pinky_01"),28.);
        break;
    case 6: // GR-12
        Fit(TEXT("thumb_01"),bRaven ? 0. : -8.);
        Fit(TEXT("index_01"),bRaven ? 8. : 16.);
        break;
    case 7: // VX-9
        if (!bRaven) Fit(TEXT("index_01"),0.,6.);
        Fit(TEXT("thumb_01"),-8.);
        if (!bRaven)
        {
            Fit(TEXT("middle_01"),20.);
            Fit(TEXT("ring_01"),8.);
        }
        break;
    }
}

void ShadyportSupportGrip::Pistol(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FTransform& Weapon,
    int32 Design,double Weight,bool bRight,bool bRaven)
{
    const int32 Top=Ref.FindBoneIndex(bRight ? TEXT("upperarm_r") : TEXT("upperarm_l"));
    const int32 Mid=Ref.FindBoneIndex(bRight ? TEXT("lowerarm_r") : TEXT("lowerarm_l"));
    const int32 Hand=Ref.FindBoneIndex(bRight ? TEXT("hand_r") : TEXT("hand_l"));
    if (!Pose.IsValidIndex(Top) || !Pose.IsValidIndex(Mid) || !Pose.IsValidIndex(Hand)) return;

    // Fitted on the drawn skin in weapon space, in cm and axis-angle degrees.
    // Roll the thumb in while leaving room for the little finger below the grip.
    const double Side=bRight ? -1. : 1.;
    struct FFit { FVector Wrist, Twist; };
    const FFit Compact=bRaven ? FFit{{-.92,4.76,.73},{-5.,-.17,-6.63}} : FFit{{-1.04,3.63,1.14},{-12.,-.7,-3.2}};
    const FFit Heavy=bRaven ? FFit{{-.01,5.7,.47},{-6.84,-1.13,-5.49}} : FFit{{-2.19,5.62,1.66},{-10.37,7.06,-14.}};
    const FFit& Fit=Design==1 ? Compact : Heavy;
    const FVector Offset=Fit.Wrist*FVector(1.,Side,1.);
    const FVector Turn=Fit.Twist*FVector(Side,1.,Side);
    const FVector Wrist=Pose[Hand].GetLocation();
    const FQuat Rotation=FQuat(Weapon.TransformVectorNoScale(Turn.GetSafeNormal()),FMath::DegreesToRadians(Turn.Size()*Weight))
        *Pose[Hand].GetRotation();
    Reach(Pose,Ref,Top,Mid,Hand,Wrist+Weapon.TransformVectorNoScale(Offset)*Weight,0.);
    TurnBranch(Pose,Ref,Hand,(Rotation*Pose[Hand].GetRotation().Inverse()).GetNormalized());
    ShareTwist(Pose,Ref,Mid,Hand);

    // Additional MCP, PIP and DIP flexion over the raised clip. The support
    // index wraps below the guard, leaving the firing index independent.
    static constexpr double Curl[2][2][4][3]={
        {{{14,34,12},{19,16,9},{12,14,8},{12,19,10}},
         {{26,34,13},{28,15,7},{21,24,6},{18,22,12}}},
        {{{19,46,18},{22,17,8},{15,17,8},{12,19,11}},
         {{28,52,21},{31,25,15},{22,26,13},{27,25,16}}}
    };
    static const TCHAR* Digits[]={TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky")};
    const FVector Axis=Weapon.TransformVectorNoScale(FVector(0,0,Side));
    // Clear the wider base of the magazine on the firing side. Keep the
    // trigger finger and wrist fixed so neither the socket nor aim moves.
    const auto Open=[&](const TCHAR* Name,double Degrees)
    {
        const int32 Bone=Ref.FindBoneIndex(*(FString(Name)+(bRight ? TEXT("_l") : TEXT("_r"))));
        if (Pose.IsValidIndex(Bone)) TurnBranch(Pose,Ref,Bone,FQuat(Axis,FMath::DegreesToRadians(Degrees*Weight)));
    };
    if (Design==1)
    {
        Open(TEXT("pinky_metacarpal"),22.);
        Open(TEXT("pinky_01"),9.);
        Open(TEXT("thumb_01"),-5.);
    }
    if (!bRaven) Open(TEXT("ring_metacarpal"),Design==1 ? 6. : 9.);
    for (int32 Digit=0;Digit<4;++Digit)
        for (int32 Joint=0;Joint<3;++Joint)
        {
            const int32 Bone=Ref.FindBoneIndex(*FString::Printf(TEXT("%s_0%d_%s"),Digits[Digit],Joint+1,bRight ? TEXT("r") : TEXT("l")));
            const double Degrees=Curl[Design==1 ? 0 : 1][bRaven ? 1 : 0][Digit][Joint];
            if (Pose.IsValidIndex(Bone)) TurnBranch(Pose,Ref,Bone,FQuat(Axis,FMath::DegreesToRadians(Degrees*Weight)));
        }
}

bool ShadyportSupportGrip::Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FTransform& Weapon,int32 Design,double Weight,bool bRight,double Back,double Away,double Lift,double* Miss,bool bRaven)
{
    FSupportGrip G;
    if (Weight<=0. || !Grip(Design,G)) return false;
    // Raven's thinner palm needs less clearance below the KA-47 handguard.
    if (Design==4 && bRaven) G.B=2.25;
    G.X-=Back;
    const auto Find=[&](const TCHAR* Name){ return Ref.FindBoneIndex(*(FString(Name)+(bRight ? TEXT("_r") : TEXT("_l")))); };
    const int32 Top=Find(TEXT("upperarm")), Mid=Find(TEXT("lowerarm")), Hand=Find(TEXT("hand"));
    static const TCHAR* Names[5][3]={
        {TEXT("thumb_01"),TEXT("thumb_02"),TEXT("thumb_03")},
        {TEXT("index_01"),TEXT("index_02"),TEXT("index_03")},
        {TEXT("middle_01"),TEXT("middle_02"),TEXT("middle_03")},
        {TEXT("ring_01"),TEXT("ring_02"),TEXT("ring_03")},
        {TEXT("pinky_01"),TEXT("pinky_02"),TEXT("pinky_03")}};
    FChain Fingers[5];
    bool bFound=Pose.IsValidIndex(Top) && Pose.IsValidIndex(Mid) && Pose.IsValidIndex(Hand);
    for (int32 F=0;F<5;++F)
        for (int32 J=0;J<3;++J)
        {
            Fingers[F].Bones[J]=Find(Names[F][J]);
            bFound&=Pose.IsValidIndex(Fingers[F].Bones[J]);
        }
    if (!bFound) return false;
    Close(Pose,Ref,Top,Mid,Hand,Fingers,Weapon,G,FMath::SmoothStep(0.,1.,FMath::Clamp(Weight,0.,1.)),bRight,Away,Lift,Design==2 ? 9. : 0.,Miss);
    return true;
}

void ShadyportSupportGrip::Stock(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FTransform& Weapon,const FTransform& Fist,
    double Weight,bool bRight)
{
    const double W=FMath::Clamp(Weight,0.,1.);
    const auto Find=[&](const TCHAR* Name){ return Ref.FindBoneIndex(*(FString(Name)+(bRight ? TEXT("_r") : TEXT("_l")))); };
    const int32 Top=Find(TEXT("upperarm")), Mid=Find(TEXT("lowerarm")), Hand=Find(TEXT("hand"));
    if (W<=0. || !Pose.IsValidIndex(Top) || !Pose.IsValidIndex(Mid) || !Pose.IsValidIndex(Hand)) return;
    static const TCHAR* Names[]={TEXT("thumb"),TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky")};
    int32 Fingers[5][3];
    for (int32 F=0;F<5;++F)
        for (int32 J=0;J<3;++J)
        {
            Fingers[F][J]=Find(*FString::Printf(TEXT("%s_0%d"),Names[F],J+1));
            if (!Pose.IsValidIndex(Fingers[F][J])) return;
        }
    const FTransform Now=Pose[Hand], Goal=Now.GetRelativeTransform(Fist)*Weapon;
    Reach(Pose,Ref,Top,Mid,Hand,FMath::Lerp(Now.GetLocation(),Goal.GetLocation(),W),0.);
    const FQuat Wanted=FQuat::Slerp(Now.GetRotation(),Goal.GetRotation(),W).GetNormalized();
    TurnBranch(Pose,Ref,Hand,(Wanted*Pose[Hand].GetRotation().Inverse()).GetNormalized());
    ShareTwist(Pose,Ref,Mid,Hand);
    // The fingers, fitted to the mesh: straight along the hand, then bent towards the palm at each joint (degrees).
    const FVector Along=(Pose[Fingers[2][0]].GetLocation()-Pose[Hand].GetLocation()).GetSafeNormal();
    const FVector Across=(Pose[Fingers[1][0]].GetLocation()-Pose[Fingers[4][0]].GetLocation()).GetSafeNormal();
    const FVector Palm=FVector::CrossProduct(Along,Across).GetSafeNormal()*(bRight ? 1. : -1.);
    const FVector Bend=FVector::CrossProduct(Along,Palm).GetSafeNormal();
    static constexpr double Curl[4][3]={{22.,24.,12.},{84.,8.,10.},{90.,95.,60.},{90.,100.,65.}};
    const auto Tip=[&](const int32* C,int32 J){ return J<2 ? Pose[C[J+1]].GetLocation() : Pose[C[2]].GetLocation()+(Pose[C[2]].GetLocation()-Pose[C[1]].GetLocation())*.8; };
    const auto Aim=[&](int32 Bone,const FVector& From,const FVector& To)
    {
        TurnBranch(Pose,Ref,Bone,FQuat::Slerp(FQuat::Identity,FQuat::FindBetweenNormals(From.GetSafeNormal(),To),W));
    };
    for (int32 F=1;F<5;++F)
    {
        for (int32 J=0;J<3;++J) Aim(Fingers[F][J],Tip(Fingers[F],J)-Pose[Fingers[F][J]].GetLocation(),Along);
        for (int32 J=0;J<3;++J) TurnBranch(Pose,Ref,Fingers[F][J],FQuat(Bend,FMath::DegreesToRadians(Curl[F-1][J]*W)));
    }
    // The thumb runs forward over the near side of the stock. Bend changes sides with the hand.
    const FVector Ahead=(Along*.959+Palm*.236+Bend*(bRight ? -.156 : .156)).GetSafeNormal();
    for (int32 J=0;J<3;++J) Aim(Fingers[0][J],Tip(Fingers[0],J)-Pose[Fingers[0][J]].GetLocation(),Ahead);
}

void ShadyportSupportGrip::Shift(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FVector& Offset,bool bRight)
{
    const auto Find=[&](const TCHAR* Name){ return Ref.FindBoneIndex(*(FString(Name)+(bRight ? TEXT("_r") : TEXT("_l")))); };
    const int32 Top=Find(TEXT("upperarm")), Mid=Find(TEXT("lowerarm")), Hand=Find(TEXT("hand"));
    if (Offset.IsNearlyZero(.001) || !Pose.IsValidIndex(Top) || !Pose.IsValidIndex(Mid) || !Pose.IsValidIndex(Hand)) return;
    const FQuat Rotation=Pose[Hand].GetRotation();
    Reach(Pose,Ref,Top,Mid,Hand,Pose[Hand].GetLocation()+Offset,0.);
    TurnBranch(Pose,Ref,Hand,(Rotation*Pose[Hand].GetRotation().Inverse()).GetNormalized());
    ShareTwist(Pose,Ref,Mid,Hand);
}

void ShadyportSupportGrip::Bolt(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FTransform& Weapon,const FTransform& Fist,
    const FVector& Knob,double Roll,double Weight)
{
    const int32 Top=Ref.FindBoneIndex(TEXT("upperarm_r")), Mid=Ref.FindBoneIndex(TEXT("lowerarm_r")), Hand=Ref.FindBoneIndex(TEXT("hand_r"));
    const double W=FMath::Clamp(Weight,0.,1.);
    if (W<=0. || !Pose.IsValidIndex(Top) || !Pose.IsValidIndex(Mid) || !Pose.IsValidIndex(Hand)) return;
    // The hollow of the closed fist, below the index finger, in the held model's own space.
    static const FVector Hollow(-4.,-1.,-1.);
    const FQuat Turn(FVector::ForwardVector,FMath::DegreesToRadians(Roll));
    const FTransform Held(Weapon.GetRotation()*Turn,Weapon.TransformPosition(Knob-Turn.RotateVector(Hollow)));
    const FTransform Now=Pose[Hand];
    const FTransform Goal=Now.GetRelativeTransform(Fist)*Held;
    // Swing out to the right on the way, clear of the stock.
    const FVector Out=Weapon.TransformVectorNoScale(FVector::RightVector)*(10.*W*(1.-W));
    Reach(Pose,Ref,Top,Mid,Hand,FMath::Lerp(Now.GetLocation(),Goal.GetLocation(),W)+Out,0.);
    const FQuat Wanted=FQuat::Slerp(Now.GetRotation(),Goal.GetRotation(),W).GetNormalized();
    TurnBranch(Pose,Ref,Hand,(Wanted*Pose[Hand].GetRotation().Inverse()).GetNormalized());
    ShareTwist(Pose,Ref,Mid,Hand);
}
