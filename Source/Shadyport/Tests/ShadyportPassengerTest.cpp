#include "ShadyportGame.h"

#if WITH_EDITOR
#include "ShadyportCar.h"
#include "ShadyportDrivingPose.h"
#include "ShadyportPassengerPose.h"
#include "ShadyportSkinSample.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/CommandLine.h"
#include "TimerManager.h"

namespace
{
    // Observe the replicated passenger independently of the driver's steering test.
    void InspectPassenger(AShadyportCharacter& Passenger,int32 Model,int32 Seat)
    {
        auto* Car=Passenger.Ride.Get();
        auto* Mesh=Passenger.GetMesh();
        if (!Car || !Mesh || !Car->Driver || Car->FleetIndex()!=Model || Passenger.RideSeat!=Seat ||
            Mesh->GetAttachParent()!=Car->CabinFrame())
        {
            UE_LOG(LogTemp,Error,TEXT("PASSENGER FAIL model=%d seat=%d attachment"),Model,Seat);
            return;
        }
        const auto* Worn=Mesh;
        for (const USceneComponent* Child:Mesh->GetAttachChildren())
            if (const auto* Part=Cast<USkeletalMeshComponent>(Child); Part && Part->ComponentHasTag(TEXT("ShadyportStreet")))
                Worn=Part;
        TArray<FVector3f> Rest,Points;
        if (!ShadyportSkinSample::Bind(*Worn,Rest))
        {
            UE_LOG(LogTemp,Error,TEXT("PASSENGER FAIL model=%d seat=%d missing skin"),Model,Seat);
            return;
        }
        ShadyportSkinSample::Skin(*Worn,Rest,Points,1);
        const auto& Frame=Car->CabinFrame()->GetComponentTransform();
        const auto Cabin=Worn->GetComponentTransform().GetRelativeTransform(Frame);
        const auto Fit=ShadyportPassengerPose::Fit(Model,Seat);
        const FVector Centre(Fit.X+7.,Fit.Y,Fit.Z+59.);
        const double Top=Seat==2 ? ShadyportPassengerPose::RearTop(Model) : Fit.Z-ShadyportDrivingPose::CushionDrop[Model];
        double Pan=1.e6;
        for (const auto& Vertex:Points)
        {
            const FVector C=Cabin.TransformPosition(FVector(Vertex))-Centre;
            if (FMath::Abs(C.X)<10 && FMath::Abs(C.Y)<14)
                Pan=FMath::Min(Pan,C.Z+73.+Fit.Z-Top);
        }
        const auto Bone=[&](FName Name){return Frame.InverseTransformPosition(Mesh->GetSocketLocation(Name));};
        const auto Flex=[&](FName A,FName B,FName C)
        {
            const FVector U=Bone(B)-Bone(A),V=Bone(C)-Bone(B);
            if (U.IsNearlyZero() || V.IsNearlyZero()) return 180.;
            return FMath::RadiansToDegrees(FMath::Acos(U.GetSafeNormal()|V.GetSafeNormal()));
        };
        const double Knee=FMath::Max(Flex("thigh_l","calf_l","foot_l"),Flex("thigh_r","calf_r","foot_r"));
        const double Elbow=FMath::Max(Flex("upperarm_l","lowerarm_l","hand_l"),Flex("upperarm_r","lowerarm_r","hand_r"));
        const FVector Hip=Bone("pelvis"),L=Bone("hand_l")-Hip,R=Bone("hand_r")-Hip;
        const double Error=FVector::Dist2D(Hip,Centre);
        const bool Ok=Hip.Y>25. && (Seat!=2 || Hip.X<ShadyportPassengerPose::Fit(Model,1).X-60.) &&
            FMath::Abs(Pan)<=1.2 && Error<=1.2 && Knee<=150. && Elbow<=145. &&
            L.Y<0. && R.Y>0. && L.X>0. && R.X>0. && L.Z>0. && R.Z>0.;
        UE_LOG(LogTemp,Display,TEXT("PASSENGER %s model=%d seat=%d speed=%.1f steer=%.3f pan=%.3f hip=%.3f lateral=%.2f knee=%.2f elbow=%.2f left=%.2f,%.2f,%.2f right=%.2f,%.2f,%.2f dt=%.3f"),
            Ok ? TEXT("PASS") : TEXT("FAIL"),Model,Seat,Car->Speed,Car->SteeringPose(),Pan,Error,Hip.Y,Knee,Elbow,
            L.X,L.Y,L.Z,R.X,R.Y,R.Z,Passenger.GetWorld()->GetDeltaSeconds()*1000.);
    }

    void PassengerTrial(const TArray<FString>& Args,UWorld* World)
    {
        if (!World || Args.Num()!=1 || !World->GetMapName().EndsWith(TEXT("TestZone")) ||
            !FParse::Param(FCommandLine::Get(),TEXT("RenderOffscreen")) ||
            (World->GetNetMode()!=NM_ListenServer && World->GetNetMode()!=NM_Client)) return;
        auto* PC=World->GetFirstPlayerController();
        if (!PC) return;
        if (World->GetNetMode()==NM_ListenServer && Args[0].IsNumeric())
        {
            // Select one of the two passenger slots without requiring a third peer.
            const int32 Seat=FCString::Atoi(*Args[0]);
            auto* P=Cast<AShadyportCharacter>(PC->GetPawn());
            if (!P || Seat<1 || Seat>2) return;
            for (TActorIterator<AShadyportCar> It(World);It;++It)
            {
                if (!It->Driver || !It->Driver->IsPlayerControlled() || It->Driver->IsLocallyControlled() ||
                    It->FleetIndex()>7 || (Seat==2 && It->FleetIndex()==7) || (P->Ride && P->Ride!=*It)) continue;
                P->Ride=*It;
                P->RideSeat=Seat;
                P->ForceNetUpdate();
                UE_LOG(LogTemp,Display,TEXT("PASSENGER staged model=%d seat=%d"),It->FleetIndex(),Seat);
                return;
            }
        }
        if (Args[0]!=TEXT("sample")) return;
        for (TActorIterator<AShadyportCharacter> It(World);It;++It)
        {
            auto* P=*It;
            if (!P->Ride || P->RideSeat<1 || P->RideSeat>2 || P->Ride->FleetIndex()>7) continue;
            const int32 Model=P->Ride->FleetIndex(),Seat=P->RideSeat;
            FTimerHandle Tick,End;
            auto& Timers=World->GetTimerManager();
            Timers.SetTimer(Tick,FTimerDelegate::CreateWeakLambda(P,[P,Model,Seat]()
            {
                InspectPassenger(*P,Model,Seat);
            }),.001f,FTimerManagerTimerParameters{.bLoop=true,.bMaxOncePerFrame=true});
            Timers.SetTimer(End,FTimerDelegate::CreateWeakLambda(PC,[World,Tick]() mutable
            {
                World->GetTimerManager().ClearTimer(Tick);
                UE_LOG(LogTemp,Display,TEXT("PASSENGER done"));
            }),4.35f,false);
            return;
        }
        UE_LOG(LogTemp,Error,TEXT("PASSENGER FAIL missing passenger"));
    }

    FAutoConsoleCommandWithWorldAndArgs PassengerCommand(TEXT("Shadyport.TestPassenger"),
        TEXT("TestZone offscreen. After TestSteering road, assign host seat 1 or 2, then sample on both peers."),
        FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&PassengerTrial));
}
#endif
