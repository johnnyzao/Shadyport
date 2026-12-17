#if !UE_BUILD_SHIPPING
#include "Algo/Count.h"
#include "ShadyportGame.h"
#include "ShadyportTradeRules.h"
#include "ShadyportCity.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

// Exercise the replicated animation state independently of stock and market access.
struct FShadyportConsumeTest
{
    // Passive record for Tests/placas_rede.py: what this machine shows of the thief during a real use.
    static void Watch(AShadyportCharacter& R)
    {
        const auto* Member=R.GetPlayerState<AShadyportPlayerState>();
        if (R.IsBot() || !Member || Member->Profile!=ShadyportCity::Thief) return;
        // Count samples after the use instead of seconds: a slow frame must not end the record early.
        static double Next=0;
        static int32 Tail=0;
        const double Now=R.Clock(),Real=FPlatformTime::Seconds();
        if (R.Consuming) Tail=5;
        if (!Tail || Real<Next) return;
        if (!R.Consuming) --Tail;
        Next=Real+.04;
        const auto Seen=[&R](const UStaticMeshComponent* Part)
        {
            return Part && Part->IsVisible() && Part->GetStaticMesh() &&
                !(R.IsLocallyControlled() && Part->bOwnerNoSee);
        };
        const FString Held=R.BodySupply && R.BodySupply->GetStaticMesh() ? R.BodySupply->GetStaticMesh()->GetName() : TEXT("none");
        const FVector Hand=R.GetMesh()->GetSocketLocation(TEXT("HandGrip_R"))-R.GetMesh()->GetBoneLocation(TEXT("pelvis"));
        UE_LOG(LogTemp,Display,TEXT("PLATE_WATCH item=%d start=%d phase=%d first=%d body=%d view=%d gun=%d mesh=%s hand=%d armor=%d hp=%d hud=%d"),
            int32(R.Consuming),FMath::RoundToInt32(R.ConsumeStart*1000.),
            FMath::RoundToInt32((Now-R.ConsumeStart)/FMath::Max(.001,R.ConsumeEnd-R.ConsumeStart)*100.),
            int32(R.bShowingFirstPerson),int32(Seen(R.BodySupply)),int32(Seen(R.ViewSupply)),
            int32(R.Prop->IsVisible() || R.OuterProp->IsVisible()),*Held,FMath::RoundToInt32(Hand.Z*10.),
            int32(R.Armor),int32(R.HP),FMath::RoundToInt32(R.LocalPlateDisplay.Visible*10.f));
    }

    static void Tick(AShadyportCharacter& R)
    {
        static const bool bWatch=FParse::Param(FCommandLine::Get(),TEXT("ShadyportPlateWatch"));
        if (bWatch) { Watch(R); return; }
        using namespace ShadyportTrade;
        static constexpr int Items[]={Plate,Dobra,Cocaine,Fonte,Conserva,Posto,Estiva,Lota,Bica};
        constexpr int N=UE_ARRAY_COUNT(Items);
        static int Seen=0, Last=-1, Switched=0, Released=0;
        static bool RemoteSeated=false;
        static bool Passed=true, Done=false;
        if (Done || R.IsBot()) return;
        // Standalone audio regression, used with -ShadyportConsumeTest -ShadyportRecorteTest.
        if (R.GetNetMode()==NM_Standalone && R.IsLocallyControlled() && FParse::Param(FCommandLine::Get(),TEXT("ShadyportRecorteTest")))
        {
            struct FUse { int Id; double Duration, Active; };
            static constexpr FUse Uses[]={
                {Cocaine,3.2,3.2},{Fonte,1.,1.},{Conserva,2.,2.},{Dobra,1.5,1.5},
                {Posto,5.,2.2},{Estiva,6.,6.},{Plate,2.,2.},{Lota,2.,2.},
                {Dobra,2.5,2.5},{Posto,5.,5.},{Fonte,1.,1.},{Fonte,1.,1.}
            };
            static const double Origin=R.Clock()+1.5;
            static int32 Checked=0;
            double At=Origin;
            for (const auto& Use : Uses)
            {
                if (R.Clock()<At) { R.Consuming=0; return; }
                if (R.Clock()<At+Use.Active)
                {
                    R.Consuming=uint8(Use.Id);
                    R.ConsumeStart=At;
                    R.ConsumeEnd=At+Use.Duration;
                    if (R.Clock()>At+.25 && Last!=Use.Id)
                    {
                        // 14 clips with three slots each; cocaine has two takes, so its third slot stays empty.
                        const bool Ok=R.ConsumeBank.Num()==42 && Algo::CountIf(R.ConsumeBank,[](const auto& W){ return !W.Get(); })==1 &&
                            R.AudioUseStart==At && R.ConsumeVoice.IsValid();
                        Passed&=Ok;
                        ++Checked;
                        Last=Use.Id;
                        UE_LOG(LogTemp,Display,TEXT("RECORTE use=%d duration=%.1f voice=%d group=%d"),Use.Id,Use.Duration,Ok,R.AudioUseGroup);
                    }
                    return;
                }
                if (R.Clock()<At+Use.Active+.35)
                {
                    R.Consuming=0;
                    Last=-1;
                    if (R.Clock()>At+Use.Active+.15) Passed&=!R.ConsumeVoice.IsValid() && R.AudioUseGroup==INDEX_NONE;
                    return;
                }
                At+=Use.Active+.35;
            }
            Done=true;
            UE_LOG(LogTemp,Display,TEXT("RECORTE %s checked=%d"),Passed && Checked==UE_ARRAY_COUNT(Uses) ? TEXT("PASS") : TEXT("FAIL"),Checked);
            if (FParse::Param(FCommandLine::Get(),TEXT("ConsumeExit"))) FPlatformMisc::RequestExit(false);
            return;
        }
        const double Now=R.Clock();
        if (R.GetNetMode()==NM_Client)
        {
            static const double Deadline=FPlatformTime::Seconds()+55.;
            if (FPlatformTime::Seconds()>Deadline)
            {
                Done=true;
                UE_LOG(LogTemp,Error,TEXT("SHADYPORT_TEST FAIL consume_pose remote mask %d"),Seen);
                if (FParse::Param(FCommandLine::Get(),TEXT("ConsumeExit"))) FPlatformMisc::RequestExit(false);
                return;
            }
            if (R.IsLocallyControlled())
            {
                for (TActorIterator<AShadyportCharacter> It(R.GetWorld());It;++It)
                    if (*It!=&R && !It->IsBot() && It->Consuming)
                        R.GetController()->SetControlRotation((It->GetActorLocation()-R.GetActorLocation()).Rotation());
                return;
            }
            // As on the host, judge a pose only after the tick that could draw it.
            static double Before=0;
            const double ShownAt=Before;
            Before=Now;
            if (!R.Consuming || ShownAt<R.ConsumeStart+.2 || Now>R.ConsumeEnd-.1) return;
            if (R.Consuming==Plate && Now>=R.ConsumeStart+1.72)
            {
                if (R.BodySupply && R.ViewSupply && !R.BodySupply->IsVisible() && !R.ViewSupply->IsVisible())
                    RemoteSeated=true;
                return;
            }
            if (R.Consuming==Plate && Now>R.ConsumeStart+1.5) return;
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
            // The host repeats the plate in every pass. The deadline above fails a seat never seen.
            if (Seen!=(1<<N)-1 || !RemoteSeated) return;
        }
        else
        {
            if (!R.IsLocallyControlled()) return;
            // Random spawns can be beyond replication range. Bring the observer to the host.
            static bool Paired=false;
            if (!Paired && R.GetNetMode()==NM_ListenServer)
            {
                for (TActorIterator<AShadyportCharacter> It(R.GetWorld());It;++It)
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
            // Plate comes first in every pass. Allow the full server duration and a reset gap.
            constexpr double Extra=ShadyportRules::PlateSeconds-1.;
            constexpr double PassSeconds=N*1.25+Extra;
            const int Pass=int((Now-Start)/PassSeconds);
            const double Within=Now-Start-Pass*PassSeconds;
            // The pose on screen belongs to the previous tick. After a slow frame, wait for one more.
            static double Before=0;
            const double Shown=Before-Start-Pass*PassSeconds;
            const double ShownAt=Before;
            Before=Now;
            const int Index=Within<1.25+Extra ? 0 : int((Within-Extra)/1.25);
            const int Step=Pass*N+Index;
            if (Step<4*N)
            {
                const int Id=Items[Step%N];
                const bool Switch=Id==Plate && Within>=.8;
                const bool First=((Step/N)%2==0)!=Switch;
                R.PerspectiveOptions.Mode=First ? ShadyportSettings::EPerspectiveMode::First : ShadyportSettings::EPerspectiveMode::Third;
                const bool bStrafe=Step>=2*N;
                R.ConsumeStart=Start+Pass*PassSeconds+Index*1.25+(Index ? Extra : 0.);
                R.ConsumeEnd=R.ConsumeStart+(Id==Plate ? ShadyportRules::PlateSeconds : 1.);
                R.Consuming=Now<R.ConsumeEnd ? Id : 0;
                if (bStrafe) R.AddMovementInput(R.GetActorRightVector(),Step%2 ? -.3f : .3f);
                if (Switch && R.BodySupply && R.ViewSupply && R.bShowingFirstPerson==First)
                {
                    if (Shown>=.85 && Within<1.6 && R.BodySupply->IsVisible() &&
                        R.ViewSupply->IsVisible() && R.ViewSupply->bOwnerNoSee==!First &&
                        R.BodySupply->bOwnerNoSee==First && R.BodySupply->GetStaticMesh())
                        Switched|=1<<Pass;
                    if (Shown>=1.64 && Within<2. && !R.BodySupply->IsVisible() && !R.ViewSupply->IsVisible())
                        Released|=1<<Pass;
                }
                if (Step==Last || Now<R.ConsumeStart+.54 || ShownAt<R.ConsumeStart+.3 || !R.Consuming) return;
                Last=Step;
                ++Seen;
                const bool Ok=R.bShowingFirstPerson==First && R.BodySupply && R.ViewSupply &&
                    R.BodySupply->IsVisible()==!Wear(Id) && R.ViewSupply->IsVisible()==!Wear(Id) &&
                    !R.BodySupply->GetComponentTransform().ContainsNaN() && !R.ViewSupply->GetComponentTransform().ContainsNaN();
                Passed &= Ok;
                UE_LOG(LogTemp,Display,TEXT("consume step %d id %d first %d ok %d"),Step,Id,R.bShowingFirstPerson,Ok);
                FString Folder;
                if (!bStrafe && FParse::Value(FCommandLine::Get(),TEXT("ConsumeShots="),Folder))
                    FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("use%02d.png"),Step),false,false);
                return;
            }
            R.Consuming=0;
            if (ShownAt<Start+4*PassSeconds) return;
            Passed &= Seen==4*N && Switched==15 && Released==15 && !R.bSupplyShown;
            UE_LOG(LogTemp,Display,TEXT("consume steps %d switched %d released %d shown %d"),Seen,Switched,Released,int32(R.bSupplyShown));
        }
        Done=true;
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TEST %s consume_pose"),Passed ? TEXT("PASS") : TEXT("FAIL"));
        if (FParse::Param(FCommandLine::Get(),TEXT("ConsumeExit"))) FPlatformMisc::RequestExit(false);
    }
};
namespace ShadyportConsumeTest
{
    void Tick(AShadyportCharacter& R) { FShadyportConsumeTest::Tick(R); }
}
#endif
