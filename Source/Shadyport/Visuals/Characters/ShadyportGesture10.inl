#include "ShadyportGesture10.h"


namespace ShadyportGesture10
{
    #include "ShadyportGesture10Data.inl"
    // Walk is the clock of the walking pace and Run the stride of the feet; State.RunClock says which one
    // drives the keys, so handing over from one to the other is a blend of poses, not a jump of phase.
    void Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,FShadyportGesture10& State,
               double Speed,double Walk,double Run,bool bRunClock,double Dt)
    {
        const int32 Root=Ref.FindBoneIndex(TEXT("spine_01"));
        if (!Pose.IsValidIndex(Root) || Pose.Num()!=Ref.GetNum()) return;
        const double Stage=State.Sample();
        const int32 A=FMath::FloorToInt(Stage), B=FMath::Min(22,A+1);
        const auto& Data=Keys[State.Small()?1:0];
        // The keys come in three sets: still (1 frame), walking (12) and running (18). Blend them by speed
        // instead of switching at a threshold, so starting to move during a draw never jumps.
        const double Still=FMath::Clamp(State.Still.Step(1.-FMath::SmoothStep(4.,70.,Speed),Dt),0.,1.);
        const double Fast=FMath::Clamp(State.Fast.Step(FMath::SmoothStep(260.,400.,Speed),Dt),0.,1.);
        const double Clock=FMath::Clamp(State.RunClock.Step(bRunClock ? 1. : 0.,Dt),0.,1.);
        // Hand over to the live posture after waist contact, in either direction.
        const double Weight=State.Weight()*(1.-FMath::SmoothStep(7.,15.,Stage));
        if (Weight<=0.) return;
        const int32 Arm=Ref.FindBoneIndex(TEXT("upperarm_r"));
        TArray<FTransform,TInlineAllocator<128>> Parts;
        Parts.SetNum(Pose.Num());
        for (int32 J=Root+1;J<Pose.Num();++J)
            if (Ref.BoneIsChildOf(J,Root))
                Parts[J]=Pose[J].GetRelativeTransform(Pose[Ref.GetParentIndex(J)]);
        for (int32 T=0;T<UE_ARRAY_COUNT(Tracks);++T)
        {
            const int32 J=Ref.FindBoneIndex(Tracks[T]);
            if (J!=Root && (J<=Root || !Ref.BoneIsChildOf(J,Root))) continue;
            const bool bArm=Arm!=INDEX_NONE && (J==Arm || Ref.BoneIsChildOf(J,Arm));
            const auto Set=[&](int32 Count,int32 Start,double Phase)
            {
                const auto Read=[&](int32 K,int32 S)
                {
                    const int16* Q=&Data[Start+K][S][4*T];
                    return FQuat(Q[0]/32767.,Q[1]/32767.,Q[2]/32767.,Q[3]/32767.).GetNormalized();
                };
                const auto At=[&](int32 K){return FQuat::Slerp(Read(K,A),Read(K,B),Stage-A);};
                const double Frame=FMath::Frac(Phase)*Count;
                const int32 I=FMath::FloorToInt(Frame);
                return FQuat::Slerp(At(I),At((I+1)%Count),Frame-I);
            };
            const auto Moving=[&](double Phase){ return FQuat::Slerp(Set(12,1,Phase),Set(18,13,Phase),Fast).GetNormalized(); };
            FQuat Rotation=Clock<=0. ? Moving(Walk) : Clock>=1. ? Moving(Run) :
                FQuat::Slerp(Moving(Walk),Moving(Run),Clock).GetNormalized();
            // Standing still the draw moves only the right arm. The chest, the collars and the free arm stay
            // in the empty-handed idle, so nothing shifts when the gesture hands over to the idle at the end.
            double Share=Weight;
            if (bArm) Rotation=FQuat::Slerp(Rotation,Set(1,0,0.),Still).GetNormalized();
            else Share*=1.-Still;
            if (Share<=0.) continue;
            auto& Part=J==Root ? Pose[J] : Parts[J];
            Part.SetRotation(FQuat::Slerp(Part.GetRotation(),Rotation,Share).GetNormalized());
        }
        for (int32 J=Root+1;J<Pose.Num();++J)
            if (Ref.BoneIsChildOf(J,Root)) Pose[J]=Parts[J]*Pose[Ref.GetParentIndex(J)];
    }
}
