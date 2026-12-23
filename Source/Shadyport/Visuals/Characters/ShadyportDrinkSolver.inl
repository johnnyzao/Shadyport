// ADREX and ORVEX, opened with the teeth by the free hand while the other keeps the weapon.
// Only mathematics: output/preview_base/studies/drink_game_22_23 compiles this file outside the engine and
// compares it with the approved study. Component space in cm: +X the runner's left, +Y ahead, +Z up.
// Everything is solved for the left hand. With the weapon in the left hand the pose is flipped before and after.
namespace ShadyportDrinkMotion
{
    // Seconds of the 2.5 s use: vial in the hand, cap at the teeth, cap free, rim on the lip, last drop, vial away.
    constexpr double Use=2.5, Grab=.32, Bite=.82, Off=1.02, Lips=1.44, Drained=1.82, Away=2.3, Spit=1.2;
    // Vial: 9 cm tall, origin at the base, Z towards the cap.
    constexpr double Rim=8.6, Neck=.88, CapTop=9.;

    struct FBody
    {
        // Lower lip in the frame of the head bone.
        FVector Lip;
        // Half width and depth of the clothed thigh with the hand beside it.
        double Wide, Deep;
        double Yaw, Roll, Out, BiteRoll, BiteOut;
        FVector HoldAt;
        FQuat HoldTurn;
        FQuat Fist[15];
    };
    #include "ShadyportDrinkBodies.inl"

    struct FPlace { FVector P=FVector(0,0,0); FQuat Q=FQuat(0,0,0,1); };
    struct FHeld
    {
        FPlace Vial, Cap;
        bool bVial=false, bCap=false;
        double Level=1.;
    };
    struct FPose { TArray<FVector> P; TArray<FQuat> Q; };

    inline double Clamp01(double X) { return X<0. ? 0. : X>1. ? 1. : X; }
    inline double Limit(double X,double A,double B) { return X<A ? A : X>B ? B : X; }
    inline double Ease(double A,double B,double X) { X=Clamp01((X-A)/(B-A)); return X*X*X*(X*(6.*X-15.)+10.); }
    inline double Bump(double A,double B,double C,double D,double X) { return Ease(A,B,X)*(1.-Ease(C,D,X)); }
    constexpr double Rad=3.14159265358979323846/180., Deg=180./3.14159265358979323846;
    inline double Dot(const FVector& A,const FVector& B) { return A.X*B.X+A.Y*B.Y+A.Z*B.Z; }
    inline FVector Cross(const FVector& A,const FVector& B) { return FVector(A.Y*B.Z-A.Z*B.Y,A.Z*B.X-A.X*B.Z,A.X*B.Y-A.Y*B.X); }
    inline double Length(const FVector& A) { return std::sqrt(Dot(A,A)); }
    inline FVector Unit(const FVector& A) { const double L=Length(A); return L>0. ? A*(1./L) : A; }
    inline FVector Across(const FVector& A,const FVector& Axis) { return A-Axis*Dot(A,Axis); }
    inline FVector Rotate(const FQuat& Q,const FVector& V)
    {
        const FVector U(Q.X,Q.Y,Q.Z), T=Cross(U,V)*2.;
        return V+T*Q.W+Cross(U,T);
    }
    inline FQuat Back(const FQuat& Q) { return FQuat(-Q.X,-Q.Y,-Q.Z,Q.W); }
    inline FQuat Normal(const FQuat& Q)
    {
        const double L=std::sqrt(Q.X*Q.X+Q.Y*Q.Y+Q.Z*Q.Z+Q.W*Q.W), S=L>0. ? 1./L : 1.;
        return FQuat(Q.X*S,Q.Y*S,Q.Z*S,Q.W*S);
    }
    inline FQuat Axis(double X,double Y,double Z,double Degrees)
    {
        const double H=Degrees*Rad*.5, S=std::sin(H);
        return FQuat(X*S,Y*S,Z*S,std::cos(H));
    }
    inline FQuat Mix(const FQuat& A,FQuat B,double T)
    {
        double D=A.X*B.X+A.Y*B.Y+A.Z*B.Z+A.W*B.W;
        if (D<0.) { D=-D; B=FQuat(-B.X,-B.Y,-B.Z,-B.W); }
        double U=1.-T, V=T;
        if (D<.9995)
        {
            const double O=std::acos(D), S=std::sin(O);
            U=std::sin((1.-T)*O)/S;
            V=std::sin(T*O)/S;
        }
        return Normal(FQuat(A.X*U+B.X*V,A.Y*U+B.Y*V,A.Z*U+B.Z*V,A.W*U+B.W*V));
    }
    inline FPlace Times(const FPlace& A,const FPlace& B) { FPlace O; O.P=A.P+Rotate(A.Q,B.P); O.Q=Normal(A.Q*B.Q); return O; }
    inline FPlace Undo(const FPlace& A) { FPlace O; O.Q=Back(A.Q); O.P=Rotate(O.Q,A.P*-1.); return O; }
    // Turn whose axes are the three given ones.
    inline FQuat Frame(const FVector& X,const FVector& Y,const FVector& Z)
    {
        const double M[3][3]={{X.X,Y.X,Z.X},{X.Y,Y.Y,Z.Y},{X.Z,Y.Z,Z.Z}}, Trace=M[0][0]+M[1][1]+M[2][2];
        if (Trace>0.)
        {
            const double S=std::sqrt(Trace+1.)*2.;
            return Normal(FQuat((M[2][1]-M[1][2])/S,(M[0][2]-M[2][0])/S,(M[1][0]-M[0][1])/S,S*.25));
        }
        const int32 I=M[0][0]>M[1][1] && M[0][0]>M[2][2] ? 0 : M[1][1]>M[2][2] ? 1 : 2, J=(I+1)%3, K=(I+2)%3;
        const double S=std::sqrt(1.+M[I][I]-M[J][J]-M[K][K])*2.;
        double Q[4]={0.,0.,0.,(M[K][J]-M[J][K])/S};
        Q[I]=S*.25;
        Q[J]=(M[J][I]+M[I][J])/S;
        Q[K]=(M[K][I]+M[I][K])/S;
        return Normal(FQuat(Q[0],Q[1],Q[2],Q[3]));
    }
    // Turn with Z along Up and X as close as possible to Side.
    inline FQuat Along(FVector Up,const FVector& Side)
    {
        Up=Unit(Up);
        FVector X=Across(Side,Up);
        if (Length(X)<1e-4) X=Across(FVector(.3,.9,.1),Up);
        X=Unit(X);
        return Frame(X,Cross(Up,X),Up);
    }

    // Fifth order, with continuous speed. A held key arrives and leaves with no speed.
    template<int32 Dim> inline void Hermite(const double* At,const bool* Hold,int32 Num,int32 I,const double (*V)[Dim],double T,double* Out)
    {
        const double H=At[I+1]-At[I], U=Clamp01((T-At[I])/H), U3=U*U*U, U4=U3*U, U5=U4*U;
        const auto Slope=[&](int32 K,int32 C)
        {
            if (Hold[K] || K==0 || K==Num-1) return 0.;
            const double A=At[K]-At[K-1], B=At[K+1]-At[K], D0=(V[K][C]-V[K-1][C])/A, D1=(V[K+1][C]-V[K][C])/B;
            if (D0*D1<=0.) return 0.;
            const double Size=std::fmin(std::fabs((D0*B+D1*A)/(A+B)),2.2*std::fmin(std::fabs(D0),std::fabs(D1)));
            return D0<0. ? -Size : Size;
        };
        for (int32 C=0;C<Dim;++C)
            Out[C]=(1.-10.*U3+15.*U4-6.*U5)*V[I][C]+(U-6.*U3+8.*U4-3.*U5)*H*Slope(I,C)+
                (10.*U3-15.*U4+6.*U5)*V[I+1][C]+(-4.*U3+7.*U4-3.*U5)*H*Slope(I+1,C);
    }
    inline int32 Segment(const double* At,int32 Num,double T)
    {
        int32 I=0;
        while (I<Num-2 && T>=At[I+1]) ++I;
        return I;
    }
    template<int32 Num> inline double Curve(const double (&Keys)[Num][2],double T)
    {
        if (T<=Keys[0][0]) return Keys[0][1];
        if (T>=Keys[Num-1][0]) return Keys[Num-1][1];
        double At[Num], V[Num][1], Out=0.;
        bool Hold[Num]={};
        for (int32 I=0;I<Num;++I) { At[I]=Keys[I][0]; V[I][0]=Keys[I][1]; }
        Hermite<1>(At,Hold,Num,Segment(At,Num,T),V,T,&Out);
        return Out;
    }

    // The skeleton as the solver reads it. Ref holds the reference pose in component space.
    struct FRig
    {
        TArray<int32> Parent, Partner;
        TArray<FQuat> Ref, Fix;
        int32 Pelvis=-1, Spine[5]={-1,-1,-1,-1,-1}, Neck[3]={-1,-1,-1}, Collar[2]={-1,-1}, Upper=-1, Other=-1, Lower=-1, Hand=-1,
            Thigh=-1, Calf=-1, Twist[2]={-1,-1}, Finger[15];
        double Straight=0.;
        bool bValid=false;

        FQuat Local(int32 Bone) const { return Parent[Bone]<0 ? Ref[Bone] : Back(Ref[Parent[Bone]])*Ref[Bone]; }
        // Parent, Partner and Ref are filled in. Find gives the index of a bone or a negative number.
        template<typename FFind> void Build(FFind&& Find)
        {
            const int32 Num=Parent.Num();
            Fix.SetNum(Num);
            for (int32 I=0;I<Num;++I) Fix[I]=Normal(Back(Flat(Ref[Partner[I]]))*Ref[I]);
            Pelvis=Find(TEXT("pelvis"));
            Spine[0]=Find(TEXT("spine_01")); Spine[1]=Find(TEXT("spine_02")); Spine[2]=Find(TEXT("spine_03"));
            Spine[3]=Find(TEXT("spine_04")); Spine[4]=Find(TEXT("spine_05"));
            Neck[0]=Find(TEXT("neck_01")); Neck[1]=Find(TEXT("neck_02")); Neck[2]=Find(TEXT("head"));
            Collar[0]=Find(TEXT("clavicle_l")); Collar[1]=Find(TEXT("clavicle_r"));
            Upper=Find(TEXT("upperarm_l")); Other=Find(TEXT("upperarm_r")); Lower=Find(TEXT("lowerarm_l")); Hand=Find(TEXT("hand_l"));
            Thigh=Find(TEXT("thigh_l")); Calf=Find(TEXT("calf_l"));
            Twist[0]=Find(TEXT("lowerarm_twist_01_l")); Twist[1]=Find(TEXT("lowerarm_twist_02_l"));
            bValid=Pelvis>=0 && Upper>=0 && Other>=0 && Lower>=0 && Hand>=0 && Thigh>=0 && Calf>=0 && Twist[0]>=0 && Twist[1]>=0 &&
                Collar[0]>=0 && Collar[1]>=0;
            for (int32 I:Spine) bValid=bValid && I>=0;
            for (int32 I:Neck) bValid=bValid && I>=0;
            for (int32 I=0;I<15;++I)
            {
                Finger[I]=Find(Fingers[I]);
                bValid=bValid && Finger[I]>=0;
            }
            if (!bValid) return;
            const FQuat Rest=Local(Hand);
            Straight=2.*std::atan2(Rest.X,Rest.W)*Deg;
        }
        static FQuat Flat(const FQuat& Q) { return FQuat(Q.X,-Q.Y,-Q.Z,Q.W); }
        // The same pose on the other side of the body. Twice gives the pose back.
        void Flip(FPose& S) const
        {
            const FPose From=S;
            for (int32 I=0;I<Parent.Num();++I)
            {
                const int32 J=Partner[I];
                S.Q[I]=Normal(Flat(From.Q[J])*Fix[I]);
                S.P[I]=FVector(-From.P[J].X,From.P[J].Y,From.P[J].Z);
            }
        }
        static FPlace Flip(const FPlace& A) { FPlace O; O.P=FVector(-A.P.X,A.P.Y,A.P.Z); O.Q=Flat(A.Q); return O; }
    };

    class FSolver
    {
    public:
        FSolver(const FRig& InRig,const FBody& InBody,FPose& InPose,double InT) : R(InRig),B(InBody),S(InPose),T(InT) {}

        FHeld Run()
        {
            const FPose Live=S;
            Bend();
            Turn(R.Collar[0],Axis(0,1,0,7.*Bump(Off+.02,Lips,Drained,Away-.08,T)));
            Arm(Live);
            // The fingers open a little on the way to the vial and close on it.
            const double Open=.9*Bump(.2,Grab-.06,Grab,Grab+.06,T), Close=Ease(Grab-.05,Grab+.05,T)*(1.-Ease(Away-.02,Away+.08,T));
            for (int32 I=0;I<15;++I)
            {
                const int32 Bone=R.Finger[I], Up=R.Parent[Bone];
                if (Open>0.) Set(Bone,S.Q[Up]*Mix(Back(S.Q[Up])*S.Q[Bone],Mix(R.Local(Bone),B.Fist[I],.3),Open),S.P[Bone]);
            }
            for (int32 I=0;I<15;++I)
            {
                const int32 Bone=R.Finger[I], Up=R.Parent[Bone];
                Set(Bone,S.Q[Up]*Mix(Back(S.Q[Up])*S.Q[Bone],B.Fist[I],Close),S.P[Bone]);
            }
            FHeld Out;
            Out.bVial=T>=Grab && T<Away;
            if (Out.bVial)
            {
                FPlace Palm;
                Palm.P=S.P[R.Hand];
                Palm.Q=S.Q[R.Hand];
                Out.Vial=Times(Palm,Hold());
            }
            Out.bCap=T>=Grab && T<Spit;
            if (Out.bCap) Out.Cap=T<Bite ? Out.Vial : AtTeeth(Bite);
            Out.Level=T<Lips ? 1. : 1.-Ease(.18,.86,(T-Lips)/(Drained-Lips));
            return Out;
        }

    protected:
        struct FAim
        {
            FVector G=FVector(0,0,0), E=FVector(0,0,1);
            // The wrist: a turn in component space, or relative to the forearm.
            FQuat Q=FQuat(0,0,0,1);
            bool bLocal=false;
        };
        struct FLimb { FVector Elbow, Wrist; FQuat Upper, Lower, Hand; double Pronation; };
        const FRig& R;
        const FBody& B;
        FPose& S;
        const double T;

        FQuat Basis(int32 Bone) const { return S.Q[Bone]*Back(R.Ref[Bone]); }
        FPlace Hold() const { FPlace O; O.P=B.HoldAt; O.Q=B.HoldTurn; return O; }
        // A bone and everything below it, with the bone taken to P.
        void Set(int32 Bone,const FQuat& Q,const FVector& P)
        {
            const FQuat D=Q*Back(S.Q[Bone]);
            const FVector From=S.P[Bone];
            TArray<bool,TInlineAllocator<160>> In;
            In.Init(false,R.Parent.Num());
            for (int32 I=Bone;I<R.Parent.Num();++I)
            {
                In[I]=I==Bone || (R.Parent[I]>=Bone && In[R.Parent[I]]);
                if (!In[I]) continue;
                S.P[I]=P+Rotate(D,S.P[I]-From);
                S.Q[I]=Normal(D*S.Q[I]);
            }
        }
        void Turn(int32 Bone,const FQuat& D) { Set(Bone,D*S.Q[Bone],S.P[Bone]); }

        // Spine, head and collars over the stride of the game.
        void Bend()
        {
            static constexpr double Lean[][2]={{0,0},{.7,-2},{.94,-3},{1.2,1},{1.5,1},{1.8,2},{2.3,0}};
            static constexpr double Yaw[][2]={{0,0},{.4,-7},{.76,-2},{.98,3},{1.18,4},{1.5,-2},{2.2,-4},{2.5,0}};
            static constexpr double Tuck[][2]={{0,0},{.8,4},{1.1,1},{1.6,0}};
            static constexpr double Look[][2]={{0,0},{.42,-8},{.76,-3},{.96,-7},{1.14,3},{1.5,8},{1.76,12},{2.1,-2},{2.5,0}};
            static constexpr double Face[][2]={{0,0},{.4,-6},{.78,-3},{.98,-6},{1.18,-18},{1.24,-17},{1.46,0},{2.2,-3},{2.5,0}};
            static constexpr double Share[5]={.12,.17,.23,.24,.24}, Nape[3]={.3,.45,1.};
            const double L=Curve(Lean,T), W=Curve(Yaw,T), K=Curve(Tuck,T), Own=Ease(0,.25,T)*(1.-Ease(Use-.3,Use,T));
            const int32 Head=R.Neck[2];
            const FQuat Natural=S.Q[Head], Stride=Basis(Head);
            for (int32 I=0;I<5;++I) Turn(R.Spine[I],Axis(0,0,1,W*Share[I])*Axis(1,0,0,L*Share[I]));
            // The head keeps the horizon, with a little of the stride left in it.
            const FQuat To=Axis(0,0,1,Curve(Face,T))*Axis(1,0,0,Curve(Look,T)-3.)*Mix(FQuat(0,0,0,1),Stride,.22);
            const FQuat Goal=Mix(Natural,To*R.Ref[Head],Own);
            for (int32 I=0;I<3;++I) Turn(R.Neck[I],Mix(FQuat(0,0,0,1),Goal*Back(S.Q[Head]),Nape[I]));
            for (int32 I=0;I<2;++I)
            {
                const double Side=I==0 ? 1. : -1.;
                Turn(R.Collar[I],Axis(0,0,1,Side*K*.8)*Axis(0,1,0,-Side*std::fmax(K,K*.4)*.7));
            }
        }

        FPlace Chest() const { FPlace O; O.Q=Mix(FQuat(0,0,0,1),Basis(R.Spine[4]),.8); O.P=(S.P[R.Upper]+S.P[R.Other])*.5; return O; }
        FPlace Mouth() const
        {
            const int32 Head=R.Neck[2];
            FPlace O;
            O.P=S.P[Head]+Rotate(S.Q[Head],B.Lip);
            O.Q=Basis(Head);
            return O;
        }
        // Two directions across the arm: down with the hand ahead (back with the hand low), and outwards.
        // Built from the outside, so a running torso never makes them collapse.
        void Sides(const FVector& Goal,FVector& Down,FVector& Out) const
        {
            const FVector Line=Unit(Goal-S.P[R.Upper]);
            Out=Unit(Across(Rotate(Chest().Q,FVector(1,-.25,0)),Line));
            Down=Cross(Line,Out);
        }
        FVector Pole(const FVector& Goal,double Degrees) const
        {
            FVector Down, Out;
            Sides(Goal,Down,Out);
            return Down*std::cos(Degrees*Rad)+Out*std::sin(Degrees*Rad);
        }
        double Swivel(const FVector& Goal,const FVector& E) const
        {
            FVector Down, Out;
            Sides(Goal,Down,Out);
            return std::atan2(Dot(E,Out),Dot(E,Down))*Deg;
        }
        // The lowest hands slide over the outside of the thigh. Sideways only, and only what is missing.
        FVector Clear(const FVector& G,bool& bMoved) const
        {
            const FVector Hip=S.P[R.Thigh], Bone=S.P[R.Calf]-Hip, Out=Unit(Rotate(Basis(R.Pelvis),FVector(1,0,0))), Ahead=Unit(Cross(Bone,Out));
            const FVector Tips=Unit(G-S.P[R.Lower])*9.;
            double Push=0.;
            for (const double Step:{0.,.5,1.})
            {
                const FVector X=G+Tips*Step;
                const double U=Dot(X-Hip,Bone)/Dot(Bone,Bone);
                const FVector V=X-(Hip+Bone*Limit(U,-.1,1.));
                const double Y=Dot(V,Ahead)/B.Deep, Miss=B.Wide*std::sqrt(std::fmax(0.,1.-Y*Y))-Dot(V,Out);
                if (std::fabs(Y)>=1.) continue;
                const double Soft=Miss<-1.5 ? 0. : Miss>1.5 ? Miss : (Miss+1.5)*(Miss+1.5)/6.;
                Push=std::fmax(Push,Soft*Ease(-.75,-.25,U)*(1.-Ease(1.,1.3,U)));
            }
            // It starts and ends on the arm the game gives.
            Push*=Ease(0.,.12,T)*(1.-Ease(Use-.08,Use,T));
            bMoved=Push>0.;
            return G+Out*Push;
        }

        FPlace Lift(const FVector& Mouthward,double RollBy,FQuat& Turned) const
        {
            Turned=Along(Mouthward,FVector(0,0,1));
            FPlace O;
            O.Q=Turned*Axis(0,0,1,RollBy);
            return O;
        }
        static FVector Heading(double YawBy,double Tilt)
        {
            const double Y=YawBy*Rad, U=Tilt*Rad;
            return FVector(-std::sin(Y)*std::cos(U),-std::cos(Y)*std::cos(U),-std::sin(U));
        }
        // The rim rests on the lower lip and the base goes up. The head carries it.
        FPlace AtLips(double At) const
        {
            const double Tilt=2.+26.*Bump(0,.55,.72,1,(At-Lips)/(Drained-Lips));
            const FVector A=Heading(B.Yaw,Tilt);
            FQuat Turned;
            FPlace O=Lift(A,B.Roll,Turned);
            const FVector Touch=FVector(0,.1,0)+Rotate(Turned,FVector(1,0,0))*(Neck-.05)+A*.12;
            O.P=Touch-Rotate(O.Q,FVector(0,0,Rim));
            return Times(Mouth(),O);
        }
        FPlace AtTeeth(double At) const
        {
            const FVector A=Heading(B.Yaw+6.,-4.);
            FQuat Turned;
            FPlace O=Lift(A,B.BiteRoll+(Ease(Bite+.03,Off-.02,At)-.5)*27.,Turned);
            O.P=FVector(0,-.35,.55)+A*.35-Rotate(O.Q,FVector(0,0,CapTop));
            return Times(Mouth(),O);
        }
        FAim Holding(const FPlace& Vial,double Out) const
        {
            const FPlace Palm=Times(Vial,Undo(Hold()));
            FAim K;
            K.G=Palm.P;
            K.Q=Palm.Q;
            K.E=Pole(K.G,Out);
            return K;
        }
        // A place around the hips: position, fingers, palm.
        FAim Belt(const FVector& At,FVector Along_,FVector Palm,double Out) const
        {
            const FQuat F=Mix(FQuat(0,0,0,1),Basis(R.Pelvis),.9);
            Along_=Unit(Along_);
            const FVector N=Unit(Across(FVector(-Palm.X,Palm.Y,Palm.Z),Along_))*-1.;
            FAim K;
            K.G=S.P[R.Pelvis]+Rotate(F,At);
            K.Q=F*Frame(Along_,N,Cross(Along_,N));
            K.E=Pole(K.G,Out);
            return K;
        }
        FAim Pulling() const
        {
            const FPlace C=Chest();
            FPlace V;
            V.Q=C.Q*Along(FVector(-.35,-.75,.3),FVector(0,0,1))*Axis(0,0,1,B.Roll);
            V.P=C.P+Rotate(C.Q,FVector(8,25,6))-Rotate(V.Q,FVector(0,0,5.5));
            return Holding(V,B.Out);
        }
        // The arm as the game left it, carried by the shoulder.
        FAim Natural(const FPose& Live) const
        {
            const FVector O=Live.P[R.Upper], G=Live.P[R.Hand], Line=Unit(G-O);
            FAim K;
            K.G=G+S.P[R.Upper]-O;
            K.E=Unit(Across(Live.P[R.Lower]-O,Line));
            K.Q=Back(Live.Q[R.Lower])*Live.Q[R.Hand];
            K.bLocal=true;
            return K;
        }

        // Two bones and a wrist within its range: pronation, then flexion (Z) and deviation (Y).
        FLimb Solve(const FVector& Goal,FVector E,const FQuat& Wrist,bool bLocal) const
        {
            const FVector O=S.P[R.Upper];
            const double A=Length(S.P[R.Lower]-O), F=Length(S.P[R.Hand]-S.P[R.Lower]);
            const double D=Limit(Length(Goal-O),std::sqrt(A*A+F*F+2.*A*F*std::cos(143.*Rad)),(A+F)*.995);
            const FVector Line=Unit(Goal-O);
            E=Unit(Across(E,Line));
            const double Near=(A*A-F*F+D*D)/(2.*D);
            FLimb L;
            L.Elbow=O+Line*Near+E*std::sqrt(std::fmax(0.,A*A-Near*Near));
            L.Wrist=O+Line*D;
            const FVector U=Unit(L.Elbow-O), V=Unit(L.Wrist-L.Elbow);
            FVector Hinge=Cross(U,V);
            Hinge=Length(Hinge)<1e-4 ? Rotate(S.Q[R.Lower],FVector(0,0,1)) : Unit(Hinge);
            const auto Facing=[&Hinge](const FVector& X)
            {
                const FVector Z=Unit(Across(Hinge,X));
                return Frame(X,Cross(Z,X),Z);
            };
            L.Upper=Facing(U);
            L.Lower=Facing(V);
            FQuat W=bLocal ? Wrist : Back(L.Lower)*Wrist;
            if (W.W<0.) W=FQuat(-W.X,-W.Y,-W.Z,-W.W);
            const double Size=std::sqrt(W.X*W.X+W.W*W.W), Safe=Size>0. ? Size : 1.;
            const FQuat Roll(W.X/Safe,0,0,W.W/Safe);
            double Twist=2.*std::atan2(Roll.X,Roll.W)*Deg-R.Straight;
            Twist=std::fmod(std::fmod(Twist+540.,360.)+360.,360.)-180.;
            FQuat Swing=W*Back(Roll);
            if (Swing.W<0.) Swing=FQuat(-Swing.X,-Swing.Y,-Swing.Z,-Swing.W);
            const double H=std::acos(Limit(Swing.W,-1.,1.)), Scale=H<1e-5 ? 2. : 2.*H/std::sin(H);
            const double Flex=Limit(-Swing.Z*Scale*Deg,-68.,73.), Side=Limit(Swing.Y*Scale*Deg,-24.,24.), Angle=std::sqrt(Flex*Flex+Side*Side);
            L.Pronation=Limit(Twist,-93.,93.);
            L.Hand=Normal((Angle<1e-5 ? FQuat(0,0,0,1) : Axis(0,Side/Angle,-Flex/Angle,Angle))*Axis(1,0,0,L.Pronation+R.Straight));
            return L;
        }
        void Reach(const FVector& Goal,const FVector& E,const FQuat& Wrist,bool bLocal)
        {
            const FLimb L=Solve(Goal,E,Wrist,bLocal);
            Set(R.Upper,L.Upper,S.P[R.Upper]);
            Set(R.Lower,L.Lower,L.Elbow);
            Set(R.Hand,Normal(L.Lower*L.Hand),L.Wrist);
            static constexpr double Share[2]={.72,.34};
            for (int32 I=0;I<2;++I) S.Q[R.Twist[I]]=Normal(L.Lower*Axis(1,0,0,L.Pronation*Share[I])*R.Local(R.Twist[I]));
        }

        void Arm(const FPose& Live)
        {
            constexpr int32 Num=11;
            const double At[Num]={0,Grab,.57,Bite,Off,1.21,Lips,Drained,2.06,Away,Use};
            const bool Stop[Num]={true,true,false,true,true,false,true,true,false,true,true};
            const FAim Start=Natural(Live);
            const auto Key=[&](int32 I)
            {
                switch (I)
                {
                case 1: case 9: return Belt(FVector(20.5,9,3),FVector(.05,.5,-.86),FVector(1,-.1,.1),38.);
                case 2: return Belt(FVector(23,37,27),FVector(-.3,.8,.5),FVector(.9,.2,-.1),46.);
                case 3: case 4: return Holding(AtTeeth(T),B.BiteOut);
                case 5: return Pulling();
                case 6: case 7: return Holding(AtLips(T),B.Out);
                case 8: return Belt(FVector(23,37,27),FVector(-.3,.85,.35),FVector(.9,.25,-.1),46.);
                default: return Start;
                }
            };
            // One slow curve for the elbow, so it follows the hand.
            const double Rest=Swivel(Start.G,Start.E);
            const double Elbow[6][2]={{0,Rest},{Bite,B.BiteOut},{Off,B.BiteOut},{Lips,B.Out},{Drained,B.Out},{Use,Rest}};
            const double Out=Curve(Elbow,T);
            const int32 I=Segment(At,Num,T);
            if (I==3 || I==6 || T>=Use)
            {
                // The vial is against the mouth: the hand follows it exactly.
                const FAim K=Key(T>=Use ? Num-1 : I);
                Reach(K.G,Pole(K.G,Out),K.Q,K.bLocal);
                return;
            }
            double G[Num][3]={}, W[Num][4]={};
            FQuat Last(0,0,0,1);
            const int32 First=I>0 ? I-1 : 0, Final=I+2<Num ? I+2 : Num-1;
            for (int32 J=First;J<=Final;++J)
            {
                const FAim K=Key(J);
                G[J][0]=K.G.X; G[J][1]=K.G.Y; G[J][2]=K.G.Z;
                FQuat Q=K.bLocal ? K.Q : Solve(K.G,K.E,K.Q,false).Hand;
                if (J>First && Q.X*Last.X+Q.Y*Last.Y+Q.Z*Last.Z+Q.W*Last.W<0.) Q=FQuat(-Q.X,-Q.Y,-Q.Z,-Q.W);
                Last=Q;
                W[J][0]=Q.X; W[J][1]=Q.Y; W[J][2]=Q.Z; W[J][3]=Q.W;
            }
            double Place[3], Wrist[4];
            Hermite<3>(At,Stop,Num,I,G,T,Place);
            Hermite<4>(At,Stop,Num,I,W,T,Wrist);
            const FVector Goal(Place[0],Place[1],Place[2]), E=Pole(Goal,Out);
            const FQuat Q=Normal(FQuat(Wrist[0],Wrist[1],Wrist[2],Wrist[3]));
            Reach(Goal,E,Q,true);
            bool bMoved=false;
            const FVector Free=Clear(Goal,bMoved);
            if (bMoved) Reach(Free,E,Q,true);
        }
    };

    // What is left of the drink lies level: a plane in the vial's own space, X*N+D<0 on the wet side.
    inline FVector Surface(const FQuat& Vial,double Level,double& D)
    {
        const FVector N=Rotate(Back(Vial),FVector(0,0,1));
        double Low=-12., High=12.;
        const auto Wet=[&N](double Height)
        {
            int32 Count=0;
            for (int32 I=0;I<13;++I)
                for (int32 J=0;J<8;++J)
                    for (const double Ring:{.36,.71,.95})
                    {
                        const double A=J*45.*Rad;
                        Count+=N.X*Ring*std::cos(A)+N.Y*Ring*std::sin(A)+N.Z*(.45+I*.53)<Height;
                    }
            return Count/312.;
        };
        for (int32 I=0;I<14;++I) (Wet((Low+High)*.5)<.9*Level ? Low : High)=(Low+High)*.5;
        D=-(Low+High)*.5;
        return N;
    }
}
