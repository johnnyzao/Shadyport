    // Included at the end of CashTick so the probe can sample the updated meshes.
    static const bool bCashProbe=FParse::Param(FCommandLine::Get(),TEXT("CashProbe"));
    if (!bCashProbe) return;

    struct FCashProbeStep
    {
        bool bRefill;
        int32 Start;
        int32 Table;
        int32 Total;
        int32 Instances;
        bool bHold;
        const TCHAR* Shot;
    };
    static const FCashProbeStep Usual[]={
        // One pickup, four held in a row, two held from one end of the table to the other, a short table, the loose bundles and a refill.
        {false,-1,2050000,2100000,41,false,TEXT("one-taken.png")},
        {false,-1,1850000,2100000,37,true,nullptr},
        {false,1700000,1600000,1950000,32,true,nullptr},
        {false,765000,715000,1115000,14,false,TEXT("short-table.png")},
        {false,15000,0,415000,0,false,TEXT("empty-table.png")},
        {true,-1,2050000,2515000,41,false,nullptr},
    };
    static const FCashProbeStep Places[]={
        {false,-1,2050000,2100000,41,false,nullptr},
        {false,1250000,1200000,1300000,24,false,nullptr},
        {false,1450000,1400000,1550000,28,false,nullptr},
        {false,2050000,2000000,2200000,40,false,nullptr},
    };
    static const TArrayView<const FCashProbeStep> Steps=FParse::Param(FCommandLine::Get(),TEXT("CashProbePlaces"))
        ? MakeArrayView(Places) : MakeArrayView(Usual);
    struct FCashProbeState
    {
        FString Shots,Skin;
        int32 Step=0;
        double Deadline=0;
        double ExitAt=0;
        bool bPositioned=false;
        bool bStarted=false;
        bool bReleased=false;
        bool bSawGrip=false;
        bool bStartShot=false;
        int32 Capture=0;
        bool bFailed=false;
    };
    static FCashProbeState Probe;
    const double ProbeTime=World->GetTimeSeconds();
    if (Probe.bFailed) return;
    if (Probe.ExitAt)
    {
        if (ProbeTime>=Probe.ExitAt) FPlatformMisc::RequestExit(false);
        return;
    }

    auto Fail=[&](const TCHAR* Reason)
    {
        UE_LOG(LogTemp,Error,TEXT("CASH_PROBE FAIL step=%d reason=%s table=%d pocket=%d pile=%d hand=%d"),
            Probe.Step+1,Reason,CashBalance,PocketCash(),CashPile->GetInstanceCount(),int32(Runner.Loot.Object.IsValid()));
        Probe.bFailed=true;
        FPlatformMisc::RequestExit(false);
    };
    auto Press=[&](FKey Key,EInputEvent Event)
    {
        return InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
            Key,Event,Event==IE_Pressed ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
    };

    if (!Probe.bPositioned)
    {
        if (ProbeTime<2.) return;
        if (!World->GetGameViewport() || !World->GetGameViewport()->Viewport)
        {
            Fail(TEXT("missing game viewport"));
            return;
        }
        FParse::Value(FCommandLine::Get(),TEXT("CashProbeShots="),Probe.Shots);
        FParse::Value(FCommandLine::Get(),TEXT("CashProbeSkin="),Probe.Skin);
        const FTransform ProbeDesk=CashDesk->GetActorTransform();
        const FVector PlayerLocal=ProbeDesk.InverseTransformPosition(Runner.GetActorLocation());
        const FRotator Facing(-24.,ProbeDesk.Rotator().Yaw,0.);
        Runner.GetCharacterMovement()->StopMovementImmediately();
        Runner.SetActorLocationAndRotation(ProbeDesk.TransformPosition(FVector(-65.,0.,PlayerLocal.Z)),
            FRotator(0.,Facing.Yaw,0.));
        SetControlRotation(Facing);
        // The weapon goes to the left hand, so the right one picks up.
        if (FParse::Param(FCommandLine::Get(),TEXT("CashProbeLeft")))
        {
            Runner.PerspectiveOptions.bShoulderFlipped=true;
        }
        Probe.bPositioned=true;
        Probe.Deadline=ProbeTime+30.;
        return;
    }
    // Converge from the shoulder camera. A fixed pitch can miss the money at arm's length.
    if (!Probe.bStarted && !bCashNear)
    {
        const FShadyportInteractionRay View(Runner);
        const FVector AimAt=CashDesk->GetActorTransform().TransformPosition(FVector(12,0,4));
        SetControlRotation((AimAt-View.Origin).Rotation());
    }
    if (ProbeTime>Probe.Deadline)
    {
        Fail(TEXT("timed out waiting for the interaction"));
        return;
    }

    const FCashProbeStep& Step=Steps[Probe.Step];
    if (!Probe.bStarted)
    {
        if (!bCashNear || FScreenshotRequest::IsScreenshotRequested()) return;
        if (Probe.Step==0)
        {
            if (ProbeTime<Probe.Deadline-29.) return; // Let the weapon settle in its hand.
            if (CashBalance!=CashDeskSim::Cap || PocketCash() || CashPile->GetInstanceCount()!=CashDeskSim::Slots)
            {
                Fail(TEXT("the practice table must start full and the pocket empty"));
                return;
            }
            if (!Probe.Shots.IsEmpty() && !Probe.bStartShot)
            {
                Probe.bStartShot=true;
                Runner.SetActorHiddenInGame(true); // The runner covers half of the table.
                FScreenshotRequest::RequestScreenshot(Probe.Shots/TEXT("full-table.png"),true,false);
                return;
            }
        }
        Runner.SetActorHiddenInGame(false);
        if (Step.Start>=0 && CashBalance!=Step.Start)
        {
            CashBalance=Step.Start;
            bCashDirty=true;
            return;
        }
        if (Step.bRefill)
        {
            Press(EKeys::T,IE_Pressed);
            Press(EKeys::T,IE_Released);
            if (CashBalance!=0) { Fail(TEXT("T refilled the table")); return; }
            CashBalance=CashDeskSim::Cap;
            bCashDirty=true;
        }
        if (CashBalance+PocketCash()!=Step.Total || !Press(EKeys::E,IE_Pressed))
        {
            Fail(TEXT("wrong starting funds or key was not consumed"));
            return;
        }
        if (!Step.bHold) Press(EKeys::E,IE_Released);
        Probe.bStarted=true;
        Probe.bReleased=!Step.bHold;
        Probe.bSawGrip=false;
        Probe.Deadline=ProbeTime+(Step.bHold ? 50. : 6.);
        return;
    }

    if (CashBalance+PocketCash()!=Step.Total)
    {
        Fail(TEXT("a transfer did not conserve credits"));
        return;
    }
    if (CashAmount && ShadyportLootGesture::Phase(Runner)>=0.)
    {
        const double Phase=ShadyportLootGesture::Phase(Runner);
        if (!Probe.Shots.IsEmpty() && Probe.Step==0 && !FScreenshotRequest::IsScreenshotRequested())
        {
            constexpr double Beats[]={.08,.18,.27,.38,.47,.56,.70,.88};
            if (Probe.Capture<8 && Phase>=Beats[Probe.Capture])
            {
                const FString Filename=FString::Printf(TEXT("pickup-%d.png"),++Probe.Capture);
                FScreenshotRequest::RequestScreenshot(Probe.Shots/Filename,false,false);
            }
        }
        if (!Probe.Skin.IsEmpty())
        {
            const FString Timing=FString::Printf(TEXT("%.5f %.6f\n"),ProbeTime,Phase);
            FFileHelper::SaveStringToFile(Timing,*(Probe.Skin/TEXT("cadence.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
        }
    }
    if (!Probe.Skin.IsEmpty() && Runner.GetMesh())
    {
        // Controller tick precedes the animation update. Read both objects after skinning.
        static FDelegateHandle Pending;
        if (Pending.IsValid()) FCoreDelegates::OnEndFrame.Remove(Pending);
        Pending=FCoreDelegates::OnEndFrame.AddLambda([Weak=TWeakObjectPtr<AShadyportCharacter>(&Runner),
            Folder=Probe.Skin,SampleStep=Probe.Step,ProbeTime,Desk,
            Amount=CashAmount,bCaptured=false]() mutable
        {
            // Removing this delegate inside the callback destroys its captured folder.
            // Retire it on the next controller tick, even when frames are skipped.
            if (bCaptured) return;
            bCaptured=true;
            auto* Pawn=Weak.Get();
            if (!Pawn || !Pawn->GetMesh()) return;
            auto& Body=*Pawn->GetMesh();
            const auto* Object=Pawn->Loot.Object.Get();
            const bool bShown=Object && Object->IsVisible();
            FTransform CentrePose=FTransform::Identity;
            if (bShown)
            {
                const auto& Notes=*Object->GetStaticMesh();
                CentrePose=FTransform(FRotator(0,90,0))*FTransform(ShadyportLootGesture::Turn(Notes).Inverse())*Object->GetComponentTransform();
                CentrePose.SetLocation(Object->GetComponentTransform().TransformPosition(Notes.GetBoundingBox().GetCenter()));
            }
            ShadyportPoseSkin::Dump(*Pawn,Body,Folder,TEXT("withdraw"),SampleStep,ProbeTime);
            for (USceneComponent* Child:Body.GetAttachChildren())
            {
                if (!Child || !Child->ComponentHasTag(TEXT("ShadyportStreet")) || !Cast<USkeletalMeshComponent>(Child)) continue;
                const auto& Frame=Child->GetComponentTransform();
                const auto Relative=[&](const FTransform& Transform)
                {
                    const FTransform Rel=Transform.GetRelativeTransform(Frame);
                    const FVector Centre=Rel.GetLocation();
                    const FQuat Q=Rel.GetRotation();
                    return FString::Printf(TEXT("%.4f %.4f %.4f %.6f %.6f %.6f %.6f"),Centre.X,Centre.Y,Centre.Z,Q.X,Q.Y,Q.Z,Q.W);
                };
                const FString Row=FString::Printf(TEXT("%.5f %d %.3f %.3f %s %s\n"),ProbeTime,bShown ? Amount : 0,
                    bShown ? 1. : 0.,ShadyportCashRules::Height(FMath::Max(1,Amount)),*Relative(CentrePose),*Relative(Desk));
                FFileHelper::SaveStringToFile(Row,*(Folder/TEXT("cash.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
                break;
            }
        });
    }
    if (const auto* Object=Runner.Loot.Object.Get(); Object && Object->IsVisible())
    {
        // It never leaves the reach of the runner and always fits the hand.
        if (FVector::Dist(Object->Bounds.Origin,Runner.GetActorLocation())>170. || Object->Bounds.BoxExtent.GetMax()>40.)
        {
            Fail(TEXT("the object is far from the runner or too large"));
            return;
        }
        Probe.bSawGrip=true;
    }
    if (CashBalance!=Step.Table) return;
    if (!Probe.bReleased)
    {
        Press(EKeys::E,IE_Released);
        Probe.bReleased=true;
    }
    if (CashAmount || bCashTaking) return;
    if (!Probe.bSawGrip || CashPile->GetInstanceCount()!=Step.Instances ||
        CashLoose->GetInstanceCount()!=ShadyportCashRules::Count(Step.Table%ShadyportCashRules::Stack))
    {
        Fail(TEXT("the final meshes or sampled grip did not match the transfer"));
        return;
    }
    UE_LOG(LogTemp,Display,TEXT("CASH_PROBE CHECK step=%d table=%d pocket=%d pile=%d"),
        Probe.Step+1,CashBalance,PocketCash(),CashPile->GetInstanceCount());
    if (Step.Shot && !Probe.Shots.IsEmpty())
        FScreenshotRequest::RequestScreenshot(Probe.Shots/Step.Shot,true,false);

    ++Probe.Step;
    Probe.bStarted=false;
    Probe.Deadline=ProbeTime+5.;
    if (Probe.Step==Steps.Num())
    {
        UE_LOG(LogTemp,Display,TEXT("CASH_PROBE PASS"));
        Probe.ExitAt=ProbeTime+.25;
    }
