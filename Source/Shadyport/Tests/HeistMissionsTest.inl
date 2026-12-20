// Included in the Bahia branch of AShadyportPlayerController::Probe().
#if !UE_BUILD_SHIPPING
if (Verb==TEXT("missions") && !GS->Block && IsLocalController() &&
    FParse::Param(FCommandLine::Get(),TEXT("HeistTest")) &&
    FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
    FParse::Param(FCommandLine::Get(),TEXT("multiprocess")))
{
    TArray<FString> Tokens;
    Arg.ParseIntoArrayWS(Tokens);
    if (Tokens.Num()!=4) return;
    const int32 Seq=FCString::Atoi(*Tokens[0]);
    const FString& Op=Tokens[1];
    const int32 Id=FCString::Atoi(*Tokens[2]), Value=FCString::Atoi(*Tokens[3]);
    AShadyportPlayerController* Subject=this;
    if (Id!=INDEX_NONE)
    {
        FString BindAddress;
        if (!HasAuthority() || World->GetNetMode()!=NM_ListenServer ||
            !FParse::Value(FCommandLine::Get(),TEXT("MULTIHOME="),BindAddress) || BindAddress!=TEXT("127.0.0.1")) return;
        Subject=nullptr;
        for (TActorIterator<AShadyportPlayerController> It(World);It;++It)
        {
            const auto* Identity=It->GetPlayerState<AShadyportPlayerState>();
            if (Identity && Identity->GetPlayerId()==Id) { Subject=*It; break; }
        }
    }
    if (!Subject) return;
    auto* IdentityState=Subject->GetPlayerState<AShadyportPlayerState>();
    auto* Body=Cast<AShadyportCharacter>(Subject->GetPawn());
    if (!IdentityState || !Body) return;
    auto* Board=Subject->FindComponentByClass<UHeistMissions>();
    if (!Board) return;
    bool Ok=Op==TEXT("read");
    if (Id==INDEX_NONE)
    {
        if (Op==TEXT("choose") && Value>=0 && Value<3) { Board->Choose(Value); Ok=true; }
        if (Op==TEXT("cancel")) { Board->CancelMission(); Ok=true; }
    }
    else
    {
        if (Op==TEXT("salary") && IdentityState->Profile==ShadyportCity::Police &&
            FParse::Param(FCommandLine::Get(),TEXT("SalaryTest")) && Subject->bHasBase)
        {
            Subject->Shift.PrepareTestBoundary();
            Ok=true;
        }
        if (Op==TEXT("fall") && !Body->Out())
        {
            World->GetAuthGameMode<AShadyportGameMode>()->Eliminate(Body);
            Ok=Body->Out();
        }
        if (Op==TEXT("dispatch") || Op==TEXT("exchange"))
        {
            Ok=Body->SetActorLocation(Op==TEXT("exchange") ? ShadyportMaps::Quay(World,0).TransformPosition(ShadyportCity::Exchange-FVector(120,0,0)) :
                FTierThreeLayout::Pose(World,31).TransformPosition(FVector(0,-390,94)),false,nullptr,ETeleportType::TeleportPhysics);
            Body->ForceNetUpdate();
        }
        if (Op==TEXT("site") || Op==TEXT("deliver"))
        {
            for (TActorIterator<AShadyportHouse> It(World);It;++It)
                if (It->SiteId==Value)
                {
                    const FVector Offset=Op==TEXT("site") ? FVector(300,180,76) : FVector(300,-640,75);
                    Ok=Body->SetActorLocation(It->SitePoint+ShadyportMaps::Turn(World,Value,Offset),false,nullptr,ETeleportType::TeleportPhysics);
                    Body->ForceNetUpdate();
                    break;
                }
        }
    }
    // Preserve punctuation and spaces in replicated labels without ambiguous log fields.
    const auto Encode=[](const FString& Label)
    {
        FTCHARToUTF8 Bytes(*Label);
        return Bytes.Length() ? BytesToHex(reinterpret_cast<const uint8*>(Bytes.Get()),Bytes.Length()) : FString(TEXT("-"));
    };
    FString Offers;
    for (int32 Slot=0;Slot<3;++Slot)
        Offers+=FString::Printf(TEXT(" n%d=%s d%d=%s"),Slot,*Encode(Board->OfferName(Slot)),Slot,*Encode(Board->OfferDetail(Slot)));
    UE_LOG(LogTemp,Display,TEXT("MISSIONS seq=%d ok=%d pid=%d out=%d credits=%d duty=%.3f rejected=%d time=%.3f active=%s progress=%s%s"),
        Seq,int32(Ok),IdentityState->GetPlayerId(),int32(Body->Out()),Subject->Wallet.Credits,Subject->Shift.Seconds(),int32(Subject->bVaultRejected),
        GS->GetServerWorldTimeSeconds(),*Encode(Board->ActiveName()),*Encode(Board->ProgressText()),*Offers);
}
#endif
