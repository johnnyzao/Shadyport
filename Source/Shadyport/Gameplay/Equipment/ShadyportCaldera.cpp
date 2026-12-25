#include "ShadyportCaldera.h"
#include "ShadyportArc.h"
#include "ShadyportSfx.h"
#include "ShadyportFpsRules.h"
#include "ShadyportDownRules.h"
#include "ShadyportKeys.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "ShadyportCity.h"
#include "ShadyportBlock.h"
#include "ShadyportAlpha.h"
#include "ShadyportConnection.h"
#include "ShadyportShipyard.h"
#include "Engine/World.h"
#include "Components/LineBatchComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"
#include "Net/UnrealNetwork.h"
#include "Misc/PackageName.h"

namespace
{
    const TCHAR* IDs[]={TEXT("Mist"),TEXT("Tremor"),TEXT("Glare"),TEXT("Pitch"),TEXT("Beacon"),TEXT("Kelp"),TEXT("Echo")};
    // Time since activation. The same envelope drives the material and game rules.
    constexpr double Lifetime[]={30.,3.4,5.4,10.,12.,10.,9.};
    constexpr double Radius[]={245.,720.,1750.,260.,0.,320.,1800.};
    static_assert(UE_ARRAY_COUNT(Lifetime)==Caldera::Count && UE_ARRAY_COUNT(Radius)==Caldera::Count);
    constexpr double Fade=1.2;
    constexpr double Spread=1.35;
    double Drift(double Age) { return 34.*FMath::Sin(Age*.32); }
    FString AssetPath(const FString& Name)
    {
        return FString::Printf(TEXT("/Game/Shadyport/Caldera/%s.%s"),*Name,*Name);
    }
    // Takes per cue and how far it carries, in cm. A blast must reach past the longest throw.
    // Until its takes are imported, a cue plays the earlier single sound, or nothing when it had none.
    struct FCue { const TCHAR* Name; int32 Takes; float Reach; const TCHAR* Earlier; };
    constexpr FCue Cues[]={{TEXT("Pin"),3,1500.f,nullptr},{TEXT("Throw"),3,2000.f,TEXT("Effort")},
        {TEXT("Mist_Bounce"),3,3800.f,TEXT("Impact")},{TEXT("Tremor_Bounce"),3,3800.f,TEXT("Impact")},
        {TEXT("Glare_Bounce"),3,3800.f,TEXT("Impact")},{TEXT("Kelp_Bounce"),3,3800.f,TEXT("Impact")},
        {TEXT("Mist"),2,5000.f,TEXT("Mist")},{TEXT("Tremor"),3,16000.f,TEXT("Tremor")},
        {TEXT("Glare"),3,12000.f,TEXT("Glare")},{TEXT("Kelp"),2,5000.f,TEXT("Kelp")}};
    // Every sound of a cue that exists on disk. Looked up once.
    const TArray<FString>& Takes(int32 Index)
    {
        static TArray<FString> Found[UE_ARRAY_COUNT(Cues)];
        static bool Ready[UE_ARRAY_COUNT(Cues)]={};
        if (!Ready[Index])
        {
            Ready[Index]=true;
            const FCue& Cue=Cues[Index];
            for (int32 Take=1;Take<=Cue.Takes;++Take)
            {
                const FString Name=FString::Printf(TEXT("S_%s_%d"),Cue.Name,Take);
                if (FPackageName::DoesPackageExist(TEXT("/Game/Shadyport/Caldera/")+Name)) Found[Index].Add(Name);
            }
            if (!Found[Index].Num() && Cue.Earlier) Found[Index].Add(FString(TEXT("S_"))+Cue.Earlier);
        }
        return Found[Index];
    }
    // Prime the small shared kit once while entering the map, before the first equip.
    void PrepareKit()
    {
        static bool Requested=false;
        if (Requested || !FApp::CanEverRender()) return;
        TArray<FSoftObjectPath> Paths;
        for (auto K:Caldera::Active)
        {
            Paths.Emplace(AssetPath(FString(IDs[K])+TEXT("_HD")));
        }
        for (auto Id:{TEXT("M_DenseTide_HD"),TEXT("M_Gloss"),TEXT("S_Cut")})
            Paths.Emplace(AssetPath(Id));
        for (int32 Cue=0;Cue<UE_ARRAY_COUNT(Cues);++Cue)
            for (const FString& Name:Takes(Cue)) Paths.Emplace(AssetPath(Name));
        Requested=UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Paths),
            FStreamableDelegate(),FStreamableManager::DefaultAsyncLoadPriority,true).IsValid();
    }
    template<class T> T* Resource(const FString& Name)
    {
        return LoadObject<T>(nullptr,*AssetPath(Name));
    }
    bool Civilian(const AShadyportCharacter& P)
    {
        const auto* PS=P.GetPlayerState<AShadyportPlayerState>();
        if (PS) return PS->Profile==ShadyportCity::Civil;
        const auto* GS=P.GetWorld()->GetGameState<AShadyportGameState>();
        return GS && GS->Block && P.BotNumber==3;
    }
    bool Eligible(const AShadyportCharacter& P)
    {
        const auto* GS=P.GetWorld()->GetGameState<AShadyportGameState>();
        return GS && GS->Elapsed()>=0 && P.GetController() && P.OnFootNow()
            && !P.HasCase() && !Civilian(P) && !P.UseStart;
    }
    bool Clear(UWorld* W,FVector From,FVector To)
    {
        FCollisionObjectQueryParams Objects;
        Objects.AddObjectTypesToQuery(ECC_WorldStatic);
        Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
        Objects.AddObjectTypesToQuery(ECC_Vehicle);
        FCollisionQueryParams Params(SCENE_QUERY_STAT(CalderaWall));
        return !W->LineTraceTestByObjectType(From,To,Objects,Params);
    }
    double Rise(double T,double A,double B)
    {
        return FMath::SmoothStep(A,B,T);
    }
    UAudioComponent* RouteAudio(const AActor& Emitter,const TCHAR* Cue,float Volume,const FVector& Point)
    {
        if (Emitter.GetNetMode()==NM_DedicatedServer) return nullptr;
        auto* PC=Emitter.GetWorld()->GetFirstPlayerController();
        if (!PC) return nullptr;
        FString Name=FString(TEXT("S_"))+Cue;
        float Reach=3800.f;
        for (int32 I=0;I<UE_ARRAY_COUNT(Cues);++I)
            if (FCString::Strcmp(Cues[I].Name,Cue)==0)
            {
                const auto& Options=Takes(I);
                if (!Options.Num()) return nullptr;
                Reach=Cues[I].Reach;
                Name=Options[FMath::RandHelper(Options.Num())];
                break;
            }
        FVector Eyes;
        FRotator Facing;
        PC->GetPlayerViewPoint(Eyes,Facing);
        const auto* P=Cast<AShadyportCharacter>(PC->GetPawn());
        float Distance=FVector::Dist(Point,Eyes);
        if (Distance>Reach) return nullptr;
        if (const auto* Grenade=Cast<AShadyportCloud>(&Emitter); Grenade && Caldera::IsActive(Grenade->Kind))
        {
            const uint8 Kind=Grenade->Kind;
            const bool bBurst=FCString::Strcmp(Cue,IDs[Kind])==0;
            if (bBurst || FCString::Strstr(Cue,TEXT("_Bounce")))
            {
                EShadyportCue Icon=Kind==Caldera::Shock ? EShadyportCue::Frag :
                    Kind==Caldera::Light ? EShadyportCue::Flash :
                    Kind==Caldera::Mist ? EShadyportCue::Smoke : EShadyportCue::Gas;
                if (bBurst && (Kind==Caldera::Shock || Kind==Caldera::Light) && P &&
                    FVector::Dist(Point,P->GetActorLocation())<=Radius[Kind])
                    Icon=EShadyportCue::Explosion;
                FShadyportArc::Emit(Emitter,Icon,Point,Reach);
            }
        }
        float Level=Volume*FMath::Square(1.f-Distance/Reach);
        if (P && P->BlindUntil>P->Clock())Level*=.54f;
        if (auto* S=Resource<USoundWave>(Name))
        {
            if (FParse::Param(FCommandLine::Get(),TEXT("CalderaTest")))
                UE_LOG(LogTemp,Display,TEXT("CALDERA_AUDIO %s %s level=%.3f"),*Emitter.GetName(),*S->GetName(),Level);
            return UGameplayStatics::SpawnSoundAtLocation(&Emitter,S,Point,FRotator::ZeroRotator,Level,1.f,0.f,ShadyportSfx::Direction());
        }
        return nullptr;
    }
}
const TCHAR* Caldera::Label(int32 Kind)
{
    static const TCHAR* Names[]={TEXT("Mist · Smoke"),TEXT("Tremor · HE"),TEXT("Glare · Flash"),TEXT("Pitch · Molotov"),TEXT("Beacon · Signal"),TEXT("Kelp · Gas"),TEXT("Echo · Decoy")};
    return Names[Kind];
}
FLinearColor Caldera::Color(int32 Kind)
{
    static const FColor Tints[]={FColor(113,225,230),FColor(255,131,103),FColor(255,222,130),FColor(253,171,91),
        FColor(255,112,137),FColor(195,229,93),FColor(205,166,255)};
    return FLinearColor::FromSRGBColor(Tints[Kind]);
}
UStaticMesh* Caldera::Model(int32 Kind){
    if (!IsActive(Kind)) return nullptr;
    return Resource<UStaticMesh>(FString(IDs[Kind])+TEXT("_HD"));
}

void AShadyportCharacter::UtilityInput()
{
    PrepareKit();
    auto* PC=Cast<APlayerController>(Controller);
    if (!PC || !Eligible(*this)) return;
    if (const auto* Player=Cast<AShadyportPlayerController>(PC); Player && Player->FieldReady()) return;
    if (ShadyportKeys::Pressed(PC,EShadyportAction::Caldera))
    {
        StopFire(); EndAim();
        ServerUtility(Utility ? 0 : LastUtility);
    }
    else if (Utility)
    {
        LastUtility=Utility;
        constexpr int32 N=UE_ARRAY_COUNT(Caldera::Active);
        int32 Index=0;
        for (int32 I=0;I<N;I++)
        {
            if (Utility==Caldera::Active[I]+1) Index=I;
            if (ShadyportKeys::Pressed(PC,ShadyportKeys::Slot(I))) { ServerUtility(Caldera::Active[I]+1); return; }
        }
        if (ShadyportKeys::Pressed(PC,EShadyportAction::NextItem)) ServerUtility(Caldera::Active[(Index+1)%N]+1);
        if (ShadyportKeys::Pressed(PC,EShadyportAction::PreviousItem)) ServerUtility(Caldera::Active[(Index+N-1)%N]+1);
    }
}
void AShadyportCharacter::ServerUtility_Implementation(uint8 Slot)
{
    if ((Slot && !Caldera::IsActive(Slot-1)) || Slot==Utility) return;
    const double Now=Clock();
    if (WindingUp()) return;
    if (Slot && (!Eligible(*this) || (!Utility && SwapLocked()) || Now<UtilitySwitch+.075)) return;
    if (const auto* Player=Cast<AShadyportPlayerController>(Controller); Slot && Player && !Player->CanSelectUtility(Slot)) return;
    // A grenade key does not cut a revive or a lock held open.
    if (Slot && (Patient || UnlockStart>0.)) return;
    PreparedUtility=HeldUtility=0;
    HoldStarted=-1.;
    UtilitySwitch=Now;
    if (Slot)
    {
        CancelReload();
        if (auto* User=Cast<AShadyportPlayerController>(Controller)) User->DropUse(*this);
    }
    Utility=Slot;
    SwapReady=EquipUntil=Now+.25;
    ForceNetUpdate();
}
FVector AShadyportCharacter::GrenadeHandPosition() const
{
    // OuterProp uses HandGrip_R on the right and the final mirrored grip on the left.
    return OuterProp->GetComponentLocation();
}
namespace
{
    // Launch, cm/s. The throw follows the view and rises a little above it. The runner's own speed is not added,
    // so the same aim always lands in the same place.
    constexpr double LaunchForward=2200.;
    constexpr double LaunchLift=600.;
    constexpr double FlightGravity=1300.;
    constexpr double FlightDrag=200.;
    // Share of the speed kept by a bounce, into and along the surface.
    constexpr double BounceNormal=.2;
    constexpr double BounceSlide=.5;
    constexpr int32 MaxBounces=2;
    constexpr double FloorNormal=.53;
    constexpr double AudibleContact=60.;
    constexpr double FlightStep=1./90;
    constexpr double FlightCap=6.;
    // Seconds from the release to the effect.
    constexpr double Fuse[]={2.,3.,2.,2.,2.,2.5,2.};
    static_assert(UE_ARRAY_COUNT(Fuse)==Caldera::Count);
    FVector CastVelocity(const FRotator& Aim)
    {
        const FRotationMatrix View(FRotator(Aim.Pitch,Aim.Yaw,0.));
        FVector Velocity=View.GetUnitAxis(EAxis::X)*LaunchForward+View.GetUnitAxis(EAxis::Z)*LaunchLift;
        // Looking almost straight up, the lift must not send the grenade behind the thrower.
        const FVector Ahead=FRotator(0.,Aim.Yaw,0.).Vector();
        const double Back=Velocity|Ahead;
        if (Back<0.) Velocity-=Ahead*Back;
        return Velocity;
    }
    bool AdvanceFlight(UWorld& World,const FCollisionQueryParams& Params,uint8 Kind,Caldera::FFlight& Flight,FHitResult* Contact=nullptr)
    {
        constexpr double Step=FlightStep;
        Flight.Age+=Step;
        Flight.Struck=0.;
        bool bLanded=Flight.bResting;
        if (!Flight.bResting)
        {
            const FVector Before=Flight.Velocity;
            const FVector Along=Before.GetSafeNormal2D();
            const double Slowed=FMath::Max(0.,Before.Size2D()-FlightDrag*Step);
            Flight.Velocity=FVector(Along.X*Slowed,Along.Y*Slowed,Before.Z-FlightGravity*Step);
            // The mean speed of the step is exact under constant acceleration.
            const FVector End=Flight.Position+(Before+Flight.Velocity)*(.5*Step);
            FHitResult Hit;
            if (World.SweepSingleByChannel(Hit,Flight.Position,End,FQuat::Identity,ECC_Visibility,FCollisionShape::MakeSphere(6.f),Params))
            {
                Flight.Position=Hit.Location+Hit.Normal*(Hit.PenetrationDepth+1.f);
                if (Contact) *Contact=Hit;
                const double Into=-(Flight.Velocity|Hit.Normal);
                const bool bFloor=Hit.Normal.Z>FloorNormal;
                if (Into>0.)
                {
                    Flight.Struck=Into;
                    bLanded=bFloor;
                    if (Flight.Bounces<MaxBounces)
                    {
                        ++Flight.Bounces;
                        const FVector Slide=Flight.Velocity+Hit.Normal*Into;
                        Flight.Velocity=Slide*BounceSlide+Hit.Normal*(Into*BounceNormal);
                    }
                    else if (bFloor)
                    {
                        Flight.bResting=true;
                        Flight.Velocity=FVector::ZeroVector;
                    }
                    // Out of bounces against a wall: drop straight down beside it.
                    else Flight.Velocity=FVector(0.,0.,FMath::Min(0.,Flight.Velocity.Z));
                }
                if (Kind==Caldera::Fire) return true;
            }
            else Flight.Position=End;
        }
        if (Flight.Age<Fuse[Kind]) return false;
        // Smoke and gas grow from the ground. A canister still in the air opens on its next floor contact.
        const bool bCanister=Kind==Caldera::Mist || Kind==Caldera::Gas;
        return !bCanister || bLanded || Flight.Age>=FlightCap;
    }
    // The aim shows only the end of the arc, fading in as it reaches the first contact, and a ring where it lands.
    // Against a wall a dot marks the hit and a fainter line follows the fall to the floor.
    // Bounces on the floor are left out and nothing is drawn once the grenade has left the hand.
    void ShowFlight(AShadyportCharacter& P,uint8 Kind,FVector Position,FVector Velocity)
    {
        UWorld& World=*P.GetWorld();
        auto* Lines=World.GetLineBatcher(UWorld::ELineBatcherType::World);
        const auto* Player=Cast<APlayerController>(P.GetController());
        if (!Lines || !Player || !Player->PlayerCameraManager) return;
        int32 Width=0,Height=0;
        Player->GetViewportSize(Width,Height);
        if (Width<=0 || Height<=0) return;
        // Width in the world of one pixel of a 900 pixel high screen, so the line looks equally thin at any distance.
        const FVector Eye=Player->PlayerCameraManager->GetCameraLocation();
        const double Pixels=Height/900.;
        const double Pixel=2.*FMath::Tan(FMath::DegreesToRadians(Player->PlayerCameraManager->GetFOVAngle()*.5))/Width*Pixels;
        const auto Thickness=[&](const FVector& At,double Wide) { return float(FVector::Dist(Eye,At)*Pixel*Wide); };

        FCollisionQueryParams Params(SCENE_QUERY_STAT(CalderaPreview),false,&P);
        Caldera::FFlight Flight;
        Flight.Position=Position;
        Flight.Velocity=Velocity;
        TArray<FVector,TInlineAllocator<600>> Path;
        Path.Add(Position);
        FHitResult Contact;
        int32 Last=0;
        bool bFloor=false;
        FVector Wall;
        for (bool bEnd=false; !bEnd && !bFloor; )
        {
            Contact=FHitResult();
            bEnd=AdvanceFlight(World,Params,Kind,Flight,&Contact);
            Path.Add(Flight.Position);
            bFloor=Contact.bBlockingHit && Contact.ImpactNormal.Z>FloorNormal;
            if (!Last && Contact.bBlockingHit)
            {
                Last=Path.Num()-1;
                Wall=FVector(Contact.ImpactPoint)+FVector(Contact.ImpactNormal)*1.2;
            }
        }
        Position=Flight.Position;
        const int32 Landing=Path.Num()-1;
        if (!Last) Last=Landing;

        // Three flight steps per segment are enough for a smooth curve.
        constexpr int32 Stride=3;
        for (int32 I=Last*3/5; I<Last; I+=Stride)
        {
            const int32 Next=FMath::Min(I+Stride,Last);
            const float Alpha=.65f*FMath::SmoothStep(.6f,.97f,float(I+Next)*.5f/Last);
            if (Alpha>.01f) Lines->DrawLine(Path[I],Path[Next],FLinearColor(1.f,1.f,1.f,Alpha),0,Thickness(Path[Next],2.));
        }
        if (Last<Landing)
        {
            for (int32 I=Last; I<Landing; I+=Stride)
            {
                const int32 Next=FMath::Min(I+Stride,Landing);
                Lines->DrawLine(Path[I],Path[Next],FLinearColor(1.f,1.f,1.f,.4f),0,Thickness(Path[Next],1.6));
            }
            Lines->DrawPoint(Wall,FLinearColor::White,float(1.8*Pixels),SDPG_Foreground);
        }
        const FVector Normal=bFloor ? FVector(Contact.ImpactNormal) : FVector::UpVector;
        const FVector Center=bFloor ? FVector(Contact.ImpactPoint)+Normal*1.2 : Position;
        FVector A,B;
        Normal.FindBestAxisVectors(A,B);
        constexpr int32 Sides=32;
        for (int32 I=0; I<Sides; ++I)
        {
            const auto Edge=[&](int32 Side)
            {
                const double Angle=UE_DOUBLE_TWO_PI*Side/Sides;
                return Center+(A*FMath::Cos(Angle)+B*FMath::Sin(Angle))*20.;
            };
            Lines->DrawLine(Edge(I),Edge(I+1),FLinearColor(1.f,1.f,1.f,.8f),0,Thickness(Center,1.8));
        }
        // The dot stays visible when the ring is seen edge-on or lies behind something.
        Lines->DrawPoint(Center,FLinearColor::White,float(1.8*Pixels),SDPG_Foreground);
#if !UE_BUILD_SHIPPING
        if (FParse::Param(FCommandLine::Get(),TEXT("CalderaTest")))
            UE_LOG(LogTemp,Display,TEXT("GrenadeMark held=%d pitch=%.2f point=%s"),int(P.HoldingThrow()),P.GetBaseAimRotation().Pitch,*Position.ToString());
#endif
    }
}
void AShadyportCharacter::ServerPrepareThrow_Implementation(uint8 Slot)
{
    PreparedUtility=(Caldera::IsActive(Slot-1) && Slot==Utility && Eligible(*this)) ? Slot : 0;
    ForceNetUpdate();
}

void AShadyportCharacter::ServerHoldUtility_Implementation(uint8 Slot)
{
    if (WindingUp()) return;
    if (Slot && Slot==Utility && Caldera::IsActive(Slot-1) && Eligible(*this) && UtilityHandReady())
    {
        if (!HoldingThrow()) HoldStarted=Clock();
        HeldUtility=Slot;
        UpdateFacing();
    }
    else
    {
        HeldUtility=0;
        HoldStarted=-1.;
    }
    ForceNetUpdate();
}
void AShadyportCharacter::ServerCast_Implementation(uint8 Slot)
{
    const double Now=Clock();
    if (!HoldingThrow() || Slot!=HeldUtility || WindingUp()) return;
    HeldUtility=0;
    ForceNetUpdate();
    if (!Caldera::IsActive(Slot-1) || Utility!=Slot || !Eligible(*this) || Now<EquipUntil) return;
    if (const auto* Player=Cast<AShadyportPlayerController>(Controller); Player && !Player->FieldReady() && !Player->CanSelectUtility(Slot)) return;
    // A quick tap still plays the pullback. A held grenade is already cocked.
    ThrowReleaseAt=FMath::Max(Now+ThrowForward,HoldStarted+ThrowWindup);
    HoldStarted=-1.;
    UpdateFacing();
    ForceNetUpdate();
}
void AShadyportCharacter::ReleaseUtility(uint8 Slot)
{
    const double Now=Clock();
    FActorSpawnParameters Args;
    Args.Instigator=this;
    Args.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FVector HandPoint=GrenadeHandPosition();
    const FRotator ThrowAim=GetBaseAimRotation();
    SetActorRotation(FRotator(0.,ThrowAim.Yaw,0.));
    const FVector AimDir=ThrowAim.Vector();
    AShadyportCloud* Cloud=GetWorld()->SpawnActor<AShadyportCloud>(HandPoint,AimDir.Rotation(),Args);
    if (!Cloud) return;
    if (auto* Player=Cast<AShadyportPlayerController>(Controller); Player && Player->FieldReady() &&
        !Player->ConsumeFieldSupply(ShadyportFieldGrid::UtilityBase+Slot-1))
    {
        Cloud->Destroy();
        PreparedUtility=Utility=0;
        ForceNetUpdate();
        return;
    }
    Cloud->ReleasedAt=Now;
    Cloud->Launch(*this,Slot-1,CastVelocity(ThrowAim));
    Cloud->PlayThrowCue(HandPoint,false);
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("CalderaTest")))
        UE_LOG(LogTemp,Display,TEXT("GrenadeRelease hand=%s spawn=%s gap=%.3f swing=%.3f"),
            *HandPoint.ToString(),*Cloud->GetActorLocation().ToString(),
            FVector::Dist(HandPoint,Cloud->GetActorLocation()),ThrowSwing);
#endif
    ShieldUntil=0;
    PreparedUtility=0;
    ThrowAt=Now;
    UpdateFacing();
    UE_LOG(LogTemp, Display, TEXT("GrenadeCast Yaw=%.2f Aim=%.2f Velocity=%s"),GetActorRotation().Yaw,ThrowAim.Yaw,*GetVelocity().ToString());
    Utility=0;
    ServerReady=Now+ThrowRecovery;
    ForceNetUpdate();
}
void AShadyportCharacter::UtilityTick()
{
    if (IsLocallyControlled() && (HeldUtility || PreparedUtility) &&
        ((HeldUtility && HeldUtility!=Utility) || (PreparedUtility && PreparedUtility!=Utility) || !Eligible(*this)))
        StopFire();
    if ((PreparingThrow() || HoldingThrow() || WindingUp()) && Utility && Caldera::IsActive(Utility-1) && IsLocallyControlled() && IsPlayerControlled() && UtilityHandReady() && Eligible(*this) && FApp::CanEverRender())
    {
        // Forecast the extended grip, not the cocked hand. The runner still travels
        // before the release, but the projectile does not inherit that speed.
        const FVector Motion=GetVelocity();
        const double Speed=Motion.Size2D();
        const double RunPace=ShadyportFps::Pace(0);
        const double SprintPace=ShadyportFps::Pace(1);
        // Mean extended grip relative to the capsule in the three locomotion poses (cm).
        const FVector Standing(51.,17.5,68.), Running(58.,17.5,54.), Sprinting(48.,17.5,59.);
        FVector Grip=Speed<RunPace ? FMath::Lerp(Standing,Running,Speed/RunPace) :
            FMath::Lerp(Running,Sprinting,FMath::Clamp((Speed-RunPace)/(SprintPace-RunPace),0.,1.));
        Grip.Y*=Shoulder.Side();
        // Input is sampled next tick. Allow half a tick for the release deadline
        // and one for the mesh to publish the final socket. Bound hitch extrapolation.
        const double Frame=FMath::Min(double(GetWorld()->GetDeltaSeconds()),1./30.);
        const FVector BaseGrip=GetActorLocation()+FRotator(0.,GetBaseAimRotation().Yaw,0.).RotateVector(Grip);
        const FVector Velocity=CastVelocity(GetBaseAimRotation());
        if (!HasAuthority() && LocalCastDeadline>=0.)
        {
            // The local pawn already predicts movement. Count down from button-up
            // instead of advancing the grip for another round trip during replication.
            const double Remaining=LocalCastDeadline-GetWorld()->GetTimeSeconds();
            if (Remaining>=0. || LocalCastVelocity.IsZero())
            {
                // The autonomous proxy leads the last move available to the
                // server. Project from the previous movement sample.
                LocalCastOrigin=BaseGrip+Motion*(FMath::Max(0.,Remaining)-Frame);
                LocalCastVelocity=Velocity;
            }
            ShowFlight(*this,Utility-1,LocalCastOrigin,LocalCastVelocity);
        }
        else
        {
            // Only the listen host also waits for its own mesh evaluation.
            const double Delay=WindingUp() ? FMath::Max(0.,ThrowReleaseAt-Clock())+1.5*Frame :
                ThrowForward+(HasAuthority() ? 2.5*Frame : 0.);
            const FVector Release=WindingUp() && ThrowSwing>=.999f ? GrenadeHandPosition() : BaseGrip+Motion*Delay;
            ShowFlight(*this,Utility-1,Release,Velocity);
        }
    }
    // The pin comes out as the arm pulls back. Cancelling the throw cuts it short.
    const bool bCocking=HoldingThrow() || WindingUp();
    if (bCocking!=bCockingHeard)
    {
        bCockingHeard=bCocking;
        if (bCocking) PinSound=RouteAudio(*this,TEXT("Pin"),1.f,GrenadeHandPosition());
        else if (auto* Pin=PinSound.Get()) Pin->FadeOut(.06f,0.f);
    }
    if (!Utility || (!HoldingThrow() && !WindingUp()))
    {
        LocalCastDeadline=-1.;
        LocalCastVelocity=FVector::ZeroVector;
    }
    if (!HasAuthority()) return;
    if (Utility && !Eligible(*this)) {Utility=0;PreparedUtility=HeldUtility=0;ForceNetUpdate();}
    if (!Utility && HeldUtility) {HeldUtility=0;ForceNetUpdate();}
    // Mesh evaluation follows the actor tick. Wait for the fully extended
    // pose to have updated the socket before detaching the projectile.
    if (ThrowReleaseAt>=0. && (!Utility || (Clock()>=ThrowReleaseAt && ThrowSwing>=.999f)))
    {
        ThrowReleaseAt=-1.;
        if (Utility && Caldera::IsActive(Utility-1) && UtilityHandReady())
            ReleaseUtility(Utility);
        ForceNetUpdate();
    }
}
void AShadyportCharacter::ResetUtilities()
{
    LocalCastDeadline=LocalPullStarted=-1.;
    LocalCastVelocity=FVector::ZeroVector;
    PreparedUtility=HeldUtility=0;
    HoldStarted=-1.;
    Utility=0;
    FlashSource.Reset();
    BurnUntil=GasUntil=BlindUntil=0;
    ThrowReleaseAt=-1.;
    ThrowPull=ThrowSwing=0.f;
    LastBurnTick=LastGasTick=ThrowAt=UtilitySwitch=LuredUntil=-10;
}
void AShadyportCharacter::UtilityDamage(int32 Amount,AShadyportCharacter* Source,FVector Origin,uint8 Kind)
{
    if (!HasAuthority() || Amount<=0 || !Present() || ShieldUntil>Clock() || Civilian(*this)) return;
    const bool bPracticeTarget=ShadyportAlpha::IsPracticeTarget(*this);
    if (Downed())
    {
        const int32 Before=DownHP;
        DownHP=ShadyportDown::AfterHit(DownHP,Amount);
        React((GetActorLocation()-Origin).GetSafeNormal());
        if (!DownHP)
        {
            if (Source && Source!=this)
            {
                if (!bPracticeTarget) ++Source->KOs;
                // The kill stays with whoever knocked the runner.
                if (!DownCredit.Killer.IsValid())
                    DownCredit=Source->KillCredit(*this,false,false,uint8(0x80 | Kind));
            }
            GetWorld()->GetAuthGameMode<AShadyportGameMode>()->Eliminate(this);
        }
        if (Source && Source!=this && !Source->IsBot()) Source->ConfirmOpponent(!DownHP,false,Before-DownHP,0,false);
        ForceNetUpdate();
        return;
    }
    const ShadyportRules::Protection Before{EffectiveHealth(),Armor};
    const ShadyportRules::Protection After=ShadyportRules::ApplyDamage(Before,false,false,Amount);
    ApplyEffectiveDamage(After.HP,After.Armor);
    UseStart=0;
    React((GetActorLocation()-Origin).GetSafeNormal());
    if (!HP)
    {
        const bool bCredited=Source && Source!=this;
        const auto Credit=bCredited ? Source->KillCredit(*this,false,false,uint8(0x80 | Kind)) : FShadyportKillCredit();
        GetWorld()->GetAuthGameMode<AShadyportGameMode>()->Fall(this);
        if (bCredited && Out())
        {
            RecordKill(*this,Credit);
            if (!bPracticeTarget) ++Source->KOs;
        }
        else if (Downed()) RecordKnock(Credit);
    }
    if (Source && Source!=this && !Source->IsBot()) Source->ConfirmOpponent(Out(),false,Before.HP+Before.Armor-After.HP-After.Armor,Before.Armor-After.Armor,Before.Armor>0 && After.Armor==0);
    ForceNetUpdate();
}

AShadyportCloud::AShadyportCloud()
{
    PrimaryActorTick.bCanEverTick=true;
    bReplicates=true;
    SetReplicateMovement(true);
    SetNetUpdateFrequency(35.f);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Anchor")));
    Item=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Caldera"));
    Item->SetupAttachment(GetRootComponent());
    Item->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Volume=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Volume"));
    Volume->SetupAttachment(GetRootComponent());
    Volume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Volume->SetCastShadow(false);
    Glow=CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
    Glow->SetupAttachment(GetRootComponent());
    Glow->SetCastShadows(false);
    Glow->SetIntensity(0);
    Glow->SetAttenuationRadius(480);
}
void AShadyportCloud::PostNetInit()
{
    Super::PostNetInit();
    // Sample the final socket after character movement and skeletal mesh evaluation.
    if (!HasAuthority()) SetTickGroup(TG_PostUpdateWork);
}
void AShadyportCloud::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AShadyportCloud,Kind);
    DOREPLIFETIME(AShadyportCloud,ActiveAt);
    DOREPLIFETIME(AShadyportCloud,Origin);
    DOREPLIFETIME_CONDITION(AShadyportCloud,ReleasedAt,COND_InitialOnly);
    DOREPLIFETIME(AShadyportCloud,ShotAt);
    DOREPLIFETIME(AShadyportCloud,BlastAt);
    DOREPLIFETIME(AShadyportCloud,CutPoint);
    DOREPLIFETIME(AShadyportCloud,CutDir);
    DOREPLIFETIME(AShadyportCloud,bSourceEast);
}
double AShadyportCloud::Clock() const
{
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    const double Local=GetWorld()->GetTimeSeconds();
    const double Synced=GS ? GS->GetServerWorldTimeSeconds() : Local;
    // After a stall the smoothed server clock can be older than the entire effect.
    // Bound the error only for a transition witnessed by this client. A late join
    // still receives the true phase of a volume already present in the world.
    if (LocalBurstAt>=0)
    {
        const double Observed=ActiveAt+Local-LocalBurstAt;
        return FMath::Clamp(Synced,Observed-.06,Observed+.16);
    }
    return Synced;
}
void AShadyportCloud::Launch(AShadyportCharacter& Player,uint8 Type,FVector Velocity)
{
    Kind=Type;
    Flight=Caldera::FFlight();
    Flight.Position=GetActorLocation();
    Flight.Velocity=Velocity;
    Origin=GetActorLocation();
    PreviousTrailPoint=GetActorLocation();
    bSourceEast=Player.East();
    SetLifeSpan(9.f);
    ForceNetUpdate();
}
void AShadyportCloud::PlayThrowCue_Implementation(FVector_NetQuantize10 Point,bool bImpact)
{
    // Each grenade rings with its own body.
    if (bImpact) RouteAudio(*this,*FString::Printf(TEXT("%s_Bounce"),IDs[Kind]),1.f,Point);
    else RouteAudio(*this,TEXT("Throw"),1.f,Point);
}
void AShadyportCloud::Fly(float Dt)
{
    FCollisionQueryParams Params(SCENE_QUERY_STAT(CalderaFlight),false,this);
    Params.AddIgnoredActor(GetInstigator());
    FlightRemainder+=Dt;
    while (FlightRemainder>=FlightStep && ActiveAt<0)
    {
        FlightRemainder-=FlightStep;
        FHitResult Contact;
        const bool bEnd=AdvanceFlight(*GetWorld(),Params,Kind,Flight,&Contact);
        const FVector Position=Flight.Position;
        if (Flight.Struck>AudibleContact)
            PlayThrowCue(Contact.ImpactPoint,true);
#if !UE_BUILD_SHIPPING
        if (bEnd && FParse::Param(FCommandLine::Get(),TEXT("CalderaTest")))
            UE_LOG(LogTemp,Display,TEXT("GrenadeRange distance=%.2f time=%.3f point=%s"),FVector::Dist2D(Position,FVector(Origin)),Flight.Age,*Position.ToString());
#endif
        SetActorLocation(Position);
        if (bEnd) Burst();
    }
}
void AShadyportCloud::Burst()
{
    using namespace Caldera;
    ActiveAt=Clock();
    Origin=GetActorLocation();
    if (Kind!=Shock && Kind!=Light)
    {
        FHitResult Hit;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(CalderaGround),false,this);
        Query.AddIgnoredActor(GetInstigator());
        if (GetWorld()->LineTraceSingleByChannel(Hit,Origin,Origin-FVector(0,0,420),ECC_Visibility,Query))
            Origin=Hit.ImpactPoint+FVector(0,0,2);
    }
    SetActorLocationAndRotation(Origin,FRotator::ZeroRotator);
    if (Kind==Shock)
        for(TActorIterator<AShadyportCloud> It(GetWorld());It;++It)
            if (It->Kind==Mist && It->ActiveAt>=0 && FVector::Dist(It->Origin,Origin)<390 &&
                Clear(GetWorld(),Origin+FVector(0,0,18),It->Origin+FVector(0,0,46)))
            {It->BlastAt=ActiveAt;It->ForceNetUpdate();}
    Affect();
    NextPulse=ActiveAt+.25;
    SetLifeSpan(float(Lifetime[Kind]));
    ForceNetUpdate();
}
void AShadyportCloud::Affect()
{
    using namespace Caldera;
    if (Kind==Mist || Kind==Flare) return;
    const double Now=Clock();
    auto* Source=Cast<AShadyportCharacter>(GetInstigator());
    for(TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
    {
        AShadyportCharacter& P=**It;
        if (!P.Present() || P.ShieldUntil>Now || Civilian(P) ||
            (&P!=Source && (Source ? ShadyportAlpha::SameTeam(P,*Source) : P.East()==bSourceEast) && !ShadyportAlpha::IsPracticeTarget(P))) continue;
        const FVector Pos=P.GetActorLocation();
        const FVector Center=Origin+FVector(0,0,32);
        const double D=FVector::Distance(Pos,Center);
        if (D>=Radius[Kind]) continue;
        if (Kind==Decoy)
        {
            if (P.IsBot()) {P.LuredUntil=Now+.55; P.LurePoint=Origin;}
            continue;
        }
        const FVector Eyes=P.GetPawnViewLocation();
        if (!Clear(GetWorld(),Center,Kind==Light ? Eyes : Pos))continue;
        if (Kind==Light && !Obscured(GetWorld(),Eyes,Center))
        {
            const double Look=FVector::DotProduct(P.GetBaseAimRotation().Vector(),(Center-Eyes).GetSafeNormal());
            if (Look>.0 || D<310)
            {
                const double Duration=1.1+4.1*(1.-D/Radius[Light])*(Look>0. ? 1. : .50);
                P.FlashSource=Source;
                P.BlindUntil=FMath::Max(double(P.BlindUntil),Now)+Duration;
                P.ForceNetUpdate();
            }
        }
        if (Kind==Shock)
            P.UtilityDamage(FMath::RoundToInt(165.*FMath::Clamp((Radius[Shock]-D)/(Radius[Shock]-85.),0.,1.)),Source,Center,Kind);
        if (Kind==Fire && Now-P.LastBurnTick>=.24)
        {
            P.BurnUntil=Now+.45; P.LastBurnTick=Now;
            P.UtilityDamage(9,Source,Center,Kind);
        }
        if (Kind==Gas && Now-P.LastGasTick>=.49)
        {
            P.GasUntil=Now+.8; P.LastGasTick=Now;
            P.UtilityDamage(6,Source,Center,Kind);
        }
    }
}
bool AShadyportCloud::Dense(FVector Point,double Now) const
{
    if (Kind!=Caldera::Mist || ActiveAt<0) return false;
    const double T=Now-ActiveAt;
    if (T<=0 || T>=Lifetime[Kind]) return false;
    // Match the emitter in caldera_world.hlsl. The flash clears old smoke,
    // then a fresh column rises from the canister before spreading sideways.
    const double S=Now-ShotAt,B=BlastAt<0 ? -1. : Now-BlastAt;
    const double E=B>=.13 ? FMath::Max(0.,B-.32) : T;
    const double Tail=1.-Rise(T,Lifetime[Kind]-Fade,Lifetime[Kind]);
    const double Width=Rise(E,.32,2.88), Height=Rise(E,0.,2.1);
    if (Width<=0. || Height<=0. || Tail<=0.) return false;
    const FVector P=Point-Origin;
    const FVector Q=P-FVector(Drift(T)*Width,6*FMath::Sin(T)*Width,104*Height*Tail);
    if (P.Z<0 || (Q*FVector(.0049/(Spread*Width),.0048/(Spread*Width),.0067/Height)).Size()>Tail*.94) return false;
    if (S>=0 && S<.55 && FVector::CrossProduct(Point-CutPoint,CutDir).Size()<16.8*Rise(S,0,.04)*(1-Rise(S,.12,.55))) return false;
    if (B>=0 && B<.13 && (P-FVector(0,0,82)).Size()<310*Rise(B,0,.13)) return false;
    return true;
}
bool Caldera::Obscured(UWorld* World,FVector From,FVector To)
{
    for(TActorIterator<AShadyportCloud> It(World);It;++It)
    {
        if (It->Kind!=Mist || It->ActiveAt<0)continue;
        const double Now=It->Clock();
        const FVector Core=It->Origin+FVector(0,0,104);
        const FVector Near=FMath::ClosestPointOnSegment(Core,From,To);
        if (FVector::DistSquared(Core,Near)>340.*340.)continue;
        const FVector Dir=(To-From).GetSafeNormal();
        const double Before=FMath::Min(340.,FVector::Distance(Near,From)),After=FMath::Min(340.,FVector::Distance(Near,To));
        for(double K=-Before;K<=After;K+=14.)
            if (It->Dense(Near+Dir*K,Now))return true;
        if (It->Dense(To,Now)) return true;
    }
    return false;
}
bool Caldera::CanSee(const AShadyportCharacter& Observer,FVector Target)
{
    return Observer.BlindUntil<=Observer.Clock() && !Obscured(Observer.GetWorld(),Observer.GetPawnViewLocation(),Target);
}
void Caldera::Cut(UWorld* World,FVector Start,FVector End)
{
    for(TActorIterator<AShadyportCloud> It(World);It;++It)
    {
        if (It->Kind!=Mist || It->ActiveAt<0) continue;
        const FVector Core=It->Origin+FVector(0,0,104);
        const FVector Point=FMath::ClosestPointOnSegment(Core,Start,End);
        if (FVector::Distance(Point,Core)>315 || !Clear(World,Point,Core))continue;
        It->CutPoint=Point;
        It->CutDir=(End-Start).GetSafeNormal();
        It->ShotAt=It->Clock();
        It->ForceNetUpdate();
    }
}

void AShadyportCloud::Present(double Now)
{
    using namespace Caldera;
    if (!bShown)
    {
        bShown=true;
        Item->SetStaticMesh(Model(Kind));
    }
    if (ActiveAt<0)
    {
        FVector Point=GetActorLocation();
        if (!HasAuthority())
        {
            // The first movement packet can already be several steps into flight.
            // Start the visible model at the replicated grip, then follow the
            // server samples without changing gameplay collisions or burst time.
            if (!PreviousTrailPoint.IsSet())
            {
                // The character and projectile travel on different actor channels.
                // Match the exact throw instead of guessing from the distance run.
                if (const auto* Runner=Cast<AShadyportCharacter>(GetInstigator()))
                {
                    // A lost character update can leave the held model visible long
                    // after the projectile channel opens. Allow its retransmission,
                    // while keeping the shorter grace period for late relevancy.
                    const bool bStillHeld=Runner->HoldingThrow() || Runner->WindingUp();
                    const double Grace=bStillHeld ? .65 : .20;
                    if (ReleasedAt>=0. && Runner->SeenThrowAt<ReleasedAt && GetGameTimeSinceCreation()<Grace)
                    {
                        Item->SetVisibility(false);
                        return;
                    }
                    if (ReleasedAt>=0. && Runner->SeenThrowAt==ReleasedAt && Runner->ThrowPoseAge()<.36)
                        Point=Runner->GrenadeHandPosition();
                }
                Item->SetVisibility(true);
                VisualOffset=Point-GetActorLocation();
            }
            else
            {
                const double Dt=GetWorld()->GetDeltaSeconds();
                VisualOffset*=FMath::Exp(-7.*Dt);
                Point=FMath::Lerp(PreviousTrailPoint.GetValue(),Point+VisualOffset,1.-FMath::Exp(-40.*Dt));
            }
            Item->SetWorldLocation(Point);
#if !UE_BUILD_SHIPPING
            if (!PreviousTrailPoint.IsSet() && FParse::Param(FCommandLine::Get(),TEXT("CalderaTest")))
            {
                if (const auto* Runner=Cast<AShadyportCharacter>(GetInstigator()))
                    UE_LOG(LogTemp,Display,TEXT("GrenadeView local=%d gap=%.3f swing=%.3f speed=%.1f slot=%d age=%.3f originGap=%.2f"),
                        int(Runner->IsLocallyControlled()),FVector::Dist(Item->GetComponentLocation(),Runner->GrenadeHandPosition()),
                        Runner->ThrowSwing,Runner->GetVelocity().Size2D(),int(Runner->Utility),Now-Runner->ThrowAt,
                        FVector::Dist(FVector(Origin),Runner->GrenadeHandPosition()));
            }
#endif
        }
        // Tumble with the real speed, on a new axis after each bounce, and lie still on the floor.
        const double Frame=GetWorld()->GetDeltaSeconds();
        if (PreviousTrailPoint.IsSet() && Frame>UE_SMALL_NUMBER)
        {
            const FVector Moved=Point-PreviousTrailPoint.GetValue();
            const FVector Heading=Moved.GetSafeNormal();
            if (SpinAxis.IsZero() || (!Heading.IsZero() && (Heading|LastHeading)<.7)) SpinAxis=FMath::VRand();
            if (!Heading.IsZero()) LastHeading=Heading;
            const double Rate=FMath::Min(540.,Moved.Size()/Frame*.45);
            Spin=FQuat(SpinAxis,FMath::DegreesToRadians(Rate*Frame))*Spin;
        }
        PreviousTrailPoint=Point;
        Item->SetRelativeRotation(Spin);
        return;
    }
    const double Age=FMath::Max(0.,Now-ActiveAt);
    if (!bPopped)
    {
        bPopped=true;
        Item->SetVisibility(Kind==Mist || Kind>=Flare);
        Item->SetRelativeLocationAndRotation(FVector(0,0,8),FRotator::ZeroRotator);
        if (Age<.8) RouteAudio(*this,IDs[Kind],1.f,Origin);
        auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube"));
        Volume->SetStaticMesh(Cube);
        Volume->SetWorldLocationAndRotation(Origin+FVector(0,0,190),FRotator::ZeroRotator);
        Volume->SetWorldScale3D(FVector(8.20,8.20,3.86));
        Material=Volume->CreateDynamicMaterialInstance(0,Resource<UMaterialInterface>(TEXT("M_DenseTide_HD")));
        if (!Material){ Volume->SetVisibility(false);return; }
        Material->SetScalarParameterValue(TEXT("Kind"),Kind);
        Material->SetScalarParameterValue(TEXT("Lifetime"),float(Lifetime[Kind]));
        Material->SetScalarParameterValue(TEXT("Spread"),Kind==Mist || Kind==Gas ? float(Spread) : 1.25f);
        Material->SetVectorParameterValue(TEXT("GroundOrigin"),FLinearColor(Origin.X,Origin.Y,Origin.Z));
        Glow->SetWorldLocation(Origin+FVector(0,0,75));
        Glow->SetLightColor(Kind==Decoy ? Color(Kind) : Kind==Light ? FLinearColor(1,.86f,.54f) : FLinearColor(1,Kind==Flare?.035f:.22f,.017f));
        if (Kind==Fire || Kind==Shock || Kind==Flare)
        {
            auto* Spark=UMaterialInstanceDynamic::Create(Resource<UMaterialInterface>(TEXT("M_Gloss")),this);
            Spark->SetVectorParameterValue(TEXT("Tint"),FLinearColor(7,1.8f,.17f));
            for(int32 I=0;I<26;++I)
            {
                auto* Part=NewObject<UStaticMeshComponent>(this);
                Part->SetStaticMesh(Cube);
                Part->SetMaterial(0,Spark);
                Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Part->SetCastShadow(false);
                Part->RegisterComponent();
                Sparks.Add(Part);
            }
        }
    }
    if (!Material)return;
    const float T=Age;
    const float BurstAge=Kind==Shock ? T : float(Now-BlastAt);
    Material->SetScalarParameterValue(TEXT("Age"),T);
    if (Kind==Mist)
    {
        Material->SetScalarParameterValue(TEXT("Shot"),ShotAt<0?-10.f:float(Now-ShotAt));
        Material->SetScalarParameterValue(TEXT("Blast"),BlastAt<0?-10.f:BurstAge);
        Material->SetVectorParameterValue(TEXT("CutPoint"),FLinearColor(CutPoint.X,CutPoint.Y,CutPoint.Z));
        Material->SetVectorParameterValue(TEXT("CutDir"),FLinearColor(CutDir.X,CutDir.Y,CutDir.Z));
        if (ShotAt>LastCut && Now-ShotAt<.4){RouteAudio(*this,TEXT("Cut"),.14f,GetActorLocation()); LastCut=ShotAt;}
    }
    float Power=0;
    if (Kind==Shock || Kind==Light)Power=6600*FMath::Exp(-6*T);
    const float Tail=FMath::Clamp(float(Lifetime[Kind]-T)/float(Fade),0.f,1.f);
    if (Kind==Fire || Kind==Flare)Power=(Kind==Fire?1450:970)*(1+.12f*FMath::Sin(37*T))*Tail;
    if (Kind==Decoy) Power=950*FMath::Exp(-5*FMath::Fmod(T,.89f))*Tail;
    Glow->SetIntensity(Power);
    FRandomStream Seed(878);
    for(auto& Part:Sparks)
    {
        const double Angle=Seed.FRandRange(0.f,6.283f);
        const FVector Axis(FMath::Cos(Angle),FMath::Sin(Angle),0);
        const double Speed=Seed.FRandRange(80.f,440.f)*(Kind==Shock ? Radius[Shock]/540. : 1.);
        FVector P,D;
        double Length;
        if (Kind==Shock)
        {
            const double Up=Seed.FRandRange(160.f,600.f);
            P=Axis*Speed*Age+FVector(0,0,21+Up*Age-599*Age*Age);
            D=Axis*Speed+FVector(0,0,Up-1198*Age);
            Length=2+15*FMath::Exp(-3*T);
        }
        else
        {
            const double W=FMath::Fmod(T*Seed.FRandRange(.65f,1.15f)+Seed.FRand(),1.f);
            P=Axis*(Kind==Flare?W*58:Speed*.48)+FVector(24*W,0,9+W*Speed*.58);
            D=FVector(.25,0,1);Length=5-W*3;
        }
        const bool Show=P.Z>0 && Age<Lifetime[Kind]-.54;
        Part->SetVisibility(Show);
        if (Show){Part->SetWorldLocationAndRotation(Origin+P,D.Rotation());Part->SetWorldScale3D(FVector(Length,1.4,1.4)/100);}
    }
}

void AShadyportCloud::Tick(float Dt)
{
    Super::Tick(Dt);
    if (!HasAuthority())
    {
        if (ActiveAt<0) bSawFlight=true;
        else if (bSawFlight && LocalBurstAt<0) LocalBurstAt=GetWorld()->GetTimeSeconds();
    }
    const double Now=Clock();
    if (HasAuthority())
    {
        if (ActiveAt<0) Fly(Dt);
        else if (Now>=NextPulse && Now-ActiveAt<Lifetime[Kind]-.54 && (Kind==Caldera::Gas || Kind==Caldera::Fire || Kind==Caldera::Decoy))
        {
            NextPulse+=.25;
            Affect();
        }
    }
    if (GetNetMode()!=NM_DedicatedServer && Kind<Caldera::Count && FApp::CanEverRender()) Present(Now);
}
