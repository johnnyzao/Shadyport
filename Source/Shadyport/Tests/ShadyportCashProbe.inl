    // Included at the end of CashTick so the probe can sample the updated meshes.
    static const bool bCashProbe=FParse::Param(FCommandLine::Get(),TEXT("CashProbe"));
    if (!bCashProbe || bCashHome) return;

    struct FCashProbeStep
    {
        FKey Key;
        int32 Table;
        int32 Total;
        int32 Instances;
        int32 Bundle;
        bool bHold;
        const TCHAR* Shot;
    };
    static const FCashProbeStep Steps[]={
        {EKeys::E,500000,550000,50,5,true,nullptr},
        {EKeys::E,550000,550000,50,5,false,TEXT("full-table.png")},
        {EKeys::R,500000,550000,50,5,false,nullptr},
        {EKeys::R,0,550000,0,5,true,nullptr},
        {EKeys::E,25000,25000,3,3,false,TEXT("partial-table.png")},
        {EKeys::R,0,25000,0,3,false,nullptr},
        {EKeys::E,10000,10000,1,1,false,nullptr},
        {EKeys::R,0,10000,0,1,false,nullptr},
        {EKeys::E,5000,5000,1,1,false,nullptr},
        {EKeys::R,0,5000,0,1,false,nullptr},
    };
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
            Probe.Step+1,Reason,CashBalance,PocketCash(),CashPile->GetInstanceCount(),CashHand->GetInstanceCount());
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
        Probe.bPositioned=true;
        Probe.Deadline=ProbeTime+5.;
        return;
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
            if (CashBalance || PocketCash() || CashPile->GetInstanceCount())
            {
                Fail(TEXT("practice table and pocket must start empty"));
                return;
            }
            for (int32 I=0;I<11;++I)
            {
                Press(EKeys::T,IE_Pressed);
                Press(EKeys::T,IE_Released);
            }
        }
        if (Step.Key==EKeys::E && Step.Total<550000)
        {
            ResetPatioInventory(Runner);
            if (!GrantFieldCash(Step.Total))
            {
                Fail(TEXT("could not seed the partial practice bundle"));
                return;
            }
        }
        if (CashBalance+PocketCash()!=Step.Total || !Press(Step.Key,IE_Pressed))
        {
            Fail(TEXT("wrong starting funds or key was not consumed"));
            return;
        }
        if (!Step.bHold) Press(Step.Key,IE_Released);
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
    if (Step.Key==EKeys::R && CashAmount && CashWeight>0)
    {
        const double Phase=ShadyportCashCadence::Phase(Runner);
        if (!Probe.Shots.IsEmpty() && Probe.Step==2 && !FScreenshotRequest::IsScreenshotRequested())
        {
            constexpr double Beats[]={.38,.50,94./151.};
            if (Probe.Capture<3 && Phase>=Beats[Probe.Capture])
            {
                const FString Filename=FString::Printf(TEXT("withdraw-%d.png"),++Probe.Capture);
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
            Folder=Probe.Skin,SampleStep=Probe.Step,bPutting=Step.Key==EKeys::E,ProbeTime,Desk,
            Amount=CashHand->IsVisible() ? CashAmount : 0,Weight=CashWeight,HeightCm=CashHeight,CentrePose=CashCentre,bCaptured=false]() mutable
        {
            // Removing this delegate inside the callback destroys its captured folder.
            // Retire it on the next controller tick, even when frames are skipped.
            if (bCaptured) return;
            bCaptured=true;
            auto* Pawn=Weak.Get();
            if (!Pawn || !Pawn->GetMesh()) return;
            auto& Body=*Pawn->GetMesh();
            ShadyportPoseSkin::Dump(*Pawn,Body,Folder,bPutting ? TEXT("deposit") : TEXT("withdraw"),SampleStep,ProbeTime);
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
                const FString Row=FString::Printf(TEXT("%.5f %d %.3f %.3f %s %s\n"),ProbeTime,Amount,
                    Weight,HeightCm,*Relative(CentrePose),*Relative(Desk));
                FFileHelper::SaveStringToFile(Row,*(Folder/TEXT("cash.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
                break;
            }
        });
    }
    if (CashHand->GetInstanceCount() && CashHand->IsVisible())
    {
        FTransform Grip;
        float HeightCm=0.f,Weight=0.f;
        bool bTwoHands=false;
        if (!Runner.CashGrip(Grip,HeightCm,Weight,bTwoHands) || HeightCm<=0.f || Weight<=0.f ||
            bTwoHands!=(Step.Key==EKeys::E && Step.Bundle>2) || CashHand->GetInstanceCount()!=Step.Bundle)
        {
            Fail(TEXT("the visible bundle has an invalid grip or note count"));
            return;
        }
        Probe.bSawGrip=true;
    }
    if (CashBalance!=Step.Table) return;
    if (!Probe.bReleased)
    {
        Press(Step.Key,IE_Released);
        Probe.bReleased=true;
    }
    if (CashAmount || CashDirection) return;
    if (!Probe.bSawGrip || CashHand->GetInstanceCount() || CashWeight || CashPile->GetInstanceCount()!=Step.Instances)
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
    if (Probe.Step==UE_ARRAY_COUNT(Steps))
    {
        UE_LOG(LogTemp,Display,TEXT("CASH_PROBE PASS"));
        Probe.ExitAt=ProbeTime+.25;
    }
