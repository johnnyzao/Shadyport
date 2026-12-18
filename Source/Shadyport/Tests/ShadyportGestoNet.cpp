#if !UE_BUILD_SHIPPING
#include "ShadyportPlayerState.h"
#include "ShadyportCharacter.h"
#include "ShadyportCarryStudy.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportKeys.h"
#include "EngineUtils.h"
#include "Components/BoxComponent.h"
#include "GameFramework/WorldSettings.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/CharacterMovementComponent.h"

// Dedicated Baia + two clients, all with -ShadyportGestoNet -NoBots.
// Actor: ?Profile=1?ShadyportName=GestoA. Observer: ?Profile=0?ShadyportName=GestoB.
// Only the owning client sends input. Both clients sample the same world rig.
namespace ShadyportGestoTest
{
    void Network(AShadyportCharacter& P,const FShadyportGesto10& G,bool Visible,bool Aim)
    {
        const auto* PS=P.GetPlayerState<AShadyportPlayerState>();
        if (!PS || P.IsBot()) return;
        auto* World=P.GetWorld();
        const bool Actor=PS->GetPlayerName()==TEXT("GestoA");
        if (!Actor && PS->GetPlayerName()!=TEXT("GestoB")) return;
        AShadyportCharacter* Other=nullptr;
        for (TActorIterator<AShadyportCharacter> It(World);It;++It)
        {
            const auto* Player=It->GetPlayerState<AShadyportPlayerState>();
            if (Player && Player->GetPlayerName()==(Actor ? TEXT("GestoB") : TEXT("GestoA")))
                { Other=*It; break; }
        }
        if (!Other) return;
        const FVector Origin(-12000,-11500,5000);
        static TWeakObjectPtr<UBoxComponent> Floor;
        if (!Floor.IsValid())
        {
            auto* Box=NewObject<UBoxComponent>(World->GetWorldSettings(),TEXT("GestoNetFloor"));
            Box->SetNetAddressable();
            Box->SetMobility(EComponentMobility::Static);
            Box->InitBoxExtent(FVector(3600,1600,20));
            Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Box->SetCollisionResponseToAllChannels(ECR_Block);
            Box->SetWorldLocation(Origin-FVector(0,0,118));
            Box->RegisterComponent();
            Floor=Box;
        }
        if (World->GetNetMode()==NM_DedicatedServer)
        {
            static bool Placed=false;
            if (Placed || !Actor || !Other->GetController() || !P.GetController()) return;
            Placed=true;
            for (auto* Player:{&P,Other})
            {
                Player->GetCharacterMovement()->StopMovementImmediately();
                Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
                Player->SetActorLocationAndRotation(Player==&P ? Origin : Origin+FVector(-370,0,0),
                    FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
                Player->ForceNetUpdate();
            }
            UE_LOG(LogTemp,Display,TEXT("GESTONET placed"));
            return;
        }
        if (World->GetNetMode()!=NM_Client) return;
        if (P.IsLocallyControlled())
        {
            P.PerspectiveOptions.bAimToggle=false;
            if (P.GetController()) P.GetController()->SetControlRotation(FRotator::ZeroRotator);
        }
        if (!Actor || !G.Initialized || FMath::Abs(P.GetActorLocation().Z-Origin.Z)>100.) return;
        const double Now=World->GetTimeSeconds();
        static double Start=Now,Last=-1.;
        const double T=Now-Start;
        if (T>25.) return;
        static bool Reported=false;
        if (!Reported && ShadyportCarryLayers::WeightFor(&P)>.99 && P.GetVelocity().Size2D()>85.)
        {
            UE_LOG(LogTemp,Display,TEXT("CARRY_NET moving role=%s"),P.IsLocallyControlled() ? TEXT("owner") : TEXT("proxy"));
            Reported=true;
        }
        if (P.IsLocallyControlled())
        {
            auto* PC=Cast<APlayerController>(P.GetController());
            if (!PC) return;
            if ((T>7.6 && T<12.4) || (T>17.9 && T<20.1))
                P.AddMovementInput(FVector::ForwardVector,FMath::Fmod(T-7.6,1.6)<.8 ? 1.f : -1.f);
            const auto Key=[&](FKey K,bool Down)
            {
                PC->InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,
                    FInputDeviceId::CreateFromInternalId(0),K,Down ? IE_Pressed : IE_Released,
                    Down ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
            };
            const auto Tap=[&](FKey K){Key(K,true);Key(K,false);};
            static int32 Step=0;
            constexpr double Times[]={3.,4.4,5.6,6.6,8.,9.8,11.,12.3,13.6,13.9,15.,16.2,17.9,18.3,19.5,20.2};
            if (Step<UE_ARRAY_COUNT(Times) && T>=Times[Step])
            {
                UE_LOG(LogTemp,Display,TEXT("GESTONET input=%d t=%.3f"),Step,T);
                switch (Step++)
                {
                case 0: case 1: case 11: Tap(EKeys::One); break;
                case 4: case 7: case 8: Tap(EKeys::Two); break;
                case 2: case 5: case 9: case 13: Key(ShadyportKeys::Get(EShadyportAction::Aim),true); break;
                case 3: case 6: case 10: case 14: Key(ShadyportKeys::Get(EShadyportAction::Aim),false); break;
                case 12: Key(ShadyportKeys::Get(EShadyportAction::Slow),true); break;
                case 15: Key(ShadyportKeys::Get(EShadyportAction::Slow),false); break;
                }
            }
        }
        if (Now<=Last) return;
        Last=Now;
        const auto* Mesh=P.GetMesh();
        const FVector Hip=Mesh->GetSocketLocation(TEXT("pelvis"));
        const FVector R=Mesh->GetSocketLocation(TEXT("hand_r"))-Hip;
        const FVector L=Mesh->GetSocketLocation(TEXT("hand_l"))-Hip;
        const auto* Body=CastChecked<UShadyportBodyMesh>(Mesh);
        const auto Rotation=[&](FName Name){ return Mesh->GetSocketTransform(Name,RTS_Component).GetRotation(); };
        const FQuat Left=Rotation(TEXT("clavicle_l")),Right=Rotation(TEXT("clavicle_r")),Arm=Rotation(TEXT("upperarm_r"));
        static FQuat PrevLeft=Left,PrevRight=Right,PrevArm=Arm;
        UE_LOG(LogTemp,Display,TEXT("GESTO_SAMPLE %.3f %.3f %d %d %d %.3f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.6f %.6f %.6f %.6f %.6f"),
            T,P.Clock(),G.Model,int(Visible),int(Aim),G.Sample(),R.X,R.Y,R.Z,L.X,L.Y,L.Z,P.GetVelocity().Size2D(),
            Body->WorldPoseWeight(),Body->GestureFocus(),Left.AngularDistance(PrevLeft),
            Right.AngularDistance(PrevRight),Arm.AngularDistance(PrevArm));
        PrevLeft=Left;
        PrevRight=Right;
        PrevArm=Arm;
    }
}
#endif
