#if WITH_EDITOR
#include "ShadyportCharacter.h"
#include "ShadyportCar.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Misc/CommandLine.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "ShadyportKeys.h"

namespace
{
    FString CabinTransform(const FTransform& T)
    {
        const auto V=T.GetLocation();
        const auto R=T.Rotator();
        return FString::Printf(TEXT("%.5f,%.5f,%.5f,%.5f,%.5f,%.5f"),V.X,V.Y,V.Z,R.Pitch,R.Yaw,R.Roll);
    }

    void RunCabinTrial(UWorld* World)
    {
        static double Ready=-1;
        static TWeakObjectPtr<AShadyportCar> Vehicle;
        static TWeakObjectPtr<AShadyportCharacter> Subject;
        static bool Done=false;
        if (Done) return;
        const double Now=World->GetTimeSeconds();
        if (!Vehicle.IsValid())
        {
            auto* PC=World->GetFirstPlayerController();
            auto* Driver=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
            if (!Driver || !Driver->OnFootNow()) return;
            for (auto It=World->GetPlayerControllerIterator();It;++It)
            {
                auto* Other=It->Get();
                if (!Other || Other==PC || !Other->GetPawn()) continue;
                if (Ready<0) Ready=Now;
                if (Now-Ready<4) return;
                const FVector Start(-4660,36000,73);
                auto* Car=World->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator);
                if (!Car) return;
                Car->SetGarageHome(Start);
                Car->Park();
                Car->SelectFleetCar(AShadyportCar::DefaultCar);
                Car->bEast=Driver->East();
                Car->SetOwner(PC);
                Driver->SetActorLocation(Start+FVector(0,-220,25));
                Driver->ServerUseCar(FRotator::ZeroRotator);
                Other->GetPawn()->SetActorLocation(Start+FVector(1200,-750,25));
                Other->ClientSetRotation(FRotator(0,90,0));
                Subject=Driver;
                Vehicle=Car;
                Ready=Now;
                UE_LOG(LogTemp,Display,TEXT("CABIN_TRIAL driver=%d"),int(Car->Driver==Driver));
                return;
            }
            return;
        }
        auto* Driver=Subject.Get();
        if (!Driver) return;
        const double T=Now-Ready;
        auto* PC=World->GetFirstPlayerController();
        if (!PC) return;
        const auto Key=[PC](EShadyportAction Action,bool Down)
        {
            const auto K=ShadyportKeys::Get(Action);
            if (PC->IsInputKeyDown(K)!=Down)
                PC->InputKey(FInputKeyEventArgs::CreateSimulated(K,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
        };
        Key(EShadyportAction::Forward,T>2 && T<3.38);
        Key(EShadyportAction::Left,T>2.65 && T<3.05);
        Key(EShadyportAction::Right,T>=3.05 && T<3.46);
        Key(EShadyportAction::Jump,T>3.38 && T<3.50);
        if (T<3.55) return;
        if (T<12)
        {
            if (Driver->RideSeat==0) Driver->ServerChangeSeat(1);
        }
        else if (Driver->Ride) Driver->Dismount(false);
        else if (T<16) Driver->AddMovementInput(FVector::RightVector);
        else if (T>18)
        {
            Done=true;
            UE_LOG(LogTemp,Display,TEXT("CABIN_TRIAL DONE"));
        }
    }

    // Sample after movement and skeletal evaluation, never inside the seat setter.
    void ProbeCabin(UWorld* World,ELevelTick Tick,float)
    {
        static const bool Enabled=FParse::Param(FCommandLine::Get(),TEXT("CabinProbe"));
        if (!Enabled || Tick!=LEVELTICK_All || !World->GetMapName().EndsWith(TEXT("TestZone"))) return;
        if (World->GetNetMode()==NM_ListenServer) { RunCabinTrial(World); return; }
        if (World->GetNetMode()!=NM_Client) return;
        for (TActorIterator<AShadyportCharacter> It(World);It;++It)
        {
            if (It->GetLocalRole()!=ROLE_SimulatedProxy || It->IsBot()) continue;
            auto* Mesh=It->GetMesh();
            auto* Car=It->Ride.Get();
            auto* Frame=Car ? Car->CabinFrame() : static_cast<USceneComponent*>(It->GetCapsuleComponent());
            if (!Frame || !Mesh || Mesh->GetBoneIndex(TEXT("head"))==INDEX_NONE) continue;
            const auto* Move=It->GetCharacterMovement();
            const int32 Smooth=Move->NetworkSmoothingMode==ENetworkSmoothingMode::Exponential ? 1 :
                Move->NetworkSmoothingMode==ENetworkSmoothingMode::Disabled && Move->bNetworkSmoothingComplete ? 0 : -1;
            const auto Head=Mesh->GetSocketTransform(TEXT("head")).GetRelativeTransform(Frame->GetComponentTransform());
            UE_LOG(LogTemp,Display,TEXT("CABIN seat=%d attached=%d smooth=%d speed=%.2f mesh=%s head=%s turn=%.3f slip=%.3f"),
                Car ? int32(It->RideSeat) : -1,int32(Mesh->GetAttachParent()==Frame),Smooth,
                Car ? double(Car->Speed) : It->GetVelocity().Size2D(),*CabinTransform(Mesh->GetRelativeTransform()),*CabinTransform(Head),
                Car ? Car->Turn : 0.f,Car ? Car->Slip : 0.f);
        }
    }

    const FDelegateHandle CabinProbeHandle=FWorldDelegates::OnWorldPostActorTick.AddStatic(ProbeCabin);
}
#endif
