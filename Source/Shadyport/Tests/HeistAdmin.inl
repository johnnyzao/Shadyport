#if !UE_BUILD_SHIPPING
if (Verb==TEXT("testheistadmin") && Arg.IsNumeric() && AdminMode() && GetNetMode()==NM_Standalone &&
    FParse::Param(FCommandLine::Get(),TEXT("HeistTest")) && FParse::Param(FCommandLine::Get(),TEXT("unattended")))
{
    auto* Subject=Cast<AShadyportCharacter>(GetPawn());
    if (!Subject || !FieldReady()) return;
    FShadyportAdminMenu::FEntry Entry;
    Entry.Kind=FShadyportAdminMenu::TestAction;
    Entry.Index=FCString::Atoi(*Arg);
    if (Entry.Index<711000 || Entry.Index>715004) return;
    auto& Panel=AdminMenu();
    Panel.Status.Reset();
    Panel.Apply(*this,*Subject,Entry,false);
    int32 State=-1;
    for (TActorIterator<AShadyportHouse> It(World);It;++It)
        if (It->SiteId==0) State=It->SiteStatus;
    UE_LOG(LogTemp,Display,TEXT("HEIST_ADMIN index=%d state=%d spawned=%d msg=%s end=1"),
        Entry.Index,State,Panel.SpawnedCount(),*Panel.Status);
}
#endif
