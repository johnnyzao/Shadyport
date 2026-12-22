// Included inside Probe(), under the city branch. Only a local command file can drive this.
#if !UE_BUILD_SHIPPING
if (Verb==TEXT("heist") && !GS->Block && IsLocalController() &&
    FParse::Param(FCommandLine::Get(),TEXT("HeistTest")) &&
    FParse::Param(FCommandLine::Get(),TEXT("unattended")) &&
    FParse::Param(FCommandLine::Get(),TEXT("multiprocess")))
{
    TArray<FString> Tokens;
    Arg.ParseIntoArrayWS(Tokens);
    if (Tokens.Num()!=3 && Tokens.Num()!=4) return;
    const int32 Seq=FCString::Atoi(*Tokens[0]);
    const FString& Op=Tokens[1];
    const int32 Number=FCString::Atoi(*Tokens[2]);
    const auto EncodeItems=[](const TArray<FShadyportFieldItem>& Items)
    {
        FString Data;
        for (const auto& Entry : Items)
            Data+=FString::Printf(TEXT("%d:%d:%d:%d,"),Entry.Id,int32(Entry.Kind),Entry.Count,int32(Entry.Cell));
        return Data.IsEmpty() ? FString(TEXT("-")) : Data;
    };
    bool Ok=Op==TEXT("read");
    FString Server;
    FString BindAddress;
    if (HasAuthority() && World->GetNetMode()==NM_ListenServer &&
        FParse::Value(FCommandLine::Get(),TEXT("MULTIHOME="),BindAddress) && BindAddress==TEXT("127.0.0.1"))
    {
        for (TActorIterator<AShadyportHouse> It(World);It;++It)
        {
            if (It->SiteId!=0) continue;
            auto& Cycle=It->Cycle;
            if (Op==TEXT("sensor") && Cycle.RefillAt<0) { Cycle.HasSensor=true; Ok=true; }
            // Advance only the deadline. The production timer, proximity check and roll still run.
            if (Op==TEXT("expire") && Cycle.RefillAt>World->GetTimeSeconds())
            {
                Cycle.RefillAt=World->GetTimeSeconds();
                Ok=true;
            }
            Server+=FString::Printf(TEXT(" alarm=%d alarm_at=%.3f locks=%d%d%d due=%.2f"),
                int32(Cycle.Alert.State),Cycle.Alert.Due,int32(Cycle.Locks[0].Open),int32(Cycle.Locks[1].Open),
                int32(Cycle.Locks[2].Open),Cycle.RefillAt-World->GetTimeSeconds());
            for (TActorIterator<AShadyportFieldCache> Box(World);Box;++Box)
                if (Box->GetOwner()==*It)
                    Server+=FString::Printf(TEXT(" box%d=%s"),Box->FurnitureIndex,*EncodeItems(Box->Stock));
        }
        for (TActorIterator<AShadyportPlayerController> It(World);It;++It)
        {
            const auto* Identity=It->GetPlayerState<AShadyportPlayerState>();
            APawn* Body=It->GetPawn();
            if (!Identity || !Body || Identity->Profile!=ShadyportCity::Thief) continue;
            Server+=FString::Printf(TEXT(" bag%d=%s"),Identity->GetPlayerId(),*EncodeItems(It->FieldPack));
            if (Number!=Identity->GetPlayerId()) continue;
            FVector Spot;
            if (Op==TEXT("door")) Spot={-500,77045,501};
            else if (Op==TEXT("left")) Spot={-345,77428,501};
            else if (Op==TEXT("right")) Spot={-345,77572,501};
            else if (Op==TEXT("drawer")) Spot={-655,77320,501};
            else if (Op==TEXT("safe")) Spot={-655,77680,501};
            else if (Op==TEXT("away")) Spot={14600,500,100};
            else if (Op==TEXT("quay")) Spot={14600,0,100};
            else continue;
            // Spots are authored in the Bay. Other maps turn them with the house or the quay.
            Spot=Op==TEXT("away") || Op==TEXT("quay") ? ShadyportMaps::Quay(World,0).TransformPosition(Spot) :
                ShadyportMaps::Site(World,0,FHouseLayout::Floor()).TransformPosition(Spot-FHouseLayout::Floor());
            Ok=Body->SetActorLocation(Spot,false,nullptr,ETeleportType::TeleportPhysics);
            Body->ForceNetUpdate();
        }
    }
    // Look at a piece of furniture for a capture. The number is the yaw in the house's own frame.
    if (Op==TEXT("look") && GetPawn())
    {
        FRotator Aim=FShadyportAuthoring::Near(World,GetPawn()->GetActorLocation()).Face(Number);
        Aim.Pitch=-16;
        SetControlRotation(Aim);
        Ok=true;
    }
    if (Op==TEXT("enter") || Op==TEXT("walk") || Op==TEXT("walkquay"))
    {
        SetControlRotation(FShadyportAuthoring::Near(World,GetPawn()->GetActorLocation()).Face(Op==TEXT("enter") ? 90 : 0));
        if (Op==TEXT("walkquay")) GetPawn()->Tags.AddUnique(TEXT("HeistTestWalkQuay"));
        Key(EKeys::W,true);
        Ok=true;
    }
    if (Op==TEXT("stop")) { GetPawn()->Tags.Remove(TEXT("HeistTestWalkQuay")); Key(EKeys::W,false); Ok=true; }
    if (Op==TEXT("use")) { Key(EKeys::E,Number!=0); Ok=true; }
    if (Op==TEXT("close")) { Key(EKeys::Escape,true); Key(EKeys::Escape,false); Ok=true; }
    if (Op==TEXT("down") || Op==TEXT("up"))
    {
        // Hit-test the actual UI, then send normal pointer and button input (as in FieldProbe).
        namespace UI=ShadyportFieldInventoryUI;
        const auto View=FieldView();
        int32 W=0,H=0;
        GetViewportSize(W,H);
        const float Scale=FMath::Min(W/1152.f,H/684.f);
        auto* Scene=World->GetGameViewport()->GetGameViewport();
        if (Scene && Scale>0 && View.Mode==UI::EMode::Loot)
        {
            const auto Matches=[&](FVector2D Pos)
            {
                const auto Hit=UI::Hit(View,W/Scale,H/Scale,Pos/Scale);
                return Hit.Zone==UI::EZone::External && Hit.Id==Number && Number>0;
            };
            const FGeometry Geometry=Scene->GetCachedGeometry();
            for (int32 Y=8;Y<H && !Ok;Y+=8)
                for (int32 X=8;X<W && !Ok;X+=8)
                {
                    const FVector2D Pt(X,Y);
                    if (!Matches(Pt) || !Matches(Pt-FVector2D(5,5)) || !Matches(Pt+FVector2D(5,5))) continue;
                    const FVector2D Pos=Geometry.LocalToAbsolute(Pt*Geometry.GetLocalSize()/FVector2D(W,H));
                    const TSet<FKey> Buttons;
                    Scene->OnMouseMove(Geometry,FPointerEvent(0,Pos,Pos,Buttons,EKeys::Invalid,0,FModifierKeysState()));
                    FVector2D Actual;
                    if (!GetMousePosition(Actual.X,Actual.Y) || !Matches(Actual)) break;
                    const bool Down=Op==TEXT("down");
                    if (!Down && (FieldPressed!=Number || !bFieldPointerDown)) break;
                    // A short, bounded client-only barrier keeps both replicas at the pressed
                    // snapshot until release. Probe timers otherwise differ by up to 250 ms.
                    if (!Down && Tokens.Num()==4 && World->GetNetMode()==NM_Client)
                    {
                        const int64 Deadline=FCString::Atoi64(*Tokens[3]);
                        const int64 Remaining=Deadline-FDateTime::UtcNow().GetTicks();
                        if (Remaining<0 || Remaining>8000000) break;
                        FPlatformProcess::Sleep(float(Remaining)/10000000.f);
                        UE_LOG(LogTemp,Display,TEXT("HEIST_RELEASE seq=%d ticks=%lld"),Seq,FDateTime::UtcNow().GetTicks());
                    }
                    Key(EKeys::LeftMouseButton,Down);
                    Ok=Down ? bFieldPointerDown && FieldPressed==Number : !bFieldPointerDown;
                }
        }
    }
    const auto* CharacterPawn=Cast<AShadyportCharacter>(GetPawn());
    const auto* NearBox=CharacterPawn ? AShadyportFieldCache::Nearby(*CharacterPawn) : nullptr;
    const FVector Here=GetPawn()->GetActorLocation();
    // Reported in the authored frame of the nearest piece, the same in every city.
    const FVector Local=FShadyportAuthoring::Near(World,Here).In(Here);
    UE_LOG(LogTemp,Display,TEXT("HEIST seq=%d ok=%d pid=%d job=%d ready=%d credits=%d x=%.0f y=%.0f z=%.0f near=%d furniture=%d mode=%d pack=%s ext=%s report=%d dispatched=%.3f time=%.3f%s"),
        Seq,int32(Ok),PS->GetPlayerId(),int32(PS->Profile),int32(bFieldReady && bHasBase),Wallet.Credits,
        Local.X,Local.Y,Local.Z,NearBox ? NearBox->FurnitureIndex : -1,NearBox ? int32(NearBox->FurnitureState) : -1,int32(FieldLocalMode),
        *EncodeItems(FieldPack),*EncodeItems(FieldExternal),
        int32(ReportUntil>0 && FShadyportAuthoring::Site(World,0).In(Report).Equals(FVector(-800,77320,425),2.)),
        ReportUntil-30.,GS->GetServerWorldTimeSeconds(),*Server);
}
#endif
