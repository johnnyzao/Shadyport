// One dedicated TestZone server and two separate clients. Only the fixture is
// installed on the server. Both requests go through the owning client's hotbar.
#include "Misc/DelayedAutoRegister.h"
#include "UObject/UObjectHash.h"
namespace
{
    // The command line is not ready during static init of the monolithic (packaged) game: reading it here aborts.
    FDelayedAutoRegisterHelper RepairNetHook(EDelayedRegisterRunPhase::EndOfEngineInit,[]()
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportRepairNet")))
            FWorldDelegates::OnWorldPostActorTick.AddStatic(&FShadyportDamageTest::RepairNet);
    });
}

void FShadyportDamageTest::RepairNet(UWorld* World,ELevelTick,float)
{
    using namespace ShadyportTrade;
    if (!World || !World->IsGameWorld() || !World->GetMapName().EndsWith(TEXT("TestZone"))) return;
    const bool Server=World->GetNetMode()==NM_DedicatedServer;
    if (!Server && World->GetNetMode()!=NM_Client) return;
    static int Phase=0;
    if (Phase==5) return;
    static TWeakObjectPtr<AShadyportCar> TargetCar;
    static double At=0;
    const double Now=World->GetTimeSeconds();
    constexpr int32 KitId=90001;
    if (Server)
    {
        AShadyportPlayerController* OwnerPC=nullptr;
        AShadyportCharacter* Other=nullptr;
        for (auto It=World->GetPlayerControllerIterator();It;++It)
        {
            auto* PC=Cast<AShadyportPlayerController>(It->Get());
            auto* Pawn=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
            if (!Pawn || !PC->FieldReady()) continue;
            if (Pawn->East()) Other=Pawn;
            else OwnerPC=PC;
        }
        if (!OwnerPC || !Other) return;
        auto* Player=CastChecked<AShadyportCharacter>(OwnerPC->GetPawn());
        if (!Phase)
        {
            if (!At) At=Now+5;
            if (Now<At || !Player->GetCharacterMovement()->IsMovingOnGround()) return;
            const FVector Base=Player->GetActorLocation();
            FActorSpawnParameters Params;
            Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            auto* Car=World->SpawnActor<AShadyportCar>(Base+FVector(0,200,-28),FRotator::ZeroRotator,Params);
            if (!Car || !Car->SelectFleetCar(AShadyportCar::DefaultCar)) { Phase=5; UE_LOG(LogTemp,Error,TEXT("REPAIR_NET FAIL spawn")); return; }
            TargetCar=Car;
            Car->BrokenPanes=1;
            Car->Integrity=80;
            Car->ForceNetUpdate();
            Other->SetActorLocation(Base+FVector(420,-160,0),false,nullptr,ETeleportType::TeleportPhysics);
            OwnerPC->Wallet.Pack=Duffel3;
            OwnerPC->FieldShortcuts.SetNumZeroed(4);
            auto& Kit=OwnerPC->FieldPack.AddDefaulted_GetRef();
            Kit.Id=KitId;
            Kit.Kind=RepairKit;
            OwnerPC->FieldShortcuts[2]=KitId;
            OwnerPC->ForceNetUpdate();
            Phase=1;
            UE_LOG(LogTemp,Display,TEXT("REPAIR_NET ready at %s"),*Base.ToString());
            return;
        }
        auto* Car=TargetCar.Get();
        if (!Car) return;
        const bool Using=Player->Consuming==RepairKit && Car->bRepairHood;
        const bool Kept=OwnerPC->FieldShortcuts.Contains(KitId);
        if ((Phase==1 || Phase==3) && Using) { At=Now; ++Phase; }
        if ((Phase==2 || Phase==4) && !Player->Consuming && !Car->bRepairHood)
        {
            const bool Cancel=Phase==2;
            const bool Ok=Cancel ? Kept && Car->Integrity==80 && Car->BrokenPanes && Now-At<5 :
                !Kept && Car->Integrity==100 && !Car->BrokenPanes && Now-At>5.8;
            UE_LOG(LogTemp,Display,TEXT("REPAIR_NET %s server cancel=%d kept=%d integrity=%d elapsed=%.2f"),
                Ok ? TEXT("PASS") : TEXT("FAIL"),int(Cancel),int(Kept),int(Car->Integrity),Now-At);
            Phase=Ok && Cancel ? 3 : 5;
        }
        return;
    }

    auto* PC=Cast<AShadyportPlayerController>(World->GetFirstPlayerController());
    auto* Local=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
    if (!Local || !PC->FieldReady()) return;
    const auto HasCase=[](AShadyportCharacter* Pawn)
    {
        const auto* Box=FindObjectFast<UStaticMeshComponent>(Pawn,TEXT("RepairKitCase"));
        return Box && Box->IsVisible() && Box->GetStaticMesh() &&
            Box->GetStaticMesh()->GetFName()==TEXT("SM_RepairKit_Case");
    };
    if (!Local->East())
    {
        static bool SawCase=false;
        SawCase|=HasCase(Local);
        if (!Phase && PC->FieldShortcuts.Contains(KitId)) { At=Now+2; Phase=1; }
        if ((Phase==1 || Phase==3) && Now>=At)
        {
            PC->FieldInput(FInputKeyEventArgs(World->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                ShadyportKeys::Get(EShadyportAction::Slot3),IE_Pressed,1.f,false,FPlatformTime::Cycles64()),*Local);
            UE_LOG(LogTemp,Display,TEXT("REPAIR_NET slot3 phase=%d"),Phase);
            ++Phase;
            At=Now;
        }
        // Step away once the bonnet is fully up, so the observer sees the gesture under the open hood.
        if (Phase==2 && Now-At>3.6 && Now-At<4.) Local->AddMovementInput(FVector::ForwardVector,1.f,true);
        if (Phase==2 && Now-At>4.1 && !Local->Consuming && PC->FieldShortcuts.Contains(KitId)) { Phase=3; At=Now+2; }
        if (Phase==4 && !Local->Consuming && !Local->bSupplyShown && !PC->FieldShortcuts.Contains(KitId))
        {
            UE_LOG(LogTemp,Display,TEXT("REPAIR_NET %s owner case=%d"),
                SawCase && !HasCase(Local) ? TEXT("PASS") : TEXT("FAIL"),int(SawCase));
            Phase=5;
        }
        return;
    }

    AShadyportCharacter* Mechanic=nullptr;
    for (TActorIterator<AShadyportCharacter> It(World);It;++It)
        if (*It!=Local && !It->IsBot() && It->GetPlayerState() && !It->East()) { Mechanic=*It; break; }
    if (!Mechanic) return;
    if (!TargetCar.IsValid())
        for (TActorIterator<AShadyportCar> It(World);It;++It)
            if (It->bRepairHood) { TargetCar=*It; break; }
    auto* Car=TargetCar.Get();
    if (!Car || !Car->Bonnet) return;
    static FVector FirstHand;
    static double Travel=0;
    static int Samples=0;
    static bool Opening=false,Closing=false;
    const double Angle=Car->Bonnet->GetRelativeRotation().Pitch*Car->EngineEnd();
    if (Phase==0 || Phase==2)
    {
        if (!Car->bRepairHood) return;
        if (!Phase)
        {
            const FVector Focus=Car->GetActorLocation()+FVector(55,-90,50);
            const FVector Eye=Focus+FVector(430,-440,170);
            if (auto* Camera=World->SpawnActor<ACameraActor>(Eye,(Focus-Eye).Rotation())) PC->SetViewTarget(Camera);
        }
        Samples=0;
        Travel=0;
        Opening=Closing=false;
        ++Phase;
    }
    if (Angle>1 && Angle<39)
    {
        if (Car->bRepairHood) Opening=true;
        else Closing=true;
    }
    if (Angle>39 && Mechanic->Consuming==RepairKit && Mechanic->DressedSupply==RepairKit &&
        Mechanic->BodySupply && Mechanic->BodySupply->IsVisible() && Mechanic->BodySupply->GetStaticMesh() &&
        Mechanic->BodySupply->GetStaticMesh()->GetFName()==TEXT("SM_RepairKit") && HasCase(Mechanic) &&
        Mechanic->GetMesh()->IsVisible() && Car->Bonnet->IsVisible())
    {
        const FVector Hand=Mechanic->GetMesh()->GetSocketTransform(TEXT("hand_r"),RTS_Component).GetLocation();
        if (!Samples++) FirstHand=Hand;
        Travel=FMath::Max(Travel,FVector::Distance(Hand,FirstHand));
    }
    if (!Car->bRepairHood && Angle<.1 && !Mechanic->Consuming && !Mechanic->bSupplyShown)
    {
        const bool Cancel=Phase==1;
        const bool Ok=!HasCase(Mechanic) && Samples>=3 && Travel>1 && Opening && Closing &&
            (Cancel ? Car->Integrity==80 && Car->BrokenPanes : Car->Integrity==100 && !Car->BrokenPanes);
        UE_LOG(LogTemp,Display,TEXT("REPAIR_NET %s observer cancel=%d samples=%d hand_cm=%.2f opening=%d closing=%d integrity=%d"),
            Ok ? TEXT("PASS") : TEXT("FAIL"),int(Cancel),Samples,Travel,int(Opening),int(Closing),int(Car->Integrity));
        Phase=Ok && Cancel ? 2 : 5;
    }
}
