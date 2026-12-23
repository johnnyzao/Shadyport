#include "ShadyportUnlock.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportCharacter.h"
#include "ShadyportLootGesture.h"
#include "ShadyportSfx.h"
#include "AnimationRuntime.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Sound/SoundWave.h"

namespace ShadyportUnlock
{
    enum ETool { Pick, Wrench, Stub, ToolCount };
    // Seconds: into the hands, back to the weapon, let go, and taken by a shot or another action.
    constexpr double Arrive=.14,Leave=.18,LetGo=.14,Taken=.08;
    // The lock gives this long before the piece opens.
    constexpr double Gives=.45;
    // Without the pick between the teeth: from one hand position to the next.
    constexpr double SwapSeconds=1.04;
    // The weapon is round the side until here, counted from the start of the draw.
    constexpr double AsideEnd=.64;
    // Centre of the body to the front of the piece in the recorded gesture, standing and crouched.
    constexpr double Front[2]={48.,50.};
    // The weapon swings this much further than the front while it goes away and comes back.
    constexpr double SwingRoom=5.;
    // Longest step before the stow, and how long after the start of the draw the body stays back.
    constexpr double StepSeconds=.14,StepHold=.7;

    struct FKeyPose
    {
        int16 X,Y,Z,QX,QY,QZ,QW;
        bool Shown() const { return QX || QY || QZ || QW; }
        FTransform Decode() const { return FTransform(FQuat(QX,QY,QZ,QW).GetNormalized(),FVector(X,Y,Z)*.01); }
    };
    static_assert(sizeof(FKeyPose)==14);

    struct FTake
    {
        uint32 Body=0,Low=0,Frames=0;
        // Length of the wait, hands on the lock, last turn, and the pick that breaks (negative without one).
        float Hold=0,Work=0,Last=0,Swap=-1;
        TArray<FKeyPose> Keys;
    };
    struct FClip
    {
        TArray<FName> Bones;
        TArray<FTake> Takes;
        float Hz=0;

        bool Load()
        {
            TArray<uint8> Bytes;
            if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Shadyport/Motion/Unlock.bin")))) return false;
            FMemoryReader R(Bytes);
            ANSICHAR Magic[4]={};
            uint32 Version=0,Count=0,Total=0;
            R.Serialize(Magic,4);
            R<<Version<<Count<<Total<<Hz;
            if (R.IsError() || FMemory::Memcmp(Magic,"LOCK",4) || Version!=1 || !Count || Count>256 || !Total || Total>64 || Hz<10.f) return false;
            for (uint32 I=0;I<Count;++I)
            {
                uint16 Length=0;
                ANSICHAR Raw[96]={};
                R<<Length;
                if (!Length || Length>=sizeof(Raw)) return false;
                R.Serialize(Raw,Length);
                if (R.IsError()) return false;
                Bones.Add(FName(ANSI_TO_TCHAR(Raw)));
            }
            for (uint32 I=0;I<Total;++I)
            {
                auto& Take=Takes.AddDefaulted_GetRef();
                R<<Take.Body<<Take.Low<<Take.Frames<<Take.Hold<<Take.Work<<Take.Last<<Take.Swap;
                const int64 Size=int64(Take.Frames)*(Bones.Num()+ToolCount)*sizeof(FKeyPose);
                if (R.IsError() || Take.Frames<2 || Take.Frames>2048 || Size>R.TotalSize()-R.Tell()) return false;
                Take.Keys.SetNumUninitialized(int32(Take.Frames)*(Bones.Num()+ToolCount));
                R.Serialize(Take.Keys.GetData(),Size);
            }
            return !R.IsError() && R.Tell()==R.TotalSize();
        }
        static const FClip* Get()
        {
            static const FClip* Clip=[]() -> const FClip*
            {
                auto* Loaded=new FClip;
                if (Loaded->Load()) return Loaded;
                UE_LOG(LogTemp,Error,TEXT("Unlock: invalid or missing Shadyport/Motion/Unlock.bin"));
                delete Loaded;
                return nullptr;
            }();
            return Clip;
        }
        // The longest take that fits, or the shortest one.
        const FTake* Find(bool bHush,bool bLow,double Length) const
        {
            const FTake* Best=nullptr;
            for (const auto& Take:Takes)
                if (Take.Body==uint32(bHush) && Take.Low==uint32(bLow) && (!Best || (Take.Hold<=Length+.01 ? Take.Hold>Best->Hold : Take.Hold<Best->Hold && Best->Hold>Length+.01)))
                    Best=&Take;
            return Best;
        }
    };

    // Second of the take that belongs to Age seconds of a wait of Length. A longer wait repeats the work back and forth,
    // slowing at each end, and leaves the breaking pick and the last turn for the end. A shorter one hurries the hands.
    double ClipTime(const FTake& Take,double Length,double Age)
    {
        const double Extra=Length-Take.Hold,Last=Length-Return;
        if (Age<=Stow) return FMath::Max(0.,Age);
        if (Age>=Last) return Take.Hold-Return+Age-Last;
        if (Extra<=0.) return Stow+(Age-Stow)*(Take.Hold-Return-Stow)/FMath::Max(.05,Last-Stow);
        const double From=Take.Work+(Take.Swap>0. ? .05 : .02),To=Take.Swap>0. ? Take.Swap-.05 : Take.Last-.1;
        const double Way=To-From,Time=Way+Extra;
        if (Age<=From) return Age;
        if (Age>=From+Time) return Age-Extra;
        const int32 Passes=2*FMath::RoundToInt((Time/Way-1.)*.5)+1;
        const double One=Time/Passes,At=(Age-From)/One;
        const int32 Pass=FMath::Min(int32(At),Passes-1);
        const double U=At-Pass,Rate=One/Way;
        // It enters and leaves at the speed of the take.
        const double A=Pass==0 ? FMath::Min(Rate,3.) : 0.,B=Pass==Passes-1 ? FMath::Min(Rate,3.) : 0.;
        const double Done=U*U*(3.-2.*U)+A*U*(1.-U)*(1.-U)-B*U*U*(1.-U);
        return Pass%2 ? To-Way*Done : From+Way*Done;
    }
    // Time given to the step back. A short wait keeps it for the hands.
    double StepLead(double Room,double Length) { return FMath::Min(StepSeconds*FMath::Min(1.,Room/8.),.5*FMath::Max(0.,Length-Shortest)); }
    double Time(const AShadyportCharacter& Runner,const FTake& Take)
    {
        const auto& Unlock=Runner.Unlock;
        return Unlock.Cut>=0. ? Unlock.Held : ClipTime(Take,Unlock.End-Unlock.Start,Runner.Clock()-Unlock.Start);
    }

    double Ease(double A,double B,double X) { return FMath::SmoothStep(A,B,X); }
    // Shoulder yaw, shoulder pitch and elbow in degrees that take the weapon round the side instead of through the piece.
    // The same curves as ASIDE in study.js.
    FVector AsideOut(double S,bool bLow)
    {
        return FVector(-76.*Ease(0.,.092,S),bLow ? 0. : 17.*Ease(0.,.05,S),35.*Ease(.02,.085,S));
    }
    FVector AsideBack(double D,bool bLow)
    {
        const double I=Ease(0.,.2,D);
        return FVector(-(45.+(bLow ? 45. : 34.)*Ease(.35,.44,D))*I*(1.-Ease(.485,.64,D)),
            bLow ? -15.*I*(1.-Ease(.42,.5,D)) : 0.,bLow ? 0. : 20.*I*(1.-Ease(.5,.64,D)));
    }
    FVector Aside(const AShadyportCharacter& Runner)
    {
        const auto& Unlock=Runner.Unlock;
        if (!Unlock.bGun || Unlock.bShot || Unlock.Start<0.) return FVector::ZeroVector;
        const double Now=Runner.Clock();
        const bool bLow=Unlock.Low>.5f;
        if (Unlock.Cut>=0.)
        {
            // Let go before the weapon was away: the arm just comes back.
            if (const double Age=Unlock.Cut-Unlock.Start;Age<Stow) return AsideOut(Age,bLow)*(1.-Ease(0.,LetGo,Now-Unlock.Cut));
            return AsideBack(Now-Unlock.Cut,bLow);
        }
        const double Age=Now-Unlock.Start,Drawn=Now-(Unlock.End-Return);
        return Drawn>=0. ? AsideBack(Drawn,bLow) : AsideOut(FMath::Min(Age,Stow),bLow);
    }

    bool Active(const AShadyportCharacter& Runner)
    {
        return Runner.Unlock.Start>=0. && (Runner.Unlock.Weight>0.f || Runner.Unlock.StepIn>0.f || Runner.Unlock.LeanIn>0.f || !Aside(Runner).IsNearlyZero(.01));
    }
    // Hidden in game, not made invisible: getting in or out of a car shows every part attached to the body again.
    void HideTools(FShadyportUnlock& Unlock)
    {
        for (const auto& Tool:Unlock.Tools)
            if (auto* Part=Tool.Get()) Part->SetHiddenInGame(true);
    }
    void Dress(AShadyportCharacter& Runner)
    {
        if (Runner.GetNetMode()==NM_DedicatedServer || !FApp::CanEverRender()) return;
        static const TCHAR* const Names[ToolCount]={TEXT("SM_Lockpick"),TEXT("SM_Lockpick_Wrench"),TEXT("SM_Lockpick_Stub")};
        for (int32 I=0;I<ToolCount;++I)
        {
            if (Runner.Unlock.Tools[I].IsValid()) continue;
            auto* Part=NewObject<UStaticMeshComponent>(&Runner);
            Part->SetMobility(EComponentMobility::Movable);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCanEverAffectNavigation(false);
            Part->SetCastShadow(false);
            Part->SetHiddenInGame(true);
            Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Equipment/Lockpicks/%s.%s"),Names[I],Names[I])));
            Part->SetupAttachment(Runner.GetMesh());
            Part->RegisterComponent();
            Runner.Unlock.Tools[I]=Part;
        }
    }

    enum ECue { Pin, Snap, Open, CueCount };
    void Play(AShadyportCharacter& Runner,ECue Cue)
    {
        static const TCHAR* const Names[CueCount]={TEXT("Pin"),TEXT("Snap"),TEXT("Open")};
        static constexpr int32 Takes[CueCount]={4,3,3};
        uint8& Last=Runner.Unlock.LastTake[Cue];
        Last=uint8(Last ? 1+(Last-1+FMath::RandRange(1,Takes[Cue]-1))%Takes[Cue] : FMath::RandRange(1,Takes[Cue]));
        auto* Wave=LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Audio/Unlock/Unlock_%s_%d.Unlock_%s_%d"),Names[Cue],Last,Names[Cue],Last));
        if (!Wave) return;
        ShadyportSfx::Route(Wave);
        // The level of the consumables, well under shots and reloads.
        UGameplayStatics::PlaySound2D(&Runner,Wave,.14f);
    }
    // Only the pins, the pick that breaks and the lock that gives, for the player who opens it.
    void Sound(AShadyportCharacter& Runner,const FTake& Take,double T)
    {
        auto& Unlock=Runner.Unlock;
        const double Was=Unlock.Heard,Now=Runner.Clock();
        Unlock.Heard=T;
        if (Was<0. || !Runner.IsLocallyControlled() || Runner.IsBot() || !ShadyportSfx::CanPlay(Runner.GetWorld())) return;
        const auto Crossed=[Was,T](double At) { return Was<At && T>=At; };
        if (Take.Swap>0. && Crossed(Take.Swap)) Play(Runner,Snap);
        if (Crossed(Take.Hold-Gives)) Play(Runner,Open);
        // The pick swings 2.3 times a second and finds a pin at the end of the swing, in either direction of the clip.
        const auto Swing=[](double At) { return FMath::FloorToInt(At*2.3-.25); };
        const bool bSwap=Take.Swap>0. && T>Take.Swap-.1 && T<Take.Swap+SwapSeconds;
        if (Swing(Was)!=Swing(T) && T>Take.Work+.08 && T<Take.Last && !bSwap && Now-Unlock.PinAt>.4)
        {
            Unlock.PinAt=Now;
            Play(Runner,Pin);
        }
    }

    // From the centre of the body to the nearest thing ahead of it, over the width and height the weapon sweeps.
    // The channel that stops the body: furniture ignores the others.
    double Gap(const AShadyportCharacter& Runner,const FVector& Way,double Reach)
    {
        const FVector Eye=Runner.GetActorLocation(),Side=FVector::UpVector^Way;
        const double Floor=Runner.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(UnlockRoom),false,&Runner);
        double Best=Reach;
        for (const double Height:{60.,95.,130.})
        {
            if (Height>Floor*2.-10.) continue;
            const FVector From=Eye+FVector(0.,0.,Height-Floor);
            for (const double Across:{-.6,0.,.6})
            {
                FHitResult Hit;
                if (Runner.GetWorld()->LineTraceSingleByChannel(Hit,From,From+(Way+Side*Across)*Reach,ECC_Pawn,Query))
                    Best=FMath::Min(Best,FVector::DotProduct(Hit.ImpactPoint-From,Way));
            }
        }
        return Best;
    }
    // How far the body has to go back, without going through what is behind it.
    void MakeRoom(AShadyportCharacter& Runner)
    {
        auto& Unlock=Runner.Unlock;
        Unlock.Step=Unlock.Lean=0.f;
        const FVector Way=(Runner.UnlockAt-Runner.GetActorLocation()).GetSafeNormal2D();
        if (!Unlock.bGun || Way.IsNearlyZero()) return;
        const double Near=Front[Runner.bIsCrouched ? 1 : 0],Ahead=Gap(Runner,Way,Near+SwingRoom);
        const double Behind=FMath::Max(0.,Gap(Runner,-Way,56.)-Runner.GetCapsuleComponent()->GetScaledCapsuleRadius());
        const double Whole=FMath::Clamp(Near+SwingRoom-Ahead,0.,FMath::Min(14.,Behind));
        Unlock.Step=float(FMath::Clamp(Near-Ahead,0.,FMath::Min(10.,Whole)));
        Unlock.Lean=float(Whole-Unlock.Step);
    }

    void Update(AShadyportCharacter& Runner,float Dt)
    {
        auto& Unlock=Runner.Unlock;
        if (Runner.UnlockStart<=0. && Unlock.Start<0.) return;
        auto* Body=Cast<UShadyportBodyMesh>(Runner.GetMesh());
        const auto* Clip=FClip::Get();
        const double Now=Runner.Clock();
        const auto Stop=[&Unlock]
        {
            HideTools(Unlock);
            Unlock.Start=Unlock.Cut=-1;
            Unlock.Weight=Unlock.StepIn=Unlock.LeanIn=0.f;
            Unlock.bStow=Unlock.bHands=false;
        };
        // The whole body belongs to something else.
        if (!Body || !Clip || Runner.Out() || Runner.Downed() || Runner.Ride || !Runner.OnFootNow() || Runner.HasCase() || Body->IsSimulatingPhysics())
        {
            Stop();
            return;
        }
        const double ShotAt=Runner.ShownShotAt();
        // The hands belong to something else.
        const bool bBusy=Runner.ReloadUntil>Now || Runner.Utility || Body->Throw.Active() || Runner.Consuming || Runner.Patient;
        if (Runner.UnlockStart>0. && !Runner.UnlockGlass && Runner.UnlockStart!=Unlock.Seen && Unlock.Weight<=0.f && !bBusy && Now-ShotAt>.3)
        {
            // Joined late, or after a reload, it takes what is left of the wait.
            const double Start=Now-Runner.UnlockStart<.35 ? Runner.UnlockStart : Now;
            Unlock.Seen=Runner.UnlockStart;
            if (Runner.UnlockEnd-Start>=Shortest)
            {
                // Still coming back from the last one: the body goes on from where it is.
                const float StepIn=Unlock.StepIn,LeanIn=Unlock.LeanIn;
                Stop();
                Unlock.StepIn=StepIn;
                Unlock.LeanIn=LeanIn;
                Unlock.End=Runner.UnlockEnd;
                Unlock.bShot=false;
                Unlock.bGun=Body->HandGesture.Model!=INDEX_NONE;
                MakeRoom(Runner);
                Unlock.Begin=Start;
                Unlock.Start=Start+StepLead(Unlock.Step+Unlock.Lean,Unlock.End-Start);
                Unlock.Low=Runner.bIsCrouched ? 1.f : 0.f;
                Unlock.Heard=Unlock.PinAt=-1;
                Dress(Runner);
            }
        }
        if (Unlock.Start<0.) return;
        Unlock.Low=FMath::FInterpConstantTo(Unlock.Low,Runner.bIsCrouched ? 1.f : 0.f,Dt,1.f/.2f);
        const auto* Take=Clip->Find(Body->Throw.bHush,Unlock.Low>.5f,Unlock.End-Unlock.Begin);
        if (!Take) { Stop(); return; }
        if (Unlock.Cut<0. && Now<Unlock.End-Return)
        {
            // The key was let go, or the server ended it. The last tenth of a second is the piece opening.
            const bool bEnded=Runner.UnlockStart!=Unlock.Seen,bShot=ShotAt>Unlock.Begin && Now-ShotAt<.3;
            if (bEnded || bShot || bBusy)
            {
                Unlock.Held=Time(Runner,*Take);
                Unlock.Cut=Now;
                Unlock.bShot=bShot || bBusy;
                HideTools(Unlock);
            }
        }
        // The other way round: the shot or the grenade came while the weapon was already returning.
        else if ((ShotAt>Unlock.Begin && Now-ShotAt<.3) || bBusy) Unlock.bShot=true;
        const bool bLive=Unlock.Cut<0. && Now<Unlock.End-Return;
        Unlock.bStow=bLive && Now>=Unlock.Start && Now-Unlock.Start<Stow;
        Unlock.bHands=bLive && Now-Unlock.Start>=Stow;
        const double Seconds=Unlock.bHands ? Arrive : Unlock.bShot ? Taken : Unlock.Cut>=0. ? LetGo : Leave;
        Unlock.Weight=FMath::FInterpConstantTo(Unlock.Weight,Unlock.bHands ? 1.f : 0.f,Dt,float(1./Seconds));
        if (Unlock.Cut<0. && !Unlock.bShot) Sound(Runner,*Take,Time(Runner,*Take));
        if (!bLive) HideTools(Unlock);
        const double Since=Now-(Unlock.Cut>=0. ? Unlock.Cut : Unlock.End-Return);
        // The body stays back while the weapon needs the room. Walking, a shot or loot in the hand ends it early.
        const bool bStill=Runner.GetVelocity().SizeSquared2D()<900. && !Unlock.bShot && ShadyportLootGesture::Phase(Runner)<0.;
        const bool bDrawing=!bLive && Since<(Unlock.Cut>=0. && Unlock.Cut<Unlock.Start+Stow ? LetGo : StepHold);
        const bool bStowing=bLive && Now<Unlock.Start+Stow+.05;
        // Still walking up to the piece when the key went down: measured again until the step begins.
        if (bLive && Unlock.StepIn<=0.f && Unlock.LeanIn<=0.f) MakeRoom(Runner);
        const double Lead=Unlock.Start-Unlock.Begin;
        Unlock.StepIn=FMath::FInterpConstantTo(Unlock.StepIn,Unlock.Step>0.f && bStill && (bLive || bDrawing) ? 1.f : 0.f,Dt,float(1./(bLive && bStill ? FMath::Max(.12,Lead+.04) : .3)));
        Unlock.LeanIn=FMath::FInterpConstantTo(Unlock.LeanIn,Unlock.Lean>0.f && bStill && (bStowing || bDrawing) ? 1.f : 0.f,Dt,float(1./(bStowing && bStill ? FMath::Max(.12,Lead+.02) : .28)));
        if (!bLive && Unlock.Weight<=0.f && Unlock.StepIn<=0.f && Unlock.LeanIn<=0.f && (Unlock.bShot || !Unlock.bGun || Since>=AsideEnd)) Stop();
    }

    // The clip as this skeleton reads it.
    struct FRig
    {
        TWeakObjectPtr<const USkeletalMesh> Mesh;
        TArray<int32> Key,Parent;
        TArray<FQuat> Ref;
        // Arm[0] is the left one: collar, upper arm, forearm and hand.
        int32 Hips=INDEX_NONE,Waist=INDEX_NONE,Arm[2][4],Leg[2][3];
        bool bValid=false;
    };
    const FRig& Rig(const USkeletalMesh& Mesh,const FClip& Clip)
    {
        static FRig Rig;
        const auto& Bones=Mesh.GetRefSkeleton();
        if (Rig.Mesh.Get()==&Mesh && Rig.Key.Num()==Bones.GetNum()) return Rig;
        Rig=FRig();
        Rig.Mesh=&Mesh;
        for (int32 I=0;I<Bones.GetNum();++I)
        {
            Rig.Key.Add(Clip.Bones.IndexOfByKey(Bones.GetBoneName(I)));
            Rig.Parent.Add(Bones.GetParentIndex(I));
            Rig.Ref.Add(FAnimationRuntime::GetComponentSpaceTransformRefPose(Bones,I).GetRotation());
        }
        Rig.Hips=Bones.FindBoneIndex(TEXT("pelvis"));
        Rig.Waist=Bones.FindBoneIndex(TEXT("spine_01"));
        static const TCHAR* const Names[2][4]={{TEXT("clavicle_l"),TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l")},
            {TEXT("clavicle_r"),TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r")}};
        Rig.bValid=Rig.Hips!=INDEX_NONE && Rig.Waist!=INDEX_NONE && Rig.Key[Rig.Hips]!=INDEX_NONE && Rig.Key[Rig.Waist]!=INDEX_NONE;
        static const TCHAR* const Legs[2][3]={{TEXT("thigh_l"),TEXT("calf_l"),TEXT("foot_l")},{TEXT("thigh_r"),TEXT("calf_r"),TEXT("foot_r")}};
        for (int32 S=0;S<2;++S)
            for (int32 I=0;I<3;++I) Rig.Leg[S][I]=Bones.FindBoneIndex(Legs[S][I]);
        for (int32 S=0;S<2;++S)
            for (int32 I=0;I<4;++I)
            {
                Rig.Arm[S][I]=Bones.FindBoneIndex(Names[S][I]);
                Rig.bValid=Rig.bValid && Rig.Arm[S][I]!=INDEX_NONE && Rig.Key[Rig.Arm[S][I]]!=INDEX_NONE;
            }
        if (!Rig.bValid) UE_LOG(LogTemp,Error,TEXT("Unlock: %s misses bones of the gesture"),*Mesh.GetName());
        return Rig;
    }

    struct FSample
    {
        const FTake& Take;
        int32 Width,Index;
        double Alpha;
        FSample(const FTake& InTake,int32 Bones,double Hz,double T) : Take(InTake),Width(Bones+ToolCount)
        {
            const double Frame=FMath::Clamp((T-Stow)*Hz,0.,double(Take.Frames-1));
            Index=FMath::Min(int32(Frame),int32(Take.Frames)-2);
            Alpha=Frame-Index;
        }
        bool Track(int32 At,FTransform& Out) const
        {
            const FKeyPose& A=Take.Keys[Index*Width+At];
            const FKeyPose& B=Take.Keys[(Index+1)*Width+At];
            if (!(Alpha<.5 ? A : B).Shown()) return false;
            if (!A.Shown()) Out=B.Decode();
            else if (!B.Shown()) Out=A.Decode();
            else Out.Blend(A.Decode(),B.Decode(),Alpha);
            return true;
        }
    };

    void Turn(TArray<FTransform>& Pose,const FReferenceSkeleton& Ref,int32 Joint,const FQuat& By)
    {
        const FVector Pivot=Pose[Joint].GetLocation();
        for (int32 I=Joint;I<Pose.Num();++I)
            if (I==Joint || Ref.BoneIsChildOf(I,Joint))
            {
                Pose[I].SetLocation(Pivot+By.RotateVector(Pose[I].GetLocation()-Pivot));
                Pose[I].SetRotation((By*Pose[I].GetRotation()).GetNormalized());
            }
    }

    // The body goes back from the piece: one foot after the other for the step, the hips alone for the lean.
    void StepBack(TArray<FTransform>& Pose,const FReferenceSkeleton& Ref,const FRig& Bones,const AShadyportCharacter& Runner)
    {
        const auto& Unlock=Runner.Unlock;
        const FVector World=(Runner.GetActorLocation()-Runner.UnlockAt).GetSafeNormal2D();
        const FVector Away=Runner.GetMesh()->GetComponentTransform().InverseTransformVectorNoScale(World).GetSafeNormal2D();
        FTransform Foot[2];
        bool bLegs=true;
        for (int32 S=0;S<2;++S)
        {
            for (int32 I=0;I<3;++I) bLegs=bLegs && Bones.Leg[S][I]!=INDEX_NONE;
            if (!bLegs) return;
            Foot[S]=Pose[Bones.Leg[S][2]];
            const double Part=S ? Ease(0.,.6,Unlock.StepIn) : Ease(.4,1.,Unlock.StepIn);
            Foot[S].AddToTranslation(Away*Unlock.Step*Part+FVector(0.,0.,FMath::Min(1.,Unlock.Step/8.)*3.*FMath::Sin(UE_DOUBLE_PI*Part)));
        }
        FVector Move=Away*(Unlock.Step*Ease(0.,1.,Unlock.StepIn)+Unlock.Lean*Ease(0.,1.,Unlock.LeanIn));
        // Sink just enough for both feet to stay where they are.
        double Sink=0.;
        for (int32 S=0;S<2;++S)
        {
            const FVector Hip=Pose[Bones.Leg[S][0]].GetLocation()+Move,Knee=Pose[Bones.Leg[S][1]].GetLocation(),Sole=Pose[Bones.Leg[S][2]].GetLocation();
            const double Length=(Knee-Hip+Move).Size()+(Sole-Knee).Size();
            const double Flat=(Foot[S].GetLocation()-Hip).SizeSquared2D(),Tall=Hip.Z-Foot[S].GetLocation().Z;
            Sink=FMath::Max(Sink,Tall-FMath::Sqrt(FMath::Max(0.,FMath::Square(Length*.998)-Flat)));
        }
        Move.Z-=FMath::Min(Sink,5.);
        for (int32 I=Bones.Hips;I<Pose.Num();++I)
            if (I==Bones.Hips || Ref.BoneIsChildOf(I,Bones.Hips)) Pose[I].AddToTranslation(Move);
        for (int32 S=0;S<2;++S)
        {
            const int32* Leg=Bones.Leg[S];
            const FVector Hip=Pose[Leg[0]].GetLocation(),Knee=Pose[Leg[1]].GetLocation(),Sole=Pose[Leg[2]].GetLocation(),Goal=Foot[S].GetLocation();
            const double A=(Knee-Hip).Size(),B=(Sole-Knee).Size(),Far=FMath::Clamp((Goal-Hip).Size(),FMath::Abs(A-B)+.1,A+B-.01);
            const FVector To=(Goal-Hip).GetSafeNormal(),Old=(Sole-Hip).GetSafeNormal();
            // The knee keeps the side it bends to.
            const FQuat Swung=FQuat::FindBetweenNormals(Old,To);
            FVector Pole=Swung.RotateVector(Knee-Hip);
            Pole=(Pole-To*FVector::DotProduct(Pole,To)).GetSafeNormal();
            if (Pole.IsNearlyZero()) Pole=-Away;
            const double Along=(A*A-B*B+Far*Far)/(2.*Far);
            const FVector Bent=Hip+To*Along+Pole*FMath::Sqrt(FMath::Max(0.,A*A-Along*Along));
            Turn(Pose,Ref,Leg[0],FQuat::FindBetweenVectors(Knee-Hip,Bent-Hip));
            Turn(Pose,Ref,Leg[1],FQuat::FindBetweenVectors(Pose[Leg[2]].GetLocation()-Pose[Leg[1]].GetLocation(),Goal-Pose[Leg[1]].GetLocation()));
            Turn(Pose,Ref,Leg[2],Foot[S].GetRotation()*Pose[Leg[2]].GetRotation().Inverse());
        }
    }

    void Apply(TArray<FTransform>& Pose,const USkeletalMesh& Mesh,AShadyportCharacter& Runner,double Turned)
    {
        auto& Unlock=Runner.Unlock;
        const auto* Clip=FClip::Get();
        if (!Clip) return;
        const FRig& Bones=Rig(Mesh,*Clip);
        const int32 Num=Pose.Num();
        if (!Bones.bValid || Num!=Bones.Key.Num()) return;
        auto* Body=CastChecked<UShadyportBodyMesh>(Runner.GetMesh());
        const auto& Ref=Mesh.GetRefSkeleton();
        if (Unlock.StepIn>0.f || Unlock.LeanIn>0.f) StepBack(Pose,Ref,Bones,Runner);
        if (const FVector Way=Aside(Runner);!Way.IsNearlyZero(.01))
        {
            const FVector Across=FQuat(FVector::UpVector,FMath::DegreesToRadians(Turned)).RotateVector(FVector::ForwardVector);
            const double Left=FMath::Clamp(double(Body->HandMirror()),0.,1.);
            for (int32 S=0;S<2;++S)
            {
                const double Share=S ? 1.-Left : Left;
                if (Share<.001) continue;
                const int32* Arm=Bones.Arm[S];
                // Mirrored: the turn about the vertical changes side, the pitch and the elbow do not.
                const FVector Angle=FVector(FMath::DegreesToRadians(Way.X*(S ? 1. : -1.)),FMath::DegreesToRadians(Way.Y),FMath::DegreesToRadians(Way.Z))*Share;
                Turn(Pose,Ref,Arm[0],FQuat(FVector::UpVector,Angle.X*.12));
                Turn(Pose,Ref,Arm[1],FQuat(Across,Angle.Y)*FQuat(FVector::UpVector,Angle.X*.88));
                const FVector Upper=Pose[Arm[2]].GetLocation()-Pose[Arm[1]].GetLocation(),Fore=Pose[Arm[3]].GetLocation()-Pose[Arm[2]].GetLocation();
                const FVector Hinge=Upper^Fore;
                if (Hinge.Size()>1.) Turn(Pose,Ref,Arm[2],FQuat(Hinge.GetSafeNormal(),Angle.Z));
            }
        }
        if (Unlock.Weight<=0.f) return;
        const double Length=Unlock.End-Unlock.Begin;
        const FTake* Takes[2]={Clip->Find(Body->Throw.bHush,false,Length),Clip->Find(Body->Throw.bHush,true,Length)};
        if (!Takes[0] || !Takes[1]) return;
        const double Low=Ease(0.,1.,Unlock.Low);
        const FSample High(*Takes[0],Clip->Bones.Num(),Clip->Hz,Time(Runner,*Takes[0])),Down(*Takes[1],Clip->Bones.Num(),Clip->Hz,Time(Runner,*Takes[1]));
        const auto Track=[&](int32 At,FTransform& Out)
        {
            if (Low<=0.) return High.Track(At,Out);
            if (Low>=1.) return Down.Track(At,Out);
            FTransform A,B;
            const bool bA=High.Track(At,A),bB=Down.Track(At,B);
            if (bA && bB) Out.Blend(A,B,Low);
            else Out=bA ? A : B;
            return bA || bB;
        };
        // Rotations are recorded as component-space changes from bind, so no bone roll is baked in.
        TArray<FTransform,TInlineAllocator<128>> Solved;
        Solved.SetNum(Num);
        for (int32 I=0;I<Num;++I)
            if (const int32 Key=Bones.Key[I];Key!=INDEX_NONE && Track(ToolCount+Key,Solved[I]))
                Solved[I].SetRotation((Solved[I].GetRotation()*Bones.Ref[I]).GetNormalized());

        // Hips and legs stay with the game. The rest is mixed joint by joint, so nothing changes length.
        const double Weight=Ease(0.,1.,Unlock.Weight);
        TArray<FTransform,TInlineAllocator<128>> Live;
        Live.Append(Pose);
        TArray<bool,TInlineAllocator<128>> Upper;
        Upper.Init(false,Num);
        const auto Plain=[](FTransform In) { In.SetScale3D(FVector::OneVector); return In; };
        for (int32 I=Bones.Waist;I<Num;++I)
        {
            const int32 Parent=Bones.Parent[I];
            Upper[I]=I==Bones.Waist || (Parent>=0 && Upper[Parent]);
            if (!Upper[I]) continue;
            const FVector Scale=Pose[I].GetScale3D();
            FTransform To=Plain(Live[I]).GetRelativeTransform(Plain(Live[Parent]));
            if (Bones.Key[I]!=INDEX_NONE && Bones.Key[Parent]!=INDEX_NONE)
            {
                const FTransform From=To;
                To.Blend(From,Solved[I].GetRelativeTransform(Solved[Parent]),Weight);
            }
            Pose[I]=To*Plain(Pose[Parent]);
            Pose[I].NormalizeRotation();
            Pose[I].SetScale3D(Scale);
        }

        // Each tool goes with its hand. The broken pick falls on its own, in front of the hips.
        const int32 Joints[ToolCount]={Bones.Arm[1][3],Bones.Arm[0][3],Bones.Hips};
        for (int32 I=0;I<ToolCount;++I)
        {
            auto* Part=Unlock.Tools[I].Get();
            if (!Part) continue;
            FTransform Tool;
            const bool bShow=Unlock.bHands && Track(I,Tool);
            if (Part->bOwnerNoSee!=Body->bOwnerNoSee) Part->SetOwnerNoSee(Body->bOwnerNoSee);
            if (bShow)
            {
                const FTransform At=Tool.GetRelativeTransform(Solved[Joints[I]])*Plain(Pose[Joints[I]]);
                Part->SetRelativeLocationAndRotation(At.GetLocation(),At.GetRotation());
            }
            Part->SetHiddenInGame(!bShow);
        }
    }
}
