#include "CoreMinimal.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportCar.h"
#include "ShadyportBlock.h"
#include "Components/BoxComponent.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

static FAutoConsoleCommand LedgeTestCommand(TEXT("Shadyport.TestLedge"),TEXT("Check drop, road and wall in standalone TestZone."),
    FConsoleCommandDelegate::CreateLambda([](){
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([](float)
        {
            UWorld* W=GEngine && GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
            if (!W || !W->HasBegunPlay()) return true;
            if (W->GetNetMode()!=NM_Standalone || !W->GetMapName().EndsWith(TEXT("TestZone"))) return false;
            const FVector Base=FShadyportBlock::Origin+FVector(1800,-4600,550);
            auto Box=[&](FVector Centre,FVector Half)
            {
                auto* A=W->SpawnActor<AActor>();
                auto* B=NewObject<UBoxComponent>(A);
                A->SetRootComponent(B);
                B->InitBoxExtent(Half);
                B->SetCollisionProfileName(TEXT("BlockAll"));
                B->SetWorldLocation(Base+Centre);
                B->RegisterComponent();
                return A;
            };
            auto* Road=Box({0,0,-25},{1800,600,25});
            auto* Wall=Box({1300,0,180},{25,600,180});
            for (double Height : {35.,120.})
            {
                auto* Lip=Box({-800,0,Height*.5},{800,600,Height*.5});
                for (int32 Model:AShadyportCar::GarageCars)
                {
                    FActorSpawnParameters Params;
                    Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
                    auto* Car=W->SpawnActor<AShadyportCar>(Base+FVector(-650,0,Height+73),FRotator::ZeroRotator,Params);
                    bool Fell=false,Landed=false,Stopped=false;
                    FVector P=FVector::ZeroVector;
                    if (Car && Car->SelectFleetCar(Model))
                    for (int32 I=0;I<400;++I)
                    {
                        Car->Speed=600;
                        Car->Tick(1.f/60);
                        P=Car->GetActorLocation()-Base;
                        Fell|=Car->IsAirborne() && P.Z>74 && P.Z<Height+72;
                        Landed|=Fell && !Car->IsAirborne() && FMath::Abs(P.Z-73)<1 && P.X>500;
                        if (Car->Speed<=0) { Stopped=P.X>800 && P.X<1275; break; }
                    }
                    UE_LOG(LogTemp,Display,TEXT("LEDGE %d %.0f %s x=%.1f z=%.1f fall=%d land=%d wall=%d"),Model,Height,Landed && Stopped ? TEXT("PASS"):TEXT("FAIL"),P.X,P.Z,Fell,Landed,Stopped);
                    if (Car) Car->Destroy();
                }
                Lip->Destroy();
            }
            Wall->Destroy();
            Road->Destroy();
            return false;
        }),3.f);
    }));
#endif
