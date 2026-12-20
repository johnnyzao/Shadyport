// Inside Probe(), in the city branch after HeistTierThree.inl. No test RPC.
#if !UE_BUILD_SHIPPING
if (Verb==TEXT("bank") && !GS->Block && IsLocalController() &&
    FParse::Param(FCommandLine::Get(),TEXT("HeistTest")) &&
    FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
    FParse::Param(FCommandLine::Get(),TEXT("multiprocess")))
{
    TArray<FString> Args;
    Arg.ParseIntoArrayWS(Args);
    if (Args.Num()!=4) return;
    const int32 Seq=FCString::Atoi(*Args[0]), Id=FCString::Atoi(*Args[2]), Index=FCString::Atoi(*Args[3]);
    const FString& Op=Args[1];
    constexpr int32 Site=36, Gold=130;
    if (Index<0 || Index>19) return;
    FString BindAddress;
    const bool Local=Id==INDEX_NONE;
    if (Local)
    {
        if (World->GetNetMode()!=NM_Client || World->URL.Host!=TEXT("127.0.0.1")) return;
    }
    else if (!HasAuthority() || World->GetNetMode()!=NM_ListenServer ||
        !FParse::Value(FCommandLine::Get(),TEXT("MULTIHOME="),BindAddress) || BindAddress!=TEXT("127.0.0.1")) return;

    AShadyportHouse* Home=nullptr;
    for (TActorIterator<AShadyportHouse> It(World);It;++It)
        if (It->SiteId==Site)
        {
            if (Home) return;
            Home=*It;
        }
    AHeistSecurity* Security=nullptr;
    if (Home)
        for (TActorIterator<AHeistSecurity> It(World);It;++It)
            if (It->GetOwner()==Home) Security=*It;
    if (Local)
    {
        auto* PawnBody=Cast<AShadyportCharacter>(GetPawn());
        if (!PawnBody) return;
        if (Op==TEXT("south")) { SetControlRotation(FShadyportAuthoring::Site(World,Site).Face(-90)); Key(EKeys::W,true); }
        else if (Op==TEXT("press") || Op==TEXT("release")) Key(EKeys::LeftMouseButton,Op==TEXT("press"));
        else if (Op!=TEXT("local")) return;
        const auto* Nearby=AShadyportFieldCache::Nearby(*PawnBody);
        UE_LOG(LogTemp,Display,TEXT("BANK seq=%d ok=1 pid=%d index=%d near=%d person=%d gate=%d jam=%d ready=%d gold=%d speed=%.0f"),
            Seq,PS->GetPlayerId(),Index,int32(Nearby && Nearby->HeistSite==Site && Nearby->FurnitureIndex==Index),
            int32(Nearby && Nearby->Kind==AShadyportFieldCache::Person),int32(Security && Security->GateReady()),
            int32(Security && Security->DrillJammed()),int32(Security && Security->GoldReady()),int32(HasHeistGold()),
            double(PawnBody->SprintSpeed()));
        return;
    }

    AShadyportPlayerController* Subject=nullptr;
    for (TActorIterator<AShadyportPlayerController> It(World);It;++It)
    {
        const auto* Identity=It->GetPlayerState<AShadyportPlayerState>();
        if (Identity && Identity->GetPlayerId()==Id && Identity->Profile==ShadyportCity::Thief) Subject=*It;
    }
    auto* Body=Subject ? Cast<AShadyportCharacter>(Subject->GetPawn()) : nullptr;
    if (!Body || !Subject->bFieldReady || !Security || !Home || Home->Security.Get()!=Security) return;
    // Continue observing the same body after the only gold bar has left it.
    static TWeakObjectPtr<AShadyportFieldCache> Evidence;
    AShadyportFieldCache *Box=nullptr, *Drop=nullptr;
    int32 Deposits=0;
    for (TActorIterator<AShadyportFieldCache> It(World);It;++It)
    {
        if (It->Kind==AShadyportFieldCache::Person && ShadyportFieldGrid::Units(It->Stock,Gold))
        {
            if (Drop) return;
            Drop=*It;
        }
        if (It->HeistSite!=Site) continue;
        if (It->GetOwner()!=Home) return;
        if (It->FurnitureIndex>=1 && It->FurnitureIndex<=12) Deposits|=1<<(It->FurnitureIndex-1);
        if (It->FurnitureIndex==Index)
        {
            if (Box) return;
            Box=*It;
        }
    }
    if (Drop) Evidence=Drop;
    else if (Evidence.IsValid() && Evidence->GetWorld()==World) Drop=Evidence.Get();
    if (!Box) return;
    const FVector Gate=Index<4 ? FTierFourLayout::Door(Site,Index) : FVector::ZeroVector;
    const FVector Floor=FTierFourLayout::Floor(Site);
    const auto Frame=FShadyportAuthoring::Site(World,Site);
    bool Ok=Op==TEXT("read");
    if (!Subject->FieldAuthorityMode && !Subject->OpeningFurniture.IsValid() && !Body->Out())
    {
        if (Op==TEXT("kit") && !ShadyportFieldGrid::Units(Subject->FieldPack,108) &&
            !ShadyportFieldGrid::Units(Subject->FieldPack,106))
            Ok=Subject->GrantHeistItem(108) && Subject->GrantHeistItem(106) && Subject->GrantHeistItem(100);
        if (Op==TEXT("fall") && Subject->HasHeistGold() && Security->GoldReady())
        {
            World->GetAuthGameMode<AShadyportGameMode>()->Eliminate(Body);
            Ok=Body->Out() && !Subject->HasHeistGold();
        }
        FVector Spot;
        bool Move=true;
        if (Index<4 && (Op==TEXT("outside") || Op==TEXT("inside")))
            Spot=Frame.Out(Gate+FVector(0,(Index==1 ? 1 : -1)*(Op==TEXT("outside") ? 110 : -110),96));
        else if (Op==TEXT("place") && (Index==1 || Index==13 || Index==14 || Index==15 || Index>=17))
            Spot=Box->GetActorLocation()+Frame.Turn(FVector(Index==1 ? -130 : 130,Index==13 || Index==14 ? -30 : 0,42));
        else if (Op==TEXT("drop") && Drop && FVector::DistSquared(Frame.In(Drop->GetActorLocation()),Floor)<FMath::Square(1200.))
            Spot=Drop->GetActorLocation()+Frame.Turn(FVector(85,0,96));
        else Move=false;
        if (Move)
        {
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
    int32 Uses=0;
    for (const auto& Item : Subject->FieldPack) if (Item.Kind==106) Uses+=Item.DrillUses;
    const FVector Pos=Frame.In(Body->GetActorLocation());
    const auto* Nearby=AShadyportFieldCache::Nearby(*Body);
    UE_LOG(LogTemp,Display,TEXT("BANK seq=%d ok=%d pid=%d index=%d near=%d person=%d deposits=%d stock=%s pack=%s drop=%s gold=%d speed=%.0f ammo=%d value=%d uses=%d gate=%d jam=%d progress=%.3f ready=%d code=%d,%d,%d alarm=%d due=%.3f time=%.3f door=%d gx=%.0f gy=%.0f gz=%.0f x=%.0f y=%.0f z=%.0f"),
        Seq,int32(Ok),Id,Index,int32(Nearby==Box),int32(Drop && Nearby==Drop),Deposits,*Encode(Box->Stock),
        *Encode(Subject->FieldPack),Drop ? *Encode(Drop->Stock) : TEXT("-"),int32(Subject->HasHeistGold()),
        double(Body->SprintSpeed()),Body->Ammo(),Subject->FieldLootValue(),Uses,int32(Security->GateReady()),
        int32(Security->DrillJammed()),double(Security->DrillProgress()),int32(Security->GoldReady()),
        Security->TestVaultSymbol(0),Security->TestVaultSymbol(1),Security->TestVaultSymbol(2),
        int32(Home->Cycle.Alert.State),double(Home->Cycle.Alert.Due),double(World->GetTimeSeconds()),
        int32(Index<4 && Security->DoorOpen(Index)),Gate.X,Gate.Y,Gate.Z,Pos.X,Pos.Y,Pos.Z);
    return;
}
#endif
