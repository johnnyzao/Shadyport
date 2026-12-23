// A shelf emptied into an open sack: one continuous gesture whose length follows the number of objects.
// Entry and exit are the approved clip. Here is only what the clip does not have: the path of the hand along the boards,
// the torso and the eyes that follow it, and the sack hanging from the fist.
// Only mathematics: output/preview_base/studies/shelf_01/tools/parity.cpp compiles this file outside the engine and
// compares it with the approved study. Component space in cm: +X the runner's left, +Y ahead, +Z up.
// Everything is solved for the left hand. With the weapon in the left hand the pose is flipped before and after.
#include "ShadyportDrinkSolver.inl"

namespace ShadyportSweepMotion
{
    using namespace ShadyportDrinkMotion;

    // Seconds of the clip: the hand arrives, the hand lets go, the sack is inside the bag, the end.
    constexpr double Arrive=.32, Release=.64, Inside=.98, Clip=1.1;
    // An object leaves its board this long before the hand is there and flies this long.
    constexpr double Early=Arrive-ShadyportLootReveal::SweepFirst, Fly=ShadyportLootReveal::SweepFly;

    struct FGrip
    {
        FVector HoldAt;
        FQuat HoldTurn;
        // Added to every radius of the body.
        double Slim;
        FQuat Fist[15];
    };
    #include "ShadyportSweepGrips.inl"

    inline double Smooth(double A,double B,double X) { X=Clamp01((X-A)/(B-A)); return X*X*(3.-2.*X); }
    inline double Lerp(double A,double B,double T) { return A+(B-A)*T; }
    inline FVector Lerp(const FVector& A,const FVector& B,double T) { return A+(B-A)*T; }
    // Shortest turn that takes one direction to another.
    inline FQuat Between(const FVector& A,const FVector& B)
    {
        const FVector X=Unit(A), Y=Unit(B), C=Cross(X,Y);
        return Normal(FQuat(C.X,C.Y,C.Z,1.+Dot(X,Y)));
    }

    // Across the boards and up, in component space.
    struct FSpot { double X=0., Z=0.; };
    inline FSpot Lerp(const FSpot& A,const FSpot& B,double T) { FSpot O; O.X=Lerp(A.X,B.X,T); O.Z=Lerp(A.Z,B.Z,T); return O; }

    // The path is worked out once, as the gesture begins. Each frame only reads two neighbours of a table.
    struct FPath
    {
        static constexpr double Rate=60.;
        // The hand, a slower copy that the body follows, and the speed of the hand.
        TArray<FSpot> At, Slow, Speed;

        // The objects in the order they leave, with their places seen by the runner.
        void Bake(const TArray<FSpot>& Objects,double Gap,bool bLow)
        {
            const int32 Num=Objects.Num();
            // The hand works inside a comfortable window. Objects outside it jump the difference.
            const double Low=bLow ? 46. : 66., High=bLow ? 108. : 126.;
            TArray<FSpot> Keys;
            Keys.SetNum(Num);
            for (int32 I=0;I<Num;++I)
            {
                const double Z=Objects[I].Z+8.;
                Keys[I].X=Objects[I].X*.62+3.;
                Keys[I].Z=Z<Low+14. ? Low+14.*std::exp((Z-Low-14.)/30.) : Limit(Z,Low,High);
            }
            const auto Straight=[&](double T)
            {
                if (Num<2) return Keys[0];
                const double U=Gap>0. ? Limit((T-Arrive)/Gap,0.,Num-1.) : 0.;
                const int32 I=int32(U)<Num-2 ? int32(U) : Num-2;
                return Lerp(Keys[I],Keys[I+1],U-I);
            };
            // Rounded corners.
            const auto Round=[&](double T,double Width)
            {
                FSpot Sum;
                double Total=0.;
                for (int32 I=-6;I<=6;++I)
                {
                    const double Share=1.-I*I/49.;
                    const FSpot Each=Straight(T+I/6.*Width);
                    Sum.X+=Each.X*Share;
                    Sum.Z+=Each.Z*Share;
                    Total+=Share;
                }
                Sum.X/=Total;
                Sum.Z/=Total;
                return Sum;
            };
            const int32 Size=int32(std::ceil((Clip+Gap*(Num-1))*Rate))+14;
            At.SetNum(Size);
            Slow.SetNum(Size);
            Speed.SetNum(Size);
            for (int32 I=0;I<Size;++I)
            {
                const double T=I/Rate;
                At[I]=Round(T,.13);
                Slow[I]=Round(T,.26);
                const FSpot Next=Round(T+.03,.16), Last=Round(T-.03,.16);
                Speed[I].X=(Next.X-Last.X)/.06;
                Speed[I].Z=(Next.Z-Last.Z)/.06;
            }
        }
        static FSpot Read(const TArray<FSpot>& Table,double T)
        {
            const double U=Limit(T*Rate,0.,Table.Num()-1.001);
            const int32 I=int32(U);
            return Lerp(Table[I],Table[I+1],U-I);
        }
    };

    struct FPlan
    {
        int32 Num=0;
        double Gap=0.;
        // Standing and crouched. A change of stance on the way slides from one to the other.
        FPath Path[2];

        void Bake(const TArray<FSpot>& Objects)
        {
            Num=Objects.Num();
            Gap=ShadyportLootReveal::SweepGap(Num);
            Path[0].Bake(Objects,Gap,false);
            Path[1].Bake(Objects,Gap,true);
        }
        // The hand stops along the boards and the clip goes on.
        double Turnaround() const { return Arrive+Gap*(Num-1); }
        double Seconds() const { return Clip+Gap*(Num-1); }
        // The clip waits while the hand works.
        double ClipTime(double T) const { const double Last=Turnaround(); return T<Arrive ? T : T<Last ? Arrive : Arrive+T-Last; }
        double LeaveAt(int32 I) const { return ShadyportLootReveal::SweepFirst+Gap*I; }
        // How swollen the sack is, from 0 to 1. A few objects do not fill it.
        double Full(double T) const
        {
            int32 In=0;
            while (In<Num && T>=LeaveAt(In)+Fly) ++In;
            return Num>0 ? double(In)/Num*std::fmin(1.,.35+Num/14.) : 0.;
        }
        FSpot At(double T,double Crouch) const { return Lerp(FPath::Read(Path[0].At,T),FPath::Read(Path[1].At,T),Crouch); }
        FSpot Slow(double T,double Crouch) const { return Lerp(FPath::Read(Path[0].Slow,T),FPath::Read(Path[1].Slow,T),Crouch); }
        FSpot Speed(double T,double Crouch) const { return Lerp(FPath::Read(Path[0].Speed,T),FPath::Read(Path[1].Speed,T),Crouch); }
    };

    struct FSack
    {
        FPlace At;
        FVector Scale=FVector(1,1,1);
    };

    class FSweep : public FSolver
    {
    public:
        // Crouch is 0 standing and 1 crouched. Plant is the share of the hips and legs, 0 on the move.
        FSweep(const FRig& InRig,int32 InFoot,const FGrip& InGrip,FPose& InPose,const FPlan& InPlan,double InT,double InCrouch,double InPlant) :
            FSolver(InRig,Bodies[0],InPose,InT),Foot(InFoot),Grip(InGrip),Plan(InPlan),End(InPlan.Turnaround()),Crouch(InCrouch),Plant(InPlant) {}

        // Over the pose of the clip. Weight is 1 except while the gesture is being called off.
        void Run(double Weight)
        {
            if (Plan.Num<2 || Weight<=0.) return;
            const double On=Smooth(.04,Arrive,T)*(1.-Smooth(End+.02,End+.34,T))*Weight;
            if (On>0.)
            {
                Body(On);
                Reach(Weight);
            }
            // The fist closes on the sack early and opens once it has gone.
            const double Close=Ease(.06,.24,T)*(1.-Ease(End+.3,End+.42,T))*Weight;
            if (Close<=0.) return;
            for (int32 I=0;I<15;++I)
            {
                const int32 Bone=R.Finger[I], Up=R.Parent[Bone];
                Set(Bone,S.Q[Up]*Mix(Back(S.Q[Up])*S.Q[Bone],Grip.Fist[I],Close),S.P[Bone]);
            }
        }

        // Where the objects go in.
        FVector Mouth() const
        {
            FPlace Palm, Hold, Up;
            Palm.P=S.P[R.Hand];
            Palm.Q=S.Q[R.Hand];
            Hold.P=Grip.HoldAt;
            Hold.Q=Grip.HoldTurn;
            Up.P=FVector(0,0,3.5);
            return Times(Times(Palm,Hold),Up).P;
        }

        // The sack on the finished pose. Flight is where the clip has it after the release.
        FSack Sack(const FVector& Flight) const
        {
            const double Tau=Plan.ClipTime(T), Full=std::fmax(.12,Plan.Full(T));
            const double Fall=Ease(Release,Release+.32,Tau), Up=Ease(End+.04,End+.3,T);
            const double Swing=T<End ? Limit(Plan.Speed(T,Crouch).X*-.12,-14.,14.) : 0.;
            const double Size=Ease(.12,.28,T)*Lerp(1.,.5,Ease(End,End+.22,T))*(1.-.5*Fall);
            FSack Out;
            Out.At.Q=Axis(0,1,0,Swing+Up*16.)*Axis(1,0,0,-Up*78.);
            Out.At.P=Tau>Release ? Lerp(Mouth(),Flight,Smooth(Release,Release+.12,Tau)) : Mouth();
            Out.Scale=FVector(Size*(.7+.3*Full),Size*(.56+.44*Full),Size*(.9+.1*Full));
            // Thrown, it passes beside the head and over the shoulder.
            const double Free=Up*(1.-Ease(Release+.2,Release+.3,Tau));
            if (Free>0.)
            {
                const FVector Belly=Out.At.P+Rotate(Out.At.Q,FVector(0,0,-15.*Size));
                Out.At.P=Out.At.P+(Keep(Belly,9.5*Size*(.75+.35*Full))-Belly)*Free;
            }
            Hang(Out,Tau>Release ? Ease(Release,Release+.06,Tau) : 0.);
            return Out;
        }

    protected:
        const int32 Foot;
        const FGrip& Grip;
        const FPlan& Plan;
        const double End, Crouch, Plant;

        // The hips move and both feet stay where they are.
        void Shift(const FVector& By)
        {
            struct FLeg { int32 Thigh, Calf, Foot; FVector Knee, Sole; FQuat Turn; double Side; };
            FLeg Legs[2];
            for (int32 I=0;I<2;++I)
            {
                FLeg& Leg=Legs[I];
                Leg.Thigh=I ? R.Partner[R.Thigh] : R.Thigh;
                Leg.Calf=I ? R.Partner[R.Calf] : R.Calf;
                Leg.Foot=I ? R.Partner[Foot] : Foot;
                Leg.Knee=S.P[Leg.Calf];
                Leg.Sole=S.P[Leg.Foot];
                Leg.Turn=S.Q[Leg.Foot];
                Leg.Side=I ? -1. : 1.;
            }
            Set(R.Pelvis,S.Q[R.Pelvis],S.P[R.Pelvis]+By);
            for (const FLeg& Leg:Legs)
            {
                const FVector O=S.P[Leg.Thigh], To=Leg.Sole-O;
                const double A=Length(S.P[Leg.Calf]-O), B_=Length(S.P[Leg.Foot]-S.P[Leg.Calf]), D=Limit(Length(To),10.,(A+B_)*.998);
                const FVector Line=Unit(To), Bend=Unit(Across(Leg.Knee+FVector(1.5*Leg.Side,9,0)-O,Line));
                const double Near=(A*A-B_*B_+D*D)/(2.*D);
                const FVector Knee=O+Line*Near+Bend*std::sqrt(std::fmax(0.,A*A-Near*Near));
                Turn(Leg.Thigh,Between(S.P[Leg.Calf]-O,Knee-O));
                Turn(Leg.Calf,Between(S.P[Leg.Foot]-S.P[Leg.Calf],O+Line*D-S.P[Leg.Calf]));
                Set(Leg.Foot,Leg.Turn,S.P[Leg.Foot]);
            }
        }

        // Torso, hips and eyes follow a slower copy of the hand.
        void Body(double On)
        {
            const FSpot Q=Plan.Slow(T,Crouch);
            const double Level=Lerp(104.,88.,Crouch), Lean=Limit((Level-Q.Z)*-.28,-11.,15.)*On, Yaw=Limit(-(Q.X-12.)*.42,-9.,19.)*On;
            const double Dip=Limit((92.-Q.Z)*.42,0.,14.)*(1.-Crouch)*On*Plant;
            if (Plant>0.) Shift(FVector(-Q.X*.03*On*Plant,-Dip*.35,-Dip));
            static constexpr double Share[5]={.14,.2,.24,.22,.2}, Nape[3]={.25,.3,.45};
            const FQuat Before=S.Q[R.Spine[4]];
            for (int32 I=0;I<5;++I) Turn(R.Spine[I],Axis(0,0,1,Yaw*Share[I])*Axis(1,0,0,Lean*Share[I]));
            // The arm with the weapon goes round with the torso and does not tip with it.
            const FQuat Bent=S.Q[R.Spine[4]]*Back(Before);
            Turn(R.Other,Normal(FQuat(0,0,Bent.Z,Bent.W))*Back(Bent));

            const int32 Head=R.Neck[2];
            const FSpot Next=Plan.Slow(T+.16,Crouch);
            const FVector To=Unit(FVector(Next.X*1.1,56.,Next.Z)-S.P[Head]-FVector(0,0,4)), Face=Rotate(Basis(Head),FVector(0,1,0));
            const auto Side=[](const FVector& V) { return std::atan2(V.X,V.Y)*Deg; };
            const auto Rise=[](const FVector& V) { return std::asin(Limit(V.Z,-1.,1.))*Deg; };
            const double Round=Limit(Side(Face)-Side(To),-26.,26.)*.6*On, Nod=Limit(Rise(To)-Rise(Face),-24.,24.)*.55*On;
            for (int32 I=0;I<3;++I) Turn(R.Neck[I],Axis(0,0,1,Round*Nape[I])*Axis(1,0,0,Nod*Nape[I]));
        }

        // The hand with the sack passes in front of the boards.
        void Reach(double Weight)
        {
            const FSpot C=Plan.At(T,Crouch);
            const double Tilt=std::sqrt(32.);
            Pass(Weight,FVector(C.X,35.-2.*Crouch+std::fmax(0.,C.Z-100.)*.12,C.Z),Axis(0,-4./Tilt,-4./Tilt,Tilt)*Axis(1,0,0,R.Straight-8.));
        }
        // From the arm of the clip to Want and back. Held is the wrist on the way, relative to the forearm.
        void Pass(double Weight,const FVector& Want,const FQuat& Held)
        {
            const FVector O=S.P[R.Upper], G=S.P[R.Hand], Out=Unit(Across(S.P[R.Lower]-O,Unit(G-O)));
            const FQuat Wrist=Back(S.Q[R.Lower])*S.Q[R.Hand];
            const FSpot V=Plan.Speed(T,Crouch);
            const double Arm=Smooth(0.,Arrive,T)*(1.-Smooth(End+.02,End+.28,T))*Weight;
            const double Deep=Smooth(.12,Arrive+.02,T)*(1.-Smooth(End+.08,End+.28,T))*Weight;
            FVector Goal=Lerp(G,Want,Arm);
            // It goes up close to the body first and only then ahead.
            const double Ahead=Lerp(std::fmin(G.Y,T<Arrive+.02 ? 35. : 34.),Want.Y,Deep);
            const double Own=T>End ? Smooth(End+.1,End+.28,T) : T<.2 ? 1.-Smooth(0.,.2,T) : 0.;
            Goal.Y=Lerp(G.Y,Lerp(Ahead,G.Y,Own),Weight);

            const FVector Line=Unit(Goal-O);
            const FQuat F=Chest().Q;
            const FVector Down=Unit(Across(Rotate(F,FVector(0,-.35,-1)),Line)), Wide=Unit(Across(Rotate(F,FVector(1,-.25,0)),Line));
            const double Open=Lerp(26.,54.,Clamp01((Want.Z-60.)/85.))*Rad;
            const FVector Elbow=Unit(Lerp(Out,Unit(Down*std::cos(Open)+Wide*std::sin(Open)),Arm));
            // The wrist trails a little behind the hand.
            const FQuat Trail=Axis(0,1,0,Limit(V.X*.07,-9.,9.)*Arm)*Axis(0,0,1,Limit(V.Z*.05,-8.,8.)*Arm);
            FSolver::Reach(Goal,Elbow,Mix(Wrist,Normal(Held*Trail),Arm),true);
        }

        static FVector Nearest(const FVector& X,const FVector& A,const FVector& B_)
        {
            const FVector D=B_-A;
            const double Size=Dot(D,D);
            return A+D*(Size>0. ? Clamp01(Dot(X-A,D)/Size) : 0.);
        }
        struct FPart { FVector A, B; double Radius; };

        // A ball out of the head, the neck, the torso and the free arm, unless that arm carries it.
        FVector Keep(FVector C,double Radius,bool bArm=true) const
        {
            const FVector Neck_=S.P[R.Neck[0]], Head=S.P[R.Neck[2]], Up=Unit(Head-Neck_), L=S.P[R.Upper], Q=S.P[R.Other];
            const FVector Waist=S.P[R.Spine[2]], Breast=S.P[R.Spine[4]], Behind=Unit(Cross(Breast-Waist,Q-L))*6., Elbow=S.P[R.Lower];
            const FPart Parts[]={{Waist,Breast,14.5},{Waist+Behind,(Breast+Neck_)*.5+Behind,14.5},{L,Q,9.},{Neck_,Head,8.},
                {Head+Up*3.,Head+Up*12.,11.},{L,Elbow,6.5},{Elbow,Lerp(Elbow,S.P[R.Hand],.75),5.}};
            for (int32 Pass=0;Pass<5;++Pass)
                for (int32 I=0;I<(bArm ? 7 : 5);++I)
                {
                    const FPart& Part=Parts[I];
                    const FVector Apart=C-Nearest(C,Part.A,Part.B);
                    const double D=Length(Apart), Need=Part.Radius+Radius+1.;
                    if (D>.1 && D<Need) C=C+Apart*((Need-D)/D);
                }
            return C;
        }

        // The sack hangs from the hand and swings away from legs, torso and arm. Thrown, it moves instead.
        // Three points along its axis against ten capsules.
        void Hang(FSack& Out,double Free) const
        {
            const double W=Grip.Slim;
            const FVector L=S.P[R.Upper], Head=S.P[R.Neck[2]];
            const int32 Thigh_=R.Partner[R.Thigh], Calf_=R.Partner[R.Calf], Foot_=R.Partner[Foot];
            const FPart Parts[]={{S.P[R.Spine[2]],S.P[R.Spine[4]],15.5+W},{S.P[R.Pelvis],S.P[R.Spine[2]],15.5+W},{L,S.P[R.Other],9.5+W},
                {S.P[R.Neck[0]],Head,8.},{Head,Head+FVector(0,0,10),11.},{L,S.P[R.Lower],7.+W},
                {S.P[R.Thigh],S.P[R.Calf],10.5+W},{S.P[R.Calf],S.P[Foot],7.5+W},{S.P[Thigh_],S.P[Calf_],10.5+W},{S.P[Calf_],S.P[Foot_],7.5+W}};
            static constexpr double Points[3][2]={{-10.,9.4},{-18.,11.1},{-26.,10.6}};
            FVector& P=Out.At.P;
            FQuat& Q=Out.At.Q;
            bool bHit=true;
            for (int32 Pass=0;Pass<8 && bHit;++Pass)
            {
                bHit=false;
                for (const auto& Point:Points)
                {
                    const FVector Arm=Rotate(Q,FVector(0,0,Point[0]*Out.Scale.Z));
                    FVector C=P+Arm;
                    for (const FPart& Part:Parts)
                    {
                        const FVector Apart=C-Nearest(C,Part.A,Part.B);
                        const double D=Length(Apart);
                        if (D<.1) continue;
                        const FVector N=Rotate(Back(Q),Apart*(1./D));
                        const double Size=Length(FVector(N.X*Out.Scale.X,N.Y*Out.Scale.Y,N.Z*Out.Scale.Z*.35));
                        const double Need=Part.Radius+Point[1]*Size+.5-D;
                        if (Need<=0.) continue;
                        bHit=true;
                        const FVector Push=Apart*(Need/D);
                        P=P+Push*Free;
                        if (Free<1.) Q=Normal(Between(Arm,Arm+Push*(1.-Free))*Q);
                        C=P+Rotate(Q,FVector(0,0,Point[0]*Out.Scale.Z));
                    }
                }
            }
        }
    };

    // An object between its board and the sack, U from 0 to 1.
    inline FVector Hop(const FVector& From,const FVector& Mouth,double U)
    {
        FVector At=Lerp(From,Mouth+FVector(0,1,3),Ease(0.,1.,U));
        At.Z+=std::sin(3.14159265358979323846*U)*9.;
        return At;
    }
}
