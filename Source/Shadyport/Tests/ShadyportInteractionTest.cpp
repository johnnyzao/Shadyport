#include "CoreMinimal.h"
#if !UE_BUILD_SHIPPING
#include "ShadyportBlock.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportFieldCache.h"
#include "ShadyportInteraction.h"
#include "ShadyportKeys.h"
#include "Camera/CameraActor.h"
#include "Components/BoxComponent.h"
#include "Containers/Ticker.h"
#include "EngineUtils.h"
#include "Engine/GameViewportClient.h"
#include "HAL/IConsoleManager.h"
#include "InputKeyEventArgs.h"

namespace
{
    void TestInteraction(UWorld* World)
    {
        if (!World || !World->GetMapName().EndsWith(TEXT("TestZone")) || World->GetNetMode()!=NM_Standalone ||
            !FParse::Param(FCommandLine::Get(),TEXT("TestInteraction"))) return;
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda(
            [Weak=TWeakObjectPtr<UWorld>(World),Step=0,Errors=0,Start=0.,Camera=TWeakObjectPtr<ACameraActor>(),
             Lower=TWeakObjectPtr<AShadyportFieldCache>(),Wall=TWeakObjectPtr<AActor>()](float) mutable
        {
            auto* W=Weak.Get();
            auto* PC=W ? Cast<AShadyportPlayerController>(W->GetFirstPlayerController()) : nullptr;
            auto* P=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
            if (!P || !PC->FieldReady()) return W!=nullptr;
            const double Now=W->GetTimeSeconds();
            if (Now<4 || Now-Start<.2) return true;
            const FVector Base=FShadyportBlock::Origin+FVector(-9758,1390,0);
            AShadyportFieldCache *Fridge=nullptr,*Cabinet=nullptr;
            for (TActorIterator<AShadyportFieldCache> It(W);It;++It)
            {
                if (It->HeistSite==-6 && It->GetActorLocation().Equals(Base,2)) Fridge=*It;
                if (*It!=Lower.Get() && It->HeistSite==-5 && FVector::Dist2D(It->GetActorLocation(),Base+FVector(18,-100,0))<2.) Cabinet=*It;
            }
            if (!Fridge || !Cabinet)
            {
                if (Now<30) return true;
                UE_LOG(LogTemp,Error,TEXT("INTERACTION_TEST FAIL missing kitchen"));
                return false;
            }
            auto Aim=[&](FVector Point,double Side=0.)
            {
                const FVector Lens=Base+FVector(-275,-65+Side,175);
                Camera->SetActorLocationAndRotation(Lens,(Base+Point-Lens).Rotation());
                PC->SetViewTarget(Camera.Get());
            };
            auto Check=[&](bool Ok,const TCHAR* Name)
            {
                Errors+=!Ok;
                UE_LOG(LogTemp,Display,TEXT("USE_CHECK %s %s"),Name,Ok ? TEXT("PASS") : TEXT("FAIL"));
            };
            auto Expect=[&](AShadyportFieldCache* Wanted,const TCHAR* Name)
            {
                auto* Hit=AShadyportFieldCache::Nearby(*P);
                Check(Hit==Wanted,Name);
                if (Hit!=Wanted)
                {
                    const FShadyportInteractionRay Ray(*P);
                    UE_LOG(LogTemp,Display,TEXT("USE_CHECK got=%s fridge=%d cabinet=%d pawn=%s lens=%s direction=%s"),
                        Hit ? *Hit->Title : TEXT("none"),Fridge->CanReach(*P),Cabinet->CanReach(*P),
                        *(P->GetActorLocation()-Base).ToString(),*(Ray.Origin-Base).ToString(),*Ray.Direction.ToString());
                }
            };
            auto Use=[&]()
            {
                PC->FieldInput(FInputKeyEventArgs(W->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),
                    ShadyportKeys::Get(EShadyportAction::Use),IE_Pressed,1.f,false,FPlatformTime::Cycles64()),*P);
            };
            const FVector Door(-34,0,101), Low(3,-100,35);
            switch (Step)
            {
            case 0:
                Camera=W->SpawnActor<ACameraActor>();
                P->SetActorLocation(Base+FVector(-81,-60,98));
                Aim(Door);
                break;
            case 1:
                {
                    const FShadyportInteractionRay Ray(*P);
                    const FQuat Frame=Ray.Direction.Rotation().Quaternion();
                    const FVector Centre=Ray.Origin+Ray.Direction*150.;
                    const double Direct=Ray.Score(Centre,FVector(20),Frame);
                    const double Edge=Ray.Score(Centre+Frame.RotateVector(FVector(0,24,0)),FVector(20),Frame);
                    Check(Direct<Edge && Edge<DBL_MAX,TEXT("direct_beats_margin"));
                    Check(Ray.Score(Centre+Frame.RotateVector(FVector(0,27,0)),FVector(20),Frame)==DBL_MAX,TEXT("margin_limit"));
                }
                Expect(Fridge,TEXT("fridge_beside_cabinet"));
                Aim(Low);
                break;
            case 2:
                Expect(Cabinet,TEXT("cabinet_without_moving"));
                Aim(FVector(3,-100,175));
                break;
            case 3:
                Expect(Cabinet,TEXT("level_view_above_low_cabinet"));
                Aim(FVector(3,-100,245));
                break;
            case 4:
                Expect(nullptr,TEXT("too_high_above_low_cabinet"));
                Aim(FVector(0,-172,125));
                break;
            case 5:
                Expect(nullptr,TEXT("wall"));
                P->SetActorLocation(Base+FVector(-255,-12,98));
                Aim(Door);
                break;
            case 6:
                Expect(nullptr,TEXT("out_of_reach"));
                P->SetActorLocation(Base+FVector(-150,-30,98));
                Wall=W->SpawnActor<AActor>();
                {
                    auto* Block=NewObject<UBoxComponent>(Wall.Get());
                    Wall->SetRootComponent(Block);
                    Block->SetBoxExtent(FVector(5,70,100));
                    Block->SetCollisionProfileName(TEXT("BlockAll"));
                    Block->RegisterComponent();
                    Wall->SetActorLocation(Base+FVector(-91,0,100));
                }
                break;
            case 7:
                Expect(nullptr,TEXT("solid_obstacle"));
                Check(!Fridge->CanReach(*P),TEXT("server_rejects_wall"));
                Wall->Destroy();
                P->SetActorLocation(Base+FVector(-79,0,98));
                Aim(Door,80);
                break;
            case 8:
                Expect(Fridge,TEXT("close_opposite_shoulder"));
                Use();
                break;
            case 9:
                if (!Fridge->FurnitureState && Now-Start<10.) return true;
                Check(Fridge->FurnitureState && !Cabinet->FurnitureState && PC->FieldOpen(),TEXT("E_opens_fridge_only"));
                if (PC->FieldOpen()) Use();
                Aim(FVector(3,-100,175));
                break;
            case 10:
                Check(!PC->FieldOpen(),TEXT("E_closes"));
                Expect(Cabinet,TEXT("next_to_open_fridge"));
                Use();
                break;
            case 11:
                if (!Cabinet->FurnitureState && Now-Start<10.) return true;
                Check(Cabinet->FurnitureState && PC->FieldOpen(),TEXT("E_opens_low_cabinet_at_level_pitch"));
                if (PC->FieldOpen()) Use();
                P->SetActorLocation(Base+FVector(-115,-90,98));
                Cabinet->SetFurnitureState(0);
                Cabinet->SetActorLocation(Base+FVector(18,-100,140));
                Aim(Low+FVector(0,0,140));
                break;
            case 12:
                Expect(Cabinet,TEXT("overhead_cabinet"));
                PC->SetViewTarget(P);
                PC->SetControlRotation((Base+Door-P->GetPawnViewLocation()).Rotation());
                break;
            case 13:
            case 14:
            case 15:
            case 16:
            case 17:
                PC->SetControlRotation((Base+Door-FShadyportInteractionRay(*P).Origin).Rotation());
                break;
            case 18:
                Check(PC->GetViewTarget()==P,TEXT("player_camera"));
                Expect(Fridge,TEXT("actual_player_view"));
                Fridge->SetFurnitureState(0);
                Aim(FVector(-34,0,234));
                break;
            case 19:
                Expect(Fridge,TEXT("above_fridge_beside_cabinet"));
                Aim(FVector(3,-100,95));
                break;
            case 20:
                Expect(Cabinet,TEXT("below_high_cabinet"));
                Aim(FVector(3,-180,95));
                break;
            case 21:
                Expect(nullptr,TEXT("vertical_help_does_not_widen_sides"));
                Lower=AShadyportFieldCache::Create(*W,AShadyportFieldCache::Crate,
                    Base+FVector(18,-100,0),Cabinet->Title,{},Cabinet->GetActorRotation());
                if (!Lower.IsValid())
                {
                    UE_LOG(LogTemp,Error,TEXT("INTERACTION_TEST FAIL second cabinet"));
                    return false;
                }
                Lower->HeistSite=-5;
                Lower->SetFurnitureState(0);
                Aim(Low);
                break;
            case 22:
                Expect(Lower.Get(),TEXT("stack_lower_direct"));
                Aim(FVector(3,-100,90));
                break;
            case 23:
                Expect(Lower.Get(),TEXT("stack_gap_near_lower"));
                Aim(FVector(3,-100,122));
                break;
            case 24:
                Expect(Cabinet,TEXT("stack_gap_near_upper"));
                Aim(FVector(3,-100,175));
                break;
            case 25:
                Expect(Cabinet,TEXT("stack_upper_direct"));
                Aim(FVector(-34,0,112));
                break;
            case 26:
                Expect(Fridge,TEXT("horizontal_switch_beside_stack"));
                Aim(FVector(3,-100,122));
                break;
            case 27:
                Use();
                break;
            case 28:
                if (!Cabinet->FurnitureState && Now-Start<10.) return true;
                Check(Cabinet->FurnitureState && !Lower->FurnitureState && PC->FieldOpen(),TEXT("E_upper_from_gap"));
                if (PC->FieldOpen()) Use();
                Aim(FVector(3,-100,90));
                break;
            case 29:
                Use();
                break;
            case 30:
                if (!Lower->FurnitureState && Now-Start<10.) return true;
                Check(Lower->FurnitureState && PC->FieldOpen(),TEXT("E_lower_from_gap"));
                UE_LOG(LogTemp,Display,TEXT("INTERACTION_TEST %s errors=%d"),Errors ? TEXT("FAIL") : TEXT("PASS"),Errors);
                return false;
            }
            Start=Now;
            ++Step;
            return true;
        }));
    }
    FAutoConsoleCommandWithWorld InteractionCommand(TEXT("Shadyport.TestInteraction"),TEXT("Check focus in the TestZone kitchen."),
        FConsoleCommandWithWorldDelegate::CreateStatic(&TestInteraction));
}
#endif
