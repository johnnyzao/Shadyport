// Inside Probe(), after HeistTierOne.inl. Input stays in HeistNetwork.inl.
#if !UE_BUILD_SHIPPING
if (Verb==TEXT("tier2") && !GS->Block && IsLocalController() && HasAuthority() &&
    World->GetNetMode()==NM_ListenServer && PS->Profile==ShadyportCity::Thief &&
    FParse::Param(FCommandLine::Get(),TEXT("HeistTest")) &&
    FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
    FParse::Param(FCommandLine::Get(),TEXT("multiprocess")))
{
    FString BindAddress;
    if (!FParse::Value(FCommandLine::Get(),TEXT("MULTIHOME="),BindAddress) || BindAddress!=TEXT("127.0.0.1")) return;
    TArray<FString> Args;
    Arg.ParseIntoArrayWS(Args);
    if (Args.Num()!=4) return;
    const int32 Seq=FCString::Atoi(*Args[0]);
    const FString& Op=Args[1];
    const int32 Site=FCString::Atoi(*Args[2]), Index=FCString::Atoi(*Args[3]);
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    if (!Runner || Site<25 || Site>30 || Index<0 || Index>=BayHeists::Containers(Site)) return;

    AShadyportFieldCache* Box=nullptr;
    for (TActorIterator<AShadyportFieldCache> It(World);It;++It)
    {
        if (It->HeistSite!=Site || It->FurnitureIndex!=Index) continue;
        if (Box) return;
        Box=*It;
    }
    auto* Home=Box ? Cast<AShadyportHouse>(Box->GetOwner()) : nullptr;
    if (!Home || Home->SiteId!=Site) return;
    const auto& Lock=Home->Cycle.Locks[Index];
    bool Ok=Op==TEXT("read");
    if (Op==TEXT("place"))
    {
        // TierTwoLayout points are 50 cm above the floor, facing +/- X.
        const FVector Offset(Index==1 ? -145. : 145.,0.,46.);
        Ok=Runner->SetActorLocation(Box->GetActorLocation()+ShadyportMaps::Turn(World,Site,Offset),false,nullptr,ETeleportType::TeleportPhysics);
        SetControlRotation(FShadyportAuthoring::Site(World,Site).Face(Index==1 ? 0 : 180));
    }
    const bool Near=AShadyportFieldCache::Nearby(*Runner)==Box;
    if (Op==TEXT("tool") && Near && bFieldReady && !FieldOpen() && !OpeningFurniture.IsValid() && !Lock.Open)
    {
        // One missing tool for the current lock only. No arbitrary item or quantity.
        const int32 Required=BayHeists::ContainerAt(Site,Index).RequiredItem;
        const int32 Tool=Required==BayHeists::PolicePass ? BayHeists::DrillKind : Required;
        auto* Game=World->GetAuthGameMode<AShadyportGameMode>();
        if (Game && (Tool==BayHeists::PickKind || Tool==BayHeists::CrowbarKind || Tool==BayHeists::DrillKind) &&
            !ShadyportFieldGrid::Units(FieldPack,Tool))
            Ok=ShadyportFieldGrid::AddUnits(FieldPack,Tool,1,false,[Game]{return Game->AllocateFieldItem();});
    }
    FString Stock;
    for (const auto& Item : Box->Stock)
        Stock+=FString::Printf(TEXT("%d:%d:%d:%d,"),Item.Id,int32(Item.Kind),Item.Count,int32(Item.Cell));
    UE_LOG(LogTemp,Display,TEXT("TIER2 seq=%d ok=%d site=%d slot=%d near=%d request=%d mode=%d open=%d progress=%.3f state=%d stock=%s alarm=%d due=%.3f status=%d cameras=%.3f time=%.3f"),
        Seq,int32(Ok),Site,Index,int32(Near),FieldAuthorityRequest,int32(FieldLocalMode),int32(Lock.Open),
        Lock.Progress,int32(Box->FurnitureState),Stock.IsEmpty() ? TEXT("-") : *Stock,
        int32(Home->Cycle.Alert.State),Home->Cycle.Alert.Due,int32(Home->SiteStatus),
        Home->CamerasOffUntil,double(World->GetTimeSeconds()));
}
#endif
