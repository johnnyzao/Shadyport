#include "HeistEvents.h"
#include "EventRules.h"
#include "HeistParkedVan.h"
#include "Heists/ShadyportHouse.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportFieldCache.h"
#include "ShadyportGameMode.h"
#include "ShadyportMaps.h"
#include "ShadyportGameState.h"
#include "ShadyportRoles.h"
#include "ShadyportText.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace CityEvents=BayHeists::Events;

namespace
{
    AShadyportHouse* HouseAt(UWorld* World,int32 Site)
    {
        for (TActorIterator<AShadyportHouse> It(World);It;++It)
            if (It->SiteId==Site && !It->SitePoint.IsZero()) return *It;
        return nullptr;
    }

    AShadyportFieldCache* CacheAt(UWorld* World,int32 Site,int32 Furniture)
    {
        for (TActorIterator<AShadyportFieldCache> It(World);It;++It)
            if (It->HeistSite==Site && It->FurnitureIndex==Furniture) return *It;
        return nullptr;
    }

    bool Available(const AShadyportHouse* Site,const AShadyportFieldCache* Box)
    {
        constexpr int32 Slot=CityEvents::LotIndex;
        return Site && Box && Box->GetOwner()==Site && !Site->Cycle.Locks[Slot].Open &&
            !Site->Opening[Slot].IsValid() && !Box->bDrilling && Box->OpeningUntil==0;
    }

    bool ParkingFree(UWorld* World,int32 Stop,FVector& Ground)
    {
        const FTransform At=ShadyportMaps::Parking(World,Stop);
        Ground=At.GetLocation();
        // Include the rear safe and the interaction space behind it.
        const FVector Centre=At.TransformPosition(FVector(-100,0,120));
        const auto Space=FCollisionShape::MakeBox(FVector(380,115,117));
        return !World->OverlapBlockingTestByChannel(Centre,At.GetRotation(),ECC_Pawn,Space);
    }
}

AHeistEvents::AHeistEvents()
{
    bReplicates=true;
    bAlwaysRelevant=true;
    SetNetUpdateFrequency(1.f);
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
}

void AHeistEvents::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AHeistEvents,Index);
    DOREPLIFETIME(AHeistEvents,Variant);
    DOREPLIFETIME(AHeistEvents,TargetPoint);
    DOREPLIFETIME(AHeistEvents,Deadline);
    DOREPLIFETIME(AHeistEvents,bStarted);
}

AHeistEvents* AHeistEvents::Find(UWorld* World)
{
    if (World)
        for (TActorIterator<AHeistEvents> It(World);It;++It) return *It;
    return nullptr;
}

void AHeistEvents::BeginPlay()
{
    Super::BeginPlay();
    if (HasAuthority()) Schedule();
}

void AHeistEvents::EndPlay(const EEndPlayReason::Type Reason)
{
    GetWorldTimerManager().ClearAllTimersForObject(this);
    if (HasAuthority() && Reason==EEndPlayReason::Destroyed) Finish();
    Super::EndPlay(Reason);
}

double AHeistEvents::Now() const
{
    const auto* State=GetWorld()->GetGameState<AShadyportGameState>();
    return State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
}

int32 AHeistEvents::Active() const
{
    return CityEvents::Running(Index,bStarted,Deadline,Now()) ? Index : CityEvents::None;
}

int32 AHeistEvents::Bonus(uint8 Kind,int32 BaseCredits) const
{
    return CityEvents::Extra(Active(),Variant,Kind,BaseCredits);
}

bool AHeistEvents::Blackout(FVector Point) const
{
    return CityEvents::Outage(Active(),FVector::DistSquared2D(TargetPoint,Point));
}

bool AHeistEvents::ShipmentActive() const
{
    return Active()==CityEvents::Shipment;
}

bool AHeistEvents::Protects(int32 SiteId) const
{
    return SiteId>=0 && CityEvents::Target(Active())==SiteId;
}

void AHeistEvents::ReadCode(AShadyportCharacter& Runner,AShadyportFieldCache& Box)
{
    if (!HasAuthority() || !CityEvents::Clue(Active(),Variant,Box.HeistSite,Box.FurnitureIndex) ||
        ClueBox.Get()!=&Box || !Home.IsValid() || Runner.Out() || Runner.Downed() ||
        !ShadyportRoles::CanRob(Runner) || !Box.CanReach(Runner)) return;
    const auto* Street=Cast<AShadyportHouse>(Box.GetOwner());
    if (Street && Street->Cycle.Locks[0].Open) Home->GrantCode(Runner);
}

FString AHeistEvents::EventName(int32 EventIndex)
{
    switch (EventIndex)
    {
    case CityEvents::ArmouredVan: return TEXT("Armoured Van");
    case CityEvents::Blackout: return TEXT("Blackout");
    case CityEvents::HotGoods: return TEXT("Hot Goods");
    case CityEvents::AuctionNight: return TEXT("Auction Night");
    case CityEvents::Shipment: return TEXT("Shipment");
    default: return {};
    }
}

FString AHeistEvents::Bulletin() const
{
    switch (Index)
    {
    case CityEvents::ArmouredVan:
        return FString::Printf(TEXT("Armoured Van near %s / Drill 60 s / 10,000"),ShadyportMaps::ParkingName(GetWorld(),Variant));
    case CityEvents::Blackout:
        return FString::Printf(TEXT("Blackout / No cameras or alarms within 200 m of %s"),ShadyportMaps::BlackoutName(GetWorld(),Variant));
    case CityEvents::HotGoods:
    {
        const TCHAR* Goods[]={TEXT("Electronics"),TEXT("Jewellery"),TEXT("Medical supplies")};
        static_assert(UE_ARRAY_COUNT(Goods)==CityEvents::Categories);
        return FString::Printf(TEXT("Hot Goods / %s +50%% at the dock"),Goods[Variant]);
    }
    case CityEvents::AuctionNight: return TEXT("Auction Night / Gold item in the Pawn Shop gun cabinet");
    case CityEvents::Shipment:
        return FString::Printf(TEXT("Shipment / Dock Warehouse / Code in street crate %d"),Variant+1);
    default: return {};
    }
}

FString AHeistEvents::Summary() const
{
    const int32 Seconds=FMath::CeilToInt32(Deadline-Now());
    if (Seconds<=0 || !CityEvents::Valid(Index)) return {};
    if (!bStarted) return ShadyportText::Show(FString::Printf(TEXT("In %d s / %s"),Seconds,*Bulletin()));
    return FString::Printf(TEXT("%d:%02d  %s"),Seconds/60,Seconds%60,*ShadyportText::Show(Bulletin()));
}

bool AHeistEvents::Marker(FVector& Point) const
{
    if (!CityEvents::Valid(Index) || Index==CityEvents::HotGoods || Deadline<=Now()) return false;
    Point=TargetPoint;
    return true;
}

void AHeistEvents::Announce()
{
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("HeistCycleTest")))
        UE_LOG(LogTemp,Display,TEXT("HEIST_CYCLE phase=%s event=%d time=%.3f deadline=%.3f lot=%d"),
            (bStarted ? TEXT("start") : TEXT("warn")),Index,Now(),Deadline,LotId);
#endif
    ForceNetUpdate();
    // Leave the RPC in English. Each recipient translates in their own HUD.
    const FString Message=bStarted ? Bulletin() : FString::Printf(TEXT("In %d s / %s"),CityEvents::Warning,*Bulletin());
    for (TActorIterator<AShadyportPlayerController> It(GetWorld());It;++It) It->CityNotice(Message);
}

void AHeistEvents::Schedule()
{
    const int32 Gap=FMath::RandRange(CityEvents::MinimumGap,CityEvents::MaximumGap);
    GetWorldTimerManager().SetTimer(Rotation,this,&AHeistEvents::Warn,float(CityEvents::NextWarning(0,Gap)),false);
}

void AHeistEvents::Warn()
{
    const int32 First=FMath::RandHelper(CityEvents::Count);
    for (int32 I=0;I<CityEvents::Count;++I)
    {
        if (!Prepare((First+I)%CityEvents::Count)) continue;
        Deadline=Now()+CityEvents::Warning;
        Announce();
        GetWorldTimerManager().SetTimer(Transition,this,&AHeistEvents::Start,float(CityEvents::Warning),false);
        return;
    }
    Schedule();
}

void AHeistEvents::AdminStart(int32 EventIndex)
{
    if (!HasAuthority() || !CityEvents::Valid(EventIndex) || Active()==EventIndex) return;
    Finish();
    if (Prepare(EventIndex)) Start();
    else Schedule();
}

bool AHeistEvents::Prepare(int32 EventIndex)
{
    if (EventIndex==CityEvents::ArmouredVan)
    {
        constexpr int32 Count=UE_ARRAY_COUNT(CityEvents::Parking);
        Variant=CityEvents::Select(FMath::RandHelper(Count),Count,
            [this](int32 Stop){return ParkingFree(GetWorld(),Stop,TargetPoint);});
        if (Variant==INDEX_NONE) return false;
    }
    else if (EventIndex==CityEvents::Blackout)
    {
        Variant=FMath::RandHelper(UE_ARRAY_COUNT(CityEvents::ZoneSites));
        const auto* Centre=HouseAt(GetWorld(),ShadyportMaps::BlackoutSite(GetWorld(),Variant));
        if (!Centre) return false;
        TargetPoint=Centre->SitePoint;
    }
    else if (EventIndex==CityEvents::HotGoods) Variant=FMath::RandHelper(CityEvents::Categories);
    else
    {
        const int32 Site=CityEvents::Target(EventIndex);
        auto* Building=HouseAt(GetWorld(),Site);
        auto* Box=CacheAt(GetWorld(),Site,CityEvents::LotIndex);
        if (!Available(Building,Box)) return false;
        if (EventIndex==CityEvents::Shipment)
        {
            Variant=CityEvents::Select(FMath::RandHelper(CityEvents::Crates),CityEvents::Crates,[this](int32 Crate)
            {
                ClueBox=CacheAt(GetWorld(),CityEvents::FirstCrate+Crate,0);
                return ClueBox.IsValid() && Cast<AShadyportHouse>(ClueBox->GetOwner());
            });
            if (Variant==INDEX_NONE) return false;
        }
        Home=Building;
        Prize=Box;
        TargetPoint=Box->GetActorLocation();
    }
    Index=EventIndex;
    return true;
}

void AHeistEvents::Start()
{
    // The next interval runs from the start, even if the loot is taken early.
    Schedule();
    if ((Index==CityEvents::ArmouredVan && !ParkVan()) ||
        ((Index==CityEvents::Shipment || Index==CityEvents::AuctionNight) && !AddLot()))
    {
        Finish();
        for (TActorIterator<AShadyportPlayerController> It(GetWorld());It;++It)
            It->CityNotice(TEXT("City event cancelled. Target unavailable."));
        return;
    }
    bStarted=true;
    const int32 Duration=CityEvents::Duration(Index);
    Deadline=Now()+Duration;
    GetWorldTimerManager().SetTimer(Transition,this,&AHeistEvents::Finish,float(Duration),false);
    if (Prize.IsValid()) GetWorldTimerManager().SetTimer(Watch,this,&AHeistEvents::CheckLot,.5f,true);
    Announce();
}

bool AHeistEvents::AddLot()
{
    if (!Available(Home.Get(),Prize.Get())) return false;
    const bool Shipping=Index==CityEvents::Shipment;
    if (Shipping && !ClueBox.IsValid()) return false;
    if (!CityEvents::StockLot(Index,[this](int32 Kind)
        {return Home->AddEventLoot(CityEvents::LotIndex,uint8(Kind),1);})) return false;
    // AddEventLoot appends a fresh, server-allocated stack. Never remove by kind:
    // another player may put an identical valuable into the same box.
    LotId=Prize->Stock.Last().Id;
    PreviousTitle=Prize->Title;
    Prize->Title=Shipping ? TEXT("Shipment container") : TEXT("Auction cabinet");
    Prize->ForceNetUpdate();
    if (Shipping) Home->RefreshCode();
    return true;
}

bool AHeistEvents::ParkVan()
{
    auto* Game=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    if (!Game) return false;
    // Someone may have parked in the announced spot during the warning.
    if (!ParkingFree(GetWorld(),Variant,TargetPoint) && !Prepare(CityEvents::ArmouredVan)) return false;
    const FTransform Pose=ShadyportMaps::Parking(GetWorld(),Variant);
    const FVector Rear=Pose.TransformPosition(FVector(-298,0,50));
    auto* Building=GetWorld()->SpawnActorDeferred<AShadyportHouse>(AShadyportHouse::StaticClass(),
        Pose,this,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Building) return false;
    Building->SiteId=CityEvents::VanSite;
    Building->SitePoint=Rear;
    Building->SetNetUpdateFrequency(1.f);
    Building->FinishSpawning(Pose);
    Home=Building;
    Van=GetWorld()->SpawnActor<AHeistParkedVan>(TargetPoint,Pose.Rotator());
    if (!Van.IsValid()) return false;
    FShadyportFieldItem Notes{Game->AllocateFieldItem(),ShadyportFieldGrid::Cash,0,false};
    Notes.Count=CityEvents::VanCash;
    auto* Safe=AShadyportFieldCache::Create(*GetWorld(),AShadyportFieldCache::Crate,Rear,
        TEXT("Armoured Van"),{Notes},FRotator(0,Pose.Rotator().Yaw+180,0));
    if (!Safe) return false;
    Safe->SetOwner(Building);
    Safe->HeistSite=CityEvents::VanSite;
    Safe->FurnitureIndex=0;
    Safe->SetFurnitureState(0);
    Building->OriginalUnits.Add(Notes.Id,Notes.Count);
    LotId=Notes.Id;
    Prize=Safe;
    return true;
}

void AHeistEvents::CheckLot()
{
    if (!Home.IsValid() || !Prize.IsValid() || Home->OriginalUnits.FindRef(LotId)<=0 ||
        !Prize->Stock.ContainsByPredicate([this](const FShadyportFieldItem& Item){return Item.Id==LotId;}) ||
        (Index==CityEvents::Shipment && !ClueBox.IsValid()) ||
        (Index==CityEvents::ArmouredVan && !Van.IsValid()))
    {
        Finish();
        return;
    }
    if (Index!=CityEvents::ArmouredVan) return;
    // The shared interaction mounts and spends the drill. Site 37 has no
    // regular house maintenance, so finish the same lock even after disconnect.
    auto& Lock=Home->Cycle.Locks[0];
    const double Time=GetWorld()->GetTimeSeconds();
    if (CityEvents::DrillReady(Prize->bDrilling,Prize->OpeningUntil,Time))
    {
        Lock.Open=true;
        Lock.Progress=CityEvents::VanDrill;
        Lock.Release(Time);
        Prize->SetFurnitureState(1);
    }
    if (Lock.Open) Van->Unlock();
}

void AHeistEvents::Finish()
{
    GetWorldTimerManager().ClearTimer(Transition);
    GetWorldTimerManager().ClearTimer(Watch);
    if (Index==CityEvents::ArmouredVan)
    {
        if (Prize.IsValid()) Prize->Destroy();
        if (Van.IsValid()) Van->Destroy();
        if (Home.IsValid()) Home->Destroy();
    }
    else if (bStarted && Home.IsValid() && LotId!=INDEX_NONE)
    {
        if (Prize.IsValid())
        {
            Prize->Title=PreviousTitle;
            const int32 Remaining=Home->OriginalUnits.FindRef(LotId);
            Prize->Stock.RemoveAll([this,Remaining](const FShadyportFieldItem& Item)
                {return CityEvents::Outstanding(LotId,Item.Id,Remaining);});
            Prize->Expose();
            if (Home->Cycle.Locks[CityEvents::LotIndex].Open && Prize->Stock.IsEmpty()) Prize->SetFurnitureState(2);
            Prize->ForceNetUpdate();
        }
        Home->OriginalUnits.Remove(LotId);
        if (Index==CityEvents::Shipment) Home->RefreshCode();
    }
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("HeistCycleTest")))
        UE_LOG(LogTemp,Display,TEXT("HEIST_CYCLE phase=%s event=%d time=%.3f deadline=%.3f lot=%d"),
            TEXT("finish"),Index,Now(),Deadline,LotId);
#endif
    Home.Reset();
    Prize.Reset();
    ClueBox.Reset();
    Van.Reset();
    PreviousTitle.Reset();
    LotId=INDEX_NONE;
    Index=INDEX_NONE;
    Variant=0;
    TargetPoint=FVector::ZeroVector;
    Deadline=0;
    bStarted=false;
    ForceNetUpdate();
}
