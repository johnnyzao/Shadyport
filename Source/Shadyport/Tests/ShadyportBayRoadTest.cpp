#include "CoreMinimal.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "ShadyportKeys.h"
#include "InputKeyEventArgs.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"

namespace BayRoadTest
{
    struct Segment
    {
        FString Name;
        FVector A,B;
    };

    static bool Load(TArray<Segment>& Routes)
    {
        FString File;
        if (!FParse::Value(FCommandLine::Get(),TEXT("BayRoads="),File)) return false;
        TArray<FString> Rows;
        if (!FFileHelper::LoadFileToStringArray(Rows,*File)) return false;
        for (auto& Row:Rows)
        {
            TArray<FString> V;
            if (Row.ParseIntoArrayWS(V)!=7) return false;
            auto Point=[&](int32 I){return FVector(FCString::Atod(*V[I]),FCString::Atod(*V[I+1]),FCString::Atod(*V[I+2]))*100.;};
            Routes.Add(Segment{V[0],Point(1),Point(4)});
        }
        return !Routes.IsEmpty();
    }

    static bool Floor(UWorld* W,FVector& P,AShadyportCar* Ignore)
    {
        FHitResult H;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(BayRoad),false,Ignore);
        const double Above=P.Y>120000 ? 440. : 320.;
        if (!W->LineTraceSingleByChannel(H,P+FVector(0,0,Above),P-FVector(0,0,320),ECC_WorldStatic,Q)
            || H.ImpactNormal.Z<.8 || H.ImpactPoint.Z<-1) return false;
        P.Z=H.ImpactPoint.Z+73;
        return true;
    }

    static AShadyportCar* Create(UWorld* W,int32 Model,FVector Start)
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto* Car=W->SpawnActor<AShadyportCar>(Start,FRotator::ZeroRotator,Params);
        if (Car && Car->SelectFleetCar(Model)) return Car;
        if (Car) Car->Destroy();
        return nullptr;
    }

    static void Solo(UWorld* W,const TArray<Segment>& Routes)
    {
        int32 Only=-1;
        FParse::Value(FCommandLine::Get(),TEXT("RoadModel="),Only);
        for (int32 Model:AShadyportCar::GarageCars)
        {
            if (Only>=0 && Model!=Only) continue;
            auto* Car=Create(W,Model,FVector(0,0,10000));
            if (!Car) { UE_LOG(LogTemp,Error,TEXT("BROAD spawn %d"),Model); continue; }
            for (const auto& R:Routes)
            for (int32 Rev=0;Rev<2;++Rev)
            {
                FVector A=Rev ? R.B : R.A;
                const FVector B=Rev ? R.A : R.B;
                const FVector D=(B-A).GetSafeNormal2D();
                const double Length=FVector::Dist2D(A,B);
                const bool Ground=Floor(W,A,Car);
                Car->SetGarageHome(A);
                Car->Park();
                Car->Integrity=100;
                Car->SetActorRotation(D.Rotation());
                FVector P=A;
                double Progress=0.;
                float Min=1.f;
                const float Pace=1500;
                for (int32 I=0;Ground && Progress<Length && I<Length/15.+60;++I)
                {
                    if (!Car->IsAirborne()) Car->Speed=Pace;
                    Car->Tick(1.f/60);
                    P=Car->GetActorLocation();
                    Progress=D.Dot(P-A);
                    Min=FMath::Min(Min,Car->Speed/Pace);
                    if (Min<.8f || Car->Integrity<100 || Car->IsOverturned()) break;
                }
                FVector Destination=B;
                const bool EndFloor=Floor(W,Destination,Car);
                const bool Ok=Ground && Progress>=Length && Min>=.8f && Car->Integrity==100 &&
                    EndFloor && FMath::Abs(P.Z-Destination.Z)<100;
                UE_LOG(LogTemp,Display,TEXT("BROAD %d %s %d %s %.0f/%.0f min=%.2f pos=%s target=%.1f hp=%d air=%d pitch=%.2f"),
                    Model,*R.Name,Rev,!Ground ? TEXT("FLOOR") : Ok ? TEXT("PASS") : TEXT("FAIL"),Progress,Length,Min,*P.ToString(),Destination.Z,Car->Integrity,Car->IsAirborne(),Car->GetActorRotation().Pitch);
            }
            Car->Destroy();
        }
    }

    struct Network
    {
        TArray<Segment> Routes;
        TWeakObjectPtr<AShadyportCar> Vehicle;
        int32 Index=0;
        double StartTime=0,Finished=-1;
        FVector Origin;
        bool Powered=false;
        bool Tick(UWorld* W)
        {
            auto* PC=W->GetFirstPlayerController();
            if (!PC || !PC->GetPawn()) return true;
            if (W->GetNetMode()==NM_Client)
            {
                auto* Player=Cast<AShadyportCharacter>(PC->GetPawn());
                if (Player && Player->Ride && Player->Ride->Driver==Player)
                {
                    auto* C=Player->Ride.Get();
                    const auto Key=ShadyportKeys::Get(EShadyportAction::Forward);
                    if (!PC->IsInputKeyDown(Key))
                        PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key,IE_Pressed,1.f));
                    UE_LOG(LogTemp,Display,TEXT("BCLIENT %d %s speed=%.1f"),C->FleetIndex(),*C->GetActorLocation().ToString(),C->Speed);
                }
                return true;
            }
            AShadyportCharacter* Driver=nullptr;
            for (auto It=W->GetPlayerControllerIterator();It;++It)
                if (It->Get() && !It->Get()->IsLocalController())
                    Driver=Cast<AShadyportCharacter>(It->Get()->GetPawn());
            if (!Driver) return true;
            const int32 Count=AShadyportCar::GarageCount;
            if (Index>=Routes.Num()*Count) return false;
            const auto& R=Routes[Index/Count];
            const int32 Model=AShadyportCar::GarageCars[Index%Count];
            const double Now=W->TimeSeconds;
            auto* Car=Vehicle.Get();
            if (!Car)
            {
                Origin=R.A;
                Origin.Z+=73;
                Car=Create(W,Model,Origin);
                if (!Car) { UE_LOG(LogTemp,Error,TEXT("BNET spawn failed %d"),Model); return false; }
                Vehicle=Car;
                Car->SetGarageHome(Origin);
                Car->SetActorLocationAndRotation(Origin,(R.B-R.A).GetSafeNormal2D().Rotation());
                PC->GetPawn()->SetActorLocation(Origin+FVector(750,-750,40));
                Car->SetOwner(Driver->GetController());
                Driver->SetActorLocation(Origin-Car->GetActorRightVector()*250.+FVector(0,0,85),
                    false,nullptr,ETeleportType::TeleportPhysics);
                Driver->Ride=Car;
                Driver->RideSeat=0;
                Car->Driver=Driver;
                Car->ForceNetUpdate();
                Driver->ForceNetUpdate();
                StartTime=Now;
                Powered=false;
                Finished=-1;
                UE_LOG(LogTemp,Display,TEXT("BSTART %d %s seat=%d"),Model,*R.Name,int32(Driver->Ride==Car));
                return true;
            }
            const FVector P=Car->GetActorLocation();
            const double Progress=(P-Origin).Dot((R.B-R.A).GetSafeNormal2D());
            Powered|=Car->Gas>0;
            if (Finished<0)
            {
                const bool Arrived=Progress>=FVector::Dist2D(R.A,R.B) && !Car->IsAirborne();
                const double Timeout=10.+FVector::Dist2D(R.A,R.B)/1800.;
                if (!Arrived && Now-StartTime<Timeout) return true;
                const bool Ok=Arrived && Powered && Driver->Ride==Car && Car->Integrity==100 && FMath::Abs(P.Z-R.B.Z-73)<100;
                UE_LOG(LogTemp,Display,TEXT("BNET %d %s %s pos=%s gas=%d speed=%.1f hp=%d"),Model,*R.Name,Ok ? TEXT("PASS"):TEXT("FAIL"),*P.ToString(),Powered,Car->Speed,Car->Integrity);
                Finished=Now;
                Car->ForceNetUpdate();
            }
            if (Now-Finished<.22) return true;
            Car->ReleaseDriver(false);
            Driver->Ride=nullptr;
            Car->Destroy();
            Vehicle.Reset();
            ++Index;
            return true;
        }
    };

    static FAutoConsoleCommand Run(TEXT("Shadyport.TestBayRoads"),TEXT("Check Bay driving routes."),
        FConsoleCommandDelegate::CreateLambda([](){
            auto State=MakeShared<Network>();
            FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([State](float){
                auto* W=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
                if (!W || !W->HasBegunPlay() || !W->GetMapName().EndsWith(TEXT("PortoGaia")) || W->TimeSeconds<2) return true;
                if (W->GetNetMode()!=NM_Client && State->Routes.IsEmpty())
                {
                    if (!Load(State->Routes)) return false;
                    for (int32 Variant:AShadyportCar::GarageCars)
                        UE_LOG(LogTemp,Display,TEXT("BROAD_MODEL %d"),Variant);
                }
                if (W->GetNetMode()==NM_Standalone) Solo(W,State->Routes);
                else if (State->Tick(W)) return true;
                UE_LOG(LogTemp,Display,TEXT("BROAD_DONE"));
                return false;
            }),.025f);
        }));
}
#endif
