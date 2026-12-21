// Included inside the city branch of Probe(), after HeistTierTwo.inl.
#if !UE_BUILD_SHIPPING
if (Verb==TEXT("tier3") && !GS->Block && IsLocalController() &&
    FParse::Param(FCommandLine::Get(),TEXT("HeistTest")) &&
    FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
    FParse::Param(FCommandLine::Get(),TEXT("multiprocess")))
{
    TArray<FString> Args;
    Arg.ParseIntoArrayWS(Args);
    if (Args.Num()!=5) return;
    const int32 Seq=FCString::Atoi(*Args[0]), Id=FCString::Atoi(*Args[2]);
    const FString& Op=Args[1];
    const int32 Site=FCString::Atoi(*Args[3]), Index=FCString::Atoi(*Args[4]);
    if (Site<31 || Site>34 || Index<0 || Index>=8 || Index>=BayHeists::Containers(Site)) return;

    AShadyportHouse* Home=nullptr;
    for (TActorIterator<AShadyportHouse> It(World);It;++It)
        if (It->SiteId==Site)
        {
            if (Home) return;
            Home=*It;
        }
    if (!Home) return;
    if (Id==INDEX_NONE)
    {
        if (Op==TEXT("south"))
        {
            SetControlRotation(FShadyportAuthoring::Site(World,Site).Face(-90));
            Key(EKeys::W,true);
        }
        else if (Op!=TEXT("local")) return;
        const auto* LocalBody=Cast<AShadyportCharacter>(GetPawn());
        const auto* Nearby=LocalBody ? AShadyportFieldCache::Nearby(*LocalBody) : nullptr;
        // A camera may refresh the same report with the thief's position after dispatch.
        const bool Notice=ReportUntil>0 &&
            FVector::DistSquared(FShadyportAuthoring::Site(World,Site).In(Report),FTierThreeLayout::Floor(Site))<FMath::Square(1200.);
        UE_LOG(LogTemp,Display,TEXT("TIER3 seq=%d ok=1 pid=%d site=%d index=%d near=%d report=%d status=%d"),
            Seq,PS->GetPlayerId(),Site,Index,int32(Nearby && Nearby->HeistSite==Site && Nearby->FurnitureIndex==Index),
            int32(Notice),int32(Home->SiteStatus));
        return;
    }

    FString BindAddress;
    if (!HasAuthority() || World->GetNetMode()!=NM_ListenServer ||
        !FParse::Value(FCommandLine::Get(),TEXT("MULTIHOME="),BindAddress) || BindAddress!=TEXT("127.0.0.1")) return;
    AShadyportPlayerController* Subject=nullptr;
    for (TActorIterator<AShadyportPlayerController> It(World);It;++It)
    {
        const auto* Identity=It->GetPlayerState<AShadyportPlayerState>();
        if (Identity && Identity->GetPlayerId()==Id && Identity->Profile==ShadyportCity::Thief) Subject=*It;
    }
    auto* Body=Subject ? Cast<AShadyportCharacter>(Subject->GetPawn()) : nullptr;
    auto* Security=Home->Security.Get();
    const auto* ThiefState=Subject ? Subject->GetPlayerState<AShadyportPlayerState>() : nullptr;
    if (!Body || !ThiefState || !Security || !Subject->bFieldReady) return;
    AShadyportFieldCache* Box=nullptr;
    for (TActorIterator<AShadyportFieldCache> It(World);It;++It)
        if (It->HeistSite==Site && It->FurnitureIndex==Index)
        {
            if (Box || It->GetOwner()!=Home) return;
            Box=*It;
        }
    if (!Box || (!Index && !Home->SitePoint.Equals(Box->GetActorLocation(),2.))) return;
    const bool IsDoor=Index<2 || (Site==31 && Index==2);
    const auto Frame=FShadyportAuthoring::Site(World,Site);
    const FVector Gate=IsDoor ? FTierThreeLayout::Door(Site,Index) : FVector::ZeroVector;
    const int32 Outward=Index==1 ? 1 : -1;
    const int32 Tool=Site==31 ? BayHeists::MedicalPass : Site==34 ? BayHeists::PickKind : BayHeists::CrowbarKind;
    bool Ok=Op==TEXT("read");
    if (Op==TEXT("lock") && Home->SiteStatus==2 && Home->CloseAt>0)
    {
        Home->TestLockdown();
        Ok=Home->CloseAt==0;
    }
    if (!Subject->FieldAuthorityMode && !Subject->OpeningFurniture.IsValid())
    {
        if (Op==TEXT("tool") && !ShadyportFieldGrid::Units(Subject->FieldPack,Tool))
        {
            auto* Game=World->GetAuthGameMode<AShadyportGameMode>();
            Ok=Game && ShadyportFieldGrid::AddUnits(Subject->FieldPack,Tool,1,false,[Game]{return Game->AllocateFieldItem();});
        }
        if ((Op==TEXT("place") && Index<2) || (IsDoor && (Op==TEXT("inside") || Op==TEXT("outside"))))
        {
            const FVector Spot=Op==TEXT("place") ? Box->GetActorLocation()+Frame.Turn(FVector(Index==1 ? -150 : 150,0,46)) :
                Frame.Out(Gate+FVector(0,Outward*(Op==TEXT("inside") ? -110 : 110),96));
            Ok=Body->SetActorLocation(Spot,false,nullptr,ETeleportType::TeleportPhysics);
            Body->ForceNetUpdate();
        }
    }
    const auto Encode=[](const TArray<FShadyportFieldItem>& Items)
    {
        FString Data;
        for (const auto& Entry : Items)
            Data+=FString::Printf(TEXT("%d:%d:%d:%d,"),Entry.Id,int32(Entry.Kind),Entry.Count,int32(Entry.Cell));
        return Data.IsEmpty() ? FString(TEXT("-")) : Data;
    };
    const auto& Lock=Home->Cycle.Locks[Index];
    const FVector Pos=Frame.In(Body->GetActorLocation());
    UE_LOG(LogTemp,Display,TEXT("TIER3 seq=%d ok=%d pid=%d site=%d index=%d near=%d open=%d progress=%.3f state=%d stock=%s pack=%s wanted=%d alarm=%d status=%d close=%.3f time=%.3f door=%d gx=%.0f gy=%.0f gz=%.0f x=%.0f y=%.0f z=%.0f cameras=%d"),
        Seq,int32(Ok),Id,Site,Index,int32(AShadyportFieldCache::Nearby(*Body)==Box),int32(Lock.Open),Lock.Progress,
        int32(Box->FurnitureState),*Encode(Box->Stock),*Encode(Subject->FieldPack),int32(ThiefState->bWanted),
        int32(Home->Cycle.Alert.State),int32(Home->SiteStatus),Home->CloseAt,double(World->GetTimeSeconds()),
        int32(IsDoor && Security->DoorOpen(Index)),Gate.X,Gate.Y,Gate.Z,Pos.X,Pos.Y,Pos.Z,
        int32(Security->CameraIntact(0) && Security->CameraIntact(1)));
}
#endif
