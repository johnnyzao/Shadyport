#include "HeistSecurity.h"
#include "Heists/Missions/HeistMissions.h"
#include "Heists/ShadyportCaseWatch.h"
#include "Heists/Events/HeistEvents.h"
#include "Heists/ShadyportHouse.h"
#include "Heists/TierThreeLayout.h"
#include "Heists/TierFourLayout.h"
#include "ShadyportCaldera.h"
#include "ShadyportCharacter.h"
#include "ShadyportCity.h"
#include "ShadyportConnection.h"
#include "ShadyportFieldCache.h"
#include "ShadyportMaps.h"
#include "ShadyportGameState.h"
#include "ShadyportPlayerState.h"
#include "ShadyportRoles.h"
#include "ShadyportSfx.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace
{
    constexpr uint8 CameraMask=0x30;

    FVector SecurityFloor(int32 Site)
    {
        return Site>=35 ? FTierFourLayout::Floor(Site) : FTierThreeLayout::Floor(Site);
    }

    FVector SecurityDoor(int32 Site,int32 Side)
    {
        return Site>=35 ? FTierFourLayout::Door(Site,Side) : FTierThreeLayout::Door(Site,Side);
    }

    bool Officer(const AShadyportCharacter& Runner)
    {
        const auto* PS=Runner.GetPlayerState<AShadyportPlayerState>();
        return PS && PS->Profile==ShadyportCity::Police;
    }

    // Distances are positive on the side from which escape must always work.
    double Inside(const FVector& Offset,int32 Side)
    {
        return Side==1 ? -Offset.Y : Offset.Y;
    }

    bool CrossingIn(const FVector& Before,const FVector& After,int32 Side)
    {
        const double A=Inside(Before,Side),B=Inside(After,Side);
        if (A>0 || B<=0 || A< -250 || B>250) return false;
        const FVector At=FMath::Lerp(Before,After,-A/(B-A));
        return FMath::Abs(At.X)<=80 && At.Z>0 && At.Z<260;
    }

    // Local to the finished floor. The two views cover different aisles.
    struct FSecurityView { FVector Mount,Target; };
    FSecurityView Viewpoint(int32 Site,int32 Index)
    {
        static const FSecurityView Views[6][2]={
            {{{190,220,282},{-150,0,110}},{{650,520,282},{415,110,110}}},
            {{{200,-65,282},{-140,-250,110}},{{200,435,282},{-90,175,110}}},
            {{{0,-525,282},{-360,-230,110}},{{810,0,282},{-150,20,110}}},
            {{{200,-65,282},{-140,-250,110}},{{200,520,282},{-90,175,110}}},
            {{{425,405,282},{-330,240,110}},{{-425,-400,282},{335,-235,110}}},
            {{{625,-155,282},{85,-490,110}},{{605,265,282},{-180,165,110}}}
        };
        return Views[Site-31][Index];
    }
}

AHeistSecurity::AHeistSecurity()
{
    bReplicates=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
    Tags.Add(TEXT("Metal"));
}

AHeistSecurity* AHeistSecurity::Install(AShadyportHouse* Home)
{
    if (!IsValid(Home) || !Home->HasAuthority() || Home->SiteId<31 || Home->SiteId>36) return nullptr;
    if (Home->Security.IsValid()) return Home->Security.Get();
    const FTransform Pose=ShadyportMaps::Site(Home->GetWorld(),Home->SiteId,SecurityFloor(Home->SiteId));
    auto* Security=Home->GetWorld()->SpawnActorDeferred<AHeistSecurity>(StaticClass(),Pose,Home,nullptr,
        ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Security) return nullptr;
    Security->SiteId=Home->SiteId;
    Security->FinishSpawning(Pose);
    return Security;
}

void AHeistSecurity::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(AHeistSecurity,SiteId,COND_InitialOnly);
    DOREPLIFETIME(AHeistSecurity,StateBits);
    DOREPLIFETIME(AHeistSecurity,VaultPhase);
    DOREPLIFETIME(AHeistSecurity,DrillClock);
}

void AHeistSecurity::BeginPlay()
{
    Super::BeginPlay();
    if (SiteId<31 || SiteId>36) return;
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto Block=[this,Cube](FVector Position,FVector Size,FRotator Angle,const TCHAR* Finish)
    {
        auto* Part=NewObject<UStaticMeshComponent>(this);
        Part->SetupAttachment(GetRootComponent());
        Part->SetRelativeTransform(FTransform(Angle,Position,Size/100.));
        Part->SetStaticMesh(Cube);
        const FString Path=FString::Printf(TEXT("/Game/Shadyport/Art/Palette/M_%s.M_%s"),Finish,Finish);
        if (auto* Material=LoadObject<UMaterialInterface>(nullptr,*Path)) Part->SetMaterial(0,Material);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        Part->RegisterComponent();
        return Part;
    };
    const FVector Origin=SecurityFloor(SiteId);
    const int32 Count=SiteId==36 ? 4 : SiteId==31 ? 3 : 2;
    for (int32 Side=0;Side<Count;++Side)
    {
        const FVector At=SecurityDoor(SiteId,Side)-Origin;
        if (SiteId==36 && Side==2)
        {
            Doors.Add(Block(At+FVector(0,0,255),{160,8,10},FRotator::ZeroRotator,TEXT("steel")));
            GateBars.Add(Block(At+FVector(0,0,5),{160,8,10},FRotator::ZeroRotator,TEXT("steel")));
            for (int32 X=-70;X<=70;X+=20)
                GateBars.Add(Block(At+FVector(X,0,130),{5,6,240},FRotator::ZeroRotator,TEXT("steel")));
        }
        else Doors.Add(Block(At+FVector(0,0,130),{160,7,260},FRotator::ZeroRotator,TEXT("steel")));
        // Keep the reader on the jamb, outside the clear passage.
        if (SiteId==35 || (SiteId==36 && Side==1) || (SiteId==31 && Side==2))
            Block(At+FVector(90,Side==1 ? 12 : -12,110),{12,4,24},FRotator::ZeroRotator,TEXT("amber"));
    }
    if (SiteId==36 && GetNetMode()!=NM_DedicatedServer)
    {
        DrillLight=NewObject<UPointLightComponent>(this);
        DrillLight->SetupAttachment(GetRootComponent());
        DrillLight->SetRelativeLocation(SecurityDoor(36,3)-Origin+FVector(-95,-48,180));
        DrillLight->SetCastShadows(false);
        DrillLight->SetAttenuationRadius(400.f);
        DrillLight->SetIntensity(1600.f);
        DrillLight->RegisterComponent();
    }
    for (int32 I=0;I<2;++I)
    {
        const auto View=Viewpoint(SiteId,I);
        const FRotator Aim=(View.Target-View.Mount).Rotation();
        // Blender kit Camera, model 33. Both the housing and lens take hits.
        Cameras.Add(Block(View.Mount-Aim.Vector()*.48,{36.04,16,17},Aim,TEXT("steel")));
        Lenses.Add(Block(View.Mount+Aim.RotateVector({18.02,0,.85}),{.96,11.52,8.16},Aim,TEXT("road")));
    }
    ApplyVault(VaultPhase);
    if (HasAuthority())
    {
        CheckDoors();
        SetNetDormancy(DORM_DormantAll);
    }
}

bool AHeistSecurity::DoorOpen(int32 Side) const
{
    return Doors.IsValidIndex(Side) && ((StateBits & (1<<Side))!=0 ||
        (Side==2 && GateReady()) || (Side==3 && GoldReady()));
}

bool AHeistSecurity::CameraIntact(int32 Index) const
{
    return Cameras.IsValidIndex(Index) && (StateBits & (16<<Index))==0;
}

void AHeistSecurity::ApplyState()
{
    auto Enable=[](UStaticMeshComponent* Part,bool Active)
    {
        Part->SetVisibility(Active);
        Part->SetCollisionEnabled(Active ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
    };
    for (int32 I=0;I<Doors.Num();++I) Enable(Doors[I],!DoorOpen(I));
    for (auto& Bar:GateBars) Enable(Bar,!DoorOpen(2));
    for (int32 I=0;I<Cameras.Num();++I)
    {
        Enable(Cameras[I],CameraIntact(I));
        Enable(Lenses[I],CameraIntact(I));
    }
}

void AHeistSecurity::Publish(uint8 Next)
{
    if (Next==StateBits) return;
    FlushNetDormancy();
    StateBits=Next;
    ApplyState();
    ForceNetUpdate();
}

bool AHeistSecurity::GateReady() const
{
    return SiteId==36 && VaultPhase>=BayHeists::BankVault::GateOpen;
}

bool AHeistSecurity::GoldReady() const
{
    return SiteId==36 && VaultPhase==BayHeists::BankVault::Open;
}

bool AHeistSecurity::DrillJammed() const
{
    return SiteId==36 && VaultPhase==BayHeists::BankVault::Jammed;
}

double AHeistSecurity::DrillProgress() const
{
    using FVault=BayHeists::BankVault;
    if (GoldReady()) return FVault::Duration;
    if (DrillJammed()) return DrillClock;
    if (VaultPhase!=FVault::Drilling) return 0;
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    const double Now=GS ? GS->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
    return FMath::Clamp(Now-DrillClock,0.,double(FVault::Duration));
}

void AHeistSecurity::ApplyVault(uint8 OldPhase)
{
    ApplyState();
    if (!DrillLight) return;
    DrillLight->SetVisibility(VaultPhase>=BayHeists::BankVault::Drilling);
    DrillLight->SetLightColor(DrillJammed() ? FLinearColor::Red :
        GoldReady() ? FLinearColor::Green : FLinearColor(1.f,.48f,.05f));
    if (OldPhase==VaultPhase || (!DrillJammed() && !GoldReady()) || !ShadyportSfx::CanPlay(GetWorld())) return;
    const auto* Listener=UGameplayStatics::GetPlayerPawn(this,0);
    if (!Listener || FVector::DistSquared(Listener->GetActorLocation(),GetActorLocation())>FMath::Square(1800.)) return;
    if (auto* Cue=ShadyportSfx::Load(DrillJammed() ? TEXT("Ping") : TEXT("Chime")))
        UGameplayStatics::PlaySoundAtLocation(this,Cue,DrillLight->GetComponentLocation());
}

void AHeistSecurity::PublishVault()
{
    if (VaultPhase==Vault.State && DrillClock==Vault.Clock) return;
    FlushNetDormancy();
    const uint8 OldPhase=VaultPhase;
    VaultPhase=Vault.State;
    DrillClock=Vault.Clock;
    if (auto* Panel=DrillPanel.Get())
    {
        // The HUD may show the ETA. Only the vault, never the ordinary timed
        // furniture path in House::Check, owns completion and jam handling.
        Panel->OpeningUntil=Vault.State==BayHeists::BankVault::Drilling ?
            Vault.Clock+BayHeists::BankVault::Duration : 0.;
        Panel->ForceNetUpdate();
    }
    ApplyVault(OldPhase);
    ForceNetUpdate();
}

void AHeistSecurity::NotifyCrew(const FString& Message) const
{
    for (const auto& Member:Admitted)
        if (auto* Runner=Member.Get(); Runner && Permitted(*Runner))
            if (auto* PC=Cast<AShadyportPlayerController>(Runner->GetController()))
                PC->CityNotice(Message);
}

#if !UE_BUILD_SHIPPING
int32 AHeistSecurity::TestVaultSymbol(int32 Step) const
{
    if (!HasAuthority() || SiteId!=36 || !FParse::Param(FCommandLine::Get(),TEXT("HeistTest"))) return 0;
    const int32 Choice=Vault.Symbol(Step);
    return Choice ? 16+Choice : 0;
}
#endif

bool AHeistSecurity::UseVault(AShadyportCharacter& Runner,AShadyportFieldCache* Panel)
{
    if (!IsValid(Panel) || !Panel->CanReach(Runner)) return true;
    const int32 Index=Panel->FurnitureIndex;
    if (SiteId!=36 || (Index!=13 && Index!=14 && (Index<17 || Index>19))) return false;
    if (!Permitted(Runner) || Runner.Out()) return true;
    auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
    auto* Home=Cast<AShadyportHouse>(GetOwner());
    if (!Home || Home->Security.Get()!=this || !PC || PC->GetPawn()!=&Runner ||
        Panel->GetOwner()!=Home || Panel->HeistSite!=SiteId) return true;

    if (GoldReady())
    {
        PC->CityNotice(TEXT("Vault open / Collect the gold"));
        return true;
    }
    if (!GateReady())
    {
        if (Index==14 || (Index!=13 && !Vault.Cipher))
        {
            PC->CityNotice(TEXT("Read the code at the vault gate"),true);
            return true;
        }
        Home->Crime(Runner);
        // As in the city vault, show hundreds first and enter units first.
        // The code belongs to the site. Reading it again never resets a step.
        if (Index==13)
        {
            if (!Vault.Cipher)
                Vault.Cipher=100*FMath::RandRange(1,3)+10*FMath::RandRange(1,3)+FMath::RandRange(1,3);
        }
        else if (!Vault.Press(Index-16))
        {
            NotifyCrew(TEXT("Wrong sequence   /   Start again from the right"));
            return true;
        }
        if (Vault.State==BayHeists::BankVault::GateOpen)
        {
            PublishVault();
            NotifyCrew(TEXT("Gate open / Mount the drill"));
            return true;
        }
        const TCHAR* Symbols[]={TEXT(""),TEXT("LEFT"),TEXT("UP"),TEXT("RIGHT")};
        const FString Message=FString::Printf(TEXT("%s %s %s / Right to left / %d of 3"),
            Symbols[Vault.Symbol(2)],Symbols[Vault.Symbol(1)],Symbols[Vault.Symbol(0)],Vault.Decoded);
        if (Index==13) PC->CityNotice(Message);
        else NotifyCrew(Message);
        return true;
    }

    if (Index!=14)
    {
        PC->CityNotice(DrillJammed() ? TEXT("Drill jammed / Use the drill to restart") : TEXT("Gate open / Go to the drill"));
        return true;
    }
    const double Now=GetWorld()->GetTimeSeconds();
    if (Vault.State==BayHeists::BankVault::Drilling)
    {
        PC->CityNotice(FString::Printf(TEXT("Drill running / %d s left"),
            FMath::CeilToInt32(BayHeists::BankVault::Duration-DrillProgress())));
        return true;
    }
    const bool Restart=DrillJammed();
    if (Restart)
    {
        if (!Vault.Resume(Now)) return true;
    }
    else
    {
        int32 Stops=FMath::RandRange(0,3);
#if !UE_BUILD_SHIPPING
        if (FParse::Param(FCommandLine::Get(),TEXT("HeistTest"))) Stops=1;
#endif
        if (!Vault.Mount(Now,Stops,[PC](){return PC->SpendHeistTool(BayHeists::DrillKind);}))
        {
            PC->CityNotice(TEXT("Drill required"),true);
            return true;
        }
        DrillPanel=Panel;
    }
    Home->Crime(Runner);
    PublishVault();
    return true;
}

void AHeistSecurity::Lockdown()
{
    if (!HasAuthority()) return;
    bLocked=true;
    CheckDoors();
}

void AHeistSecurity::ResetSecurity()
{
    if (!HasAuthority()) return;
    bLocked=false;
    Previous.Reset();
    Admitted.Reset();
    if (SiteId==36)
    {
        Vault={};
        DrillPanel.Reset();
        PublishVault();
    }
    Publish(0);
    CheckDoors();
}

bool AHeistSecurity::Permitted(AShadyportCharacter& Runner) const
{
    if (!HasAuthority() || !Runner.Present() || Runner.Downed()) return false;
    const auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
    if (!PC) return false;
    if (SiteId>=35)
    {
        const FVector Local=GetActorTransform().InverseTransformPosition(Runner.GetActorLocation());
        return Admitted.Contains(&Runner) && ShadyportRoles::CanRob(Runner) &&
            FMath::Abs(Local.X)<(SiteId==35 ? 490 : 690) && Local.Z>0 && Local.Z<300 &&
            FMath::Abs(Local.Y)<(SiteId==35 ? 490 : 790);
    }
    if (SiteId==31)
    {
        const FVector Local=GetActorTransform().InverseTransformPosition(Runner.GetActorLocation());
        return Admitted.Contains(&Runner) && Local.X> -400 && Local.X<800 && Local.Z>0 && Local.Z<300 &&
            Local.Y>SecurityDoor(31,2).Y-SecurityFloor(31).Y && Local.Y<590;
    }
    return PC->FieldCarries(SiteId==34 ? BayHeists::PickKind : BayHeists::CrowbarKind);
}

bool AHeistSecurity::CanEnter(AShadyportCharacter& Runner,int32 Side) const
{
    if (SiteId==36 && Side>=2) return Side==2 ? GateReady() : GoldReady();
    if (bLocked) return false;
    if (Officer(Runner) || (SiteId==31 && Side!=2) || (SiteId==36 && Side==0)) return true;
    const auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
    if (SiteId>=35)
        return PC && ShadyportRoles::CanRob(Runner) &&
            PC->FieldCarries(uint8(BayHeists::TierFourEntry::For(SiteId,Side).Pass));
    if (SiteId!=31) return Permitted(Runner);
    return PC && ShadyportRoles::CanRob(Runner) && PC->FieldCarries(BayHeists::MedicalPass);
}

bool AHeistSecurity::Enter(AShadyportCharacter& Runner,int32 Side)
{
    if (!CanEnter(Runner,Side)) return false;
    if (Officer(Runner)) return true;
    auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
    auto* Home=Cast<AShadyportHouse>(GetOwner());
    if (SiteId>=35)
    {
        if (Side>=2 || !ShadyportRoles::CanRob(Runner)) return true;
        const auto* PS=Runner.GetPlayerState<AShadyportPlayerState>();
        if (!Home || !PC || !PS || Runner.Downed() || !Runner.OnFootNow()) return false;
        const auto Entry=BayHeists::TierFourEntry::For(SiteId,Side);
        if (Entry.Pass && !PC->SpendHeistTool(uint8(Entry.Pass))) return false;
        Admitted.Add(&Runner);
        if (Entry.Pass) if (auto* Dossier=UShadyportCaseWatch::Of(PC)) Dossier->Night.Enter(SiteId);
        auto& Alert=Home->Cycle.Alert;
        // Arm before Crime so the house can cancel the alarm during a blackout.
        // A second entrant never resets the deadline or replaces the offender.
        const bool Fresh=Entry.Arm(Alert,GetWorld()->GetTimeSeconds(),PS->GetPlayerId());
        Home->Crime(Runner);
        if (Fresh && Entry.Delay && Alert.State==BayHeists::Alarm::Pending)
            PC->CityNotice(FString::Printf(TEXT("Bank alarm in %d s"),Entry.Delay));
        return true;
    }
    if (Side!=2) return true;
    if (!Home || !PC || !PC->SpendHeistTool(BayHeists::MedicalPass)) return false;
    Admitted.Add(&Runner);
    Home->Crime(Runner);
    return true;
}

void AHeistSecurity::CheckDoors()
{
    if (!IsValid(GetOwner()))
    {
        Destroy();
        return;
    }
    if (SiteId==36 && Vault.Advance(GetWorld()->GetTimeSeconds()))
    {
        PublishVault();
        NotifyCrew(DrillJammed() ? TEXT("Drill jammed / Use the drill to restart") : TEXT("Vault open / Collect the gold"));
    }
    uint8 Next=StateBits & CameraMask;
    bool Nearby=false;
    for (auto It=Previous.CreateIterator();It;++It)
    {
        auto* Runner=It.Key().Get();
        if (!Runner || !Runner->Present() || !Runner->IsPlayerControlled() ||
            FVector::DistSquared(Runner->GetActorLocation(),GetActorLocation())>FMath::Square(1800.))
        {
            Admitted.Remove(It.Key());
            It.RemoveCurrent();
        }
    }

    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        auto* PC=It->Get();
        auto* Runner=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
        if (!Runner || !Runner->Present()) continue;
        if (FVector::DistSquared(Runner->GetActorLocation(),GetActorLocation())>FMath::Square(1800.)) continue;
        // Doors are measured in the building's own space, whichever way it faces.
        FVector Position=GetActorTransform().InverseTransformPosition(Runner->GetActorLocation());
        Nearby=true;
        const FVector* Last=Previous.Find(Runner);
        for (int32 Side=0;Side<Doors.Num();++Side)
        {
            const FVector Door=SecurityDoor(SiteId,Side)-SecurityFloor(SiteId);
            FVector Offset=Position-Door;
            // A shared open door is not proof of permission. Check each crossing,
            // including someone following a player who is leaving during lockdown.
            if (Last && DoorOpen(Side) && CrossingIn(*Last-Door,Offset,Side) && !Enter(*Runner,Side))
            {
                FVector Outside=*Last;
                Outside.Y=Door.Y+(Side==1 ? 1. : -1.)*55.;
                Runner->SetActorLocation(GetActorTransform().TransformPosition(Outside),false,nullptr,ETeleportType::TeleportPhysics);
                Position=GetActorTransform().InverseTransformPosition(Runner->GetActorLocation());
                Offset=Position-Door;
            }
            if (SiteId==31 && Side==2 && (Inside(Offset,Side)<=0 || Offset.X<=-400)) Admitted.Remove(Runner);
            if (SiteId>=35 && Side<2 && Inside(Offset,Side)<=0) Admitted.Remove(Runner);
            if (SiteId==36 && Side>=2 && CanEnter(*Runner,Side)) continue;
            if (Offset.Z<0 || Offset.Z>260 || FMath::Abs(Offset.X)>125 || FMath::Abs(Offset.Y)>175) continue;
            const double Depth=Inside(Offset,Side);
            // Do not close on a 40 cm capsule straddling a retracting panel.
            if (Depth>0 || (DoorOpen(Side) && Depth>=-46) || CanEnter(*Runner,Side))
                Next|=1<<Side;
        }
        Previous.Add(Runner,Position);
    }
    Publish(Next);
    GetWorldTimerManager().SetTimer(DoorTimer,this,&AHeistSecurity::CheckDoors,Nearby ? .04f : .25f,false);
}

void AHeistSecurity::Shot(AShadyportCharacter& Shooter,const FHitResult& Hit)
{
    if (!HasAuthority() || !Hit.bBlockingHit || Hit.GetActor()!=this) return;
    for (int32 I=0;I<Cameras.Num();++I)
    {
        if (!CameraIntact(I) || (Hit.GetComponent()!=Cameras[I].Get() && Hit.GetComponent()!=Lenses[I].Get())) continue;
        Publish(StateBits | (16<<I));
        // Only a surviving camera can witness the shot.
        if (auto* Home=Cast<AShadyportHouse>(GetOwner()); Home && ShadyportRoles::CanRob(Shooter))
            Home->Crime(Shooter);
        return;
    }
}

void AHeistSecurity::Observe(AShadyportCharacter& Runner)
{
    if (!HasAuthority() || !ShadyportRoles::CanRob(Runner)) return;
    const auto* Home=Cast<AShadyportHouse>(GetOwner());
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    if (const auto* Events=AHeistEvents::Find(GetWorld()); Events && Events->Blackout(GetActorLocation())) return;
    if (!Home || !GS || Home->CamerasOffUntil>GetWorld()->GetTimeSeconds()) return;
    const FVector Position=Runner.GetActorLocation();
    const FVector Target=Position+FVector(0,0,25);
    for (int32 I=0;I<Cameras.Num();++I)
    {
        if (!CameraIntact(I)) continue;
        const FVector From=Lenses[I]->GetComponentLocation();
        const FVector Delta=Target-From;
        if (Delta.SizeSquared()>FMath::Square(2400.) ||
            FVector::DotProduct(Lenses[I]->GetForwardVector(),Delta.GetSafeNormal())<.342) continue;
        FCollisionQueryParams Trace(SCENE_QUERY_STAT(HeistCamera),false,&Runner);
        Trace.AddIgnoredComponent(Cameras[I].Get());
        Trace.AddIgnoredComponent(Lenses[I].Get());
        if (GetWorld()->LineTraceTestByChannel(From,Target,ECC_Visibility,Trace) ||
            Caldera::Obscured(GetWorld(),From,Target)) continue;

        if (SiteId==31)
            if (auto* Player=Cast<AShadyportPlayerController>(Runner.GetController()))
                if (auto* Missions=Player->FindComponentByClass<UHeistMissions>()) Missions->Seen(31);
        for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        {
            auto* PC=Cast<AShadyportPlayerController>(It->Get());
            const auto* PS=PC ? PC->GetPlayerState<AShadyportPlayerState>() : nullptr;
            if (!PS || PS->Profile!=ShadyportCity::Police) continue;
            PC->Report=Position;
            PC->ReportUntil=GS->GetServerWorldTimeSeconds()+30.;
            PC->ForceNetUpdate();
        }
        return;
    }
}
