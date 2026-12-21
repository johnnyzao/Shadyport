#if !UE_BUILD_SHIPPING
// Compare against the browser on the same incoming torso and arm transforms.
static void CheckArmReference(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref)
{
    static bool Checked=false;
    if (Checked) return;
    Checked=true;
    FString Path;
    if (!FParse::Value(FCommandLine::Get(),TEXT("Gesture11ArmReference="),Path)) return;
    TArray<FString> Rows;
    FFileHelper::LoadFileToStringArray(Rows,*Path);
    const FName Names[]={TEXT("clavicle_l"),TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l"),TEXT("index_01_l")};
    double Worst[5]={};
    int32 Count=0;
    FShadyportFreeArm Sample;
    double TimingError=0.;
    for (const FString& Row:Rows)
    {
        TArray<FString> Fields;
        Row.ParseIntoArrayWS(Fields);
        if (Fields.Num()!=54 && Fields.Num()!=55) continue;
        auto Num=[&](int32 I){ return FCString::Atod(*Fields[I]); };
        auto Rotation=[&](int32 I){ return FQuat(Num(I),Num(I+1),Num(I+2),Num(I+3)).GetNormalized(); };
        if (Num(2)==0.) Sample=FShadyportFreeArm{};
        const double Hz=Fields.Num()==55 ? Num(54) : 60.;
        if (Hz!=30. && Hz!=60.) continue;
        Sample.Tick(int32(Num(1)),Num(4),1./Hz);
        TimingError=FMath::Max(TimingError,FMath::Abs(Sample.Focus-Num(3)));
        TArray<FTransform> Copy(Pose.GetData(),Pose.Num());
        int32 K=5;
        for (FName Name:{FName(TEXT("pelvis")),FName(TEXT("spine_02")),Names[0]})
        {
            Copy[Ref.FindBoneIndex(Name)].SetLocation(FVector(Num(K),Num(K+1),Num(K+2)));
            K+=3;
        }
        for (int32 I=0;I<5;++I)
        {
            const int32 Bone=Ref.FindBoneIndex(Names[I]);
            Copy[Bone].SetRotation(Rotation(14+4*I)*FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Bone).GetRotation());
        }
        Sample.Apply(Copy,Ref,1.-Sample.Focus);
        for (int32 I=0;I<5;++I)
        {
            const int32 Bone=Ref.FindBoneIndex(Names[I]);
            const FQuat Expected=Rotation(34+4*I)*FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Bone).GetRotation();
            Worst[I]=FMath::Max(Worst[I],FMath::RadiansToDegrees(Expected.AngularDistance(Copy[Bone].GetRotation())));
        }
        ++Count;
    }
    UE_LOG(LogTemp,Display,TEXT("G11_ARM samples=%d timing=%.8f degrees=%.6f %.6f %.6f %.6f %.6f"),Count,TimingError,Worst[0],Worst[1],Worst[2],Worst[3],Worst[4]);
}
#endif
