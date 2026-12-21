// Inside Probe(), after HeistNetwork.inl. Input and inventory clicks use the H1 probe.
#if !UE_BUILD_SHIPPING
if (Verb==TEXT("tier1") && !GS->Block && IsLocalController() && HasAuthority() &&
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
    if (!Runner) return;
    const FVector Before=Runner->GetActorLocation();
    bool Ok=Op==TEXT("read");
    if (Op==TEXT("go") || Op==TEXT("halt"))
    {
        WalkingPawn.Reset();
        if (Op==TEXT("go"))
        {
            WalkGoal=FVector(Site,Index,Before.Z);
            WalkingPawn=Runner;
            SetControlRotation((WalkGoal-Before).Rotation());
        }
        Key(EKeys::W,WalkingPawn.IsValid());
        Ok=true;
    }
    if ((Op==TEXT("door") || Op==TEXT("place")) && Site>=0 && Site<11 && Index>=0 && Index<3)
    {
        const auto Frame=FShadyportAuthoring::Site(World,Site);
        FBox Bounds(ForceInit);
        AShadyportFieldCache* Boxes[3]={};
        for (TActorIterator<AShadyportFieldCache> It(World);It;++It)
        {
            const auto* Home=Cast<AShadyportHouse>(It->GetOwner());
            if (!Home || Home->SiteId!=Site) continue;
            const int32 Slot=It->FurnitureIndex;
            if (Slot<0 || Slot>=3 || Boxes[Slot]) return;
            Boxes[Slot]=*It;
            Bounds+=Frame.In(It->GetActorLocation());
        }
        if (Boxes[0] && Boxes[1] && Boxes[2])
        {
            const FVector Target=Frame.In(Boxes[Index]->GetActorLocation());
            const FVector Inward=(Bounds.GetCenter()-Target).GetSafeNormal2D();
            FVector Spot=Target+Inward*145.;
            // Front wall is 170 cm before the drawers, 150 cm before a register.
            if (Op==TEXT("door"))
            {
                Spot.X=Bounds.GetCenter().X;
                Spot.Y=Bounds.Min.Y-(Site<6 ? 275. : 255.);
            }
            Spot.Z=Bounds.Min.Z+(Site<6 ? 76. : 48.);
            Ok=Runner->SetActorLocation(Frame.Out(Spot),false,nullptr,ETeleportType::TeleportPhysics);
            SetControlRotation(Frame.Face(Op==TEXT("door") ? 90 : (-Inward).Rotation().Yaw));
        }
    }
    if (Op==TEXT("market"))
    {
        const FTransform Shop=ShadyportMaps::Shop(World,0);
        Ok=Runner->SetActorLocation(Shop.TransformPosition(ShadyportCity::Market-FVector(145,0,-12)),false,nullptr,ETeleportType::TeleportPhysics);
        SetControlRotation(Shop.Rotator());
    }
    if (Op==TEXT("buy") && bShop && ShopTab==0 && ShopRow==0)
    {
        Key(EKeys::Enter,true);
        Key(EKeys::Enter,false);
        Ok=true;
    }
    const auto* Box=AShadyportFieldCache::Nearby(*Runner);
    const auto* OwnerHouse=Box ? Cast<AShadyportHouse>(Box->GetOwner()) : nullptr;
    FString Stock;
    if (OwnerHouse)
        for (const auto& Item : Box->Stock)
            Stock+=FString::Printf(TEXT("%d:%d:%d:%d,"),Item.Id,int32(Item.Kind),Item.Count,int32(Item.Cell));
    UE_LOG(LogTemp,Display,TEXT("TIER1 seq=%d ok=%d site=%d slot=%d stock=%s loot=%d credits=%d bag=%d owned=%d equipped=%d price=%d shop=%d walking=%d speed=%.1f distance=%.1f time=%.3f"),
        Seq,int32(Ok),OwnerHouse ? OwnerHouse->SiteId : -1,Box ? int32(Box->FurnitureIndex) : -1,
        Stock.IsEmpty() ? TEXT("-") : *Stock,FieldLootValue()+Goods().Value(),Wallet.Credits,Wallet.Pack,
        int32(Wallet.Has(ShadyportTrade::Duffel1)),int32(PS->MarketPack),ShadyportTrade::Price[ShadyportTrade::Duffel1],
        int32(bShop),int32(WalkingPawn.IsValid()),Runner->GetVelocity().Size2D(),FVector::Dist2D(Before,Runner->GetActorLocation()),GS->GetServerWorldTimeSeconds());
}
#endif
