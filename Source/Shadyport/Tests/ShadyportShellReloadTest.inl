    // -PoseShells: the R-880 loaded shell by shell (and the AWX at its own pace) with the game's own clock, over both shoulders.
    // Logs every frame (SHELL_FRAME) for Tests/shell_reload.py. -PoseShots=<folder> films it and -PoseSkin=<folder>
    // records the skin for Tests/skin.py and Tests/amplitudes.py. -ShellCase=<name> runs one case, -ShellView=close|hand|front|side.
    static void ShellTick(AShadyportCharacter& R)
    {
        struct FShellCase { const TCHAR* Name; int32 Input, Loaded, Design; double Shot, Length; int32 Shots=0; };
        static const FShellCase List[]={
            {TEXT("one"),Still,3,2,0.,1.9},{TEXT("six"),Still,0,2,0.,4.7},{TEXT("cut"),Still,0,2,1.43,2.6},
            {TEXT("walk"),W,0,2,0.,4.7},{TEXT("low"),Low,0,2,0.,4.7},{TEXT("lowwalk"),W|Low,2,2,0.,1.9},
            {TEXT("aim"),Aim,3,2,0.,1.9},{TEXT("aimwalk"),W|Aim,3,2,0.,1.9},{TEXT("bolt"),Still,0,3,0.,3.8},
            {TEXT("boltwalk"),W,0,3,0.,3.8},{TEXT("boltlow"),Low,0,3,0.,3.8},{TEXT("boltcut"),Still,0,3,1.45,2.6},
            // Shots with shells left: the pump once each, .8 s apart. The last one breaks a reload that still leaves some.
            {TEXT("shots"),Still,6,2,0.,3.6,4},{TEXT("shotswalk"),W,6,2,0.,3.6,4},{TEXT("shotslow"),Low,6,2,0.,3.6,4},
            {TEXT("shotsaim"),Aim,6,2,0.,3.6,4},{TEXT("shotcut"),Still,3,2,.45,1.9},
            // The AWX with rounds left: the bolt once after each shot. Its reload waits for the empty magazine.
            {TEXT("cycle"),Still,5,3,0.,5.4,3},{TEXT("cyclewalk"),W,5,3,0.,5.4,3},{TEXT("cyclelow"),Low,5,3,0.,5.4,3},{TEXT("cycleaim"),Aim,5,3,0.,5.4,3}};
        static const FVector Start(-14200,-11500,3598);
        static int32 Step=0;
        static double At=-1., Began=-1.;
        static bool bAsked=false, bShot=false, bPassed=true;
        static int32 Wanted=0, Fired=0;
        static FString Folder, Skin, Only, View;
        static TWeakObjectPtr<ACameraActor> Lens;
        auto* PC=Cast<AShadyportPlayerController>(R.GetController());
        const double Now=R.GetWorld()->GetTimeSeconds();
        constexpr int32 Cases=UE_ARRAY_COUNT(List);
        if (!PC || Now<2. || Step>2*Cases) return;
        if (!Lens.IsValid())
        {
            FParse::Value(FCommandLine::Get(),TEXT("PoseShots="),Folder);
            FParse::Value(FCommandLine::Get(),TEXT("PoseSkin="),Skin);
            FParse::Value(FCommandLine::Get(),TEXT("ShellCase="),Only);
            FParse::Value(FCommandLine::Get(),TEXT("ShellView="),View);
            auto* Floor=R.GetWorld()->SpawnActor<AActor>();
            auto* Box=NewObject<UBoxComponent>(Floor);
            Floor->SetRootComponent(Box);
            Box->SetBoxExtent(FVector(9000,9000,20));
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            Box->SetWorldLocation(Start-FVector(0,0,118));
            Box->SetMobility(EComponentMobility::Static);
            Box->RegisterComponent();
            Lens=R.GetWorld()->SpawnActor<ACameraActor>();
            Lens->GetCameraComponent()->bConstrainAspectRatio=false;
        }
        while (Step<2*Cases && !Only.IsEmpty() && Only!=List[Step%Cases].Name) ++Step;
        if (Step>=2*Cases)
        {
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s shell_reload"),bPassed ? TEXT("PASS") : TEXT("FAIL"));
            Step=2*Cases+1;
            FPlatformMisc::RequestExit(false);
            return;
        }
        const FShellCase& Case=List[Step%Cases];
        const bool Left=Step>=Cases;
        if (At<0.)
        {
            At=Now;
            Began=-1.;
            bAsked=bShot=false;
            Fired=0;
            R.SetActorLocationAndRotation(Start,FRotator::ZeroRotator,false,nullptr,ETeleportType::ResetPhysics);
            R.GetCharacterMovement()->StopMovementImmediately();
            PC->SetControlRotation(FRotator::ZeroRotator);
        }
        R.Utility=0;
        R.PerspectiveOptions.ShoulderMode=Left ? ShadyportSettings::EShoulderMode::Left : ShadyportSettings::EShoulderMode::Right;
        if (!(bShot && Case.Design==3) && (R.DesignIndex()!=Case.Design || !PC->FieldOwnsDesign(Case.Design) || R.bHolstered) && !PC->EquipTestZoneItem(R,Case.Design))
        {
            UE_LOG(LogTemp,Error,TEXT("SHADYPORT_TEST FAIL shell_reload equip=%d"),Case.Design);
            FPlatformMisc::RequestExit(false);
            return;
        }
        Drive(R,Case.Input);
        auto* Body=CastChecked<UShadyportBodyMesh>(R.GetMesh());
        const double Age=Now-At-1.2;
        if (Age>=0. && !bAsked)
        {
            bAsked=true;
            R.Charge=Case.Loaded;
            if (R.Reserve()<12) PC->GrantFieldAmmo(ShadyportFieldGrid::AmmoOf(R.DesignIndex())-ShadyportFieldGrid::AmmoBase);
            if (!Case.Shots) R.Reload();
            Began=Now;
            Wanted=Case.Shots ? Case.Loaded-Case.Shots : Case.Design==3 ? R.Capacity() : Case.Loaded ? Case.Loaded+1 : R.Capacity();
        }
        if (Case.Shots)
        {
            const double Gap=Case.Design==3 ? ShadyportFps::SniperInterval+.08 : .8;
            if (Fired<Case.Shots && Age>=.2+Gap*Fired) { ++Fired; R.StartFire(); }
            else if (R.bFiring && Age>=.2+Gap*(Fired-1)+.1) R.StopFire();
        }
        // A shot never breaks the AWX's reload. Another weapon does, with the magazine still in the hand.
        if (Case.Shot>0. && Age>=Case.Shot && !bShot && Case.Design==3) { bShot=true; PC->EquipTestZoneItem(R,0); Wanted=R.Ammo(); }
        else if (Case.Shot>0. && Age>=Case.Shot && !bShot) { bShot=true; Wanted=R.Ammo()-1; R.StartFire(); }
        else if (bShot && Age>Case.Shot+.1 && R.bFiring) R.StopFire();
        const TCHAR* Shoulder=Left ? TEXT("_l") : TEXT("");
        const FString Name=FString(Case.Name)+Shoulder;
        if (Age>=-.1 && R.OuterProp)
        {
            // Everything in the held model's space, from the body as drawn.
            const FTransform Held=R.OuterProp->GetComponentTransform();
            USkeletalMeshComponent* Worn=Body;
            for (USceneComponent* Child:Body->GetAttachChildren())
                if (auto* Part=Cast<USkeletalMeshComponent>(Child); Part && Part->ComponentHasTag(TEXT("ShadyportStreet")) && Part->GetSkeletalMeshAsset()) Worn=Part;
            const TCHAR* Hand=Left ? TEXT("_r") : TEXT("_l");
            FString Line;
            for (const TCHAR* Bone:{TEXT("hand"),TEXT("lowerarm"),TEXT("upperarm"),TEXT("thumb_02"),TEXT("thumb_03"),TEXT("index_01"),TEXT("index_02"),TEXT("index_03"),
                TEXT("middle_01"),TEXT("middle_02"),TEXT("middle_03"),TEXT("ring_02"),TEXT("ring_03"),TEXT("pinky_02"),TEXT("pinky_03")})
            {
                const FVector P=Held.InverseTransformPosition(Worn->GetBoneLocation(FName(FString(Bone)+Hand)));
                Line+=FString::Printf(TEXT(" %s=%.2f,%.2f,%.2f"),Bone,P.X,P.Y,P.Z);
            }
            const FVector Wrist=Body->GetComponentTransform().InverseTransformPosition(Worn->GetBoneLocation(FName(FString(TEXT("hand"))+Hand)))-
                Body->GetBoneLocation(TEXT("pelvis"),EBoneSpaces::ComponentSpace);
            const FVector Gun=Body->GetComponentTransform().InverseTransformPosition(Held.GetLocation())-Body->GetBoneLocation(TEXT("pelvis"),EBoneSpaces::ComponentSpace);
            const auto& L=Body->Shells();
            const auto& M=Body->Mag();
            const bool bMag=Case.Design==3;
            const FTransform Carried=bMag ? M.Part : L.Shell;
            const FVector S=Carried.GetLocation(), Nose=Carried.GetRotation().GetForwardVector();
            const FQuat Turned=Carried.GetRotation();
            // The magazine as drawn, by the middle of its mesh.
            FVector Piece=FVector::ZeroVector;
            // The parts really drawn: the hull is the layer with the plain cylinder in red.
            int32 Drawn=0;
            for (const USceneComponent* Part:R.OuterProp->GetAttachChildren())
                if (const auto* Mesh=Cast<UStaticMeshComponent>(Part); Mesh && Mesh->GetStaticMesh() && !Mesh->bHiddenInGame && Mesh->GetStaticMesh()->GetName()==TEXT("Cylinder")) ++Drawn;
            bool bPiece=false;
            if (bMag)
                for (const USceneComponent* Child:R.OuterProp->GetAttachChildren())
                    if (const auto* Mesh=Cast<UStaticMeshComponent>(Child); Mesh && Mesh->GetStaticMesh() && !Mesh->bHiddenInGame && !Mesh->IsUsingAbsoluteLocation() &&
                        Mesh->GetStaticMesh()->GetName().EndsWith(TEXT("_Piece")))
                    {
                        const FVector Middle=Mesh->GetRelativeTransform().TransformPosition(ShadyportMag::Centre);
                        if (!bPiece || (Middle-S).SizeSquared()<(Piece-S).SizeSquared()) Piece=Middle;
                        bPiece=true;
                    }
            Line+=FString::Printf(TEXT(" turn=%.4f,%.4f,%.4f,%.4f piece=%.2f,%.2f,%.2f knob=%.2f,%.2f,%.2f"),Turned.X,Turned.Y,Turned.Z,Turned.W,Piece.X,Piece.Y,Piece.Z,
                ShadyportBolt::At(M.Phase).TransformPosition(ShadyportBolt::Knob).X,ShadyportBolt::At(M.Phase).TransformPosition(ShadyportBolt::Knob).Y,ShadyportBolt::At(M.Phase).TransformPosition(ShadyportBolt::Knob).Z);
            Line+=FString::Printf(TEXT(" bolt=%.3f since=%.3f"),Body->BoltWeight(),Body->WorkingBolt() ? Body->BoltSeconds() : 0.);
            UE_LOG(LogTemp,Display,TEXT("SHELL_FRAME %s t=%.4f ammo=%d until=%.3f on=%d phase=%.3f weight=%.3f shoot=%.3f back=%.2f sound=%u shown=%d falling=%d drawn=%d shell=%.2f,%.2f,%.2f nose=%.3f,%.3f,%.3f wrist=%.2f,%.2f,%.2f gun=%.2f,%.2f,%.2f%s"),
                *Name,Age,R.Ammo(),R.ReloadUntil>0. ? R.ReloadUntil-R.Clock() : 0.,bMag ? M.bOn : L.bOn,bMag ? M.Phase : L.Phase,bMag ? M.Weight : L.Weight,Body->WorldPoseWeight(),Body->PumpBack(),R.PumpAudio.IsValid() ? R.PumpAudio->GetUniqueID() : 0u,bMag ? bPiece : L.bShell,L.bFalling,bMag ? int32(bPiece) : Drawn,S.X,S.Y,S.Z,Nose.X,Nose.Y,Nose.Z,
                Wrist.X,Wrist.Y,Wrist.Z,Gun.X,Gun.Y,Gun.Z,*Line);
            if (!Skin.IsEmpty()) ShadyportPoseSkin::Dump(R,*Body,Skin,*Name,Case.Design,Age);
            if (!Folder.IsEmpty())
            {
                // Close: the gate from the side of the free hand. Front: head to toe. Side: the same side, further back.
                const bool bClose=View!=TEXT("front") && View!=TEXT("side");
                const double Yaw=R.GetActorRotation().Yaw+(Left ? 1. : -1.)*(View==TEXT("front") ? 25. : bClose ? 62. : 80.);
                FVector Focus=bClose ? Held.TransformPosition(FVector(14.,0.,-10.)) : R.GetActorLocation()+FVector(0,0,18);
                const bool bHand=View==TEXT("hand");
                if (bHand && L.bOn) Focus=Held.TransformPosition(L.Hand.GetLocation()+FVector(-2.,0.,0.));
                else if (bHand && M.bOn) Focus=Held.TransformPosition(S);
                const FVector Eye=Focus+FRotator(bClose ? -8. : 0.,Yaw,0).RotateVector(FVector(bClose ? 150. : 330.,0,0));
                Lens->GetCameraComponent()->SetFieldOfView(bHand ? 11. : bClose ? 34. : 36.);
                Lens->SetActorLocationAndRotation(Eye,(Focus-Eye).Rotation());
                if (PC->GetViewTarget()!=Lens.Get()) PC->SetViewTarget(Lens.Get());
                FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("%s_%05d.png"),*Name,FMath::RoundToInt32(Age*1000.)),false,false);
            }
        }
        if (Age<Case.Length) return;
        const bool Ok=R.Ammo()==Wanted && R.ReloadUntil==0.;
        bPassed&=Ok;
        UE_LOG(LogTemp,Display,TEXT("SHELL_CASE %s ammo=%d wanted=%d ok=%d"),*Name,R.Ammo(),Wanted,Ok);
        ++Step;
        At=-1.;
    }

    // -ShellNet -GesturePistol=2: GestureA empties the R-880, loads the six shells, empties it again and cuts the
    // second reload with a shot. Both clients log the hands they draw for Tests/shell_net.py.
    static void ShellNetwork(AShadyportCharacter& P)
    {
        static double Began=-1., Asked=-1.;
        static int32 Round=0;
        const double Now=P.GetWorld()->GetTimeSeconds();
        if (P.DesignIndex()!=2) return;
        if (Began<0.) Began=Now;
        const double T=Now-Began;
        if (P.IsLocallyControlled())
        {
            auto* PC=Cast<APlayerController>(P.GetController());
            if (!PC || T<3. || Round>2) return;
            PC->SetControlRotation(FRotator::ZeroRotator);
            if (Asked<0. && P.Ammo()>0) { P.bFiring ? P.StopFire() : P.StartFire(); }
            else if (Asked<0.)
            {
                P.StopFire();
                P.Reload();
                if (P.ReloadUntil>0.) Asked=Now;
            }
            else if (const auto& Hands=Cast<UShadyportBodyMesh>(P.GetMesh())->Shells(); Round==1 && Hands.Shells==2 && Hands.Phase>.55 && P.ReloadUntil>0.) P.StartFire();
            else if (P.ReloadUntil==0. && Now-Asked>(Round ? 2.6 : 4.6)) { P.StopFire(); Asked=-1.; if (++Round==2) Round=3; }
        }
        const auto* Body=Cast<UShadyportBodyMesh>(P.GetMesh());
        const auto& L=Body->Shells();
        const FVector W=Body->GetSocketTransform(TEXT("hand_l"),RTS_Component).GetLocation()-Body->GetSocketTransform(TEXT("pelvis"),RTS_Component).GetLocation();
        UE_LOG(LogTemp,Display,TEXT("SHELL_NET role=%s ammo=%d reserve=%d clock=%.4f until=%.4f chain=%d on=%d shells=%d phase=%.3f weight=%.3f shoot=%.3f back=%.2f shown=%d falling=%d wrist=%.2f,%.2f,%.2f"),
            P.IsLocallyControlled() ? TEXT("owner") : TEXT("proxy"),P.Ammo(),P.Reserve(),P.Clock(),P.ReloadUntil,P.bReloadChain,L.bOn,L.Shells,L.Phase,L.Weight,Body->WorldPoseWeight(),
            Body->PumpBack(),L.bShell,L.bFalling,W.X,W.Y,W.Z);
        FString Folder;
        if (!P.IsLocallyControlled() && L.bOn && FParse::Value(FCommandLine::Get(),TEXT("ShellNetShots="),Folder))
        {
            static TWeakObjectPtr<ACameraActor> Lens;
            static int32 Shot=0;
            if (!Lens.IsValid()) Lens=P.GetWorld()->SpawnActor<ACameraActor>();
            const FVector Focus=P.GetActorLocation()+FVector(0,0,22), Eye=Focus+FRotator(0,P.GetActorRotation().Yaw-55.,0).RotateVector(FVector(260,0,0));
            Lens->GetCameraComponent()->SetFieldOfView(36.f);
            Lens->SetActorLocationAndRotation(Eye,(Focus-Eye).Rotation());
            if (auto* PC=P.GetWorld()->GetFirstPlayerController()) PC->SetViewTarget(Lens.Get());
            if (++Shot%4==0 && Shot<=480) FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("net_%04d.png"),Shot),false,false);
        }
    }
