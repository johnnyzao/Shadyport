#if !UE_BUILD_SHIPPING
if (Verb==TEXT("perf") && (Arg==TEXT("start") || Arg==TEXT("stop")) &&
    FParse::Param(FCommandLine::Get(),TEXT("HeistPerf")))
{
    int32 Sites=0,Boxes=0,Far=0,Ticking=0,Awake=0;
    if (HasAuthority())
    {
        for (TActorIterator<AShadyportHouse> It(World);It;++It) ++Sites;
        for (TActorIterator<AShadyportFieldCache> It(World);It;++It)
        {
            ++Boxes;
            bool Near=false;
            for (auto P=World->GetPlayerControllerIterator();P;++P)
                if (P->IsValid() && P->Get()->GetPawn() && It->GetDistanceTo(P->Get()->GetPawn())<=8000.f) { Near=true; break; }
            if (Near) continue;
            ++Far;
            Ticking+=It->IsActorTickEnabled();
            Awake+=It->NetDormancy!=DORM_DormantAll;
        }
    }
    ConsoleCommand(FString(TEXT("csvprofile "))+Arg);
    UE_LOG(LogTemp,Display,TEXT("HEIST_PERF phase=%s players=%d sites=%d boxes=%d far=%d ticking=%d awake=%d"),
        *Arg,GS->PlayerArray.Num(),Sites,Boxes,Far,Ticking,Awake);
}
#endif
