#if !UE_BUILD_SHIPPING
#include "FugaGame.h"
#include "FugaTradeRules.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

// Exercise the replicated animation state independently of stock and market access.
struct FFugaConsumeTest
{
    static void Tick(AFugaCharacter& R)
    {
        using namespace FugaTrade;
        static constexpr int Items[]={Plate,Dobra,Cafe,Fonte,Conserva,Posto,Estiva,Lota,Bica};
        constexpr int N=UE_ARRAY_COUNT(Items);
        static int Seen=0, Last=-1;
        static bool Passed=true, Done=false;
        if (Done || R.IsBot()) return;
        const double Now=R.Clock();
        if (R.GetNetMode()==NM_Client)
        {
            static const double Deadline=FPlatformTime::Seconds()+55.;
            if (FPlatformTime::Seconds()>Deadline)
            {
                Done=true;
                UE_LOG(LogTemp,Error,TEXT("FUGA_TEST FAIL consume_pose remote mask %d"),Seen);
                if (FParse::Param(FCommandLine::Get(),TEXT("ConsumeExit"))) FPlatformMisc::RequestExit(false);
                return;
            }
            if (R.IsLocallyControlled())
            {
                for (TActorIterator<AFugaCharacter> It(R.GetWorld());It;++It)
                    if (*It!=&R && !It->IsBot() && It->Consuming)
                        R.GetController()->SetControlRotation((It->GetActorLocation()-R.GetActorLocation()).Rotation());
                return;
            }
            if (!R.Consuming || Now<R.ConsumeStart+.2 || Now>R.ConsumeEnd-.1) return;
            for (int I=0;I<N;++I)
            {
                if (Items[I]!=R.Consuming || (Seen & (1<<I))) continue;
                if (!R.BodySupply || R.DressedSupply!=R.Consuming) return;
                Seen|=1<<I;
                FString Folder;
                if (FParse::Value(FCommandLine::Get(),TEXT("ConsumeShots="),Folder))
                    FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("remote%02d.png"),I),false,false);
                Passed &= R.BodySupply && R.BodySupply->IsVisible()==!Wear(Items[I]) && !R.ViewSupply->IsVisible();
                UE_LOG(LogTemp,Display,TEXT("consume remote %d mask %d"),Items[I],Seen);
            }
            if (Seen!=(1<<N)-1) return;
        }
        else
        {
            if (!R.IsLocallyControlled()) return;
            // Random spawns can be beyond replication range. Bring the observer to the host.
            static bool Paired=false;
            if (!Paired && R.GetNetMode()==NM_ListenServer)
            {
                for (TActorIterator<AFugaCharacter> It(R.GetWorld());It;++It)
                {
                    if (*It==&R || It->IsBot() || !It->IsPlayerControlled()) continue;
                    const FVector Place=R.GetActorLocation()+R.GetActorForwardVector()*240.;
                    Paired=It->TeleportTo(Place,(-R.GetActorForwardVector()).Rotation());
                    UE_LOG(LogTemp,Display,TEXT("consume paired %d distance %.0f"),Paired,It->GetDistanceTo(&R));
                    break;
                }
            }
            static const double Start=Now+3.;
            if (Now<Start) return;
            const int Step=int((Now-Start)/1.25);
            if (Step<4*N)
            {
                const int Id=Items[Step%N];
                const bool First=(Step/N)%2==0;
                R.PerspectiveOptions.Mode=First ? FugaSettings::EPerspectiveMode::First : FugaSettings::EPerspectiveMode::Third;
                R.bComfort=Step>=2*N;
                R.ConsumeStart=Start+1.25*Step;
                R.ConsumeEnd=R.ConsumeStart+1.;
                R.Consuming=Now<R.ConsumeEnd ? Id : 0;
                if (R.bComfort) R.AddMovementInput(R.GetActorRightVector(),Step%2 ? -.3f : .3f);
                if (Step==Last || Now<R.ConsumeStart+.54 || !R.Consuming) return;
                Last=Step;
                ++Seen;
                const bool Ok=R.bShowingFirstPerson==First && R.BodySupply && R.ViewSupply &&
                    R.BodySupply->IsVisible()==!Wear(Id) && R.ViewSupply->IsVisible()==!Wear(Id) &&
                    !R.BodySupply->GetComponentTransform().ContainsNaN() && !R.ViewSupply->GetComponentTransform().ContainsNaN();
                Passed &= Ok;
                UE_LOG(LogTemp,Display,TEXT("consume step %d id %d first %d ok %d"),Step,Id,R.bShowingFirstPerson,Ok);
                FString Folder;
                if (!R.bComfort && FParse::Value(FCommandLine::Get(),TEXT("ConsumeShots="),Folder))
                    FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("use%02d.png"),Step),false,false);
                return;
            }
            R.Consuming=0;
            Passed &= Seen==4*N && !R.bSupplyShown;
        }
        Done=true;
        UE_LOG(LogTemp,Display,TEXT("FUGA_TEST %s consume_pose"),Passed ? TEXT("PASS") : TEXT("FAIL"));
        if (FParse::Param(FCommandLine::Get(),TEXT("ConsumeExit"))) FPlatformMisc::RequestExit(false);
    }
};
namespace FugaConsumeTest
{
    void Tick(AFugaCharacter& R) { FFugaConsumeTest::Tick(R); }
}
#endif
