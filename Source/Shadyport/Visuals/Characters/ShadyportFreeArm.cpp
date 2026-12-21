#include "ShadyportFreeArm.h"
#include "AnimationRuntime.h"
#include "../../Tests/ShadyportArmReference.inl"

namespace
{
    double EaseArm(double X) { return FMath::SmoothStep(0.,1.,X); }
    double EdgeWeight(double T)
    {
        if (T>.86) return 1.-EdgeWeight(1.-T);
        return (T<.14 ? T*T/.28 : T-.07)/.86;
    }
    // poses.js pumpKeys, in metres and radians, in the preview's XYZ frame.
    constexpr double Keys[12][8]={

 {-.58,.320,1.30,.225,-.12,.50,-.11,.48},
 {-.28,.302,1.46,.163,-.02,.37,-.10,.59},
 { .01,.265,1.83,.123, .16,.23,-.03,.72},
 { .19,.245,2.24,.088, .24,.13, .07,.81},
 { .22,.239,2.25,.082, .22,.14, .12,.89},
 { .09,.247,1.91,.146, .14,.23, .06,.77},
 {-.115,.260,1.46,.210, .02,.37,-.01,.61},
 {-.425,.284,1.085,.259,-.10,.48,-.08,.49},
 {-.83,.304, .87,.288,-.21,.56,-.12,.40},
 {-1.12,.315, .79,.299,-.26,.55,-.10,.38},
 {-1.02,.316, .94,.291,-.27,.55,-.07,.40},
 {-.82,.313,1.13,.263,-.22,.55,-.08,.46}
    };
    void PumpAt(double Phase,double Soft,double (&Out)[8])
    {
        const double T=FMath::Frac(Phase)*12.;
        const int32 I=int32(T);
        const double X=T-I,Y=1.-X;
        const double K[]={Y*Y*Y,4.-6.*X*X+3.*X*X*X,1.+3.*X+3.*X*X-3.*X*X*X,X*X*X};
        for (int32 J=0;J<4;++J)
        {
            const int32 R=(I+J+11)%12;
            for (int32 C=0;C<8;++C)
            {
                const double V=Keys[R][C];
                const double Sprint=.76*V+.12*(Keys[(R+11)%12][C]+Keys[(R+1)%12][C]);
                Out[C]+=K[J]*FMath::Lerp(V,Sprint,EaseArm(Soft))/6.;
            }
        }
    }
}

void FShadyportFreeArm::Tick(int32 M,double Target,double Dt,double Stride)
{
    if (Target!=Goal)
    {
        Edges.Add(FEdge{0.,Target-Goal,!Edges.IsEmpty()});
        Goal=Target;
    }
    for (auto& E:Edges) E.Age+=Dt;
    while (!Edges.IsEmpty() && Edges[0].Age>=.215)
    {
        Base+=Edges[0].Delta;
        Edges.RemoveAt(0,1,EAllowShrinking::No);
    }
    double Raw=Base,Keep=1.;
    for (const auto& E:Edges)
    {
        Raw+=E.Delta*EdgeWeight(E.Age/.215);
        if (E.Rapid) Keep*=1.-EaseArm(E.Age/.065)*EaseArm((.215-E.Age)/.086);
    }
    Raw=FMath::Clamp(Raw,0.,1.);
    const double Alpha=1.-FMath::Exp(-27.*Dt);
    Damper=Keep<1. ? FMath::Lerp(Damper,Raw,Alpha) : Raw;
    Balance=Keep<1. ? FMath::Lerp(Balance,Damper,Alpha) : Raw;
    Focus=Raw+(Balance-Raw)*(1.-Keep);

    const bool Fast=M==Gesture11::Sprint, Running=Fast || M==Gesture11::Run, Walking=M==Gesture11::Walk;
    const double Period=Fast ? .51 : .6;
    const double Cycle=Running ? Period : Walking ? 1.28 : M==Gesture11::Idle ? 1.4 :
        M==Gesture11::Back ? 1.32 : M==Gesture11::Left || M==Gesture11::Right ? 1.12 : 2.;
    // Normalized phase survives a mode change, including the outgoing stride.
    Phase=Stride>=0. ? FMath::Frac(Stride) : FMath::Frac(Phase+Dt/Cycle);
    Clock=FMath::Frac(Clock+Dt/Period);
    auto Sync=[&](double Previous,double Duration,bool Active,double Drive)
    {
        const double Predicted=FMath::Frac(Previous+Dt/Duration);
        if (!Active) return Predicted;
        const double Exact=Phase;
        if (Drive<=0.) return Exact;
        const double Error=FMath::Frac(Exact-Predicted+1.5)-.5;
        return FMath::Frac(Predicted+FMath::Clamp(Error,-Dt*.93,Dt*.93)+1.);
    };
    RunPhase=Sync(RunPhase,Period,Running,Run);
    WalkPhase=Sync(WalkPhase,1.28,Walking,Walk);
    Soft=FMath::Clamp(Soft+(Fast ? Dt : -Dt)/.14,0.,1.);
    Run=FMath::Clamp(Run+(Running ? Dt : -Dt)/.265,0.,1.);
    Walk=FMath::Clamp(Walk+(Walking ? Dt : -Dt)/.265,0.,1.);
    Flow=FMath::Lerp(Flow,M==Gesture11::Idle || M==Gesture11::Crouch ? 0. : 1.,1.-FMath::Exp(-15.*Dt));
}

namespace
{
    using V=FVector;
    using Q=FQuat;
    V Preview(V P) { return V(P.X,P.Z,P.Y)*.01; }
    Q UnrealDelta(Q D) { return Q(-D.X,-D.Z,-D.Y,D.W); }
    Q Frame(V A,V B) { return FRotationMatrix::MakeFromXY(A,B).ToQuat(); }
    V Link(double Pitch,double Dx,double Length)
    {
        const double X=FMath::Clamp(Dx/Length,-.9,.9),R=FMath::Sqrt(1.-X*X);
        return V(X,-R*FMath::Cos(Pitch),R*FMath::Sin(Pitch));
    }
}

void FShadyportFreeArm::Cache(const FReferenceSkeleton& Ref,int32 Clav)
{
    CachedRef=&Ref;
    Chain.Reset();
    const auto& Local=Ref.GetRefBonePose();
    BindPose.SetNum(Local.Num());
    TargetPose.SetNum(Local.Num());
    for (int32 I=0;I<Local.Num();++I)
    {
        const int32 Parent=Ref.GetParentIndex(I);
        BindPose[I]=Parent==INDEX_NONE ? Local[I] : Local[I]*BindPose[Parent];
        if (I!=Clav && !Ref.BoneIsChildOf(I,Clav)) continue;
        const FString Name=Ref.GetBoneName(I).ToString();
        FJoint Joint{I,Name.Contains(TEXT("_twist_")),Name.StartsWith(TEXT("upperarm")),
            Name.Contains(TEXT("_01_")) ? 1./3. : 2./3.,0.,0.};
        // The GLB metacarpals are not animated channels in itens/poses.json.
        if (!Name.Contains(TEXT("metacarpal")) && (Name.StartsWith(TEXT("index")) || Name.StartsWith(TEXT("middle")) ||
            Name.StartsWith(TEXT("ring")) || Name.StartsWith(TEXT("pinky"))))
        {
            const bool First=Name.Contains(TEXT("01")),Second=Name.Contains(TEXT("02"));
            Joint.Curl=First ? .31 : Second ? .48 : .30;
            Joint.Closure=First ? .29 : Second ? .52 : .23;
        }
        Chain.Add(Joint);
    }
}

void FShadyportFreeArm::Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,double Weight)
{
#if !UE_BUILD_SHIPPING
    CheckArmReference(Pose,Ref);
#endif
    if (Weight<1.e-6) return;
    const int32 Hip=Ref.FindBoneIndex(TEXT("pelvis")),Belt=Ref.FindBoneIndex(TEXT("spine_02"));
    const int32 Clav=Ref.FindBoneIndex(TEXT("clavicle_l")),Arm=Ref.FindBoneIndex(TEXT("upperarm_l"));
    const int32 Fore=Ref.FindBoneIndex(TEXT("lowerarm_l")),Hand=Ref.FindBoneIndex(TEXT("hand_l"));
    const int32 Middle=Ref.FindBoneIndex(TEXT("middle_01_l")),Index=Ref.FindBoneIndex(TEXT("index_01_l"));
    const int32 Pinky=Ref.FindBoneIndex(TEXT("pinky_01_l"));
    for (int32 I:{Hip,Belt,Clav,Arm,Fore,Hand,Middle,Index,Pinky}) if (!Pose.IsValidIndex(I)) return;
    if (CachedRef!=&Ref || BindPose.Num()!=Ref.GetNum()) Cache(Ref,Clav);
    auto Bind=[&](int32 I)->const FTransform& { return BindPose[I]; };
    auto Rest=[&](int32 I,int32 J){ return Preview(Bind(J).GetLocation()-Bind(I).GetLocation()); };
    const V Upper=Rest(Arm,Fore),Lower=Rest(Fore,Hand),Along=Rest(Hand,Middle);
    const V Normal=(Along^Rest(Pinky,Index)).GetSafeNormal(),Collar=Rest(Clav,Arm);
    const V Center=Preview(Pose[Hip].GetLocation()),Anchor=Preview(Pose[Clav].GetLocation())-Center;
    const double Beat=Flow*FMath::Sin(2.*UE_PI*Clock),G=2.*UE_PI*(WalkPhase-.52);
    const double R=EaseArm(Run),W=EaseArm(Walk),Swing=R+W;
    double P[8]={};
    PumpAt(RunPhase+.032,Soft,P);
    const double Turn=P[4],Roll=P[5],Grip=P[7];
    const double Dy=.433+.005*Turn-Anchor.Y,Dz=.098+.18*Turn-Anchor.Z;
    const V FastClav(FMath::Sqrt(FMath::Max(.001,Collar.SizeSquared()-Dy*Dy-Dz*Dz)),Dy,Dz);
    const V SlowClav(1,-.30,.035+.13*FMath::Cos(G+.25));
    // At rest the collar keeps its bind angle on the chest, as with empty hands: the shoulder neither
    // drops nor rolls forward because the other hand carries a weapon.
    const int32 Chest=Ref.FindBoneIndex(TEXT("spine_05"));
    const FQuat ChestTurn=Pose.IsValidIndex(Chest) ? Pose[Chest].GetRotation()*
        FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Chest).GetRotation().Inverse() : FQuat::Identity;
    const V IdleClav=Preview(ChestTurn.RotateVector(Bind(Arm).GetLocation()-Bind(Clav).GetLocation())).GetSafeNormal()+
        V(0,.023*Beat,.01*Beat);
    const V Direction=(IdleClav.GetSafeNormal()*(1.-Swing)+FastClav.GetSafeNormal()*R+SlowClav.GetSafeNormal()*W).GetSafeNormal();
    const Q CollarQ=Q::FindBetweenNormals(Collar.GetSafeNormal(),Direction);
    const V Shoulder=Center+Anchor+Direction*Collar.Size();
    // At rest the free arm hangs almost straight beside the thigh, the elbow only just behind the shoulder.
    const V Wrist=Center+V(.205+.004*Beat,-.085+.012*Flow+.007*Beat,.055+.008*Flow+.005*Beat);
    const V Axis=(Wrist-Shoulder).GetSafeNormal();
    const double A=Upper.Size(),B=Lower.Size(),D=(Wrist-Shoulder).Size();
    if (D<UE_SMALL_NUMBER || A<UE_SMALL_NUMBER || B<UE_SMALL_NUMBER) return;
    const double H=(A*A-B*B+D*D)/(2.*D);
    const V Pole=V::VectorPlaneProject(V(.50,-.28,-1),Axis).GetSafeNormal();
    const V Elbow=Shoulder+Axis*H+Pole*FMath::Sqrt(FMath::Max(0.,A*A-H*H));
    const V Sleeve=Wrist-Elbow;
    const Q UpperBase=Frame(Upper,Lower).Inverse(),ForeBase=Frame(Lower,Normal).Inverse(),PalmBase=Frame(Along,Normal).Inverse();
    struct FLimbPose { Q Rot[3]; };
    auto Limb=[&](V U,V F,V Palm,V Tip,double Twist=0.) -> FLimbPose
    {
        return {{Frame(U,F)*UpperBase,Frame(F,Palm)*ForeBase,Q(Tip.GetSafeNormal(),Twist)*Frame(Tip,Palm)*PalmBase}};
    };
    FLimbPose Result=Limb(Elbow-Shoulder,Sleeve,V(-.12,-1,0),FMath::Lerp(Sleeve.GetSafeNormal(),V(-.75,-.30,.53),.33));
    if (Swing>0.)
    {
        const double Lateral=Shoulder.X-Center.X,Reference=.167+.020*FMath::Cos(2.*UE_PI*(RunPhase-.24));
        const V FastArm=Link(P[0],P[1]-.65*Lateral-.35*Reference,A),FastFore=Link(P[2],P[3]-P[1],B);
        const V Palm(-FMath::Cos(Roll),-FMath::Sin(Roll),0);
        const V Tip=Q((FastFore^Palm).GetSafeNormal(),P[6]).RotateVector(FastFore);
        const auto Fast=Limb(FastArm,FastFore,Palm,Tip,(Roll-.31)*.39);
        auto Vector=[](double T,double X){ return V(X,-FMath::Cos(T),FMath::Sin(T)).GetSafeNormal(); };
        const V SlowFore=Vector(.26+.32*FMath::Cos(G-.22),-.047);
        const auto Slow=Limb(Vector(-.24+.32*FMath::Cos(G),.246),SlowFore,V(-1,-.08,.04),SlowFore+V(-.055,-.065,.01));
        for (int32 I=0;I<3;++I)
            Result.Rot[I]=Q::Slerp(Result.Rot[I],Q::Slerp(Slow.Rot[I],Fast.Rot[I],R/Swing),Swing);
    }

    // Build the full target first. Blend component rotations, never an already blended parent.
    const auto& Local=Ref.GetRefBonePose();
    for (const FJoint& Joint:Chain)
    {
        const int32 I=Joint.Index;
        if (!Pose.IsValidIndex(I)) continue;
        const int32 Parent=Ref.GetParentIndex(I);
        Q& Dest=TargetPose[I];
        if (I==Clav || I==Arm || I==Fore || I==Hand)
        {
            const Q Delta=I==Clav ? CollarQ : Result.Rot[I==Arm ? 0 : I==Fore ? 1 : 2];
            Dest=UnrealDelta(Delta)*Bind(I).GetRotation();
        }
        else
        {
            Dest=TargetPose[Parent]*Local[I].GetRotation();
            if (Joint.Twist)
            {
                const bool Top=Joint.Upper;
                const double Part=Joint.Portion;
                const Q Delta=Result.Rot[Top ? 0 : 1];
                const V TwistAxis=Delta.RotateVector(Top ? Upper : Lower).GetSafeNormal();
                const double Angle=Top ? Turn*R*.43*(1.-Part) : -R*(Roll-.30)*.57*Part;
                Dest=UnrealDelta(Q(TwistAxis,Angle)*Delta)*Bind(I).GetRotation();
            }
            else if (R>0. && Joint.Curl>0.)
            {
                const double Curl=Joint.Curl+Joint.Closure*Grip;
                const Q RestQ=Bind(I).GetRotation();
                Dest=Dest*RestQ.Inverse()*UnrealDelta(Q((Along^Normal).GetSafeNormal(),Curl*R))*RestQ;
            }
        }
        if (I!=Clav) Pose[I].SetLocation(Pose[Parent].TransformPosition(Local[I].GetLocation()));
        Pose[I].SetRotation(Q::Slerp(Pose[I].GetRotation(),Dest,Weight));
    }
}
