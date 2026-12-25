#include "ShadyportCar.h"
#include "ShadyportFieldCache.h"
#include "ShadyportArc.h"
#include "../../Tests/ShadyportPoleTest.h"
#include "../ShadyportInteraction.h"
#include "ShadyportRoadStep.h"
#include "ShadyportRewind.h"
#include "AudioDeviceManager.h"
#include "Misc/PackageName.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundSubmix.h"
#include "SubmixEffects/AudioMixerSubmixEffectReverb.h"
#include "ShadyportBike.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "../Equipment/ShadyportPairSupport.h"
#include "ShadyportSeats.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "TimerManager.h"
#include "ShadyportContact.h"
#include "ShadyportDents.h"
#include "ShadyportDriving.h"
#include "ShadyportBody.h"
#include "ShadyportDrivingPose.h"
#include "ShadyportPassengerPose.h"
#include "ShadyportFleetHeight.h"
#include "ShadyportImpactRules.h"
#include "ShadyportSfx.h"
#include "ShadyportPanelAudio.h"
#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportBlock.h"
#include "ShadyportCity.h"
#include "ShadyportDownRules.h"
#include "ShadyportKeys.h"
#include "ShadyportMaps.h"
#include "ShadyportPlayerState.h"
#include "ShadyportTrade.h"
#include "ShadyportTradeRules.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundWave.h"

void PlayHoodAudio(AActor* Car,const FVector& Point,bool bOpening);

namespace
{
    constexpr float CarIgnitionSeconds=1.5f;
    constexpr float BikeIgnitionSeconds=1.2f;

    float IgnitionSeconds(const AShadyportCar& Vehicle)
    {
        return Vehicle.IsMotorcycle() ? BikeIgnitionSeconds : CarIgnitionSeconds;
    }

    // People who jumped out of a rolling car. It may slide towards their side, and
    // must neither flatten them nor stop against them while it moves clear.
    struct FRecentExit { TWeakObjectPtr<const AShadyportCar> Car; double At=0.; };
    TMap<TWeakObjectPtr<const AShadyportCharacter>,FRecentExit>& RecentExits()
    {
        static TMap<TWeakObjectPtr<const AShadyportCharacter>,FRecentExit> Exits;
        return Exits;
    }
    bool JustLeft(const AShadyportCharacter& Runner,const AShadyportCar& Car)
    {
        const auto* Exit=RecentExits().Find(&Runner);
        if (!Exit || Exit->Car!=&Car) return false;
        if (Car.GetWorld()->GetTimeSeconds()-Exit->At<1.) return true;
        RecentExits().Remove(&Runner);
        return false;
    }
}

// Bay batches its drivable decks separately from buildings and retaining
// walls. Only these boxes can supply a road plane at a vertical slab end.
static bool BayDeck(const FHitResult& Hit,FTransform* Transform=nullptr)
{
    const auto* Pieces=Cast<UInstancedStaticMeshComponent>(Hit.GetComponent());
    if (!Pieces || !Hit.GetActor() || !Hit.GetActor()->ActorHasTag(TEXT("FozWorld"))) return false;
    const auto* Mat=Pieces->GetMaterial(0);
    if (!Mat || Mat->GetFName()!=TEXT("M_shale")) return false;
    return !Transform || Pieces->GetInstanceTransform(Hit.Item,*Transform,true);
}


USceneComponent* AShadyportCar::CabinFrame() const
{
    return Body.Get();
}

// One wet return shared by all engines. The direct signal stays positional.
static void SendMotorEcho(UAudioComponent* Voice,float Amount)
{
    auto* Manager=GEngine ? GEngine->GetAudioDeviceManager() : nullptr;
    if (!Manager) return;
    static TStrongObjectPtr<USoundSubmix> Bus;
    if (!Bus.IsValid())
    {
        Bus.Reset(NewObject<USoundSubmix>(GetTransientPackage(),NAME_None,RF_Transient));
        auto* Reverb=NewObject<USubmixEffectReverbPreset>(Bus.Get());
        FSubmixEffectReverbSettings R;
        R.ReflectionsDelay=.072f;
        R.ReflectionsGain=1.1f;
        R.LateDelay=.085f;
        R.DecayTime=1.45f;
        R.GainHF=.82f;
        R.DecayHFRatio=.72f;
        R.Gain=.85f;
        R.WetLevel=1.f;
        R.DryLevel=0.f;
        Reverb->SetSettings(R);
        Bus->SubmixEffectChain.Add(Reverb);
        Manager->RegisterSoundSubmix(Bus.Get());
    }
    Voice->SetSubmixSend(Bus.Get(),Amount);
}

AShadyportCar::AShadyportCar()
{
    bReplicates=true;
    bAlwaysRelevant=true;
    SetReplicateMovement(true);
    SetNetUpdateFrequency(50);
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.TickGroup=TG_PostPhysics;
    Hull=CreateDefaultSubobject<UBoxComponent>(TEXT("Chassis"));
    SetRootComponent(Hull);
    Hull->SetBoxExtent(FVector(ShadyportDriving::HalfLength,ShadyportDriving::HalfWidth,48));
    Hull->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Hull->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
    Hull->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Ignore);
    Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VehicleFrame"));
    Body->SetupAttachment(Hull);
    Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Body->SetRelativeLocation(FVector(0,0,-59));
    SteeringWheel=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("SteeringWheel"));
    SteeringWheel->SetupAttachment(Body);
    SteeringWheel->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    SteeringWheel->SetCanEverAffectNavigation(false);
    Motor=CreateDefaultSubobject<UAudioComponent>(TEXT("Motor"));
    RoadAudio=CreateDefaultSubobject<UAudioComponent>(TEXT("Rolling"));
    SlipAudio=CreateDefaultSubobject<UAudioComponent>(TEXT("Skidding"));
    IgnitionAudio=CreateDefaultSubobject<UAudioComponent>(TEXT("IgnitionAudio"));
    DriveAudio=CreateDefaultSubobject<UAudioComponent>(TEXT("DriveAudio"));
    BassAudio=CreateDefaultSubobject<UAudioComponent>(TEXT("BassAudio"));
    ExhaustAudio=CreateDefaultSubobject<UAudioComponent>(TEXT("ExhaustAudio"));
    IntakeAudio=CreateDefaultSubobject<UAudioComponent>(TEXT("IntakeAudio"));
    ShiftAudio=CreateDefaultSubobject<UAudioComponent>(TEXT("ShiftAudio"));
    for (UAudioComponent* Layer : {Motor.Get(),RoadAudio.Get(),SlipAudio.Get(),IgnitionAudio.Get(),DriveAudio.Get(),
        BassAudio.Get(),ExhaustAudio.Get(),IntakeAudio.Get(),ShiftAudio.Get()})
    {
        Layer->SetupAttachment(Hull);
        Layer->bAutoActivate=false;
    }
}
void AShadyportCar::BeginPlay()
{
    Super::BeginPlay();
    if (ShadyportSfx::CanPlay(GetWorld()))
        if (auto* Bank=GetWorld()->GetSubsystem<UShadyportPanelAudio>()) Bank->Prepare();
    if (ShadyportSfx::CanPlay(GetWorld()))
    {
        auto Bind=[](UAudioComponent* Layer,const TCHAR* Path)
        {
            auto* Wave=LoadObject<USoundWave>(nullptr,Path);
            ShadyportSfx::Route(Wave);
            Layer->SetSound(Wave);
        };
        Bind(Motor,TEXT("/Game/Shadyport/Audio/Rivet/Engine.Engine"));
        Bind(RoadAudio,TEXT("/Game/Shadyport/Audio/Rivet/Road.Road"));
        Bind(SlipAudio,TEXT("/Game/Shadyport/Audio/Rivet/Slip.Slip"));
    }
    if (GetNetMode()!=NM_DedicatedServer) CrashSound=ShadyportSfx::Load(TEXT("GT_Crash"));
    if (GetNetMode()!=NM_DedicatedServer) WreckSound=ShadyportSfx::Load(TEXT("GT_Wreck"));
    Smooth=GetActorLocation();
    SmoothYaw=GetActorRotation().Yaw;
    FleetReady=true;
    ApplyFleetVariant(FleetVariant);
}
void AShadyportCar::PreReplication(IRepChangedPropertyTracker& Tracker)
{
    Super::PreReplication(Tracker);
    if (HasAuthority() && GetNetMode()!=NM_Standalone)
    {
        ShadyportRewind::Record(this);
        ChassisStamp=Driver || Speed!=0 ? ShadyportRewind::Stamp(GetWorld()->GetTimeSeconds()) : 0;
    }
}

void AShadyportCar::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AShadyportCar,FleetVariant);
    DOREPLIFETIME(AShadyportCar,Coat);
    DOREPLIFETIME(AShadyportCar,bRearAccessLeft);
    DOREPLIFETIME(AShadyportCar,ChassisStamp);
    DOREPLIFETIME(AShadyportCar,bEast);
    DOREPLIFETIME(AShadyportCar,bOpen);
    DOREPLIFETIME(AShadyportCar,OpenAngle);
    DOREPLIFETIME(AShadyportCar,Driver);
    DOREPLIFETIME(AShadyportCar,Speed);
    DOREPLIFETIME(AShadyportCar,SuspensionTravel);
    DOREPLIFETIME(AShadyportCar,WheelTravel);
    DOREPLIFETIME(AShadyportCar,SuspensionTilt);
    DOREPLIFETIME(AShadyportCar,Gas);
    DOREPLIFETIME(AShadyportCar,bBurnout);
    DOREPLIFETIME(AShadyportCar,bFullSupport);
    DOREPLIFETIME(AShadyportCar,Slip);
    DOREPLIFETIME(AShadyportCar,Rack);
    DOREPLIFETIME(AShadyportCar,Turn);
    DOREPLIFETIME(AShadyportCar,bRearLocked);
    DOREPLIFETIME(AShadyportCar,WheeliePhase);
    DOREPLIFETIME(AShadyportCar,Integrity);
    DOREPLIFETIME(AShadyportCar,Crumple);
    DOREPLIFETIME(AShadyportCar,SideFolds);
    DOREPLIFETIME(AShadyportCar,BrokenPanes);
    DOREPLIFETIME(AShadyportCar,bRepairHood);
    DOREPLIFETIME(AShadyportCar,TyreHits);
    DOREPLIFETIME(AShadyportCar,bArmouredTyres);
    DOREPLIFETIME(AShadyportCar,Pits);
    DOREPLIFETIME(AShadyportCar,bBurnt);
}
bool AShadyportCar::RetireDelivery(AShadyportCar* Replacement)
{
    if (!HasAuthority() || Driver || Seats() || HasRemainingRiders()) return false;
    auto* World=GetWorld();
    auto* Mode=World->GetAuthGameMode<AShadyportGameMode>();
    if (!Mode) return false;

    // The mission case has its own replicated actor state. Never copy its grid placeholder.
    auto Items=FieldStock;
    Items.RemoveAll([](const FShadyportFieldItem& Item){ return Item.Kind==ShadyportFieldGrid::Case; });
    AShadyportFieldCache* Drop=nullptr;
    if (!Items.IsEmpty())
    {
        FCollisionQueryParams Query(SCENE_QUERY_STAT(TrunkDrop),false,this);
        if (Replacement) Query.AddIgnoredActor(Replacement);
        FVector Start=Boot();
        Start.Z=GetActorLocation().Z+60.;
        FHitResult Floor;
        if (!World->LineTraceSingleByChannel(Floor,Start,Start-FVector(0,0,10000),ECC_WorldStatic,Query))
            return false;
        Drop=AShadyportFieldCache::Create(*World,AShadyportFieldCache::VehicleCargo,Floor.ImpactPoint,
            FleetName(),MoveTemp(Items),FRotationMatrix::MakeFromZX(Floor.ImpactNormal,GetActorForwardVector()).Rotator());
        if (!Drop) return false;
    }
    Mode->ReleaseCargo(this);
    if (!Destroy())
    {
        if (Drop) Drop->Destroy();
        return false;
    }
    FieldStock.Reset();
    return true;
}

int32 AShadyportCar::Seats() const
{
    int32 Count=0;
    for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It) if (It->Ride==this) ++Count;
    return Count;
}
AShadyportCar* AShadyportCar::Near(AActor* Player,bool Rear)
{
    AShadyportCar* Best=nullptr;
    const auto* Pawn=Cast<APawn>(Player);
    const auto* PC=Pawn ? Pawn->GetController() : nullptr;
    double Dist=Rear ? 225 : (Player->GetActorLocation().X<-12600 ? 720 : 360);
    for (TActorIterator<AShadyportCar> It(Player->GetWorld());It;++It)
    {
        if (!It->Running()) continue;
        const double D=FVector::Distance(Rear ? It->Boot() : It->GetActorLocation(),Player->GetActorLocation());
        if (!Rear && PC && D<(Player->GetActorLocation().X<-12600 ? 720. : 360.) && It->GetOwner()==PC)
            return *It;
        if (D<Dist) { Best=*It; Dist=D; }
    }
    return Best;
}
static double VehicleHullDistance(const AShadyportCharacter& Runner,const AShadyportCar& Car,FVector& Local,FVector& Extent)
{
    Local=Car.GetActorTransform().InverseTransformPosition(Runner.GetActorLocation());
    Extent=Car.CollisionExtent();
    const double Dx=FMath::Max(0.,FMath::Abs(Local.X)-Extent.X);
    const double Dy=FMath::Max(0.,FMath::Abs(Local.Y)-Extent.Y);
    return FMath::Sqrt(Dx*Dx+Dy*Dy);
}

static bool InBoardRange(const AShadyportCharacter& Runner,const AShadyportCar& Car)
{
    FVector Local,Extent;
    const double Out2D=VehicleHullDistance(Runner,Car,Local,Extent);
    const double Reach=Runner.GetActorLocation().X<-12600. ? 450. : (Car.IsMotorcycle() ? 145. : 165.);
    return Out2D<=Reach && Local.Z>=-140. && Local.Z<=Extent.Z+180.;
}

static bool IsInBootZone(const AShadyportCharacter& Runner,const AShadyportCar& Car,const FVector& Local,const FVector& Extent,double Out2D)
{
    const bool Bike=Car.IsMotorcycle();
    const double Reach=Bike ? 145. : 165.;
    if (Out2D>Reach || Local.Z<-140. || Local.Z>Extent.Z+180.) return false;
    const double Along=-Local.X*Car.EngineEnd();
    // Cover the whole luggage end including its side corners (rear quarter/taillights or front fenders on frunk cars).
    const double Start=Bike ? Extent.X-40. : Extent.X*.58;
    return Along>=Start && FVector::DistSquared(Runner.GetActorLocation(),Car.Boot())<=FMath::Square(225.);
}

// Spatial proximity zones around the vehicle, independent of camera gaze direction:
// the boot end zone opens the trunk; the sides and engine end board the vehicle.
AShadyportCar* AShadyportCar::UnderCrosshair(const AShadyportCharacter& Runner,bool& bBoot)
{
    bBoot=false;
    if (!Runner.OnFootNow()) return nullptr;
    const FVector Here=Runner.GetActorLocation();
    const auto* PC=Runner.GetController();
    AShadyportCar* Result=nullptr;
    double Best=DBL_MAX;
    bool BestOwned=false;
    for (TActorIterator<AShadyportCar> It(Runner.GetWorld());It;++It)
    {
        if (!It->Running()) continue;
        FVector Local,Extent;
        const double Out2D=VehicleHullDistance(Runner,**It,Local,Extent);
        const double Reach=Here.X<-12600. ? 450. : (It->IsMotorcycle() ? 145. : 165.);
        if (Out2D>Reach || Local.Z<-140. || Local.Z>Extent.Z+180.) continue;
        const bool CandidateBoot=IsInBootZone(Runner,**It,Local,Extent,Out2D);
        const bool Owned=PC && It->GetOwner()==PC;
        if (Out2D>Best+5. || (FMath::Abs(Out2D-Best)<=5. && (!Owned || BestOwned))) continue;
        FCollisionQueryParams Trace(SCENE_QUERY_STAT(CarCrosshair),false,&Runner);
        Trace.AddIgnoredActor(*It);
        if (Owned)
        {
            if (const auto* Capsule=Runner.GetCapsuleComponent())
            {
                for (TActorIterator<AShadyportCharacter> OtherIt(Runner.GetWorld());OtherIt;++OtherIt)
                {
                    if (*OtherIt==&Runner) continue;
                    const auto* Other=OtherIt->GetCapsuleComponent();
                    const FVector Delta=OtherIt->GetActorLocation()-Here;
                    if (Other && Delta.SizeSquared2D()<FMath::Square(Capsule->GetScaledCapsuleRadius()+Other->GetScaledCapsuleRadius()) &&
                        FMath::Abs(Delta.Z)<Capsule->GetScaledCapsuleHalfHeight()+Other->GetScaledCapsuleHalfHeight())
                        Trace.AddIgnoredActor(*OtherIt);
                }
            }
        }
        const FVector TraceStart=CandidateBoot ? Runner.GetPawnViewLocation() : Here;
        const FVector TraceEnd=CandidateBoot ? It->Boot() : It->GetActorLocation();
        if (Runner.GetWorld()->LineTraceTestByChannel(TraceStart,TraceEnd,ECC_Visibility,Trace)) continue;
        if (!CandidateBoot && Runner.GetWorld()->LineTraceTestByChannel(TraceStart,TraceEnd,ECC_Pawn,Trace)) continue;
        Best=Out2D;
        BestOwned=Owned;
        bBoot=CandidateBoot;
        Result=*It;
    }
    return Result;
}

void AShadyportCar::Park()
{
    bBurnout=false;
    RoadState={};
    bFullSupport=true;
    ResetSuspension();
    bAirborne=false;
    DriveMotion={};
    bRearLocked=false;
    Speed=Turn=Gas=Rack=Slip=Handwheel=RenderedHandwheel=0;
    LeanRoll=LeanPitch=LeanLastSpeed=0.f;
    WheelieDrive=WheeliePeak=WheelieRate=WheelieDisplay=WheeliePhase=0.f;
    BikePitchInput=0;
    Driver=nullptr;
    bOpen=Brake=bCoasting=bSlidingExit=false;
    SetActorLocationAndRotation(Home(),FRotator::ZeroRotator);
    OpenAngle=0;
    ClearContact();
    ResetDamage();
#if !UE_BUILD_SHIPPING
    TrialSpeed=0;
#endif
    ResetMotion();
    ForceNetUpdate();
}
bool AShadyportCar::HasRemainingRiders() const
{
    return RemainingRiders.ContainsByPredicate([](const auto& Rider){ return Rider.IsValid(); });
}

void AShadyportCar::PlayerLeaving(AController* Exiting)
{
    if (!HasAuthority() || !Exiting) return;
    RemainingRiders.RemoveAll([Exiting](const auto& Rider){ return !Rider.IsValid() || Rider.Get()==Exiting; });
    if (GetOwner()!=Exiting) return;
    if (const auto* PC=Cast<AShadyportPlayerController>(Exiting)) OwnerAccount=PC->GarageAccount;

    // Capture only authorised occupants before LeaveSquad dissolves a two-player party.
    // Controllers survive a respawn, but cannot confer this access on a new party.
    for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
        if (It->Ride==this && It->GetController() && It->GetController()!=Exiting && AllowsOccupant(**It))
            RemainingRiders.AddUnique(It->GetController());
    ReleaseGarageOwner();
}

bool AShadyportCar::RestoreGarageOwner(APlayerController& Buyer,const FString& Account)
{
    if (!HasAuthority() || !AwaitingGarageOwner() || OwnerAccount!=Account || GetOwner()) return false;
    OwnerAccount.Reset();
    bRemoveWhenVacant=false;
    SetOwner(&Buyer);
    ForceNetUpdate();
    return true;
}

bool AShadyportCar::AllowsOccupant(const AShadyportCharacter& Runner) const
{
    if (Runner.GetController() && RemainingRiders.Contains(Runner.GetController())) return true;
    if (bRemoveWhenVacant) return false;
    const auto* Buyer=Cast<APlayerController>(GetOwner());
    if (!Buyer || Buyer==Runner.GetController()) return true;
    const auto* OwnerState=Buyer->GetPlayerState<AShadyportPlayerState>();
    return OwnerState && OwnerState->Squad && OwnerState->Squad==Runner.SquadId();
}

void AShadyportCar::TakeWheel(AShadyportCharacter* NewDriver)
{
    if (NewDriver && !AllowsOccupant(*NewDriver)) return;
    BikePitchInput=0;
    AcceptedRoad=0;
    LastRoadReply=-1;
    Driver=NewDriver;
    Gas=0;
    DriveReadyAt=GetWorld()->TimeSeconds+IgnitionSeconds(*this);
}

void AShadyportCar::ReleaseDriver(bool bVoluntary)
{
    RoadState={};
    bBurnout=false;
    const bool bStopping=Gas*Speed<0;
    Driver=nullptr;
    Gas=Turn=0;
    Brake=true;
    DriveMotion={};
    bSlidingExit=bVoluntary && !bStopping && FMath::Abs(Slip)>12.f && Speed>0;
    bCoasting=bVoluntary && !bStopping && Speed!=0 && !bSlidingExit;
    ForceNetUpdate();
}
void AShadyportCar::ResetMotion()
{
    PreviousLocation=GetActorLocation();
    PreviousYaw=GetActorRotation().Yaw;
    PreviousAngle=OpenAngle;
}
void AShadyportCar::ClearContact()
{
    ContactVelocity=ImpactDirection=Lent=FVector::ZeroVector;
    ImpactAge=1.f;
    ImpactStrength=ImpactCooldown=0.f;
}

bool AShadyportCar::IsAudioTyre(const UPrimitiveComponent* Part) const
{
    // A bare rim rings like the rest of the bodywork.
    const int32 Wheel=TyreIndex(Part);
    return Wheel!=INDEX_NONE && TyreState(Wheel)==ShadyportTyres::State::Sound;
}

bool AShadyportCar::IsAudioPanel(const UPrimitiveComponent* Part) const
{
    if (!Part || IsAudioTyre(Part)) return false;
    // The GT has a separate lens mesh.
    for (const auto& Panel:FleetParts) if (Part==Panel.Get()) return true;
    return false;
}

void AShadyportCar::WallImpact_Implementation(FVector_NetQuantize Point,FVector_NetQuantizeNormal Normal,
                                        uint8 Surface,uint8 Strength)
{
    if (GetNetMode()==NM_DedicatedServer) return;
    ImpactAge=0.f;
    ImpactStrength=Strength/255.f;
    ImpactDirection=Normal;
    ShadyportContact::ShowCar(GetWorld(),Point,Normal,Surface,ImpactStrength);
    const bool Glazed=Surface==ShadyportContact::Glass;
    FShadyportArc::Emit(*this,Glazed ? EShadyportCue::Glass : EShadyportCue::Crash,Point,4500.f);
    if (!CrashSound || !ShadyportSfx::CanPlay(GetWorld())) return;
    const float Gain=(.16f+.36f*ImpactStrength)*(Glazed ? .6f : 1.f);
    if (const auto* Player=GetWorld()->GetFirstPlayerController())
    {
        const float Distance=FVector::Dist(Player->PlayerCameraManager
            ? Player->PlayerCameraManager->GetCameraLocation() : GetActorLocation(),Point);
        if (Distance>=4500.f) return;
        // Full level for the people in the car, gone at the same distance as the crash.
        if (Glazed)
            if (auto* Shards=ShadyportSfx::Load(TEXT("GT_Glass")))
                UGameplayStatics::PlaySoundAtLocation(this,Shards,Point,
                    (.27f+.48f*ImpactStrength)*FMath::Min(1.f,(4500.f-Distance)/3500.f),1.f,0.f,ShadyportSfx::Direction());
        UGameplayStatics::PlaySoundAtLocation(this,CrashSound,Point,Gain*(1.f-Distance/4500.f),1.f,0.f,ShadyportSfx::Direction());
    }
}

FVector AShadyportCar::SweepDrive(const FVector& From,const FVector& To,FRotator& Facing,
                             const FVector& DriveDirection,float Step)
{
    auto* World=GetWorld();
    FCollisionQueryParams Query(SCENE_QUERY_STAT(DriveContact),false,this);
    const auto Shapes=CollisionShapes(FleetVariant);
    int32 ContactShape=0;
    const FVector Velocity=DriveDirection*Speed+ContactVelocity;
    auto SweepShapes=[&](FHitResult& Hit,const FVector& Start,const FVector& End)
    {
        const FQuat Rotation=Facing.Quaternion();
        bool Blocked=false;
        for (int32 I=0;I<Shapes.Num();++I)
        {
            const auto& Shape=Shapes[I];
            const FVector Offset=Rotation.RotateVector(Shape.Centre);
            // The first and last bike sections enclose the tyres. Their
            // centres follow pitch, but the circular tread has no pitching
            // corner that can strike the ground ahead of the actual wheel.
            const bool Tyre=IsMotorcycle() && (bAirborne || bBikeLanding) && (I==0 || I==Shapes.Num()-1);
            const FQuat SweepRotation=Tyre ? FRotator(0.,Facing.Yaw,Facing.Roll).Quaternion() : Rotation;
            FHitResult PartHit;
            // The deck is supported by wheel and body probes. Only the
            // outside wall can oppose entry from below. Retry without the
            // deck on top contacts so a second obstacle is still detected.
            const auto CastBox=[&](const FCollisionQueryParams& Params)
            {
                return World->SweepSingleByChannel(PartHit,Start+Offset,End+Offset,SweepRotation,
                    ECC_WorldDynamic,FCollisionShape::MakeBox(Shape.Extent),Params);
            };
            if (!CastBox(Query)) continue;
            static const FName RampSide(TEXT("RampSide"));
            if (PartHit.GetComponent() && PartHit.GetComponent()->ComponentHasTag(RampSide))
            {
                FCollisionQueryParams Across=Query;
                do
                {
                    const auto* Wall=PartHit.GetComponent();
                    const FVector AcrossAxis=Wall->GetRightVector();
                    const double Side=(Start-Wall->GetComponentLocation()).Dot(AcrossAxis);
                    // A rotating chassis already straddling the crest has
                    // its load resolved by the rollover contact solver.
                    if (!(bTumbling && PartHit.bStartPenetrating) &&
                        FMath::Abs(PartHit.Normal.Dot(AcrossAxis))>.8 &&
                        Side*PartHit.Normal.Dot(AcrossAxis)>0. && Side*(End-Start).Dot(AcrossAxis)<0.) break;
                    Across.AddIgnoredComponent(Wall);
                    if (!CastBox(Across)) break;
                } while (PartHit.GetComponent() && PartHit.GetComponent()->ComponentHasTag(RampSide));
                if (!PartHit.bBlockingHit) continue;
            }
            if (Blocked && (PartHit.Time>Hit.Time ||
                (PartHit.Time==Hit.Time && PartHit.PenetrationDepth<=Hit.PenetrationDepth)))
                continue;
            // Return the chassis pivot. The impact point stays on the surfaces.
            PartHit.Location-=Offset;
            Hit=PartHit;
            ContactShape=I;
            Blocked=true;
        }
        return Blocked;
    };
    // People on foot never hold a car: RunOver knocks them down or shoves them out of its way.
    // Riders, knocked and flattened bodies are ignored.
    auto Sweep=[&](FHitResult& Hit,const FVector& Start,const FVector& End)
    {
        for (int32 Passed=0;SweepShapes(Hit,Start,End);++Passed)
        {
            auto* Runner=Cast<AShadyportCharacter>(Hit.GetActor());
            if (!Runner || Passed>=32) return true;
            if (Runner->OnFootNow() && !JustLeft(*Runner,*this))
            {
                const FVector Motion=(End-Start)*(Hit.bStartPenetrating ? 1. : 1.-Hit.Time);
                RunOver(*Runner,Hit,Velocity,Motion,ContactShape,Facing);
            }
            Query.AddIgnoredActor(Runner);
        }
        return false;
    };
    ContactVelocity*=FMath::Exp((!PairCooldowns.IsEmpty() ? -3.2f : -11.f)*Step);
    if (ContactVelocity.SizeSquared()<1.) ContactVelocity=FVector::ZeroVector;
    FHitResult Hit;
    if (!Sweep(Hit,From,To))
    {
        // At rest a substep can be shorter than the half-centimetre skin.
        // Confirm the support is still there before suppressing drive into it.
        // Reverse and tangential motion remain free even when the obstacle moves.
        const FVector Delta=To-From;
        if (Velocity.SizeSquared()<FMath::Square(170.) && !Delta.IsNearlyZero() &&
            Sweep(Hit,From,To+Delta.GetSafeNormal2D()*.55) && !Hit.bStartPenetrating &&
            Hit.Normal.Dot(Delta.GetSafeNormal2D())<-.98 && !Cast<AShadyportCar>(Hit.GetActor()))
        {
            Speed=Slip=Rack=0;
            ContactVelocity=FVector::ZeroVector;
            return From;
        }
        return To;
    }
    // A yaw change can overlap a corner before any translation. Retry with the last
    // clear orientation so turning beside a kerb still allows reversing away.
    if (Hit.bStartPenetrating && !FMath::IsNearlyEqual(Facing.Yaw,GetActorRotation().Yaw))
    {
        Slip=FRotator::NormalizeAxis(Facing.Yaw+Slip-GetActorRotation().Yaw);
        Facing.Yaw=GetActorRotation().Yaw;
        if (!Sweep(Hit,From,To)) return To;
    }
    // The rear overhang can still be on the lip after the centre probe
    // has dropped. Keep the vertical contact and recheck the full drive
    // at that height so a wall beyond the lip still blocks the chassis.
    const auto RoadContact=[](const FHitResult& H)
    {
        return H.GetComponent() && !Cast<APawn>(H.GetActor()) && !Cast<AShadyportCar>(H.GetActor()) &&
            (H.GetComponent()->GetCollisionObjectType()==ECC_WorldStatic ||
             H.GetComponent()->Mobility==EComponentMobility::Static ||
             H.GetComponent()->IsA<UInstancedStaticMeshComponent>());
    };
    // The nose can touch a kerb before the hub is over it. Verify the
    // actual top and overhead clearance regardless of the mesh name.
    if (IsMotorcycle() && !bAirborne && RoadContact(Hit) && Hit.ImpactPoint.Z<From.Z)
    {
        const auto* Surface=Hit.GetComponent();
        const FVector Inside=Hit.ImpactPoint-Hit.ImpactNormal.GetSafeNormal2D()*3.;
        const FVector FloorPoint(Inside.X,Inside.Y,From.Z-73.);
        FHitResult Top;
        // On the way down the trailing corner already hit the top. A
        // second ray exactly on the outer edge can miss by a fraction.
        const bool Leaving=Hit.Normal.Z>.98 && To.Z<=From.Z &&
            Hit.ImpactPoint.Z<=FloorPoint.Z+13. && Hit.ImpactPoint.Z>=FloorPoint.Z-2.;
        if (Leaving || (World->LineTraceSingleByChannel(Top,FloorPoint+FVector(0,0,15.),FloorPoint-FVector(0,0,2.),
            ECC_WorldStatic,Query) && !Top.bStartPenetrating && Top.GetComponent()==Surface &&
            Top.ImpactNormal.Z>.98 && Top.ImpactPoint.Z<=FloorPoint.Z+13.))
        {
            const int32 Saved=ContactShape;
            for (double Lift : {1.,2.,4.,7.,13.})
            {
                const FVector Offset(0,0,Lift);
                FHitResult Above,Across;
                if (SweepShapes(Above,From,From+Offset) &&
                    !(Above.GetComponent()==Surface && Above.Time==0.f && Above.Normal.Z>.95)) break;
                if (!SweepShapes(Across,From+Offset,To+Offset)) return To+Offset;
            }
            ContactShape=Saved;
        }
    }
    // At a change of grade the overhang can reach the next road slab
    // before the axle. Resolve only shallow upward contacts, preserving
    // the whole horizontal sweep against walls and other road users.
    FTransform Deck;
    const bool OnDeck=BayDeck(Hit,&Deck);
    if (OnDeck)
    {
        const FVector Up=Deck.GetRotation().GetUpVector();
        const FVector Top=Deck.TransformPosition(FVector(0,0,50));
        // A span's plane ends at the joint. Extrapolating it under the whole
        // chassis overestimates clearance at a crest. Sweep the actual boxes
        // and use the smallest available displacement within wheel travel.
        const bool AboveRoad=From.Z>Hit.ImpactPoint.Z || Up.Dot(From-Top)>15.;
        if (Up.Z>.82 && AboveRoad && Up.Dot(Hit.ImpactPoint-Top)>-35.)
        {
            const int32 Saved=ContactShape;
            for (double Lift : {1.,3.,6.,10.,16.,24.})
            {
                const FVector Offset(0,0,Lift);
                FHitResult Above,Across;
                if (SweepShapes(Above,From,From+Offset) && !(Above.Normal.Z>.82 && RoadContact(Above))) break;
                if (!SweepShapes(Across,From+Offset,To+Offset))
                {
                    if (bAirborne) VerticalSpeed=0;
                    return To+Offset;
                }
                if (Across.Normal.Z<.82 && !BayDeck(Across)) break;
            }
            ContactShape=Saved;
        }
    }
    if (!bAirborne && RoadContact(Hit) && Hit.Normal.Z>.85 &&
        (Hit.Normal.Z<.99999 || (To.Z>From.Z && Hit.bStartPenetrating)) && Hit.ImpactPoint.Z<From.Z)
    {
        const double Lift=FMath::Max(0.,double(Hit.PenetrationDepth)-FMath::Min(0.,Hit.Normal.Dot(To-From)))/Hit.Normal.Z+.75;
        if (Lift<=16.)
        {
            const FVector Offset(0,0,Lift);
            FHitResult Above;
            const int32 Saved=ContactShape;
            const bool Blocked=SweepShapes(Above,From,From+Offset);
            ContactShape=Saved;
            if ((!Blocked || (Above.Normal.Z>.85 && RoadContact(Above))) &&
                !Sweep(Hit,From+Offset,To+Offset))
                return To+Offset;
        }
    }
    if ((!IsMotorcycle() || bAirborne) && To.Z<=From.Z &&
        (Hit.bStartPenetrating || Hit.Normal.Z>.9) && RoadContact(Hit))
    {
        FVector Supported=To;
        Supported.Z=From.Z;
        Facing.Pitch=GetActorRotation().Pitch;
        Facing.Roll=GetActorRotation().Roll;
        if (!Sweep(Hit,From,Supported))
        {
            if (bAirborne && To.Z<Supported.Z)
            {
                FHitResult Below;
                const int32 DriveShape=ContactShape;
                if (!SweepShapes(Below,Supported,To)) return To;
                ContactShape=DriveShape;
                if (!Below.bStartPenetrating && Below.Normal.Z>.9 && RoadContact(Below))
                    Supported.Z=FMath::Clamp(Below.Location.Z+.5,To.Z,From.Z);
            }
            VerticalSpeed=0;
            return Supported;
        }
    }
    // At a convex seam Chaos can still report a top contact at time zero
    // while moving away from it. Check clearance above and ahead before
    // consuming the remaining horizontal movement, never skip a component.
    if (bAirborne && To.Z<=From.Z && Hit.Normal.Z>.95 && RoadContact(Hit) &&
        Hit.Normal.Dot((To-From).GetSafeNormal2D())>=0.)
    {
        Facing.Pitch=GetActorRotation().Pitch;
        Facing.Roll=GetActorRotation().Roll;
        const FVector Lifted=From+FVector(0,0,1.);
        const FVector Across(To.X,To.Y,Lifted.Z);
        FHitResult Ceiling;
        const int32 SavedShape=ContactShape;
        const bool Obstructed=SweepShapes(Ceiling,From,Lifted);
        ContactShape=SavedShape;
        if ((!Obstructed || (Ceiling.Normal.Z>.95 && RoadContact(Ceiling))) &&
            !Sweep(Hit,Lifted,Across))
        {
            VerticalSpeed=0;
            return Across;
        }
    }
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("NorthTrace")))
        UE_LOG(LogTemp,Display,TEXT("NCONTACT from=%s to=%s air=%d road=%d %s %s idx=%d point=%s normal=%s depth=%.2f"),*From.ToString(),*To.ToString(),bAirborne,RoadContact(Hit),*GetNameSafe(Hit.GetActor()),*GetNameSafe(Hit.GetComponent()),Hit.Item,*Hit.ImpactPoint.ToString(),*Hit.Normal.ToString(),Hit.PenetrationDepth);
#endif
    const FVector Normal=Hit.Normal.GetSafeNormal2D();
    // Rotation or another vehicle can leave multiple hull sections inside an obstacle.
    // Separate locally before driving. Never apply impact damage again for an overlap.
    if (Hit.bStartPenetrating && !IsMotorcycle() && !bTumbling)
    {
        FHitResult Contact=Hit;
        FVector Out=From;
        FVector Along=Velocity;
        double Remaining=40.; // cm, shared by all corrections in this step
        for (int Pass=0;Pass<4;++Pass)
        {
            if (Cast<APawn>(Contact.GetActor()) || FMath::Abs(Contact.Normal.Z)>=.5) break;
            const FVector Axis=Contact.Normal.GetSafeNormal2D();
            const double Horizontal=Contact.Normal.Dot(Axis);
            if (Horizontal<.8) break;
            const double Distance=Contact.PenetrationDepth/Horizontal+.5;
            if (Distance>Remaining) break;
            Out+=Axis*Distance;
            Remaining-=Distance;
            Along-=Axis*FMath::Min(0.,Along.Dot(Axis));

            // Check every box, including the opposite bumper when pinned between cars.
            FHitResult Next;
            if (SweepShapes(Next,Out,Out+Axis*.01) && Next.bStartPenetrating)
            {
                Contact=Next;
                continue;
            }
            const FVector End=Out+Along*Step;
            FHitResult Block;
            const bool Blocked=!Along.IsNearlyZero() && Sweep(Block,Out,End);
            if (Blocked && Block.bStartPenetrating) break;
            Speed=Along.Dot(DriveDirection);
            ContactVelocity=Along-DriveDirection*Speed;
            return Blocked ? Block.Location : End;
        }
    }
    if (Normal.IsNearlyZero() || Hit.bStartPenetrating)
    {
        Speed=Rack=Slip=0;
        ContactVelocity=FVector::ZeroVector;
        return From;
    }
    if (auto* Other=Cast<AShadyportCar>(Hit.GetActor()))
        return ResolvePair(*Other,Hit,Shapes[ContactShape],Facing,Velocity,Normal);
    const float AlongNormal=FVector::DotProduct(Velocity,Normal);
    uint8 Finish=ShadyportContact::Surface(Hit);
    const bool Pane=Finish==ShadyportContact::Glass;
    const auto Contact=Pane ? ShadyportDriving::AgainstPane(AlongNormal) : ShadyportDriving::AgainstWall(AlongNormal);
    const FVector Tangent=(Velocity-Normal*AlongNormal)*Contact.Grip;
    const FVector Safe=Hit.Location+Normal*.5;
    const bool bHardHit=Contact.Closing>=170.f && (ImpactCooldown<=0.f || ImpactDirection.Dot(Normal)<.7);
    if (bHardHit)
    {
#if !UE_BUILD_SHIPPING
        if (this==ShadyportPoleTest::Front && !ShadyportPoleTest::Post &&
            Hit.GetComponent() && Hit.GetComponent()->ComponentHasTag(TEXT("ChasePost")))
            ShadyportPoleTest::Post=++ShadyportPoleTest::Sequence;
#endif
        ImpactCooldown=.26f;
        ImpactDirection=Normal;
        const float Strength=FMath::Clamp(Contact.Closing/2950.f,0.f,1.f);
        FHitResult Visual=Hit;
        Visual.TraceStart=Hit.ImpactPoint+Normal*145.;
        if (!Pane) ShadyportContact::Dress(World,Visual,Finish);
        WallImpact(Visual.ImpactPoint,Visual.ImpactNormal,Finish,uint8(FMath::RoundToInt(Strength*255.f)));
        // An oblique corner can rotate the chassis against a wall as well.
        const FVector Arm=Hit.ImpactPoint-Hit.Location;
        const FVector Force=Tangent+Normal*Contact.Rebound-Velocity;
        const FVector Side=Facing.UnrotateVector(-Normal);
        const bool Flush=FMath::Max(FMath::Abs(Side.X),FMath::Abs(Side.Y))>.9998;
        const FVector Lever=Flush ? Normal*Arm.Dot(Normal) : Arm;
        if (bTumbling && !Flush)
        {
            // Share the wall impulse between translation and rotation about
            // the mass centre. The drive model's yaw kick is not used in flight.
            const FQuat Q=Facing.Quaternion();
            const FVector Offset=Arm-Q.RotateVector(TumbleCentre);
            const FVector Axis=Offset^Normal;
            const FVector Local=Q.UnrotateVector(Axis);
            const double InverseMass=1.+Local.Dot(Local/TumbleInertia);
            const double Closing=-AlongNormal-Local.Dot(Q.UnrotateVector(TumbleMomentum)/TumbleInertia);
            const double J=FMath::Max(0.,Closing+Contact.Rebound)/InverseMass;
            TumbleMomentum+=Axis*J;
            const FVector After=Tangent+Normal*(AlongNormal+J);
            Speed=After.Dot(DriveDirection);
            ContactVelocity=After-DriveDirection*Speed;
            RecordCollision(-Normal,Offset,After-Velocity,Contact.Closing,false,Pane);
            return Safe;
        }
        if (!Flush)
        {
            const auto Model=CollisionBody();
            const float ContactSpin=ShadyportDriving::SpinDegrees(FVector::CrossProduct(Lever,Force).Z*Model.Mass,Model);
            YawKick=FMath::Clamp(YawKick+ContactSpin*.27f,-165.f,165.f);
        }
        RecordCollision(-Normal,Lever,Force,Contact.Closing,false,Pane);
    }
    Speed=Tangent.Dot(DriveDirection);
    if (FMath::Abs(Speed)<1.f) Speed=0.f;
    ContactVelocity=Tangent-DriveDirection*Speed+(bHardHit ? Normal*Contact.Rebound : FVector::ZeroVector);
    if (bHardHit) { RoadState.Rolling=false; Rack*=.55f; DriveMotion.Spin*=.4f; }
    if (!Speed) Slip=Rack=0.f;

    // Finish the remaining time sliding along the obstacle. Sweep again so a
    // corner can stop the slide without allowing the hull to cross a second wall.
    const FVector End=Safe+Tangent*Step*(1.f-Hit.Time);
    FHitResult Corner;
    if (!Tangent.IsNearlyZero() && Sweep(Corner,Safe,End))
        return Corner.bStartPenetrating ? Safe : Corner.Location;
    return End;
}

// Height, pitch and roll of a car come from its four springs, its shell and gravity. The tyre model
// has already moved it over the ground. Roads keeps the hub index: X is height, Y its vertical speed.
void AShadyportCar::AdvanceBody(float Step,const FVector& From,FVector& To,FRotator& Face,const FHitResult& Ground,
    const FVector& Motion,TArrayView<FVector2D> Roads)
{
    const UWorld& World=*GetWorld();
    const int32 Count=FMath::Min(Roads.Num(),6);
    const auto Spec=ShadyportBody::Car(FleetVariant);
    const auto Shapes=CollisionShapes(FleetVariant);
    const FRotator Heading(0,Face.Yaw,0);
    const FQuat Now=GetActorQuat();
    // Spawn, teleport and the end of a rollover have no springs yet. Start on the road plane.
    const bool Seed=WheelTravel.Num()!=Count && !bAirborne;
    const bool Loose=bAirborne || !bFullSupport || WheelTravel.Num()!=Count;
    if (WheelTravel.Num()!=Count) WheelTravel.Init(bAirborne ? -Spec.Down : 0.f,Count);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CarBody),false,this);
    FVector Base=Ground.ImpactNormal;
    FTransform Span;
    if (Base.Z<.82 && BayDeck(Ground,&Span)) Base=Span.GetRotation().GetUpVector();
    if (Base.Z<.5) Base=FVector::UpVector;
    double Belly=BIG_NUMBER;
    for (const auto& Shape:Shapes) Belly=FMath::Min(Belly,Shape.Centre.Z-Shape.Extent.Z+73.);
    const double Moved=FVector::Dist2D(From,To);
    // How far a wheel or a panel can sink into the road during this step.
    const double Sink=(FMath::Max(0.,-VerticalSpeed)+250.*(FMath::Abs(PitchRate)+FMath::Abs(RollRate)))*Step;

    ShadyportBody::Wheel Wheels[6];
    bool DifferentPlanes=false;
    double Side[2]={}, Track[2]={}, Axle[2]={}, Reach[2]={};
    int32 Sides[2]={}, Axles[2]={}, Found=0;
    for (int32 I=0;I<Count;++I)
    {
        const FVector Hub=WheelHub(I);
        auto& Wheel=Wheels[I];
        Wheel.X=Hub.X;
        Wheel.Y=Hub.Y;
        const FVector Offset=Heading.RotateVector(FVector(Hub.X,Hub.Y,0));
        const FVector Probe=Ground.ImpactPoint+Offset;
        const double Foot=From.Z+Now.RotateVector(FVector(Hub.X,Hub.Y,-73.)).Z;
        const double Tyre=Seed ? Ground.ImpactPoint.Z : Foot+WheelTravel[I];
        // Whatever the shell clears, the wheel climbs. Anything taller is for the shell to hit.
        const double Climb=FMath::Max(13.,Belly+3.)+Sink;
        const double Top=(Seed ? Ground.ImpactPoint.Z+(BayDeck(Ground) ? 275. : 65.) : Tyre+Climb+Moved*.7);
        FHitResult Road;
        const bool Hit=World.LineTraceSingleByChannel(Road,FVector(Probe.X,Probe.Y,Top),
            FVector(Probe.X,Probe.Y,Top-500.),ECC_WorldStatic,Query);
        const double Rise=Hit ? Road.ImpactPoint.Z-Tyre : 0.;
        const bool Steep=Hit && Road.ImpactNormal.Z<.9 && (Road.ImpactNormal.Z<.82 || !BayDeck(Road));
        const bool Someone=Hit && (Cast<APawn>(Road.GetActor()) || Cast<AShadyportCar>(Road.GetActor()));
        FVector Normal=Base;
        double Level=Ground.ImpactPoint.Z-(Base.X*Offset.X+Base.Y*Offset.Y)/Base.Z;
        if (!Hit || (Steep && Rise<=0. && !Road.bStartPenetrating)) continue;
        // Inside a wall, over a person or against a steep face the wheel stays on the floor beside it.
        if (Road.bStartPenetrating || Someone || Steep) Level=FMath::Min(Level,Tyre);
        else { Normal=Road.ImpactNormal; Level=Road.ImpactPoint.Z; }
        // A round tyre rolls up a step instead of jumping onto it.
        if (!Seed) Level=FMath::Min(Level,Tyre+2.+Sink+Moved);
        Wheel.Road=true;
        Wheel.Level=Level;
        Wheel.Rise=-Normal.Dot(Motion)/Normal.Z;
        const FVector Local=Heading.UnrotateVector(Normal);
        Wheel.SlopeX=-Local.X/Local.Z;
        Wheel.SlopeY=-Local.Y/Local.Z;
        Roads[I]=FVector2D(Level,Wheel.Rise);
        DifferentPlanes|=FMath::Abs(Base.Dot(FVector(Offset.X,Offset.Y,Level-Ground.ImpactPoint.Z)))>4.;
        const int32 S=Hub.Y>0, A=Hub.X>0;
        Side[S]+=Level; Track[S]+=Hub.Y; ++Sides[S];
        Axle[A]+=Level; Reach[A]+=Hub.X; ++Axles[A];
        ++Found;
    }
    const auto Grade=[](const double (&Level)[2],const double (&At)[2],const int32 (&Num)[2])
    {
        return Num[0] && Num[1] ? (Level[1]/Num[1]-Level[0]/Num[0])/(At[1]/Num[1]-At[0]/Num[0]) : 0.;
    };
    const double Across=Grade(Side,Track,Sides);
    bSplitSupport=!bAirborne && DifferentPlanes && (FMath::Abs(Across)>.12 || !Sides[0]!=!Sides[1]);

    ShadyportBody::State S;
    S.Z=From.Z;
    S.Pitch=FMath::DegreesToRadians(FRotator::NormalizeAxis(GetActorRotation().Pitch));
    S.Roll=FMath::DegreesToRadians(FRotator::NormalizeAxis(GetActorRotation().Roll));
    S.Fall=VerticalSpeed;
    S.PitchRate=PitchRate;
    S.RollRate=RollRate;
    if (Seed)
    {
        const double Along=Found>=3 ? Grade(Axle,Reach,Axles) : 0.;
        const double Lateral=Found>=3 ? FMath::Clamp(Across,-.55,.55) : 0.;
        S.Pitch=FMath::Atan(Along);
        S.Roll=-FMath::Atan2(Lateral,FMath::Sqrt(1.+Along*Along));
        S.Z=Ground.ImpactPoint.Z+73.*FMath::Sqrt(1.+Along*Along+Lateral*Lateral);
        S.Fall=-Base.Dot(Motion)/Base.Z;
        S.PitchRate=S.RollRate=0;
    }

    // The middle of the floor and, whenever a wheel hangs, the lowest corner of each quarter.
    ShadyportBody::Skid Skids[5];
    int32 Points=1;
    Skids[0]={0.,0.,Belly-73.,Ground.ImpactPoint.Z+2.,-Base.Dot(Motion)/Base.Z};
    if (Loose)
    {
        const FQuat Pose=FRotator(FMath::RadiansToDegrees(S.Pitch),Face.Yaw,FMath::RadiansToDegrees(S.Roll)).Quaternion();
        for (double X : {-1.,1.})
        for (double Y : {-1.,1.})
        {
            FVector Corner=FVector::ZeroVector;
            double Low=BIG_NUMBER;
            for (const auto& Shape:Shapes)
            {
                const FVector P=Shape.Centre+FVector(X*Shape.Extent.X,Y*Shape.Extent.Y,-Shape.Extent.Z);
                const double Height=Pose.RotateVector(P).Z;
                if (P.X*X>0. && Height<Low) { Low=Height; Corner=P; }
            }
            if (Low==BIG_NUMBER) continue;
            const FVector At=FVector(To.X,To.Y,S.Z)+Pose.RotateVector(Corner);
            FHitResult Floor;
            // A wall beside the panel is above this start and stays with the hull sweep.
            if (!World.LineTraceSingleByChannel(Floor,At+FVector(0,0,8.+Sink+Moved*.6),At-FVector(0,0,300.),ECC_WorldStatic,Query) ||
                Floor.bStartPenetrating || Floor.ImpactNormal.Z<.82 ||
                Cast<APawn>(Floor.GetActor()) || Cast<AShadyportCar>(Floor.GetActor())) continue;
            Skids[Points++]={Corner.X,Corner.Y,Corner.Z,Floor.ImpactPoint.Z+2.,-Floor.ImpactNormal.Dot(Motion)/Floor.ImpactNormal.Z};
        }
    }

    const bool Tyres=Driver && !bAirborne && RoadState.Rolling;
    const double Ahead=Tyres ? RoadState.Ax*100. : 0., Sideways=Tyres ? RoadState.Ay*100. : 0.;
    const bool Still=ShadyportBody::Advance(S,Spec,Wheels,Count,Skids,Points,Ahead,Sideways,Speed,Step);

    int32 Down=0, Rears=0;
    bool Resting=false;
    for (int32 I=0;I<Points;++I) Resting|=Skids[I].Hit;
    for (int32 I=0;I<Count;++I)
    {
        const auto& Wheel=Wheels[I];
        WheelTravel[I]=float(Wheel.Travel);
        Down+=Wheel.Down;
        const int32 Right=Wheel.Y>0;
        const int32 Corner=Wheel.X>0 ? Right : 2+Right+(Rears++>=2 ? 2 : 0);
        RoadState.Load[Corner]=Wheel.Down ? float(FMath::Clamp(Wheel.Load,.15,1.8)) : 0.f;
    }
    bFullSupport=Down==Count;
    bSpringsMoving=!Still;
    // On its belly the car is not flying, and the shell scrapes in place of the tyres that hang.
    bAirborne=!Down && !Resting;
    if (Resting && Down<Count) Speed=FMath::FInterpConstantTo(Speed,0.f,Step,600.f*(Count-Down)/Count);
    SuspensionTravel=0;
    SuspensionTilt=FVector2D::ZeroVector;
    VerticalSpeed=S.Fall;
    PitchRate=float(S.PitchRate);
    RollRate=S.RollRate;
    Face.Pitch=FMath::RadiansToDegrees(S.Pitch);
    Face.Roll=FMath::RadiansToDegrees(S.Roll);
    To.Z=S.Z;
}

// The hull sweep only decides the way ahead. Height and tilt belong to the springs, so a wall
// or a rough floor under the shell can never leave a car hanging.
void AShadyportCar::SettleBody(FVector& To,const FRotator& Swept,FRotator& Face,double Height,float Step)
{
    Face.Yaw=Swept.Yaw;
    const double Gap=To.Z-Height;
    if (FMath::Abs(Gap)<.01 && Swept.Equals(Face,.01)) { HullHold=0; return; }
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CarSettle),false,this);
    const FQuat Pose=Face.Quaternion();
    bool Free=true;
    for (const auto& Shape:CollisionShapes(FleetVariant))
    {
        const FVector Offset=Pose.RotateVector(Shape.Centre);
        FHitResult Hit;
        if (GetWorld()->SweepSingleByChannel(Hit,FVector(To.X,To.Y,FMath::Max(To.Z,Height)+1.)+Offset,FVector(To.X,To.Y,Height)+Offset,
            Pose,ECC_WorldDynamic,FCollisionShape::MakeBox(Shape.Extent-FVector(1.)),Query) && !Cast<APawn>(Hit.GetActor()) &&
            !(Hit.GetComponent() && Hit.GetComponent()->ComponentHasTag(TEXT("RampSide"))))
        {
            Free=false;
            break;
        }
    }
    if (Free) { To.Z=Height; HullHold=0; return; }
    Face=Swept;
    if (Gap>0.) VerticalSpeed=FMath::Max(0.,VerticalSpeed);
    PitchRate=0;
    RollRate=0;
    // Something under the shell that no probe saw. Put the wheels on the road plane, as on a spawn.
    HullHold=bFullSupport ? 0.f : HullHold+Step;
    if (HullHold>.12f)
    {
        HullHold=0;
        bAirborne=false;
        bSpringsMoving=true;
        WheelTravel.Reset();
    }
}

float AShadyportCar::WheelieAlpha() const
{
    return IsMotorcycle() ? ShadyportBike::LiftWeight(HasAuthority() ? WheeliePhase : WheelieDisplay) : 0.f;
}

void AShadyportCar::Tick(float Dt)
{
    Super::Tick(Dt);
    ImpactCooldown=FMath::Max(0.f,ImpactCooldown-Dt);
    if (!PairCooldowns.IsEmpty())
        for (auto It=PairCooldowns.CreateIterator();It;++It)
            if (!It.Key().IsValid() || (It.Value()-=Dt)<=0.f) It.RemoveCurrent();
    for (auto It=Struck.CreateIterator();It;++It)
        if (!It.Key().IsValid() || (It.Value()-=Dt)<=0.f) It.RemoveCurrent();
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    if (HasAuthority() && bRemoveWhenVacant && !HasRemainingRiders() && (!GS || GS->Cargo!=this) && Seats()==0)
    {
        Destroy();
        return;
    }
    if (HasAuthority())
    {
        if (!Running() && RecoverAt>0 && GetWorld()->TimeSeconds>=RecoverAt)
        {
            FCollisionQueryParams Q(SCENE_QUERY_STAT(GarageReturn),false,this);
            if (!IsParkingBlocked(*GetWorld(),FleetVariant,Home(),Q)) Park();
            else RecoverAt=GetWorld()->TimeSeconds+1.;
        }
        ResetMotion();
        if (!IsValid(Driver) || Driver->Ride!=this)
        {
            // An empty wheel stays empty: passengers only take it through the seat picker.
            if (auto* OccupantDriver=Occupant(0)) TakeWheel(OccupantDriver);
            else Driver=nullptr;
        }
        if (Driver)
        {
            LastDriver=Driver;
            LastDriverAt=GetWorld()->TimeSeconds;
        }
        const bool bActiveSession=GS && GS->Elapsed()>=0;
        bSlidingExit=bSlidingExit && !Driver && Speed>0 && bActiveSession;
        bCoasting=bCoasting && !Driver && Speed!=0 && bActiveSession;
        if (!Driver || GetWorld()->TimeSeconds-InputTime>.42 || !bActiveSession)
        { Gas=Turn=BikePitchInput=0; Brake=!bCoasting; }
#if !UE_BUILD_SHIPPING
        if (!Running() || Driver || !GS || GS->Elapsed()<0 || GetActorLocation().X>4500 || FMath::Abs(GetActorLocation().Y-44175)>3000) TrialSpeed=0;
        if (TrialSpeed>0) { Gas=TrialSpeed/DriveTune().ForwardSpeed; Brake=false; }
#endif
        if (!Running()) { Gas=Turn=BikePitchInput=0; Brake=true; }
        bRearLocked=ShadyportDriving::RearWheelsLocked(Driver!=nullptr,Brake,Gas,bSlidingExit,Speed);
        const auto Flats=TyreFlats();
        float Left=FMath::Min(Dt,.15f);
        if (IsMotorcycle())
        {
            const bool Lift=Driver && Gas>=0.f && !Brake && BikePitchInput>0 &&
                !bAirborne && !bTumbling && !bOnRoof && !Flats.Rear() && !Flats.Front();
            // Keep the approved propulsion and steering response independent of pitch.
            const float PreviousDrive=WheelieDrive;
            WheelieDrive=ShadyportBike::LiftStep(PreviousDrive,Left,Speed,Lift);
            const bool Raising=WheelieDrive>0.f && WheelieDrive>=PreviousDrive;
            WheeliePhase=ShadyportBike::LiftTravel(WheeliePhase,WheelieRate,Left,Raising);
            if (bAirborne || bTumbling || bOnRoof) WheeliePeak=0.f;
            else if (WheeliePhase>0.f) WheeliePeak=FMath::Max(WheeliePeak,WheelieAlpha());
            else if (WheeliePeak>0.f) bSpringsMoving=true;
        }
        else WheelieDrive=WheeliePeak=WheelieRate=WheeliePhase=0.f;
        if (!LastRoadPosition.Equals(GetActorLocation(),1.))
        {
            bAirborne=false;
            ResetSuspension();
        }
        if (bOnRoof || bTumbling)
        {
            if (bOnRoof) Speed=0;
            // A fresh chord may be queued while sliding or inverted in
            // flight. The recovery torque itself needs a ground contact.
            if (!Driver || Gas<=0 || Turn==0 || Brake)
            {
                RecoveryHold=0.;
                bWaitForRelease=false;
            }
            else if (!bRecovering && !bOnRoof && GetActorUpVector().Z>=.1)
            {
                RecoveryHold=0.;
                bWaitForRelease=true;
            }
            else if (!bRecovering && !bWaitForRelease)
            {
                if (RecoveryHold*Turn<0.) RecoveryHold=0.;
                RecoveryHold+=Turn*Left;
                if (FMath::Abs(RecoveryHold)>=.05)
                {
                    bOnRoof=false;
                    bRecovering=bTumbling=true;
                    if (WheelTravel.IsEmpty()) WheelTravel.Init(-4.f,FleetVariant ? FleetHubs.Num() : 4);
                    ForceNetUpdate();
                }
            }
        }
        while (Left>1.e-6f && !bOnRoof && (Gas!=0 || Speed!=0 || YawKick!=0 || !ContactVelocity.IsZero() ||
            bAirborne || bSpringsMoving || bTumbling))
        {
            // A long overhang can hit the approach while the pivot is still
            // one step behind the new pitch. Bound ground travel per sweep.
            const float Step=FMath::Min(Left,bAirborne || IsMotorcycle() ? 1.f/120.f :
                FMath::Min(1.f/120.f,14.f/FMath::Max(1.f,FMath::Abs(Speed))));
            Left-=Step;
            if (bTumbling)
            {
                AdvanceRollover(Step);
                continue;
            }
            float Yaw=0.f;
            // In the air nothing opposes a push, and after a pit the tyres have to answer it.
            if (Driver && !IsMotorcycle() && (bAirborne || bTyresTakePush || RoadState.Pit>0)) TakePush();
            if (!bAirborne)
            {
                if (bSlidingExit) ShadyportDriving::CoastSideways(Step,Speed,Rack,Slip);
                // Only release automatic parking resistance for collision-driven motion.
                // A player holding the brake retains full control.
                else if (!Driver && Brake && !Gas && !Lent.IsZero() && bActiveSession &&
                         FMath::Abs(Speed)*.036f<ShadyportDriving::MinDriftKmh)
                {
                    Speed=ShadyportDriving::RollUnderPush(Speed,Step);
                    if (!Speed) { Rack=Slip=0; DriveMotion={}; }
                }
                else if (Driver)
                {
                    Yaw=ShadyportRoad::Advance(RoadState,Step,Gas*ShadyportDriving::Power(Integrity),
                        Turn,Brake,Speed,Rack,Slip,DriveTune(),DriveMotion,Flats,FleetVariant,
                        ShadyportBike::LiftWeight(WheelieDrive));
                    bRearLocked=Brake && !RoadState.Burnout;
                }
                else Yaw=ShadyportDriving::Advance(Step,Gas*ShadyportDriving::Power(Integrity),Turn,Brake,Speed,Rack,Slip,DriveTune(),DriveMotion,Flats);
            }
            else
            {
                // No tyre forces in flight. Retain external collision impulses.
                if (Driver)
                {
                    RoadState.Rolling=false;
                    RoadState.Pit=FMath::Max(0.f,RoadState.Pit-Step);
                    Rack=0;
                    DriveMotion.Spin*=FMath::Exp(-.5f*Step);
                    Yaw=FMath::RadiansToDegrees(DriveMotion.Spin*Step);
                    Slip=FRotator::NormalizeAxis(Slip-Yaw);
                    if (FMath::Abs(Slip)>90.f)
                    {
                        Speed=-Speed;
                        Slip=FRotator::NormalizeAxis(Slip+180.f);
                    }
                }
                else { Rack=Slip=0.f; DriveMotion={}; }
            }
            Yaw+=RotatePush(Step);
            FRotator Face=GetActorRotation()+FRotator(0,Yaw,0);
            const FVector From=GetActorLocation();
            const FVector Travel=FRotator(0,Face.Yaw+Slip,0).Vector();
            FVector To=From+(Travel*Speed+ContactVelocity)*Step;
            // The pedestrian crossing limit belongs to the old arena. Bay has roads beyond it.
            FHitResult Ground;
            FCollisionQueryParams Query(SCENE_QUERY_STAT(Drive),false,this);
            // People are never road: the car rolls on over someone lying flat.
            bool bGround=false;
            for (int32 Pass=0;Pass<4;++Pass)
            {
                const double Reach=bAirborne ? 5000. : 400.;
                bGround=GetWorld()->LineTraceSingleByChannel(Ground,To+FVector(0,0,30),To-FVector(0,0,Reach),ECC_WorldStatic,Query);
                if (!bGround || !Cast<AShadyportCharacter>(Ground.GetActor())) break;
                Query.AddIgnoredActor(Ground.GetActor());
            }
            if (!bGround || Cast<AShadyportCharacter>(Ground.GetActor())
                || Ground.ImpactPoint.Z<-1 || (Ground.ImpactPoint.Z>From.Z-(IsMotorcycle() ? 42 : 38) && (!bSplitSupport || Ground.ImpactNormal.Z>.9999)) || ((!GS || !GS->bCity) && To.X>15600))
            {
                Speed=Slip=Rack=0;
                ContactVelocity=FVector::ZeroVector;
                if (bAirborne)
                {
                    // Stop at the map boundary but finish falling in place.
                    VerticalSpeed=FMath::Min(0.,VerticalSpeed);
                    continue;
                }
                break;
            }
            To.Z=Ground.ImpactPoint.Z+73;
            TArray<FVector2D,TInlineAllocator<6>> Roads;
            if (!IsMotorcycle() && FleetHubs.Num()>=4)
            {
                Roads.Init(FVector2D(-BIG_NUMBER,0.),FleetHubs.Num());
                AdvanceBody(Step,From,To,Face,Ground,Travel*Speed+ContactVelocity,Roads);
                const double Height=To.Z;
                FRotator Swept=Face;
                To=SweepDrive(From,To,Swept,Travel,Step);
                SettleBody(To,Swept,Face,Height,Step);
                SetActorLocationAndRotation(To,Face);
                // Past the reach of the springs the free body takes over, with the speeds it had.
                if (bSplitSupport || FMath::Abs(Face.Roll)>32. || FMath::Abs(Face.Pitch)>50. ||
                    (bAirborne && (FMath::Abs(Face.Roll)>12. || FMath::Abs(RollRate)>.6))) CheckRollover(Roads);
                DecayLent(FRotator(0,Face.Yaw+Slip,0).Vector()*Speed+ContactVelocity,Step);
                continue;
            }
            const double LandingRate=bAirborne ? VerticalSpeed : 0.;
            // Two inline contacts give the pitch. Keep the centre probe as a
            // clearance constraint when the axles straddle a sharp crest.
            {
                Face.Pitch=Face.Roll=0;
                const FRotator Heading(0,Face.Yaw,0);
                const int32 HubCount=FleetHubs.Num();
                Roads.Init(FVector2D(-BIG_NUMBER,0.),HubCount);
                TArray<FVector,TInlineAllocator<6>> Samples;
                int32 Count=0;
                bool BlockedEdge=false;
                // A newly parked car has no wheel pose yet. Use the road
                // under its centre to seed the uphill probes, never a deck
                // above a car approaching from the low side of a wall.
                const bool InitialGrade=Springs.IsEmpty() && !bAirborne &&
                    Ground.ImpactNormal.Z>.82 && BayDeck(Ground);
                for (int32 I=0;I<HubCount;++I)
                {
                    FVector P=WheelHub(I);
                    P.Z=0;
                    const FVector Probe=Ground.ImpactPoint+Heading.RotateVector(P);
                    FHitResult Road;
                    // A wheel may climb a continuous slope in either gear.
                    // It cannot acquire the top of a deck through its side.
                    const double Foot=From.Z+GetActorQuat().RotateVector(FVector(P.X,P.Y,-73.)).Z;
                    const double Reach=Foot+18.+FVector::Dist2D(From,To)*.7;
                    const double Top=InitialGrade ? Ground.ImpactPoint.Z+275. :
                        bAirborne ? Ground.ImpactPoint.Z+65. : Reach;
                    // A raised deck ignores the normal drive sweep. Stop at
                    // its lip when the tyre approaches from below, in either gear.
                    if (!bAirborne && Ground.ImpactNormal.Z>.9999 && !bBikeLanding)
                    {
                        FHitResult Lip;
                        if (GetWorld()->LineTraceSingleByChannel(Lip,Probe+FVector(0,0,275.),
                            FVector(Probe.X,Probe.Y,Top),ECC_WorldStatic,Query) &&
                            Lip.ImpactNormal.Z>.9 && Lip.ImpactNormal.Z<.9999 &&
                            Lip.ImpactPoint.Z>Top && !Cast<APawn>(Lip.GetActor()) && !Cast<AShadyportCar>(Lip.GetActor()))
                        {
                            FHitResult Previous;
                            const FVector Prior=Probe+(From-To);
                            if (!GetWorld()->LineTraceSingleByChannel(Previous,Prior+FVector(0,0,275.),
                                FVector(Prior.X,Prior.Y,Top),ECC_WorldStatic,Query))
                            {
                                BlockedEdge=true;
                                break;
                            }
                        }
                    }
                    if (!GetWorld()->LineTraceSingleByChannel(Road,FVector(Probe.X,Probe.Y,Top),
                        FVector(Probe.X,Probe.Y,Top-500.),ECC_WorldStatic,Query) ||
                        Road.bStartPenetrating ||
                        (Road.ImpactNormal.Z<.9 && (Road.ImpactNormal.Z<.82 || !BayDeck(Road))) || Cast<APawn>(Road.GetActor()) ||
                        Cast<AShadyportCar>(Road.GetActor())) continue;
                    P.Z=Road.ImpactPoint.Z-Ground.ImpactPoint.Z;
                    // Reject raised horizontal obstacles, even at a kerb.
                    if (P.Z>13. && Road.ImpactNormal.Z>.9999) continue;
                    if (Ground.ImpactNormal.Z>.9999 && (P.Z<-65 ||
                        (P.Z<-12 && Road.ImpactNormal.Z>.9999))) continue;
                    Roads[I]=FVector2D(Road.ImpactPoint.Z,-Road.ImpactNormal.Dot(Travel*Speed+ContactVelocity)/Road.ImpactNormal.Z);
                    Samples.Add(P);
                    ++Count;
                }
                if (BlockedEdge)
                {
                    Speed=Slip=Rack=0;
                    ContactVelocity=FVector::ZeroVector;
                    break;
                }
                // A tyre trace can miss at the seam between two inclined
                // spans. Keep the bike on the centre plane in both directions
                // so the uphill end cannot snap down into the asphalt.
                if (Count<2 && !bAirborne &&
                    Ground.ImpactNormal.Z>.82 && Ground.ImpactNormal.Z<.9999 &&
                    BayDeck(Ground))
                {
                    const double Grade=-Ground.ImpactNormal.Dot(Heading.Vector())/Ground.ImpactNormal.Z;
                    Face.Pitch=FMath::RadiansToDegrees(FMath::Atan(Grade));
                    To.Z+=73.*(FMath::Sqrt(1.+Grade*Grade)-1.);
                }
                else if (Count==2)
                {
                    // Two inline contacts define pitch, never a four-wheel roll plane.
                    const FVector Delta=Samples[1]-Samples[0];
                    if (FMath::Abs(Delta.X)>1.)
                    {
                        const double Grade=Delta.Z/Delta.X;
                        Face.Pitch=FMath::RadiansToDegrees(FMath::Atan(Grade));
                        To.Z+=FMath::Max(0.,Samples[0].Z-Grade*Samples[0].X)
                            +73.*(FMath::Sqrt(1.+Grade*Grade)-1.);
                    }
                }
            }
            // A bike follows both hubs over seams, and leaves a real crest
            // with the vertical velocity it gained on the approach.
            const bool FlatStep=Ground.ImpactNormal.Z>.9999 && From.Z>To.Z+12.;
            if (bAirborne || FlatStep || (Roads.Num()==2 &&
                Roads[0].X>=-1. && Roads[1].X>=-1.))
            {
                const double Gravity=GetWorld()->GetGravityZ();
                const double RoadZ=To.Z;
                const double FreeZ=From.Z+(VerticalSpeed+.5*Gravity*Step)*Step;
                // Small changes of grade are taken up by the available droop.
                // At a crest the road falls away faster than the wheels can follow.
                FVector SurfaceNormal=Ground.ImpactNormal;
                FTransform RoadSpan;
                if (SurfaceNormal.Z<.82 && BayDeck(Ground,&RoadSpan))
                    SurfaceNormal=RoadSpan.GetRotation().GetUpVector();
                const double SurfaceRate=-SurfaceNormal.Dot(Travel*Speed+ContactVelocity)/
                    FMath::Max(.5,double(SurfaceNormal.Z));
                const bool Launch=!bBikeLanding && !bAirborne && VerticalSpeed>0 &&
                    VerticalSpeed*VerticalSpeed>2.*FMath::Abs(Gravity)*4. &&
                    SurfaceRate<=0;
                const bool Drop=!bAirborne && !bBikeLanding && Ground.ImpactNormal.Z>.9999 &&
                    FreeZ>RoadZ+12.;
                if (Launch || Drop || bAirborne)
                {
                    if (!bAirborne)
                    {
                        BikePitchRate=WheelieAlpha()*24.;
                        BikeRollRate=0.;
                    }
                    AdvanceBikeFlight(Step,Face);
                    To.Z=FreeZ;
                    VerticalSpeed+=Gravity*Step;
                    bAirborne=true;
                    bBikeLanding=false;
                }
                else
                {
                    VerticalSpeed=SurfaceRate;
                    bAirborne=false;
                    // Spawn and teleport have no previous road pose. Start on
                    // the measured plane instead of burying a bumper uphill.
                    if (!Springs.IsEmpty())
                    {
                        // Settle about the contacting tyre, easing the last few degrees
                        // so the second wheel does not slam into the ground at a fixed rate.
                        const double PitchGap=FMath::Abs(GetActorRotation().Pitch-Face.Pitch);
                        const double PitchSpeed=bBikeLanding ? FMath::Clamp(16.*PitchGap,46.,135.) : 110.;
                        Face.Pitch=FMath::FInterpConstantTo(GetActorRotation().Pitch,Face.Pitch,Step,PitchSpeed);
                        Face.Roll=FMath::FInterpConstantTo(GetActorRotation().Roll,Face.Roll,Step,110.);
                    }
                }
            }
            if (bAirborne || bBikeLanding)
            {
                // Lift only as far as the first tyre requires. The second
                // axle settles over subsequent steps at the suspension rate.
                double Support=-BIG_NUMBER;
                const FQuat Rotation=Face.Quaternion();
                for (int32 I=0;I<Roads.Num();++I)
                {
                    if (Roads[I].X<-1.) continue;
                    const FVector H=WheelHub(I);
                    const double Bottom=Rotation.RotateVector(FVector(H.X,H.Y,H.Z-59.)).Z-(H.Z+14.);
                    Support=FMath::Max(Support,Roads[I].X-Bottom);
                }
                if (Support==-BIG_NUMBER) Support=Ground.ImpactPoint.Z+73.;
                // Include the ends of the fairing at steep pitch. The hull
                // sweep must not arrest descent while the tyres still hang.
                const FVector LocalNormal=Rotation.UnrotateVector(Ground.ImpactNormal);
                const auto BikeShapes=CollisionShapes(FleetVariant);
                // End sections are the two tyres already resolved above.
                for (int32 Part=1;Part+1<BikeShapes.Num();++Part)
                {
                    const auto& Shape=BikeShapes[Part];
                    const double Bottom=LocalNormal.Dot(Shape.Centre)-LocalNormal.GetAbs().Dot(Shape.Extent);
                    Support=FMath::Max(Support,Ground.ImpactPoint.Z+(1.-Bottom)/FMath::Max(.82,double(Ground.ImpactNormal.Z)));
                }
                if (bAirborne && VerticalSpeed<=0. && To.Z<=Support)
                {
                    bAirborne=false;
                    bBikeLanding=true;
                    VerticalSpeed=0.;
                    BikePitchRate=BikeRollRate=0.;
                }
                else if (bBikeLanding && Support<=To.Z+1. && FMath::Abs(Face.Roll)<.1) bBikeLanding=false;
                if (!bAirborne) To.Z=FMath::Max(To.Z,Support);
            }
            const double TargetZ=To.Z;
            To=SweepDrive(From,To,Face,Travel,Step);
            if (bAirborne) To.Z=FMath::Max(To.Z,TargetZ);
            AdvanceSuspension(Step,Face,To.Z,Roads,LandingRate);
            SetActorLocationAndRotation(To,Face);
            DecayLent(FRotator(0,Face.Yaw+Slip,0).Vector()*Speed+ContactVelocity,Step);
        }
        LastRoadPosition=GetActorLocation();
        if (!Speed && !bAirborne && (IsMotorcycle() || !bSpringsMoving)) VerticalSpeed=0;
        if (!Speed && ContactVelocity.IsZero()) Lent=FVector::ZeroVector;
    }
    if (HasAuthority())
    {
        if (bAirborne || bTumbling || bOnRoof) bFullSupport=false;
        bBurnout=Driver && !bAirborne && !bTumbling && !bOnRoof && RoadState.Burnout;
        if (bTumbling || bOnRoof) RoadState={};
    }
    UpdateRoadPrediction(Dt);
    // A non-rendering observer receives replicated damage but has no visual
    // wheel buffers. Keep server simulation and regular clients unchanged.
    if (GetNetMode()==NM_Client && !FApp::CanEverRender()) return;
    // Latch the same angle for the rim and any pending hand IK.
    SteeringFrame=GFrameCounter;
    RenderedHandwheel=Handwheel;
    if (SteeringWheel->GetStaticMesh() && ShadyportDrivingPose::HasProfile(FleetVariant))
        SteeringWheel->SetRelativeRotation(ShadyportDrivingPose::WheelRotation(FleetVariant,RenderedHandwheel));
    const float TargetSteer=Driver && !bAirborne && Running() ? (FMath::Abs(Speed)<5.f || GetActorUpVector().Z<.5 ? Turn : (Predicting ? Forecast.Rack : Rack)) : 0.f;
    UpdateBodyDamage(Dt);
    const float K=FMath::Abs(Speed)/DriveTune().ForwardSpeed;
    UpdateTyres(Dt);
    if (HasAuthority() && (bOpen ? OpenAngle<68.f : OpenAngle>0.f))
    {
        // Invert smoothstep before stepping so a reversal preserves the current angle.
        const float U=.5f-FMath::Sin(FMath::Asin(FMath::Clamp(1.f-2.f*OpenAngle/68.f,-1.f,1.f))/3.f);
        const float T=FMath::Clamp(U+(bOpen ? Dt/.95f : -Dt/.72f),0.f,1.f);
        OpenAngle=68.f*T*T*(3.f-2.f*T);
    }
    // Observe replicated motion locally, including automatic closure after catching a bag.
    const bool bRelease=LastBootAngle==0.f && OpenAngle>0.f;
    const bool bShut=LastBootAngle>0.f && OpenAngle==0.f;
    LastBootAngle=OpenAngle;
    if ((bRelease || bShut) && GetNetMode()!=NM_DedicatedServer && ShadyportSfx::CanPlay(GetWorld()))
    {
        const auto* Listener=GetWorld()->GetFirstPlayerController();
        if (Listener && Listener->PlayerCameraManager)
        {
            const FVector Point=Boot();
            const float Gain=FMath::Clamp(1.f-FVector::Distance(Listener->PlayerCameraManager->GetCameraLocation(),Point)/1800.f,0.f,1.f);
            if (Gain>0.f) PlayHoodAudio(this,Point,bRelease);
        }
    }
    MoveFleetParts(Dt);
    UpdateLamps();
    if (bSideDoorMoving) TickSideDoors(Dt);
    Handwheel=FMath::FInterpConstantTo(Handwheel,TargetSteer,Dt,4.5f);
    UpdateHood(Dt);
    const bool SnapChassis=!Predicting && FVector::DistSquared(Smooth,GetActorLocation())>1e6;
    if (!Predicting)
    {
        if (SnapChassis) Smooth=GetActorLocation();
        Smooth=FMath::VInterpTo(Smooth,GetActorLocation(),Dt,20);
        SmoothYaw+=FRotator::NormalizeAxis(GetActorRotation().Yaw-SmoothYaw)*FMath::Min(1.f,Dt*18);
    }
    const bool bTrunk=bOpen || (GS && (GS->bFlying || GS->Cargo==this));
    const bool Precise=bTrunk || HasAuthority();
    // Interpolate the server sample time with the same weight as the visible
    // cabin. Between packets the last received transform remains the target.
    const uint16 StepMs=uint16(ChassisStamp-PreviousChassisStamp);
    if (Precise || !ChassisStamp || !PreviousChassisStamp || SnapChassis || StepMs>300)
        DisplayLagMs=0;
    else
        DisplayLagMs=uint16(FMath::RoundToInt((DisplayLagMs+StepMs)*(1.f-FMath::Min(1.f,Dt*20.f))));
    PreviousChassisStamp=ChassisStamp;
    FRotator BodyAngle=GetActorRotation();
    if (!Precise) BodyAngle.Yaw=SmoothYaw;
    const FVector RoadUp=BodyAngle.RotateVector(FVector::UpVector);
    BodyAngle.Pitch+=TyrePitch+SuspensionTilt.X;
    BodyAngle.Roll+=TyreRoll+SuspensionTilt.Y;
    UpdateLean(Dt);
    if ((!bTrunk || IsMotorcycle()) && !bTumbling && !bOnRoof)
    {
        BodyAngle.Roll+=LeanRoll;
    }
    if (!bTrunk && !bTumbling && !bOnRoof && ImpactAge<.42f)
    {
        const FVector Local=FRotator(0,BodyAngle.Yaw,0).UnrotateVector(ImpactDirection);
        const float Rock=ImpactStrength*FMath::Exp(-10.f*ImpactAge)*FMath::Sin(25.f*ImpactAge);
        BodyAngle.Pitch+=6.5f*Local.X*Rock;
        BodyAngle.Roll-=8.f*Local.Y*Rock;
    }
    ImpactAge=FMath::Min(1.f,ImpactAge+Dt);
    // Pivot about the rounded tyre contact patch instead of the frame origin.
    const double RollDrop=IsMotorcycle() ? 6.5*(1.-FMath::Cos(FMath::DegreesToRadians(double(LeanRoll)))) : 0.;
    FVector Origin=(Precise ? GetActorLocation() : Smooth)-RoadUp*(59.+TyreHeave-SuspensionTravel+RollDrop);
    if (!HasAuthority())
    {
        WheelieDisplay=FMath::Lerp(WheelieDisplay,WheeliePhase,1.f-FMath::Exp(-22.f*Dt));
        if (FMath::Abs(WheeliePhase-WheelieDisplay)<.001f) WheelieDisplay=WheeliePhase;
    }
    if (WheelieAlpha()>0.f && FleetWheels.IsValidIndex(1) && !bTumbling && !bOnRoof)
    {
        // Pitch the whole visual assembly (including rider) about the suspended rear hub.
        const FVector Rear=FleetWheels[1]->GetRelativeLocation();
        const FQuat Base=BodyAngle.Quaternion();
        const FQuat Raised=Base*FRotator(24.*WheelieAlpha(),0.,0.).Quaternion();
        Origin+=Base.RotateVector(Rear)-Raised.RotateVector(Rear);
        BodyAngle=Raised.Rotator();
    }
    Body->SetWorldLocationAndRotation(Origin,BodyAngle);
    auto* PC=GetWorld()->GetFirstPlayerController();
    if (!PC) return;
    // A client without an audio device must still see passing vehicles.
    const bool Powered=Running() && Driver!=nullptr;
    const float V=FMath::Min(K,1.f);
    AudioLoad=FMath::FInterpTo(AudioLoad,Powered ? FMath::Abs(Gas) : 0.f,Dt,12.f);
    const float Power=FMath::Clamp(V*4.f+AudioLoad,0.f,1.f);
    const float Range=FMath::Lerp(6500.f,15000.f,Power);
    if (Powered && FMath::Abs(Speed)>45.f)
        FShadyportArc::Emit(*this,IsMotorcycle() ? EShadyportCue::Motorcycle : EShadyportCue::Car,GetActorLocation(),Range);
    if (!Motor->GetSound()) return;
    FVector Listener,Front,Right;
    PC->GetAudioListenerPosition(Listener,Front,Right);
    const float Distance=FVector::Distance(Listener,GetActorLocation());
    const float Close=FMath::Clamp(1.f-Distance/3200.f,0.f,1.f);
    // Fleet selection can replicate after BeginPlay. Rebind once per model change.
    if (AudioVariant!=FleetVariant)
    {
        AudioVariant=FleetVariant;
        MotorDistanceGain=-1.f;
        bAudioPowered=false;
        StartRemaining=0.f;
        MotorGears={};
        for (auto* Voice : {Motor.Get(),RoadAudio.Get(),SlipAudio.Get(),IgnitionAudio.Get(),DriveAudio.Get(),
            BassAudio.Get(),ExhaustAudio.Get(),IntakeAudio.Get(),ShiftAudio.Get()})
        {
            Voice->Stop();
            // The road and the skid sound the same in every car.
            if (Voice!=RoadAudio && Voice!=SlipAudio) Voice->SetSound(nullptr);
            Voice->bAllowSpatialization=true;
            FSoundAttenuationSettings Spatial;
            Spatial.bSpatialize=true;
            Spatial.bAttenuate=false; // Distance gain is applied once below.
            Spatial.NonSpatializedRadiusStart=2700.f;
            Spatial.NonSpatializedRadiusEnd=600.f;
            Spatial.bEnableReverbSend=false;
            Voice->AdjustAttenuation(Spatial);
        }
        USoundWave* Idle=nullptr;
        USoundWave* Start=nullptr;
        USoundWave* Drive=nullptr;
        const FString Model=FString(FleetName(FleetVariant)).Replace(TEXT(" "),TEXT("_"));
        // Keep the generic engine available in builds without the bike bank.
        if (!IsMotorcycle() || FPackageName::DoesPackageExist(TEXT("/Game/Shadyport/Audio/Engines/")+Model+TEXT("_Start")))
        {
            auto LoadCue=[&Model](const TCHAR* Cue)
            {
                const FString Name=Model+TEXT("_")+Cue;
                auto* Wave=LoadObject<USoundWave>(nullptr,*(TEXT("/Game/Shadyport/Audio/Engines/")+Name+TEXT(".")+Name));
                ShadyportSfx::Route(Wave);
                return Wave;
            };
            Idle=LoadCue(TEXT("Idle"));
            const bool bLegacyBike=IsMotorcycle() &&
                !FPackageName::DoesPackageExist(TEXT("/Game/Shadyport/Audio/Engines/")+Model+TEXT("_KeyStart"));
            Start=LoadCue(bLegacyBike ? TEXT("Start") : TEXT("KeyStart"));
            Drive=LoadCue(TEXT("Torque"));
            BassAudio->SetSound(LoadCue(TEXT("Bass")));
            ExhaustAudio->SetSound(LoadCue(TEXT("Exhaust")));
            IntakeAudio->SetSound(LoadCue(TEXT("Intake")));
            ShiftAudio->SetSound(LoadCue(TEXT("Shift")));
        }
        if (!Idle || !Start || !Drive)
        {
            Idle=LoadObject<USoundWave>(nullptr,TEXT("/Game/Shadyport/Audio/Rivet/Engine.Engine"));
            ShadyportSfx::Route(Idle);
            Start=Drive=nullptr;
        }
        Motor->SetSound(Idle);
        IgnitionAudio->SetSound(Start);
        DriveAudio->SetSound(Drive);
    }
    const float Slide=FMath::Clamp((FMath::Abs(Slip)-7.f)/19.f,0.f,1.f);
    AudioSlide=FMath::FInterpTo(AudioSlide,Slide*FMath::Min(1.f,V*4.f),Dt,16.f);
    // Round the peak at closest approach. Smooth only propagation, so gear
    // changes and throttle transients keep their timing on every layer.
    const float TargetGain=(1.f-FMath::SmoothStep(.58f*Range,Range,Distance))/
        FMath::Sqrt(1.f+FMath::Square(Distance/2450.f));
    if (MotorDistanceGain<0.f || !Powered || Distance>=15000.f)
        MotorDistanceGain=TargetGain;
    else
    {
        const float Tau=TargetGain>MotorDistanceGain ? .075f : .155f;
        MotorDistanceGain+=(TargetGain-MotorDistanceGain)*(1.f-FMath::Exp(-Dt/Tau));
    }
    const float Near=MotorDistanceGain;
    auto Mix=[this,Near,Close](UAudioComponent* Layer,float Gain,float Pitch,float Echo=0.f)
    {
        const float Falloff=Layer==RoadAudio || Layer==SlipAudio ? Close : Near;
        if (!Layer->GetSound()) return;
        if (Gain*Falloff<.001f)
        {
            if (Layer->IsPlaying())
            {
                UE_LOG(LogTemp,Verbose,TEXT("Rivet stop %s"),*GetNameSafe(Layer->GetSound()));
                Layer->Stop();
            }
            return;
        }
        Layer->SetVolumeMultiplier(ShadyportVehicleLevel*Gain*Falloff);
        Layer->SetPitchMultiplier(Pitch);
        if (!Layer->IsPlaying())
        {
            if (Echo>0.f) SendMotorEcho(Layer,Echo);
            Layer->Play();
            UE_LOG(LogTemp,Verbose,TEXT("Rivet start %s playing=%d gain=%.3f pitch=%.3f"),
                *GetNameSafe(Layer->GetSound()),int32(Layer->IsPlaying()),Gain*Falloff,Pitch);
        }
    };
    if (auto* Start=IgnitionAudio->GetSound())
    {
        const bool bStarting=Powered && !bAudioPowered && Near>.001f && V<.04f;
        if (bStarting)
        {
            StartRemaining=Start->GetDuration();
            if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportSeatTest")) ||
                FParse::Param(FCommandLine::Get(),TEXT("ShadyportCarCamera")))
                UE_LOG(LogTemp,Display,TEXT("Ignition %s target=%.3fs total=%.3fs"),
                    *Start->GetName(),IgnitionSeconds(*this),StartRemaining);
            IgnitionAudio->SetVolumeMultiplier(ShadyportVehicleLevel*.34f*Near);
            SendMotorEcho(IgnitionAudio,.27f);
            IgnitionAudio->Play();
        }
        bAudioPowered=Powered;
        if (!Powered || Near<=.001f)
        {
            StartRemaining=0.f;
            if (IgnitionAudio->IsPlaying()) IgnitionAudio->Stop();
        }
        if (!bStarting) StartRemaining=FMath::Max(0.f,StartRemaining-Dt);
        const float Throttle=FMath::Clamp(AudioLoad,0.f,1.f);
        const float RunningGain=Powered ? FMath::Max(1.f-FMath::Clamp(StartRemaining/.20f,0.f,1.f),
            FMath::Min(1.f,V*12.f)) : 0.f;
        if (IgnitionAudio->IsPlaying())
            IgnitionAudio->SetVolumeMultiplier(ShadyportVehicleLevel*.34f*Near*(1.f-.8f*RunningGain));
        if (Powered)
        {
            const bool bReverse=Speed<-5.f;
            const float Ratio=bReverse ? -Speed/DriveTune().ReverseSpeed : V;
            const float Pedal=Gas*Speed<0.f && FMath::Abs(Speed)>50.f ? 0.f : Throttle;
            MotorGears.Update(FleetVariant,Ratio,Pedal,bReverse,Dt);
        }
        else MotorGears={};
        const float Rev=MotorGears.Rev;
        const float Load=MotorGears.Load;
        // Leave headroom for the master compressor. The power and exhaust
        // tracks share a phase reference, so keep them running together on lift.
        const float Rate=.31f+.82f*Rev;
        const float RpmGain=.31f+.21f*Rev;
        const float Detail=RunningGain*(1.f-FMath::SmoothStep(2600.f,4800.f,Distance));
        const float Pull=Load*(.66f+.34f*Rev);
        const float Coast=.105f*Rev;
        const float Dip=1.f-.26f*MotorGears.Cut;
        const float EngineGain=RunningGain*RpmGain*Dip;
        const float LayerGain=Detail*RpmGain*Dip;
        Mix(Motor,RunningGain*(.24f-.21f*Rev)*(1.f-FMath::SmoothStep(3500.f,6500.f,Distance)),1.f+.88f*Rev,.15f);
        Mix(DriveAudio,EngineGain*(1.35f*Coast+.60f*Pull+.008f),Rate,.40f);
        Mix(ExhaustAudio,LayerGain*(.012f+.135f*Rev*(1.f-.57f*Load)),Rate);
        const float Harmonics=.010f+.015f*Pull+.021f*Rev+.009f*MotorGears.Blip;
        Mix(BassAudio,LayerGain*4.f*Harmonics*FMath::Min(1.f,Rev*4.f),.248f+1.752f*Rev);
        const float Air=.007f*Pull+.015f*Pull*Rev+.002f*Rev+.007f*MotorGears.Cut;
        Mix(IntakeAudio,EngineGain*10.f*Air*(1.f-FMath::SmoothStep(8000.f,12000.f,Distance)),1.f);
        Mix(ShiftAudio,Detail*.034f*MotorGears.Impact,1.f);
    }
    else
    {
        Mix(Motor,Powered ? (.35f+.30f*V)*(.77f+.52f*AudioLoad) : 0.f,
            .97f+1.07f*V+.48f*AudioLoad+.21f*FMath::Frac(3.f*V));
    }
    // Tyres still roll when the driver jumps out of a moving car.
    const float RoadGain=IgnitionAudio->GetSound() ? .075f : .25f;
    Mix(RoadAudio,RoadGain*FMath::Sqrt(V),.32f+1.5f*V);
    // Only rubber squeals.
    const auto Lost=TyreFlats();
    Mix(SlipAudio,.33f*AudioSlide*(1.f-.5f*(Lost.Front()+Lost.Rear())),1.f);
}
void AShadyportCar::UpdateLean(float Dt)
{
    if (Dt<=0) return;
    // The springs already lean a car under its tyre forces.
    if (!IsMotorcycle()) { LeanPitch=LeanRoll=0; return; }
    const double Yaw=Predicting ? SmoothYaw : GetActorRotation().Yaw;
    const float VisibleSpeed=DriverSpeed();
    // m/s². A crash or a teleport is not a suspension load.
    const float Along=FMath::Clamp((VisibleSpeed-LeanLastSpeed)*.01f/Dt,-22.f,22.f);
    LeanLastSpeed=VisibleSpeed;
    LeanLastYaw=Yaw;
    // Squat under power and dive under braking.
    LeanPitch=FMath::FInterpTo(LeanPitch,Along*.075f,Dt,7.f);
    // A motorcycle banks into the turn. Smooth replicated heading steps as well.
    {
        const auto Arc=ShadyportBike::Curve(VisibleSpeed,Predicting ? Forecast.Rack : Rack,DriveTune(),ShadyportBike::Grip(TyreFlats()));
        const float Target=Driver && Running() ? Arc.Bank : 0.f;
        // Bound the roll rate through centre even when a network update skips rack samples.
        const float Response=FleetVariant==8 ? 15.f : 18.f;
        // Keep reversal time close to city handling as the lean arc gets longer.
        const float Deep=FMath::SmoothStep(30.f,48.f,FMath::Max(FMath::Abs(Target),FMath::Abs(LeanRoll)));
        const float Step=(FleetVariant==8 ? 345.f : 390.f)*(1.f+.32f*Deep)*Dt;
        LeanRoll+=FMath::Clamp((Target-LeanRoll)*(1.f-FMath::Exp(-Response*Dt)),-Step,Step);
    }
}
void AShadyportCar::PlaceCamera(const FShadyportCarLook& Look,FMinimalViewInfo& View) const
{
    const FVector Pivot=Smooth+FVector(0,0,121);
    const FVector Back=Pivot+FRotator(Look.Pitch,Look.Yaw,0).RotateVector(FVector(-690,0,165));
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(Chase),false,this);
    View.Location=GetWorld()->SweepSingleByChannel(Hit,Pivot,Back,FQuat::Identity,ECC_Camera,
        FCollisionShape::MakeSphere(15),Q) ? Hit.Location : Back;
    View.Rotation=Look.Rotation();
    View.FOV=87.f;
}
void AShadyportCharacter::UseCar()
{
    ServerUseCar(Ride && CarLook.bInitialized ? CarLook.Rotation() : GetControlRotation());
}
// Only the local player holds the car key, so one hold per process is enough.
static struct
{
    TWeakObjectPtr<const AShadyportCharacter> Who;
    double Start=0;
    TWeakObjectPtr<AShadyportCar> Car;
    uint8 Seat=0;
    bool Opening=false;
} GCarHold;

// Press of the shared interact key inside a car, until it is known to be a tap or a hold.
static struct
{
    TWeakObjectPtr<const AShadyportCharacter> Who;
    double Start=0;
} GUseTap;

// Shared by input and the authoritative boarding request.
static bool CanBoard(AShadyportCharacter& Runner,const AShadyportCar* Car)
{
    if (!Runner.OnFootNow() || Runner.HasCase()) return false;
    const auto* GS=Runner.GetWorld()->GetGameState<AShadyportGameState>();
    return IsValid(Car) && Car->Running() && InBoardRange(Runner,*Car) && !(Car->IsMotorcycle() && (Car->bOpen || Car->OpenAngle>0.f)) && !Car->IsOverturned() &&
        FMath::Abs(Car->Speed)<=120 && Car->Seats()<Car->SeatCount() && ((GS && GS->bCity) || Car->bEast==Runner.East());
}

// Something in reach that the interact key would use. Mirrors AShadyportGameMode::Interact with
// replicated state. A new squad invite does not count, so a friend beside the car never blocks the door.
static bool HasInteraction(AShadyportCharacter& Runner,bool bBoot)
{
    const auto* World=Runner.GetWorld();
    const auto* GS=World->GetGameState<AShadyportGameState>();
    const auto* Mine=Runner.GetPlayerState<AShadyportPlayerState>();
    if (!GS) return true;
    if (bBoot) return true;
    const FVector Here=Runner.GetActorLocation();
    const FVector View=Runner.GetControlRotation().Vector().GetSafeNormal2D();
    for (TActorIterator<AShadyportCharacter> It(World);It;++It)
    {
        if (*It==&Runner) continue;
        const FVector Offset=It->GetActorLocation()-Here;
        if (Runner.SquadMate(**It) && It->Downed() && !It->Rescuer && It->Consuming!=ShadyportTrade::Syringe &&
            Offset.Size()<=ShadyportDown::ReviveReach) return true;
        const auto* Other=It->GetPlayerState<AShadyportPlayerState>();
        if (!Mine || !Other || !It->OnFootNow()) continue;
        if (Mine->SquadInviteFrom && Mine->SquadInviteFrom==Other->GetPlayerId() && Offset.Size2D()<=250. &&
            FVector::DotProduct(Offset.GetSafeNormal2D(),View)>=.85) return true;
        if (GS->bCity && Mine->Profile==ShadyportCity::Police && Other->Profile==ShadyportCity::Thief && Other->bWanted &&
            Offset.Size()<=210.) return true;
    }
    const auto Near=[&Here](const FVector& Point){ return FVector::DistSquared(Here,Point)<=FMath::Square(ShadyportCity::Reach); };
    const bool bBlock=GS->Block.IsValid();
    if (GS->bCity)
    {
        if (!bBlock && ShadyportMaps::AtMarket(World,Here)) return true;
        if (!Mine) return false;
        // The TestZone has no job points, only the bag.
        if (bBlock && GS->Block->Shop.bLab && (GS->bLocked || Mine->Profile!=ShadyportCity::Thief)) return false;
        if (Mine->Profile==ShadyportCity::Civil)
        {
            const auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
            if (!PC) return false;
            if (PC->bParcel) return Near(bBlock ? FShadyportBlock::Depot : ShadyportMaps::Depot(World,Here));
            return Near(bBlock ? FShadyportBlock::Dispatch : ShadyportMaps::Dispatch(World));
        }
        if (Mine->Profile!=ShadyportCity::Thief) return false;
        if (!bBlock && AShadyportConsignment::Nearby(&Runner)) return true;
        if (GS->bLocked) return bBlock && (Near(FShadyportBlock::Card) || Near(FShadyportBlock::Vault));
    }
    if (GS->Carrier>=0) return false;
    if (GS->Cargo) return AShadyportCar::Near(&Runner,true)==GS->Cargo && FMath::Abs(GS->Cargo->Speed)<60;
    return FVector::DistSquared(Here,GS->Bag)<=FMath::Square(235.);
}

void AShadyportCharacter::PressUse()
{
    if (!ShadyportKeys::CarSharesUse() || Downed()) { TryPickup(); return; }
    if (Ride) { GUseTap={this,GetWorld()->GetTimeSeconds()}; return; }
    bool bBoot=false;
    auto* Target=AShadyportCar::UnderCrosshair(*this,bBoot);
    if (CanBoard(*this,Target) && !HasInteraction(*this,bBoot && Target->CanAccessBoot(*this))) ServerUseVehicle(Target,GetControlRotation());
    else TryPickup();
}
void AShadyportCharacter::ReleaseUseKey()
{
    const bool bTap=GUseTap.Who==this && Ride && !Out() && !bKnocked;
    CancelUseTap();
    if (bTap) ServerHatch();
    else if (ShadyportKeys::CarSharesUse()) ReleaseCar();
    ReleaseUse();
}
void AShadyportCharacter::CancelUseTap() { GUseTap={}; }

void AShadyportCharacter::ServerExitHold_Implementation(bool Start)
{
    if (!Ride) return;
    if (Start && (Out() || bKnocked)) return;
    Ride->ExitHold(RideSeat,Start);
}

void AShadyportCharacter::PressCar()
{
    if (GCarHold.Who==this) return;
    if (!Ride)
    {
        bool bBoot=false;
        if (auto* Target=AShadyportCar::UnderCrosshair(*this,bBoot)) ServerUseVehicle(Target,GetControlRotation());
        return;
    }
    const bool Opening=AShadyportCar::HasScissorDoors(Ride->FleetIndex());
    GCarHold={this,GetWorld()->GetTimeSeconds(),Ride.Get(),RideSeat,Opening};
    if (Opening)
    {
        if (!HasAuthority()) Ride->ExitHold(RideSeat,true);
        ServerExitHold(true);
    }
}
void AShadyportCharacter::ReleaseCar()
{
    if (GCarHold.Who!=this) return;
    if (GCarHold.Opening && GCarHold.Car.IsValid())
    {
        if (!HasAuthority() || Ride!=GCarHold.Car.Get() || RideSeat!=GCarHold.Seat)
            GCarHold.Car->ExitHold(GCarHold.Seat,false);
        if (Ride==GCarHold.Car.Get() && RideSeat==GCarHold.Seat) ServerExitHold(false);
    }
    GCarHold={};
}
float AShadyportCharacter::CarHoldFraction() const
{
    if (GCarHold.Who!=this || !GCarHold.Start || !Ride) return 0.f;
    return FMath::Clamp(float((GetWorld()->GetTimeSeconds()-GCarHold.Start)/CarHoldSeconds),0.f,1.f);
}
void AShadyportCharacter::CarHoldTick()
{
    // Both the owner and the rider can leave the squad while the seat is occupied.
    if (HasAuthority() && Ride && !Ride->AllowsOccupant(*this)) Dismount(true);
    if (!ShadyportSeats::IsOpen(*this)) ShadyportSeats::Close(*this);
    if (GUseTap.Who==this)
    {
        if (!Ride || !IsLocallyControlled() || Out() || bKnocked) CancelUseTap();
        else if (GetWorld()->GetTimeSeconds()-GUseTap.Start>=UseTapSeconds)
        {
            CancelUseTap();
            PressCar();
        }
    }
    if (GCarHold.Who!=this || !GCarHold.Start) return;
    if (!Ride || Ride!=GCarHold.Car.Get() || RideSeat!=GCarHold.Seat ||
        !IsLocallyControlled() || Out() || bKnocked) { ReleaseCar(); return; }
    if (GetWorld()->GetTimeSeconds()-GCarHold.Start<CarHoldSeconds) return;
    // One exit per hold: release and press again to retry if every way out was blocked.
    GCarHold={};
    UseCar();
}
// Scripted garage starts and test fixtures have no displayed aim frame.
void AShadyportCharacter::ServerUseCar(FRotator ExitView)
{
    ServerUseVehicle(Ride ? nullptr : AShadyportCar::Near(this),ExitView);
}

void AShadyportCharacter::ServerUseVehicle_Implementation(AShadyportCar* Car,FRotator ExitView)
{
    if (Out() || bKnocked) return;
    if (Ride)
    {
        if (Car) return;
        Dismount(false,ExitView);
        if (Ride) Ride->ExitHold(RideSeat,false);
        return;
    }
    if (!CanBoard(*this,Car) || !Car->AllowsOccupant(*this)) return;
    FHitResult Check;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(EnterCar),false,this);
    if (Car->GetOwner()==GetController())
    {
        // Pawns can overlap at a city start. An overlapping capsule should not
        // occlude access to the owner's parked car. World blockers still apply.
        const auto* Capsule=GetCapsuleComponent();
        for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
        {
            if (*It==this) continue;
            const auto* Other=It->GetCapsuleComponent();
            const auto Delta=It->GetActorLocation()-GetActorLocation();
            if (Delta.SizeSquared2D()<FMath::Square(Capsule->GetScaledCapsuleRadius()+Other->GetScaledCapsuleRadius()) &&
                FMath::Abs(Delta.Z)<Capsule->GetScaledCapsuleHalfHeight()+Other->GetScaledCapsuleHalfHeight())
                Q.AddIgnoredActor(*It);
        }
    }
    if (GetWorld()->LineTraceSingleByChannel(Check,GetActorLocation(),Car->GetActorLocation(),ECC_Visibility,Q) &&
        Check.GetActor()!=Car) return;
    if (GetWorld()->LineTraceSingleByChannel(Check,GetActorLocation(),Car->GetActorLocation(),ECC_Pawn,Q) &&
        Check.GetActor()!=Car) return;
    uint8 Free=0;
    while (Car->Occupant(Free)) ++Free;
    if (Free>=Car->SeatCount()) return;
    if (Free==2 && AShadyportCar::HasDoorParts(Car->FleetIndex()))
    {
        Car->bRearAccessLeft=Car->GetActorTransform().InverseTransformPosition(GetActorLocation()).Y<0.;
        Car->ForceNetUpdate();
    }
    RideSeat=Free;
    Ride=Car;
    if (!Free) Car->TakeWheel(this);
    Car->UseSideDoor(RideSeat,GetActorLocation(),false);
    UseStart=ReloadUntil=0;
    ForceNetUpdate();
}
void AShadyportCharacter::ServerHatch_Implementation(AShadyportCar* Target)
{
    if (Target && (Ride || !IsValid(Target) || !Target->CanAccessBoot(*this))) return;
    AShadyportCar* Car=Ride ? Ride.Get() : Target;
    if (Car && !Car->AllowsStorage(*this)) return;
    if (!Out() && Car && (!Car->IsMotorcycle() || (!Ride && !Car->Driver)) && Car->Running() && (!Ride || Car->Driver==this) && GetWorld()->GetGameState<AShadyportGameState>()->Cargo!=Car)
    { Car->bOpen=!Car->bOpen; Car->ForceNetUpdate(); }
}


void AShadyportCharacter::Dismount(bool bForce,FRotator ExitView)
{
    if (!Ride) return;
    auto* Car=Ride.Get();
    // Read before the driver lets go. Forced exits (arrest, wreck, leaving the match) never hurt.
    const double ExitSpeed=Car->ExitSpeedCmSec();
    const int32 Loss=bForce ? 0 : ShadyportImpact::Exit(ExitSpeed);
    FVector Exit=Car->GetActorLocation();
    bool Free=false;
    const bool bRollingExit=!bForce && FMath::Abs(Car->Speed)>420;
    const FVector Extent=Car->CollisionExtent();
    // Everyone leaves on the side they sit on: the driver left, both passengers right.
    // The other side is only for a blocked own side, tried beside the seat, close to the
    // body and at the middle of the car. The ends are the last resort.
    const double Own=RideSeat==0 ? -1. : 1., Wide=Extent.Y+88., Near=Extent.Y+48., End=Extent.X+102.;
    // From the back of a coupe people come out through the front door.
    const double SeatX=Car->IsMotorcycle() ? 0. : RideSeat==2 && AShadyportCar::DoorLeaves(Car->FleetIndex())==2
        ? ShadyportPassengerPose::Fit(Car->FleetIndex(),1).X : Car->GetActorTransform().InverseTransformPosition(SeatedHead()).X;
    TArray<FVector,TInlineAllocator<8>> Offsets;
    for (const double Y:{Own,-Own})
        Offsets.Append({FVector(SeatX,Y*Wide,0),FVector(SeatX,Y*Near,0),FVector(0,Y*Wide,0)});
    Offsets.Append({FVector(-End,0,0),FVector(End+1.,0,0)});
    for (const FVector& Offset:Offsets)
    {
        // Never step out in front of a rolling chassis.
        if (bRollingExit && Offset.Y==0. && Car->Speed*Offset.X>0) continue;
        auto Pos=Car->GetActorTransform().TransformPosition(Offset);
        FCollisionQueryParams Query(SCENE_QUERY_STAT(LeaveCar),false,this);
        Query.AddIgnoredActor(Car);
        FHitResult Floor;
        if (!GetWorld()->LineTraceSingleByChannel(Floor,Pos+FVector(0,0,70),Pos-FVector(0,0,130),ECC_Visibility,Query)
            || Floor.ImpactPoint.Z<-1 || Floor.ImpactNormal.Z<.8) continue;
        Pos=Floor.ImpactPoint+FVector(0,0,98);
        if (!GetWorld()->OverlapBlockingTestByChannel(Pos,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(40,92),Query)
            && !GetWorld()->LineTraceTestByChannel(Car->GetActorTransform().TransformPosition(FVector(Offset.X*(Offset.Y==0. ? 0. : 1.),0,0)),
                Pos,ECC_Visibility,Query)) {Exit=Pos; Free=true; break;}
    }
    if (!Free && !bForce) return;
    // The door held open belongs to the seat. Close it when the exit is not on that side.
    const double ExitY=Car->GetActorTransform().InverseTransformPosition(Exit).Y;
    if (bForce || ExitY*Own<=1.) Car->ExitHold(RideSeat,false);
    if (!bForce)
    {
        if (RideSeat==2) Car->bRearAccessLeft=ExitY<-1.;
        if (FMath::Abs(ExitY)>1.) Car->UseSideDoor(RideSeat,Exit,true);
    }
    if (bRollingExit) RecentExits().Add(this,{Car,GetWorld()->GetTimeSeconds()});
    RideSeat=0;
    Ride=nullptr;
    // Outside, the grenade is back in the hand and the weapon away.
    if (Utility) CancelReload();
    // A supply started in the seat goes on outside, alone in the hands.
    if (Consuming)
    {
        CancelReload();
        if (Utility) ServerUtility_Implementation(0);
    }
    if (Car->Driver==this) Car->ReleaseDriver(!bForce);
    if (!Free && !Car->Running())
    {
        if (auto* GM=GetWorld()->GetAuthGameMode<AShadyportGameMode>()) { GM->ResetRunner(this); return; }
    }
    SetActorLocation(Exit,false,nullptr,ETeleportType::TeleportPhysics);
    if (!Car->Running() && !Out())
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    ResetView(Exit);
    if (auto* PC=Cast<APlayerController>(Controller))
    {
        if (bForce || ExitView.ContainsNaN()) ExitView=Car->GetActorRotation();
        const FRotator Facing(FMath::ClampAngle(ExitView.Pitch,-84.,84.),
            FRotator::NormalizeAxis(ExitView.Yaw),0.);
        PC->SetControlRotation(Facing);
        SetActorRotation(FRotator(0.,Facing.Yaw,0.),ETeleportType::TeleportPhysics);
        // The owning client retains its latest local camera while waiting for Ride to replicate.
        if (bForce) PC->ClientSetRotation(Facing,true);
    }
    if (Loss>0) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CAR_EXIT speed=%.0f loss=%d"),ExitSpeed,Loss);
    // Last: it can knock the person out, who by now is on foot beside the car.
    ApplyImpactLoss(Loss);
    ForceNetUpdate();
}
void AShadyportCharacter::ServerDrive_Implementation(int8 Throttle,int8 Steer,bool bBrake,int8 PitchInput)
{
    if (!Ride || !Ride->Running() || Ride->Driver!=this || Out() || !Ride->AllowsOccupant(*this)) return;
    Ride->Gas=GetWorld()->TimeSeconds<Ride->DriveReadyAt ? 0 : FMath::Clamp(int32(Throttle),-1,1);
    Ride->Turn=Ride->IsAirborne() ? 0 : FMath::Clamp(int32(Steer),-1,1);
    Ride->Brake=bBrake;
    Ride->BikePitchInput=Ride->IsMotorcycle() ? FMath::Clamp(int32(PitchInput),-1,1) : 0;
    Ride->InputTime=GetWorld()->TimeSeconds;
}

#if !UE_BUILD_SHIPPING
const UStaticMesh* AShadyportCar::PanelMesh() const
{
    return FleetParts.IsEmpty() ? Body->GetStaticMesh() : FleetParts[0]->GetStaticMesh();
}
bool AShadyportCar::HasSmoke() const
{
    for (int32 I=16;I<24 && I<Plume.Num();++I) if (Plume[I]->IsVisible()) return true;
    return false;
}
bool AShadyportCar::BodyMatchesDamage() const
{
    return VisibleDents==Crumple && VisibleSideFolds==SideFolds && VisibleIntegrity==Integrity && FleetFoldsReady();
}
bool AShadyportCar::HasDentMesh() const
{
    // Fleet cars fold their own mesh in place, so the pointer does not change.
    return (Crumple || SideFolds) && BodyMatchesDamage() && FleetBodyDented();
}
#endif
