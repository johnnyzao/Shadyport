#if !UE_BUILD_SHIPPING
#include "ShadyportPlayerState.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportShipyard.h"
#include "Components/StaticMeshComponent.h"
#include "ShadyportCarryStudy.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportKeys.h"
#include "ShadyportTradeRules.h"
#include "ShadyportConnection.h"
#include "ShadyportDownClip.h"
#include "EngineUtils.h"
#include "Components/BoxComponent.h"
#include "GameFramework/WorldSettings.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"
#include "GameFramework/CharacterMovementComponent.h"

// Dedicated Baia + two clients, all with -ShadyportGestureNet -NoBots.
// Actor: ?Profile=1?ShadyportName=GestureA. Observer: ?Profile=0?ShadyportName=GestureB.
// Only the owning client sends input. Both clients sample the same world rig.
namespace ShadyportPoseSkin { void Dump(AShadyportCharacter&,USkeletalMeshComponent&,const FString&,const TCHAR*,int32,double); }
namespace ShadyportPoseMotionTest { void ShellNetwork(AShadyportCharacter&); void ShellAmmo(AShadyportPlayerController&,AShadyportCharacter&); }
namespace ShadyportGestureTest
{
    void Network(AShadyportCharacter& P,const FShadyportGesture10& G,bool Visible,bool Aim)
    {
        const auto* PS=P.GetPlayerState<AShadyportPlayerState>();
        if (!PS || P.IsBot()) return;
        auto* World=P.GetWorld();
        const bool Actor=PS->GetPlayerName()==TEXT("GestureA");
        if (!Actor && PS->GetPlayerName()!=TEXT("GestureB")) return;
        AShadyportCharacter* Other=nullptr;
        for (TActorIterator<AShadyportCharacter> It(World);It;++It)
        {
            const auto* Player=It->GetPlayerState<AShadyportPlayerState>();
            if (Player && Player->GetPlayerName()==(Actor ? TEXT("GestureB") : TEXT("GestureA")))
                { Other=*It; break; }
        }
        if (!Other) return;
        const FVector Origin(-12000,-11500,5000);
        static TWeakObjectPtr<UBoxComponent> Floor;
        if (!Floor.IsValid())
        {
            auto* Box=NewObject<UBoxComponent>(World->GetWorldSettings(),TEXT("GestureNetFloor"));
            Box->SetNetAddressable();
            Box->SetMobility(EComponentMobility::Static);
            Box->InitBoxExtent(FVector(3600,1600,20));
            Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
            Box->SetCollisionResponseToAllChannels(ECR_Block);
            Box->SetWorldLocation(Origin-FVector(0,0,118));
            Box->RegisterComponent();
            Floor=Box;
        }
        // Optional replicated pose fixture. Actual inventory/use rules run in ShadyportDownTest.
        static const bool SyringeNet=FParse::Param(FCommandLine::Get(),TEXT("DownSyringeNet"));
        // -GesturePistol=8 runs the sequence with that pistol in the second slot. Each side names the model it draws.
        static const int32 Pistol=[]{int32 N=INDEX_NONE;FParse::Value(FCommandLine::Get(),TEXT("GesturePistol="),N);return N;}();
        if (World->GetNetMode()==NM_DedicatedServer)
        {
            static bool Placed=false;
            if (SyringeNet && Placed && Actor)
            {
                auto* Owner=Cast<AShadyportPlayerController>(P.GetController());
                if (!Owner) return;
                static const double Start=P.Clock();
                static int32 Phase=0;
                if (!Phase && P.Clock()-Start>3.)
                {
                    if (!ShadyportTrade::Amount(Owner->Wallet.Carry,ShadyportTrade::Syringe))
                        Owner->Wallet.Carry+=ShadyportTrade::Unit(ShadyportTrade::Syringe);
                    P.HP=0;
                    P.Knock();
                    P.ForceNetUpdate();
                    Phase=1;
                }
                if (Phase==1 && P.Clock()-Start>6.)
                {
                    Owner->BeginSyringeHold(P);
                    UE_LOG(LogTemp,Display,TEXT("SYR_NET server down=%d use=%d"),int32(P.Downed()),int32(P.Consuming));
                    P.ForceNetUpdate();
                    Phase=2;
                }
                return;
            }
            if (Placed || !Actor || !Other->GetController() || !P.GetController()) return;
            // Joining still moves the pawn to its spawn, so the pair is placed once both have settled.
            static const double Joined=World->GetTimeSeconds();
            if (World->GetTimeSeconds()-Joined<3.) return;
            Placed=true;
            for (auto* Player:{&P,Other})
            {
                Player->GetCharacterMovement()->StopMovementImmediately();
                Player->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
                Player->SetActorLocationAndRotation(Player==&P ? Origin : Origin+FVector(-370,0,0),
                    FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
                Player->ForceNetUpdate();
            }
            if (Pistol>=0)
            {
                auto* Control=Cast<AShadyportPlayerController>(P.GetController());
                UE_LOG(LogTemp,Display,TEXT("GESTURENET pistol=%d equipped=%d"),Pistol,int(Control && Control->EquipTestZoneItem(P,Pistol)));
                // -ShellNet empties the magazine and loads it whole, then part of another.
                if (Control && FParse::Param(FCommandLine::Get(),TEXT("ShellNet"))) ShadyportPoseMotionTest::ShellAmmo(*Control,P);
            }
            UE_LOG(LogTemp,Display,TEXT("GESTURENET placed"));
            return;
        }
        if (World->GetNetMode()!=NM_Client) return;
        static const bool ShellNet=FParse::Param(FCommandLine::Get(),TEXT("ShellNet"));
        if (ShellNet)
        {
            if (Actor) ShadyportPoseMotionTest::ShellNetwork(P);
            return;
        }
        static const bool NeckNet=FParse::Param(FCommandLine::Get(),TEXT("ShadyportNeckNet"));
        if (SyringeNet)
        {
            if (!Actor) return;
            static bool Seen=false;
            if (P.Downed() && P.Consuming==ShadyportTrade::Syringe)
            {
                Seen=true;
                const auto* Mesh=P.GetMesh();
                const FVector Hand=Mesh->GetSocketTransform(TEXT("hand_r"),RTS_Component).GetLocation()
                    -Mesh->GetSocketTransform(TEXT("thigh_r"),RTS_Component).GetLocation();
                UE_LOG(LogTemp,Display,TEXT("SYR_NET owner=%d gasp=%d t=%.4f hand=%.3f %.3f %.3f"),
                    int32(P.IsLocallyControlled()),int32(ShadyportDownClip::SyringeClip()==ShadyportDownClip::EClip::SyringeGASP),
                    P.Clock()-P.ConsumeStart,Hand.X,Hand.Y,Hand.Z);
            }
            else if (Seen && !P.Downed())
            {
                UE_LOG(LogTemp,Display,TEXT("SYR_NET stood"));
                Seen=false;
            }
            return;
        }
        if (P.IsLocallyControlled())
        {
            P.PerspectiveOptions.bAimToggle=false;
            if (auto* PC=Cast<APlayerController>(P.GetController()))
            {
                if (!NeckNet) PC->SetControlRotation(FRotator::ZeroRotator);
                else
                {
                    static double NeckStart=World->GetTimeSeconds();
                    const double NeckTime=World->GetTimeSeconds()-NeckStart;
                    if (NeckTime<=35.)
                    {
                        PC->SetControlRotation(FRotator(9.+2.*FMath::Sin(.45*NeckTime),0.f,0.f));
                        constexpr double ShoulderTimes[]={2.4,4.9,7.2,8.6,10.4,12.8,16.8,17.4,18.6,19.7,21.5,27.8};
                        static int32 ShoulderStep=0;
                        if (ShoulderStep<UE_ARRAY_COUNT(ShoulderTimes) && NeckTime>=ShoulderTimes[ShoulderStep])
                        {
                            const FKey ShoulderKey=ShadyportKeys::Get(EShadyportAction::Shoulder);
                            PC->InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,
                                FInputDeviceId::CreateFromInternalId(0),ShoulderKey,IE_Pressed,1.f,false,FPlatformTime::Cycles64()));
                            PC->InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,
                                FInputDeviceId::CreateFromInternalId(0),ShoulderKey,IE_Released,0.f,false,FPlatformTime::Cycles64()));
                            ++ShoulderStep;
                        }
                    }
                }
            }
        }
        if (static double Next=0.; Actor && World->GetTimeSeconds()>Next && (!G.Initialized || FMath::Abs(P.GetActorLocation().Z-Origin.Z)>100.))
        {
            Next=World->GetTimeSeconds()+5.;
            UE_LOG(LogTemp,Display,TEXT("GESTURENET waiting gesture=%d foot=%d at=%s"),int(G.Initialized),int(P.OnFootNow()),*P.GetActorLocation().ToCompactString());
        }
        if (!Actor || !G.Initialized || FMath::Abs(P.GetActorLocation().Z-Origin.Z)>100.) return;
        const double Now=World->GetTimeSeconds();
        static double Start=Now,Last=-1.;
        const double T=Now-Start;
        if (T>(NeckNet ? 35. : 25.)) return;
        static bool Reported=false;
        if (!Reported && ShadyportCarryLayers::WeightFor(&P)>.99 && P.GetVelocity().Size2D()>85.)
        {
            UE_LOG(LogTemp,Display,TEXT("CARRY_NET moving role=%s"),P.IsLocallyControlled() ? TEXT("owner") : TEXT("proxy"));
            Reported=true;
        }
        if (Pistol>=0 && Pistol<Shipyard::Count && Shipyard::Designs[Pistol].Mesh)
        {
            static bool Seen=false;
            if (!Seen && P.DesignIndex()==Pistol && Visible)
            {
                const FString Wanted=FPaths::GetBaseFilename(Shipyard::Designs[Pistol].Mesh);
                TArray<UStaticMeshComponent*> Parts;
                P.GetComponents(Parts);
                for (const auto* Part:Parts)
                    if (Part->IsVisible() && Part->GetStaticMesh() && Part->GetStaticMesh()->GetName()==Wanted) Seen=true;
                if (Seen) UE_LOG(LogTemp,Display,TEXT("GESTURENET model=%s role=%s"),*Wanted,P.IsLocallyControlled() ? TEXT("owner") : TEXT("proxy"));
            }
        }
        if (P.IsLocallyControlled())
        {
            auto* PC=Cast<APlayerController>(P.GetController());
            if (!PC) return;
            if ((T>7.6 && T<12.4) || (T>17.9 && T<20.1) ||
                (NeckNet && ((T>23.2 && T<24.2) || (T>25.2 && T<26.2) ||
                             (T>29.4 && T<30.4) || (T>31.4 && T<32.4))))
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
                UE_LOG(LogTemp,Display,TEXT("GESTURENET input=%d t=%.3f"),Step,T);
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
            if (NeckNet)
            {
                constexpr double NeckActionTimes[]={22.0,22.6,24.6,27.2,28.2,28.8,30.8,33.4};
                static int32 NeckActionStep=0;
                if (NeckActionStep<UE_ARRAY_COUNT(NeckActionTimes) && T>=NeckActionTimes[NeckActionStep])
                {
                    UE_LOG(LogTemp,Display,TEXT("NECK_ACTION %d t=%.3f actor_side=%d"),NeckActionStep,T,
                        int32(P.PerspectiveOptions.PreferredSide()<0.f));
                    Tap(EKeys::One);
                    ++NeckActionStep;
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
        if (NeckNet)
        {
            const FQuat NeckRotation=Mesh->GetSocketTransform(TEXT("neck_01"),RTS_Component).GetRotation();
            const FQuat HeadRotation=Mesh->GetSocketTransform(TEXT("head"),RTS_Component).GetRotation();
            static TMap<FString,FQuat> PreviousNeckRotation,PreviousHeadRotation;
            const FString SampleKey=PS->GetPlayerName();
            const FQuat* PreviousNeck=PreviousNeckRotation.Find(SampleKey);
            const FQuat* PreviousHead=PreviousHeadRotation.Find(SampleKey);
            const double NeckAngularDelta=PreviousNeck ? FMath::RadiansToDegrees(PreviousNeck->AngularDistance(NeckRotation)) : 0.;
            const double HeadAngularDelta=PreviousHead ? FMath::RadiansToDegrees(PreviousHead->AngularDistance(HeadRotation)) : 0.;
            // The repair correction is a component-space X twist. Keep its axis projection
            // separate from the full quaternion delta so unrelated yaw does not hide a snap.
            const auto AxisXDelta=[](const FQuat* Previous,const FQuat& Current)
            {
                if (!Previous) return 0.;
                FQuat Delta=(Current*Previous->Inverse()).GetNormalized();
                if (Delta.W<0.) Delta=FQuat(-Delta.X,-Delta.Y,-Delta.Z,-Delta.W);
                FQuat Twist(Delta.X,0.,0.,Delta.W);
                if (Twist.SizeSquared()<SMALL_NUMBER) return 0.;
                Twist.Normalize();
                return FMath::RadiansToDegrees(2.*FMath::Atan2(Twist.X,Twist.W));
            };
            const double NeckXDelta=AxisXDelta(PreviousNeck,NeckRotation);
            const double HeadXDelta=AxisXDelta(PreviousHead,HeadRotation);
            PreviousNeckRotation.Add(SampleKey,NeckRotation);
            PreviousHeadRotation.Add(SampleKey,HeadRotation);
            const auto* LocalPC=World->GetFirstPlayerController();
            const auto* ViewPawn=LocalPC ? Cast<AShadyportCharacter>(LocalPC->GetPawn()) : nullptr;
            const double ViewPitch=LocalPC ? LocalPC->GetControlRotation().Pitch : 0.;
            // ActorSide identifies the sampled rig. ViewSide identifies the camera on this client.
            const int32 ActorSide=int32(P.PerspectiveOptions.PreferredSide()<0.f);
            const int32 ViewSide=ViewPawn ? int32(ViewPawn->PerspectiveOptions.PreferredSide()<0.f) : ActorSide;
            UE_LOG(LogTemp,Display,TEXT("NECK_SAMPLE %s %.3f %d %d %d %.2f %d %d %.3f %.3f %.3f %.3f %.3f"),
                *SampleKey,T,G.Model,int(Visible),int(Aim),P.GetVelocity().Size2D(),ActorSide,ViewSide,
                NeckXDelta,HeadXDelta,NeckAngularDelta,HeadAngularDelta,ViewPitch);
        }
        static FString Capture;
        static const bool Record=FParse::Value(FCommandLine::Get(),TEXT("CarrySkin="),Capture);
        if (Record) ShadyportPoseSkin::Dump(P,*P.GetMesh(),Capture,P.PerspectiveOptions.PreferredSide()<0.f ? TEXT("net_l") : TEXT("net"),G.Model,T);
        UE_LOG(LogTemp,Display,TEXT("GESTURE_SAMPLE %.3f %.3f %d %d %d %.3f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.6f %.6f %.6f %.6f %.6f"),
            T,P.Clock(),G.Model,int(Visible),int(Aim),G.Sample(),R.X,R.Y,R.Z,L.X,L.Y,L.Z,P.GetVelocity().Size2D(),
            Body->WorldPoseWeight(),Body->GestureFocus(),Left.AngularDistance(PrevLeft),
            Right.AngularDistance(PrevRight),Arm.AngularDistance(PrevArm));
        PrevLeft=Left;
        PrevRight=Right;
        PrevArm=Arm;
    }
}
#endif
