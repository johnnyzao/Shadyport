// Inside Probe(), after HeistBank.inl. Never leave the practice world in legacy mode.
#if !UE_BUILD_SHIPPING
if (Verb==TEXT("testzonevault") && GS->Block && !GS->Block->Shop.bLab && !GS->bAlpha &&
    World->GetMapName()==TEXT("TestZone") && World->GetNetMode()==NM_Standalone &&
    HasAuthority() && IsLocalController() && PS->Profile==ShadyportCity::Thief &&
    FParse::Param(FCommandLine::Get(),TEXT("HeistTest")) &&
    FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
    FParse::Param(FCommandLine::Get(),TEXT("multiprocess")))
{
    TArray<FString> Args;
    Arg.ParseIntoArrayWS(Args);
    auto* Mode=World->GetAuthGameMode<AShadyportGameMode>();
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    if (!Mode || !Runner || Args.Num()!=3 || !Args[0].IsNumeric()) return;
    const bool AtCard=Args[1]==TEXT("card");
    if ((!AtCard && Args[1]!=TEXT("vault")) || !Args[2].IsNumeric()) return;
    const int32 Choice=FCString::Atoi(*Args[2]);
    if (Choice<0 || Choice>3 || (AtCard && Choice)) return;

    const FVector Point=AtCard ? FShadyportBlock::Card : FShadyportBlock::Vault;
    Runner->SetActorLocation(Point+FVector(0,0,45),false,nullptr,ETeleportType::TeleportPhysics);
    const double Distance=FVector::Dist(Runner->GetActorLocation(),Point);
    const double Now=World->GetTimeSeconds();
    const bool Ready=Runner->OnFootNow() && Distance<=ShadyportCity::Reach && Now>=NextAction;
    if (Ready) Mode->CityAction(Runner,Choice);
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TESTZONE_VAULT seq=%s op=%s choice=%d ready=%d distance=%.1f lab=%d acted=%d card=%d wanted=%d seal=%d code=%d solved=%d locked=%d timeout=%.2f bag=%d me=%d owner=%d rev=%d end=1"),
        *Args[0],*Args[1],Choice,int32(Ready),Distance,int32(GS->Block->Shop.bLab),int32(NextAction>Now),
        int32(bCard),int32(PS->bWanted),int32(GS->bSealBroken),Cipher,Decoded,int32(GS->bLocked),
        FMath::Max(0.,double(Mode->BankTimeout)-Now),int32(Runner->HasCase()),PS->GetPlayerId(),GS->Carrier,GS->Revision);
    return;
}
#endif
