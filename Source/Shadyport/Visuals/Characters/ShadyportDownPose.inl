// Knockdown, crawl, revive and syringe poses. Included by ShadyportBodyMesh.cpp, which supplies
// Legs, Arms, Reach and TransformBranch. Every pose is built from the bind pose in the body frame
// (+Y front, +X the runner's left, Z up, floor at Z=0), so the contacts with the floor, the thigh and
// the squad mate are solved exactly instead of drifting with the clip underneath.
//
// The tables below are the editable source of the animation: key times, contact targets in
// centimetres for a 91 cm pelvis and angles in degrees. Scale follows the body like the locomotion.

struct FBendMemory_Down
{
    FVector Point=FVector::ZeroVector;
    bool bValid=false;
};

namespace ShadyportDownPose
{
    struct FBones
    {
        int32 Pelvis=INDEX_NONE, Neck=INDEX_NONE, Head=INDEX_NONE;
        int32 Spine[5]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
        int32 Thigh[2], Calf[2], Foot[2], Ball[2];
        int32 Upper[2], Lower[2], Hand[2], Middle[2], Index[2], Pinky[2], Thumb[2];
        TArray<int32> Curl[2];
        bool bValid=false;
    };

    inline FBones Find(const FReferenceSkeleton& Ref)
    {
        FBones B;
        const auto Bone=[&](const TCHAR* Name){ return Ref.FindBoneIndex(FName(Name)); };
        B.Pelvis=Bone(TEXT("pelvis"));
        static const TCHAR* Spine[]={TEXT("spine_01"),TEXT("spine_02"),TEXT("spine_03"),TEXT("spine_04"),TEXT("spine_05")};
        for (int32 I=0;I<5;++I) B.Spine[I]=Bone(Spine[I]);
        B.Neck=Bone(TEXT("neck_01"));
        B.Head=Bone(TEXT("head"));
        bool bOk=B.Pelvis!=INDEX_NONE && B.Neck!=INDEX_NONE && B.Head!=INDEX_NONE;
        for (int32 I=0;I<5;++I) bOk&=B.Spine[I]!=INDEX_NONE;
        for (int32 S=0;S<2;++S)
        {
            const TCHAR* Side=S==0 ? TEXT("l") : TEXT("r");
            const auto Sided=[&](const TCHAR* Stem){ return Bone(*FString::Printf(TEXT("%s_%s"),Stem,Side)); };
            B.Thigh[S]=Sided(TEXT("thigh")); B.Calf[S]=Sided(TEXT("calf")); B.Foot[S]=Sided(TEXT("foot")); B.Ball[S]=Sided(TEXT("ball"));
            B.Upper[S]=Sided(TEXT("upperarm")); B.Lower[S]=Sided(TEXT("lowerarm")); B.Hand[S]=Sided(TEXT("hand"));
            B.Middle[S]=Sided(TEXT("middle_01")); B.Index[S]=Sided(TEXT("index_01")); B.Pinky[S]=Sided(TEXT("pinky_01")); B.Thumb[S]=Sided(TEXT("thumb_01"));
            for (int32 V:{B.Thigh[S],B.Calf[S],B.Foot[S],B.Ball[S],B.Upper[S],B.Lower[S],B.Hand[S],B.Middle[S],B.Index[S],B.Pinky[S],B.Thumb[S]})
                bOk&=V!=INDEX_NONE;
            for (const TCHAR* Stem:{TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky")})
                for (const TCHAR* Joint:{TEXT("01"),TEXT("02"),TEXT("03")})
                {
                    const int32 Finger=Bone(*FString::Printf(TEXT("%s_%s_%s"),Stem,Joint,Side));
                    if (Finger!=INDEX_NONE) B.Curl[S].Add(Finger);
                }
        }
        B.bValid=bOk;
        return B;
    }

    inline void BindPose(const FReferenceSkeleton& Ref,TArray<FTransform>& Out)
    {
        Out.SetNum(Ref.GetNum());
        for (int32 Bone=0;Bone<Ref.GetNum();++Bone)
        {
            const int32 Parent=Ref.GetParentIndex(Bone);
            Out[Bone]=Parent==INDEX_NONE ? Ref.GetRefBonePose()[Bone] : Ref.GetRefBonePose()[Bone]*Out[Parent];
        }
    }

    // The rotation that carries A1 onto B1 and turns A2 as close as possible to B2.
    inline FQuat AlignPair(FVector A1,FVector A2,FVector B1,FVector B2)
    {
        A1=A1.GetSafeNormal(); B1=B1.GetSafeNormal();
        const FQuat First=FQuat::FindBetweenNormals(A1,B1);
        const FVector C=FVector::VectorPlaneProject(First.RotateVector(A2),B1).GetSafeNormal();
        const FVector D=FVector::VectorPlaneProject(B2,B1).GetSafeNormal();
        if (C.IsNearlyZero() || D.IsNearlyZero()) return First;
        const double Angle=FMath::Atan2(FVector::DotProduct(B1,FVector::CrossProduct(C,D)),FVector::DotProduct(C,D));
        return (FQuat(B1,Angle)*First).GetNormalized();
    }

    // Sets a bone's component rotation from two directions measured on the bind pose.
    inline void Orient(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const TArray<FTransform>& Bind,
        int32 Bone,const FVector& BindA,const FVector& BindB,const FVector& WantA,const FVector& WantB,double Weight=1.)
    {
        if (!Pose.IsValidIndex(Bone) || Weight<=0.) return;
        const FQuat Target=AlignPair(BindA,BindB,WantA,WantB)*Bind[Bone].GetRotation();
        const FQuat Current=Pose[Bone].GetRotation();
        const FQuat Delta=FQuat::Slerp(FQuat::Identity,(Target*Current.Inverse()).GetNormalized(),Weight);
        TransformBranch(Pose,Ref,Bone,Delta,Pose[Bone].GetLocation());
    }

    // Upper bone through Joint, lower bone towards Goal. Lengths are those of the body.
    inline void Aim(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,int32 Top,int32 Mid,int32 End,const FVector& Joint,const FVector& Goal)
    {
        TransformBranch(Pose,Ref,Top,FQuat::FindBetweenVectors(Pose[Mid].GetLocation()-Pose[Top].GetLocation(),Joint-Pose[Top].GetLocation()),Pose[Top].GetLocation());
        TransformBranch(Pose,Ref,Mid,FQuat::FindBetweenVectors(Pose[End].GetLocation()-Pose[Mid].GetLocation(),Goal-Pose[Mid].GetLocation()),Pose[Mid].GetLocation());
    }

    inline void Spread(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FBones& B,double Bow,double Twist,double Lean)
    {
        constexpr double Share[]={.14,.2,.24,.22,.2};
        for (int32 I=0;I<5;++I)
        {
            const FQuat Turn=FQuat(FVector::UpVector,FMath::DegreesToRadians(Twist*Share[I]))*
                FQuat(FVector::RightVector,FMath::DegreesToRadians(Lean*Share[I]))*
                FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-Bow*Share[I]));
            TransformBranch(Pose,Ref,B.Spine[I],Turn.GetNormalized(),Pose[B.Spine[I]].GetLocation());
        }
    }

    // Front of a bone's frame: the bind front (+Y) carried by the bone's current turn.
    inline FVector Front(TArrayView<const FTransform> Pose,const TArray<FTransform>& Bind,int32 Bone)
    {
        return (Pose[Bone].GetRotation()*Bind[Bone].GetRotation().Inverse()).RotateVector(FVector(0,1,0));
    }
    inline FVector Up(TArrayView<const FTransform> Pose,const TArray<FTransform>& Bind,int32 Bone)
    {
        return (Pose[Bone].GetRotation()*Bind[Bone].GetRotation().Inverse()).RotateVector(FVector(0,0,1));
    }

    // Everything one frame of the knocked body needs. Positions in cm for a 91 cm pelvis.
    struct FShape
    {
        FVector Pelvis=FVector(3,-4,44);
        FRotator Hips=FRotator::ZeroRotator;     // Pitch forward, Yaw, Roll towards the left
        double Bow=0, Twist=0, Lean=0;            // Spine, degrees
        double HeadPitch=0, HeadYaw=0;            // Positive pitch lifts the face
        bool bKneel[2]={true,true};               // Knee on the floor, foot behind; otherwise the foot is planted
        FVector Knee[2]={FVector(15,14,7),FVector(-13,10,7)};
        FVector Foot[2]={FVector(19,-28,11),FVector(-20,-30,11)};
        FVector Hand[2]={FVector(26,40,6),FVector(-24,36,6)};
        FVector Pole[2]={FVector(1,-.4,.2),FVector(-1,-.4,.2)};
        FVector Fingers[2]={FVector(.25,1,0),FVector(-.25,1,0)};
        FVector Thumb[2]={FVector(-1,0,0),FVector(1,0,0)};
        double Curl[2]={.1,.1};
    };

    // Legs and spine. Hands are placed separately because their targets read the posed body.
    inline void Body(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const TArray<FTransform>& Bind,const FBones& B,
        const FShape& S,double Scale)
    {
        for (int32 I=0;I<Pose.Num();++I) Pose[I]=Bind[I];
        const FQuat Hips=FQuat(FVector::UpVector,FMath::DegreesToRadians(S.Hips.Yaw))*
            FQuat(FVector::RightVector,FMath::DegreesToRadians(S.Hips.Roll))*
            FQuat(FVector::ForwardVector,FMath::DegreesToRadians(-S.Hips.Pitch));
        TransformBranch(Pose,Ref,B.Pelvis,Hips.GetNormalized(),S.Pelvis*Scale);
        Spread(Pose,Ref,B,S.Bow,S.Twist,S.Lean);
        // Look back up along the bowed spine.
        const FQuat Look=FQuat(FVector::UpVector,FMath::DegreesToRadians(S.HeadYaw))*FQuat(FVector::ForwardVector,FMath::DegreesToRadians(S.HeadPitch));
        TransformBranch(Pose,Ref,B.Neck,FQuat::Slerp(FQuat::Identity,Look,.55),Pose[B.Neck].GetLocation());
        TransformBranch(Pose,Ref,B.Head,FQuat::Slerp(FQuat::Identity,Look,.45),Pose[B.Head].GetLocation());
        // Raise or lower the whole body until the kneeling thighs reach the floor.
        double Lift=0; int32 Count=0;
        for (int32 L=0;L<2;++L)
        {
            if (!S.bKneel[L]) continue;
            const double Thigh=(Bind[B.Calf[L]].GetLocation()-Bind[B.Thigh[L]].GetLocation()).Size();
            const FVector Hip=Pose[B.Thigh[L]].GetLocation(), Knee=S.Knee[L]*Scale;
            const double Flat=FMath::Min(FVector::Dist2D(Hip,Knee),Thigh*.94);
            Lift+=Knee.Z+FMath::Sqrt(Thigh*Thigh-Flat*Flat)-Hip.Z;
            ++Count;
        }
        if (Count) TransformBranch(Pose,Ref,B.Pelvis,FQuat::Identity,Pose[B.Pelvis].GetLocation()+FVector(0,0,Lift/Count));
        for (int32 L=0;L<2;++L)
        {
            const FVector Hip=Pose[B.Thigh[L]].GetLocation();
            const FVector BindToe=Bind[B.Ball[L]].GetLocation()-Bind[B.Foot[L]].GetLocation();
            if (S.bKneel[L])
            {
                // Keep the knee on the floor: slide it along the thigh's reach instead of lifting it.
                const double Thigh=(Bind[B.Calf[L]].GetLocation()-Bind[B.Thigh[L]].GetLocation()).Size();
                FVector Knee=S.Knee[L]*Scale;
                const FVector Flat=FVector(Knee.X-Hip.X,Knee.Y-Hip.Y,0);
                const double Height=Hip.Z-Knee.Z;
                const double Reachable=FMath::Sqrt(FMath::Max(1.,Thigh*Thigh-Height*Height));
                Knee=Hip+Flat.GetSafeNormal(UE_SMALL_NUMBER,FVector(0,1,0))*FMath::Min(Reachable,Thigh*.94)-FVector(0,0,Height);
                Aim(Pose,Ref,B.Thigh[L],B.Calf[L],B.Foot[L],Knee,S.Foot[L]*Scale);
                // The instep lies on the floor, toes behind.
                const FVector Shin=(Pose[B.Foot[L]].GetLocation()-Pose[B.Calf[L]].GetLocation()).GetSafeNormal();
                Orient(Pose,Ref,Bind,B.Foot[L],BindToe,FVector(0,0,1),FVector(Shin.X,Shin.Y,-.45).GetSafeNormal(),FVector(0,.15,-1));
            }
            else
            {
                FBendMemory_Down Memory;
                Reach(Pose,Ref,Legs[L],S.Foot[L]*Scale,FVector(0,1,.35)+(S.Knee[L]-S.Pelvis).GetSafeNormal(),1.f,0.,0.,Memory,0.);
                const FVector Toes(L==0 ? .2 : -.2,1.,0.);
                Orient(Pose,Ref,Bind,B.Foot[L],BindToe,FVector(0,0,1),Toes.GetSafeNormal(),FVector(0,0,1));
            }
        }
    }

    inline void Hands(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const TArray<FTransform>& Bind,const FBones& B,
        const FShape& S,double Scale,const double* Weights=nullptr)
    {
        for (int32 I=0;I<2;++I)
        {
            const double W=Weights ? Weights[I] : 1.;
            if (W<=0.) continue;
            const FVector Before=Pose[B.Hand[I]].GetLocation();
            FBendMemory_Down Memory;
            Reach(Pose,Ref,Arms[I],FMath::Lerp(Before,S.Hand[I]*Scale,W),S.Pole[I],float(W),0.,0.,Memory,0.,true);
            const FVector BindFingers=Bind[B.Middle[I]].GetLocation()-Bind[B.Hand[I]].GetLocation();
            const FVector BindThumb=Bind[B.Thumb[I]].GetLocation()-Bind[B.Hand[I]].GetLocation();
            Orient(Pose,Ref,Bind,B.Hand[I],BindFingers,BindThumb,S.Fingers[I],S.Thumb[I],W);
            // Close the fingers about the palm's own side axis.
            const double Curl=S.Curl[I]*W;
            if (Curl>.01)
            {
                const FVector Across=(Pose[B.Pinky[I]].GetLocation()-Pose[B.Index[I]].GetLocation()).GetSafeNormal();
                const FVector Along=(Pose[B.Middle[I]].GetLocation()-Pose[B.Hand[I]].GetLocation()).GetSafeNormal();
                // The palm faces away from the back of the hand; fold the fingers towards it.
                const FVector Palm=FVector::CrossProduct(Along,Across)*(I==0 ? -1. : 1.);
                const FVector Axis=FVector::CrossProduct(Along,Palm).GetSafeNormal();
                for (int32 Finger:B.Curl[I])
                    TransformBranch(Pose,Ref,Finger,FQuat(Axis,FMath::DegreesToRadians(52.*Curl)),Pose[Finger].GetLocation());
            }
        }
    }

    // Local-space blend from A to Pose, written into Pose. Bone lengths stay those of the body.
    inline void Blend(TArrayView<FTransform> Pose,TArrayView<const FTransform> From,const FReferenceSkeleton& Ref,double Alpha)
    {
        if (From.Num()!=Pose.Num() || Alpha>=1.) return;
        Alpha=FMath::Clamp(Alpha,0.,1.);
        TArray<FTransform,TInlineAllocator<160>> Local;
        Local.SetNum(Pose.Num());
        for (int32 I=0;I<Pose.Num();++I)
        {
            const int32 Parent=Ref.GetParentIndex(I);
            const FTransform A=Parent==INDEX_NONE ? From[I] : From[I].GetRelativeTransform(From[Parent]);
            const FTransform B=Parent==INDEX_NONE ? Pose[I] : Pose[I].GetRelativeTransform(Pose[Parent]);
            Local[I].Blend(A,B,float(Alpha));
        }
        for (int32 I=0;I<Pose.Num();++I)
        {
            const int32 Parent=Ref.GetParentIndex(I);
            Pose[I]=Parent==INDEX_NONE ? Local[I] : Local[I]*Pose[Parent];
            Pose[I].NormalizeRotation();
        }
    }

    inline void Turn(TArrayView<FTransform> Pose,double Degrees)
    {
        if (Degrees==0.) return;
        const FQuat Q(FVector::UpVector,FMath::DegreesToRadians(Degrees));
        for (FTransform& Bone:Pose)
        {
            Bone.SetLocation(Q.RotateVector(Bone.GetLocation()));
            Bone.SetRotation((Q*Bone.GetRotation()).GetNormalized());
        }
    }

    // ---- Key data --------------------------------------------------------------------------

    // Knocked at rest: on both knees, sitting back on the left heel, the left hand braced in front
    // and the right hand pressed to the right side of the belly.
    inline FShape Rest()
    {
        FShape S;
        S.Pelvis=FVector(4,-6,40);
        S.Hips=FRotator(24,-6,7);
        S.Bow=30; S.Twist=-8; S.Lean=4;
        S.HeadPitch=34; S.HeadYaw=4;
        S.Knee[0]=FVector(16,16,6); S.Foot[0]=FVector(14,-26,10);
        S.Knee[1]=FVector(-15,13,6); S.Foot[1]=FVector(-17,-29,10);
        S.Hand[0]=FVector(25,42,6);
        S.Fingers[0]=FVector(.3,1,-.05); S.Thumb[0]=FVector(-1,.2,0);
        S.Pole[0]=FVector(1,-.5,.3);
        // The right hand is solved against the belly in Wound().
        S.Fingers[1]=FVector(1,.2,-.1); S.Thumb[1]=FVector(0,.2,1);
        S.Pole[1]=FVector(-1,-.4,-.6);
        S.Curl[0]=.12; S.Curl[1]=.35;
        return S;
    }

    // Hands-and-knees crawl, one stride (55 cm) per cycle, diagonal pairs.
    constexpr double Stride=55., Duty=.65;
    inline FShape Crawl()
    {
        FShape S=Rest();
        S.Pelvis=FVector(0,-8,50);
        S.Hips=FRotator(46,0,2);
        S.Bow=30; S.Twist=0; S.Lean=0;
        S.HeadPitch=52; S.HeadYaw=0;
        S.Knee[0]=FVector(14,-2,6); S.Foot[0]=FVector(15,-42,12);
        S.Knee[1]=FVector(-14,-2,6); S.Foot[1]=FVector(-15,-42,12);
        S.Hand[0]=FVector(21,40,6); S.Hand[1]=FVector(-21,40,6);
        S.Fingers[1]=FVector(-.3,1,-.05); S.Thumb[1]=FVector(1,.2,0);
        S.Pole[1]=FVector(-1,-.5,.3);
        S.Curl[1]=.12;
        return S;
    }

    inline FShape Mix(const FShape& A,const FShape& B,double T)
    {
        FShape S=A;
        S.Pelvis=FMath::Lerp(A.Pelvis,B.Pelvis,T);
        S.Hips=FRotator(FMath::Lerp(A.Hips.Pitch,B.Hips.Pitch,T),FMath::Lerp(A.Hips.Yaw,B.Hips.Yaw,T),FMath::Lerp(A.Hips.Roll,B.Hips.Roll,T));
        S.Bow=FMath::Lerp(A.Bow,B.Bow,T); S.Twist=FMath::Lerp(A.Twist,B.Twist,T); S.Lean=FMath::Lerp(A.Lean,B.Lean,T);
        S.HeadPitch=FMath::Lerp(A.HeadPitch,B.HeadPitch,T); S.HeadYaw=FMath::Lerp(A.HeadYaw,B.HeadYaw,T);
        for (int32 I=0;I<2;++I)
        {
            S.Knee[I]=FMath::Lerp(A.Knee[I],B.Knee[I],T); S.Foot[I]=FMath::Lerp(A.Foot[I],B.Foot[I],T);
            S.Hand[I]=FMath::Lerp(A.Hand[I],B.Hand[I],T); S.Pole[I]=FMath::Lerp(A.Pole[I],B.Pole[I],T);
            S.Fingers[I]=FMath::Lerp(A.Fingers[I],B.Fingers[I],T); S.Thumb[I]=FMath::Lerp(A.Thumb[I],B.Thumb[I],T);
            S.Curl[I]=FMath::Lerp(A.Curl[I],B.Curl[I],T);
        }
        return S;
    }

    // Planted limb offset along the travel for a phase. Stance drags back, swing lifts and reaches.
    inline FVector Step(double Phase,const FVector& Travel,double Lift)
    {
        const double Range=Duty*Stride;
        Phase=FMath::Frac(Phase);
        if (Phase<Duty)
            return Travel*(.5-Phase/Duty)*Range;
        const double U=(Phase-Duty)/(1.-Duty);
        return Travel*(FMath::SmoothStep(0.,1.,U)-.5)*Range+FVector(0,0,Lift*FMath::Sin(PI*U));
    }

    // Kneeling on the left knee with the right foot planted: the first beat of standing up and
    // the reviver's posture.
    inline FShape KneelUp()
    {
        FShape S;
        S.Pelvis=FVector(0,-10,52);
        S.Hips=FRotator(10,0,0);
        S.Bow=16; S.HeadPitch=10;
        S.bKneel[0]=true; S.Knee[0]=FVector(12,4,6); S.Foot[0]=FVector(12,-38,10);
        S.bKneel[1]=false; S.Knee[1]=FVector(-14,40,52); S.Foot[1]=FVector(-14,34,9);
        // Both hands push on the raised right knee.
        S.Hand[0]=FVector(-3,30,47); S.Hand[1]=FVector(-15,36,52);
        S.Fingers[0]=FVector(-.6,1,-.5); S.Thumb[0]=FVector(-.3,0,1);
        S.Fingers[1]=FVector(.2,1,-.6); S.Thumb[1]=FVector(.4,0,1);
        S.Pole[0]=FVector(1,-.6,-.4); S.Pole[1]=FVector(-1,-.6,-.4);
        S.Curl[0]=S.Curl[1]=.25;
        return S;
    }

    // Self-injection with the right hand over 4 s. Offsets from the right thigh's outer face.
    struct FJab { float At; FVector Hand; FVector Fingers; FVector Thumb; float Curl, Bow, Head, Shiver; };
    const FJab Jab[]={
        {.00f,{-14, 10,  0},{ 1, .2, 0},{0,0,1}, .4f, 0, 0,0},   // From the wound to the hip pocket
        {.10f,{-10, -4,  6},{ 0, 1,-.4},{1,0,0}, .9f, 4,-10,0},  // Draws the syringe
        {.20f,{ -4, 26, 34},{ 1, .1, 0},{0,0,1},1.f, 2,-22,0},   // Shows it in front, thumb on the plunger
        {.29f,{-16,  6, 26},{ .4,1,0},{0,0,1},1.f, 6,-30,0},     // Winds up beside the thigh
        {.33f,{-10,  4,  2},{ .3,1,0},{0,0,1},1.f,12,-38,1},     // Stab into the outer thigh
        {.40f,{ -9,  4,  0},{ .3,1,0},{0,0,1},1.f,16,-40,1},     // Shudder as it goes in
        {.72f,{ -9,  4, -1},{ .3,1,0},{0,0,1},1.f,12,-26,0},     // Plunger pressed home
        {.80f,{-14,  6, 18},{ .3,1,0},{0,0,1},1.f, 6,-10,0},     // Pulls it out
        {.88f,{-38, 20, 16},{-.2,1,0},{0,0,1},.2f, 2, 6,0},      // Tosses it aside
        {.96f,{-11, 30,-17},{-.3,1,0},{1,.2,0},.1f, 0, 0,0},     // Hand back to the floor
        {1.f, {-11, 30,-17},{-.3,1,0},{1,.2,0},.1f, 0, 0,0}};
    // Prop window: drawn at 0.10, gone after the toss.
    constexpr float JabDraw=.10f, JabToss=.88f;

    inline FJab SampleJab(float Phase)
    {
        Phase=FMath::Clamp(Phase,0.f,1.f);
        int32 A=0;
        while (A+2<int32(UE_ARRAY_COUNT(Jab)) && Jab[A+1].At<=Phase) ++A;
        const FJab& P=Jab[A]; const FJab& Q=Jab[A+1];
        const float T=FMath::SmoothStep(0.f,1.f,(Phase-P.At)/FMath::Max(.001f,Q.At-P.At));
        return {Phase,FMath::Lerp(P.Hand,Q.Hand,T),FMath::Lerp(P.Fingers,Q.Fingers,T),FMath::Lerp(P.Thumb,Q.Thumb,T),
            FMath::Lerp(P.Curl,Q.Curl,T),FMath::Lerp(P.Bow,Q.Bow,T),FMath::Lerp(P.Head,Q.Head,T),FMath::Lerp(P.Shiver,Q.Shiver,T)};
    }

    // Fall into the knock (0.6 s): buckle, knees land at 0.32 s, the hand plants at 0.42 s.
    constexpr double FallSeconds=.6;
    inline double FallBlend(double T) { return T>=.32 ? 1. : FMath::Pow(FMath::Max(0.,T)/.32,1.7); }
    inline double FallDip(double T) { return T<.30 ? 0. : -5.*FMath::Sin(PI*FMath::Clamp((T-.30)/.26,0.,1.)); }
    inline double FallBow(double T) { return 12.*FMath::Sin(PI*FMath::Clamp(T/.55,0.,1.)); }
    inline double FallHand(double T) { return 16.*(1.-FMath::SmoothStep(.28,.44,T)); }

    // Standing back up (0.75 s): to one knee by 0.4 s, then up into the live standing pose.
    constexpr double RiseSeconds=.75, RiseKneel=.4;
}
