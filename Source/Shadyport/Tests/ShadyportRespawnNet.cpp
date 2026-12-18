// Network check: does a shot still land under the reticle after the shooter dies and respawns?
// Pátio da Foz, attacker (profile 0) and victim (profile 1): a dedicated server with two clients, or with -Listen
// the attacker hosts the room. The attacker dies by gunfire, respawns and fires again down the sights.
// Run with Tests/RespawnNet.ps1.
#include "ShadyportDamageNet.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportGame.h"
#include "ShadyportPerspective.h"
#include "ShadyportBodyMesh.h"
#include "AnimationRuntime.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

namespace
{
    // The shot origin and reticle ray as ResolveAttempt builds them on the server, from this machine's state.
    FVector ServerCamera(const AShadyportCharacter& R,const FRotator& View,float Third,float Aim,float Side)
    {
        const FVector Start=R.GetActorLocation()+FVector(0,0,R.bIsCrouched ? 29.f : 68.f);
        if (Third<=0) return Start;
        const float Height=R.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+(R.bIsCrouched ? 29.f : 68.f);
        const float Offset=CastChecked<UShadyportBodyMesh>(R.GetMesh())->ShoulderHeight()-Height;
        FRotator Unused;
        return ShadyportPerspective::Place(*R.GetWorld(),&R,Start,View,Third,Aim,Unused,Offset,Side);
    }

    FVector HeadCentre(const AShadyportCharacter& R);

    // Where this machine holds the victim's head: the body asset, the head bone and the pose playing.
    FString Body(const AShadyportCharacter& R)
    {
        const auto* Mesh=R.GetMesh();
        const auto* Asset=Mesh->GetSkeletalMeshAsset();
        const int32 Head=Mesh->GetBoneIndex(TEXT("head"));
        const FVector At=Head!=INDEX_NONE ? Mesh->GetBoneLocation(TEXT("head")) : FVector::ZeroVector;
        return FString::Printf(TEXT("asset=%s ext=%.1f centre=%s head=%s headz=%.1f anim=%s mode=%d tick=%d"),
            Asset ? *Asset->GetName() : TEXT("none"),Asset ? Asset->GetImportedBounds().BoxExtent.Z : 0.,*HeadCentre(R).ToCompactString(),
            *At.ToCompactString(),At.Z-R.GetActorLocation().Z,
            Mesh->GetAnimInstance() ? *Mesh->GetAnimInstance()->GetClass()->GetName() : TEXT("none"),
            int32(Mesh->GetAnimationMode()),int32(Mesh->VisibilityBasedAnimTickOption));
    }

    // The same head in the runner's own frame, with what turns and bends the body on this machine.
    FString Pose(const AShadyportCharacter& R)
    {
        const auto* Mesh=CastChecked<UShadyportBodyMesh>(R.GetMesh());
        return FString::Printf(TEXT("yaw=%.2f localhead=%s pitch=%.2f clip=%.3f %s"),R.GetActorRotation().Yaw,
            *R.GetActorTransform().InverseTransformPosition(HeadCentre(R)).ToCompactString(),
            FRotator::NormalizeAxis(R.GetBaseAimRotation().Pitch),Mesh->GetPosition(),*Mesh->DebugWeights());
    }

    // The centre of the head volume ShadyportShot::Resolve tests, from this machine's pose (same formula).
    FVector HeadCentre(const AShadyportCharacter& R)
    {
        const auto& Mesh=*R.GetMesh();
        const auto* Asset=Mesh.GetSkeletalMeshAsset();
        const int32 Index=Mesh.GetBoneIndex(TEXT("head"));
        if (!Asset || !Mesh.GetComponentSpaceTransforms().IsValidIndex(Index)) return R.GetActorLocation()+FVector(0,0,80);
        const auto Bind=FAnimationRuntime::GetComponentSpaceTransformRefPose(Asset->GetRefSkeleton(),Index);
        const auto Bounds=Asset->GetImportedBounds();
        const double Scale=FMath::Clamp(Bounds.BoxExtent.Z/91.,.86,1.15);
        FVector Face=Bind.GetLocation();
        Face.Z=Bounds.Origin.Z+Bounds.BoxExtent.Z-11.2*Scale;
        return Mesh.GetBoneTransform(Index).TransformPosition(Bind.InverseTransformPosition(Face));
    }

    FString State(const AShadyportCharacter& R)
    {
        const auto* Body=CastChecked<UShadyportBodyMesh>(R.GetMesh());
        return FString::Printf(TEXT("loc=%s half=%.1f crouch=%d mode=%d meshrel=%s meshrot=%s shoulder=%.1f tucked=%d yaw=%.1f"),
            *R.GetActorLocation().ToCompactString(),R.GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(),int32(R.bIsCrouched),
            int32(R.GetCharacterMovement()->MovementMode),*R.GetMesh()->GetRelativeLocation().ToCompactString(),
            *R.GetMesh()->GetRelativeRotation().ToCompactString(),Body->ShoulderHeight(),int32(R.bTucked),R.GetActorRotation().Yaw);
    }

    AShadyportCharacter* Other(UWorld* World,bool bEast)
    {
        for (TActorIterator<AShadyportCharacter> It(World);It;++It)
            if (!It->IsBot() && It->GetPlayerState() && It->East()==bEast) return *It;
        return nullptr;
    }
}

void FShadyportDamageNet::TickRespawn(AShadyportCharacter& Runner)
{
    UWorld* World=Runner.GetWorld();
    // The authority places the victim and judges each shot. On a listen server it is also the attacker,
    // as when a player hosts a Pátio room for the others.
    const bool Server=World->GetNetMode()==NM_DedicatedServer || World->GetNetMode()==NM_ListenServer;
    const auto* GS=World->GetGameState<AShadyportGameState>();
    if (!GS || GS->Elapsed()<0 || !Runner.GetPlayerState() || Runner.IsBot()) return;
    const double Now=World->GetTimeSeconds();

    if (Server && !Runner.East())
    {
        AShadyportCharacter* Victim=Other(World,true);
        if (!Victim || !Victim->OnFootNow()) return;
        // Stage per life: 0 place the victim, 1 wait for both shots, 2 eliminate.
        static int32 Life=0, Stage=0, Shots=0, LastAmmo=-1, HPBefore=100;
        static double StageAt=0, ShotAt=0;
        static bool bWasOut=false;
        if (Runner.Out()) { bWasOut=true; return; }
        if (bWasOut)
        {
            bWasOut=false;
            ++Life;
            Stage=0;
            StageAt=Now+2.0;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=server life=%d back %s"),Life,*State(Runner));
        }
        // The dedicated server hitches while it streams the Pátio in; let it settle first.
        if (!StageAt) StageAt=Now+12.0;
        if (Life>1) return;
        if (Stage==0 && Now>=StageAt)
        {
            const FVector Ahead=FRotator(0,Runner.GetActorRotation().Yaw,0).Vector();
            Victim->SetActorLocation(Runner.GetActorLocation()+Ahead*1200.,false,nullptr,ETeleportType::TeleportPhysics);
            // A negative shield never protects; it tells the attacker client which placement this is.
            Victim->HP=100; Victim->Armor=0; Victim->ShieldUntil=-(Life+1);
            Victim->ForceNetUpdate();
            Runner.ShieldUntil=0;
            Shots=0; LastAmmo=Runner.Ammo(); HPBefore=100;
            Stage=1;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=server life=%d placed victim=%s %s"),Life,
                *Victim->GetActorLocation().ToCompactString(),*State(Runner));
        }
        else if (Stage==1)
        {
            // The RPC applies the damage before this tick runs; the victim was reset to 100 before the shot.
            if (Runner.Ammo()<LastAmmo) { LastAmmo=Runner.Ammo(); ShotAt=Now; HPBefore=100; }
            if (ShotAt && Now-ShotAt>.4)
            {
                ++Shots;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=server life=%d shot=%d loss=%d %s victim=%s"),Life,Shots,
                    HPBefore-Victim->HP,*State(Runner),*Victim->GetActorLocation().ToCompactString());
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=server life=%d shot=%d victimbody %s"),Life,Shots,*Body(*Victim));
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=server life=%d shot=%d victimpose %s"),Life,Shots,*Pose(*Victim));
                for (float Third : {0.f,1.f})
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=server life=%d shot=%d formula third=%.0f cam=%s"),Life,Shots,Third,
                        *ServerCamera(Runner,Runner.GetBaseAimRotation(),Third,0,1).ToCompactString());
                Victim->HP=100;
                Victim->ForceNetUpdate();
                ShotAt=0;
                if (Shots==2) { Stage=2; StageAt=Now+.6; }
            }
        }
        else if (Stage==2 && Now>=StageAt)
        {
            Stage=3;
            // Knocked first, as an alpha runner with a syringe is, then finished off.
            if (Life==0 && !Runner.Downed())
            {
                Runner.Knock();
                Stage=2; StageAt=Now+2.5;
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=server life=0 knocked=%d"),int32(Runner.Downed()));
            }
            // Die the way players do: shot by the other runner, ragdoll and impulse included.
            else if (Life==0)
            {
                Runner.ShieldUntil=0;
                const FVector Chest=Runner.GetActorLocation()+FVector(0,0,25);
                for (int32 Round=0;Round<40 && !Runner.Out();++Round)
                    Victim->HitRunner(&Runner,{Chest},0);
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=server life=0 shot down out=%d hp=%d"),int32(Runner.Out()),Runner.HP);
                if (!Runner.Out()) World->GetAuthGameMode<AShadyportGameMode>()->Eliminate(&Runner);
            }
            else UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=server DONE"));
        }
    }

    // The victim's own view of its body, twice a second, to line up with the shots by time.
    if (World->GetNetMode()!=NM_DedicatedServer && Runner.IsLocallyControlled() && Runner.East())
    {
        static double PoseAt=0;
        if (Now>=PoseAt && Runner.ShieldUntil<0)
        {
            PoseAt=Now+.5;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=victim victimbody %s"),*Body(Runner));
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=victim victimpose %s"),*Pose(Runner));
        }
    }
    if (World->GetNetMode()==NM_DedicatedServer || !Runner.IsLocallyControlled() || Runner.East()) return;
    auto* PC=Cast<APlayerController>(Runner.GetController());
    AShadyportCharacter* Victim=Other(World,true);
    if (!PC || !Victim) return;
    static int32 Life=0, Shots=0;
    static bool bWasOut=false;
    static FVector LastVictim=FVector::ZeroVector;
    static double StillSince=0, NextShot=0;
    // One press per shot: let go of the trigger on the next frame, before a repeating weapon fires again.
    if (Runner.bFiring && !Runner.bPressPending) Runner.bFiring=false;
    if (Runner.Out()) { bWasOut=true; return; }
    if (bWasOut)
    {
        bWasOut=false;
        ++Life; Shots=0; StillSince=0; NextShot=0;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=client life=%d back %s"),Life,*State(Runner));
    }
    // The eyes after the respawn: a body that still answers to the knock pose would carry them off the capsule.
    {
        static double EyesAt=0;
        const auto* Mesh=CastChecked<UShadyportBodyMesh>(Runner.GetMesh());
        if (Now>=EyesAt)
        {
            EyesAt=Now+.5;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=client life=%d eyes=%s ahead=%s ownbody=%d downed=%d rendered=%d first=%d"),Life,
                *Runner.Eyes->GetRelativeLocation().ToCompactString(),*Mesh->DownEyeAhead().ToCompactString(),int32(Mesh->ShowsOwnBody()),
                int32(Runner.Downed()),int32(Mesh->WasRecentlyRendered(.2f)),int32(Runner.ShowsFirstPerson()));
        }
    }
    if (Life>1 || Shots>=2 || !Runner.OnFootNow()) return;
    if (Victim->ShieldUntil!=-(Life+1)) return;
    // Wait for the server to put the victim 12 m ahead and for it to settle.
    const FVector At=Victim->GetActorLocation();
    if (FVector::Dist2D(At,Runner.GetActorLocation())>1400 || FVector::Dist2D(At,Runner.GetActorLocation())<1000 ||
        !At.Equals(LastVictim,1.)) { LastVictim=At; StillSince=Now; return; }
    if (Now-StillSince<1.5 || Now<NextShot) return;
    // After the respawn, look down the sights (first person in Automatic) as players do.
    if (Life==1 && !Runner.bAiming) Runner.StartAim();
    // Aim like a player: put the reticle (the camera centre) on the chest, then on the upper chest.
    // -ShadyportRespawnHead (RespawnNet.ps1 -Head) aims the second shot at the head this client draws.
    static const bool bHead=FParse::Param(FCommandLine::Get(),TEXT("ShadyportRespawnHead"));
    const FVector Target=Shots==0 ? At+FVector(0,0,25.) : bHead ? HeadCentre(*Victim) : At+FVector(0,0,50.);
    const FVector Camera=PC->PlayerCameraManager->GetCameraLocation();
    const FRotator Look=(Target-Camera).Rotation();
    PC->SetControlRotation(FRotator(Look.Pitch,Look.Yaw,0));
    if (!NextShot) { NextShot=Now+(Life ? 1. : .5); return; }
    // Same frame as the shot: what the camera shows and what the server formula gives from this client's state.
    const float Third=Runner.Perspective.ThirdWeight(), Side=Runner.Shoulder.Side();
    const FVector Formula=ServerCamera(Runner,Runner.GetBaseAimRotation(),Third,Runner.Aim,Side);
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=client life=%d shot=%d gate ammo=%d reload=%.2f equip=%.2f next=%.2f clock=%.2f holstered=%d utility=%d sprint=%d model=%d/%d victim=%s look=%s"),
        Life,Shots+1,Runner.Ammo(),Runner.ReloadUntil,Runner.EquipUntil,Runner.NextAttempt,Runner.Clock(),int32(Runner.bHolstered),int32(Runner.Utility),
        int32(Runner.Sprinting()),Runner.PressModel,Runner.DesignIndex(),*At.ToCompactString(),*Look.ToCompactString());
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=client life=%d shot=%d third=%.2f aim=%.2f side=%.2f camera=%s formula=%s gap=%.1f eyes=%s %s"),
        Life,Shots+1,Third,Runner.Aim,Side,*Camera.ToCompactString(),*Formula.ToCompactString(),
        FVector::Dist(Formula,Camera),*Runner.Eyes->GetRelativeLocation().ToCompactString(),*State(Runner));
    if (const auto* Seen=Other(World,true))
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=client life=%d shot=%d victimbody %s"),Life,Shots+1,*Body(*Seen));
    if (const auto* Seen=Other(World,true))
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=client life=%d shot=%d victimpose %s"),Life,Shots+1,*Pose(*Seen));
    Runner.bFiring=true;
    Runner.PressModel=Runner.DesignIndex();
    Runner.bPressPending=true;
    ++Shots;
    NextShot=Now+2.0;
    if (Shots==2) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RESPAWN role=client life=%d fired"),Life);
}
#endif
