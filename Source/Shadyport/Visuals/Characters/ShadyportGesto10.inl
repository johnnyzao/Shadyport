#include "ShadyportGesto10.h"


namespace ShadyportGesto10
{
    #include "ShadyportGesto10Data.inl"
    void Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const FShadyportGesto10& State,
               double Speed,double Phase)
    {
        const int32 Root=Ref.FindBoneIndex(TEXT("spine_01"));
        if (!Pose.IsValidIndex(Root) || Pose.Num()!=Ref.GetNum()) return;
        const double Stage=State.Sample();
        const int32 A=FMath::FloorToInt(Stage), B=FMath::Min(22,A+1);
        const int32 Count=Speed<10. ? 1 : Speed<330. ? 12 : 18;
        const int32 Start=Count==1 ? 0 : Count==12 ? 1 : 13;
        const double Frame=FMath::Frac(Phase)*Count;
        const int32 I=FMath::FloorToInt(Frame);
        const auto& Data=Keys[State.Small()?1:0];
        // Hand over to the live posture after waist contact, in either direction.
        const double Weight=State.Weight()*(1.-FMath::SmoothStep(7.,15.,Stage));
        if (Weight<=0.) return;
        // Standing still the draw moves only the right arm. The chest, the collars and the free arm stay in
        // the empty-handed idle, so nothing shifts when the gesture hands over to the idle at the end.
        const int32 Arm=Count==1 ? Ref.FindBoneIndex(TEXT("upperarm_r")) : INDEX_NONE;
        TArray<FTransform,TInlineAllocator<128>> Parts;
        Parts.SetNum(Pose.Num());
        for (int32 J=Root+1;J<Pose.Num();++J)
            if (Ref.BoneIsChildOf(J,Root))
                Parts[J]=Pose[J].GetRelativeTransform(Pose[Ref.GetParentIndex(J)]);
        for (int32 T=0;T<UE_ARRAY_COUNT(Tracks);++T)
        {
            const int32 J=Ref.FindBoneIndex(Tracks[T]);
            if (J!=Root && (J<=Root || !Ref.BoneIsChildOf(J,Root))) continue;
            if (Arm!=INDEX_NONE && J!=Arm && !Ref.BoneIsChildOf(J,Arm)) continue;
            const auto Read=[&](int32 K,int32 S)
            {
                const int16* Q=&Data[Start+K][S][4*T];
                return FQuat(Q[0]/32767.,Q[1]/32767.,Q[2]/32767.,Q[3]/32767.).GetNormalized();
            };
            const auto At=[&](int32 K){return FQuat::Slerp(Read(K,A),Read(K,B),Stage-A);};
            const FQuat Rotation=FQuat::Slerp(At(I),At((I+1)%Count),Frame-I);
            auto& Part=J==Root ? Pose[J] : Parts[J];
            Part.SetRotation(FQuat::Slerp(Part.GetRotation(),Rotation,Weight).GetNormalized());
        }
        for (int32 J=Root+1;J<Pose.Num();++J)
            if (Ref.BoneIsChildOf(J,Root)) Pose[J]=Parts[J]*Pose[Ref.GetParentIndex(J)];
    }
}
