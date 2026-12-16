static void CaptureExtra(AFugaCharacter& P,UStaticMeshComponent* Item,bool& Aim,UStaticMeshComponent* Supply)
{
    auto* B=CastChecked<UFugaBodyMesh>(P.GetMesh());
    auto* M=P.GetCharacterMovement();
    static int32 Frame=-120,Design=0,Action=0;
    static FString Out;
    const auto& R=B->GetSkeletalMeshAsset()->GetRefSkeleton();
    const auto Bones=[&](bool Bind){
        FString S=TEXT("{");
        for (int32 I=0;I<R.GetNum();++I)
        {
            const FString N=R.GetBoneName(I).ToString();
            if (!(N==TEXT("pelvis")||N.StartsWith(TEXT("spine"))||N.StartsWith(TEXT("neck"))||N.StartsWith(TEXT("clavicle"))||N.StartsWith(TEXT("upperarm"))||N.StartsWith(TEXT("lowerarm"))||N.StartsWith(TEXT("hand_"))||N==TEXT("head")||N.Contains(TEXT("_0")))) continue;
            const auto T=Bind?FAnimationRuntime::GetComponentSpaceTransformRefPose(R,I):B->GetSocketTransform(R.GetBoneName(I),RTS_Component);
            if(S.Len()>1) S+=TEXT(",");
            S+=TEXT("\"")+N+TEXT("\":[")+Quat11(T.GetRotation())+TEXT("]");
        }
        return S+TEXT("}");
    };
    if (Design>=9) return;
    if(Frame==-120) Out=TEXT("{\"fps\":60,\"bind\":")+Bones(true)+TEXT(",\"clips\":{");
    const TCHAR* Names[]={TEXT("utility"),TEXT("plate"),TEXT("dobra"),TEXT("cafe"),TEXT("fonte"),TEXT("conserva"),TEXT("posto"),TEXT("estiva"),TEXT("vest")};
    const TCHAR* Actions[]={Design==0?TEXT("low"):TEXT("use"),TEXT("run")};
    const int32 Type[]={0,19,15,18,14,16,17,13,6};
    const int32 N[]={30,120,120,60,60,120,300,360,120};
    const int32 Warm[]={0,66};
    const int32 Length[]={N[Design],36};
    if(Design && Supply) Item=Supply;
    if(Frame>=Warm[Action])
    {
        if(Frame==Warm[Action])
        {
            if(!Action) Out+=FString(Design?TEXT(","):TEXT(""))+TEXT("\"")+Names[Design]+TEXT("\":{");
            Out+=FString(Action?TEXT(","):TEXT(""))+TEXT("\"")+Actions[Action]+TEXT("\":[");
        }
        else Out+=TEXT(",");
        const FTransform Object=Item->GetComponentTransform().GetRelativeTransform(B->GetComponentTransform());
        FString Parts=TEXT("{");
        if(Action==3)
        {
            for(USceneComponent* Child:Item->GetAttachChildren())
            {
                const auto* C=Cast<UStaticMeshComponent>(Child);
                if(!C||!C->GetStaticMesh()||C->bHiddenInGame)continue;
                if(Parts.Len()>1)Parts+=TEXT(",");
                Parts+=TEXT("\"")+C->GetStaticMesh()->GetName()+TEXT("_")+FString::FromInt(Item->GetAttachChildren().IndexOfByKey(Child))+TEXT("\":")+Tr11(C->GetRelativeTransform());
            }
        }
        Parts+=TEXT("}");
        Out+=FString::Printf(TEXT("{\"time\":%.6f,\"phase\":%.6f,\"visible\":%s,\"pelvisPos\":[%s],\"bones\":%s,\"item\":%s,\"parts\":%s}"),
            (Frame-Warm[Action])/60.,B->Motion.Seconds(),Item->IsVisible()?TEXT("true"):TEXT("false"),*Vec11(B->GetSocketTransform(TEXT("pelvis"),RTS_Component).GetLocation()),*Bones(false),*Tr11(Object),*Parts);
        if(Frame>=Warm[Action]+Length[Action])
        {
            Out+=TEXT("]");
            UE_LOG(LogTemp,Display,TEXT("CAP11 %d %d %d"),Design,Action,Frame);
            if(++Action==(Design ? 1 : 2))
            {
                Out+=TEXT("}");
                Action=0;
                if(++Design==9)
                {
                    Out+=TEXT("}}");
                    FFileHelper::SaveStringToFile(Out,*(FPaths::ProjectDir()/TEXT("extra.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
                    FPlatformMisc::RequestExit(false);
                    return;
                }
                Frame=-75;
            }
            else Frame=0;
        }
    }
    P.bHolstered=false;
    P.bCompact=false;
    P.PrimaryDesign=0;
    P.Utility=Design==0 ? 1 : 0;
    P.Consuming=Frame>=0 ? Type[Design] : 0;
    P.ConsumeStart=P.Clock()-Frame/60.;
    P.ConsumeEnd=P.ConsumeStart+N[Design]/60.+.00001;
    P.EquipUntil=P.ReloadUntil=0;
    Aim=false;
    M->SetMovementMode(MOVE_Walking);
    M->Velocity=P.GetActorForwardVector()*(Action==1?560.:0.);
    ++Frame;
}
