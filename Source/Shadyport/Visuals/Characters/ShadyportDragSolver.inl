// A whole pile taken with one press: the approved money gesture held open in the middle. The free hand makes one slow drag
// over the loot, from the far side to the free shoulder, and the loot leaves in a line over that shoulder into the backpack.
// Entry and exit are the clip, the torso follows the hand as in ShadyportSweepSolver.inl. Here are the path and the flight.
// Only mathematics: output/preview_base/studies/loot_carry_02/tools/parity.cpp compares it with the approved study.
#include "ShadyportSweepSolver.inl"

namespace ShadyportSweepMotion
{
    // Seconds of a flight, and of its first part, from the pile to the palm.
    constexpr double AirTime=.56, HopTime=.15;

    struct FDragPlan
    {
        // Times, torso and eyes. The hand has a path of its own.
        FPlan Pace;
        TArray<FVector> Hand[2];

        // Centres of the objects seen by the runner, in the order they leave. Floor is the lowest height the hand respects.
        void Bake(const TArray<FVector>& Objects,double Floor)
        {
            Pace.Num=Objects.Num();
            Pace.Gap=ShadyportLootReveal::DragGap(Pace.Num);
            const double Span=Pace.Gap*(Pace.Num-1);
            const auto Top=[&](double X)
            {
                double Z=Floor;
                for (const FVector& Object:Objects) if (std::fabs(Object.X-X)<16.) Z=std::fmax(Z,Object.Z);
                return Z+15.;
            };
            for (int32 Low=0;Low<2;++Low)
            {
                // Crouched, the shoulder is lower and so is the hand.
                const double Down=Low ? CrouchDrop : 0., From=Limit(Top(-7.),94.,116.)-Down, To=Limit(Top(24.),96.,116.)-Down;
                const auto Straight=[&](double When)
                {
                    const double X=Span>0. ? (When-Arrive)/Span : 0., U=Smooth(0.,1.,X)*.35+Clamp01(X)*.65;
                    return FVector(Lerp(-7.,24.,U),Lerp(12.,3.,U)+std::sin(U*3.14159265358979323846)*2.,Lerp(From,To,U));
                };
                const auto Round=[&](double When,double Width)
                {
                    FVector Sum(0,0,0);
                    double Total=0.;
                    for (int32 I=-6;I<=6;++I)
                    {
                        const double Share=1.-I*I/49.;
                        Sum=Sum+Straight(When+I/6.*Width)*Share;
                        Total+=Share;
                    }
                    return Sum*(1./Total);
                };
                const int32 Size=int32(std::ceil(Pace.Seconds()*FPath::Rate))+20;
                FPath& Path=Pace.Path[Low];
                Hand[Low].SetNum(Size);
                Path.Slow.SetNum(Size);
                Path.Speed.SetNum(Size);
                for (int32 I=0;I<Size;++I)
                {
                    const double When=I/FPath::Rate;
                    const FVector Slow=Round(When,.26), Speed=(Round(When+.03,.16)-Round(When-.03,.16))*(1./.06);
                    Hand[Low][I]=Round(When,.12);
                    Path.Slow[I].X=Slow.X; Path.Slow[I].Z=Slow.Z;
                    Path.Speed[I].X=Speed.X; Path.Speed[I].Z=Speed.Z;
                }
            }
        }
        FVector At(double T,double Crouch) const
        {
            const auto Read=[T](const TArray<FVector>& Table)
            {
                const double U=Limit(T*FPath::Rate,0.,Table.Num()-1.001);
                const int32 I=int32(U);
                return Lerp(Table[I],Table[I+1],U-I);
            };
            return Lerp(Read(Hand[0]),Read(Hand[1]),Crouch);
        }
        static constexpr double CrouchDrop=4.;
    };

    struct FFlown { FVector At; double Size=1., Spin=0.; };

    class FDrag : public FSweep
    {
    public:
        // Open is the relaxed hand of the clip as it stretches out.
        FDrag(const FRig& InRig,int32 InFoot,const FGrip& InGrip,const FQuat* InOpen,FPose& InPose,const FDragPlan& InPlan,double InT,double InCrouch,double InPlant) :
            FSweep(InRig,InFoot,InGrip,InPose,InPlan.Pace,InT,InCrouch,InPlant),Way(InPlan),Open(InOpen) {}

        void Run(double Weight)
        {
            if (Plan.Num<2 || Weight<=0.) return;
            const double On=Smooth(.04,Arrive,T)*(1.-Smooth(End+.02,End+.34,T))*Weight;
            if (On<=0.) return;
            Body(On);
            FVector Want=Way.At(T,Crouch);
            Want.Y+=31.-2.*Crouch;
            Pass(Weight,Want,Axis(0,0,1,12.)*Axis(1,0,0,R.Straight+18.));
            const double Loose=Smooth(0.,Arrive,T)*(1.-Smooth(End+.02,End+.28,T))*Weight;
            for (int32 I=0;I<15;++I)
            {
                const int32 Bone=R.Finger[I], Up=R.Parent[Bone];
                Set(Bone,S.Q[Up]*Mix(Back(S.Q[Up])*S.Q[Bone],Open[I],Loose),S.P[Bone]);
            }
        }
        FVector Palm() const { return S.P[R.Hand]+Rotate(S.Q[R.Hand],FVector(9,3.5,0)); }

        // An object T seconds after it left. Met is where the palm was as it got there, Mouth the open bag.
        // Under a shelf it comes out before it goes up.
        FFlown Fly(const FVector& Rest,const FVector& Met,const FVector& Mouth,double Since,bool bUnder) const
        {
            FFlown Out;
            if (Since<HopTime)
            {
                const double U=Ease(0.,1.,Since/HopTime);
                Out.At=Lerp(Rest,Palm(),U);
                if (bUnder) Out.At.Z=Lerp(Rest.Z,Palm().Z,Ease(.35,1.,Since/HopTime));
                Out.Size=Lerp(1.,.6,U);
                Out.Spin=U*25.;
                return Out;
            }
            const double U=Clamp01((Since-HopTime)/(AirTime-HopTime)), E=Smooth(0.,1.,U)*.35+U*.65, Y=1.-E;
            const FVector L=S.P[R.Upper];
            const FVector A(std::fmax(L.X+15.,Met.X*.4+L.X*.6+8.),std::fmax(L.Y+14.,Met.Y-6.),std::fmax(Met.Z,L.Z+2.)+9.), C=L+FVector(11,-15,25);
            Out.At=Met*(Y*Y*Y)+A*(3.*Y*Y*E)+C*(3.*Y*E*E)+Mouth*(E*E*E);
            const double Free=Ease(0.,.25,U)*(1.-Ease(.72,.9,U));
            if (Free>0.) Out.At=Lerp(Out.At,Keep(Out.At,3.5),Free);
            Out.Size=.6*Lerp(1.,.45,Ease(.3,1.,U));
            Out.Spin=25.+U*200.;
            return Out;
        }
        // The last object goes with the hand, as in the clip. Carried is where the clip has it on this pose.
        FFlown Last(const FVector& Rest,const FVector& Carried,double Since,bool bUnder) const
        {
            const double Tau=Plan.ClipTime(T), U=Ease(0.,1.,Since/(Arrive-ShadyportLootReveal::SweepFirst));
            const double Free=Ease(.5,.62,Tau)*(1.-Ease(.86,.96,Tau));
            FVector To=Carried;
            if (Free>0.) To=Lerp(To,Keep(To,3.5,false),Free);
            FFlown Out;
            Out.At=Lerp(Rest,To,U);
            if (bUnder) Out.At.Z=Lerp(Rest.Z,To.Z,Ease(.35,1.,Since/(Arrive-ShadyportLootReveal::SweepFirst)));
            Out.Size=Lerp(1.,.62*(1.-.55*Ease(.74,.96,Tau)),U);
            Out.Spin=U*40.;
            return Out;
        }

    private:
        const FDragPlan& Way;
        const FQuat* Open;
    };
}
