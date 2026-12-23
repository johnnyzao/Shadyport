#include "ShadyportHouse.h"
#include "HeistAudio.h"
#include "HouseDraw.h"
#include "TierOneLayout.h"
#include "TierOneLoot.h"
#include "TierTwoLayout.h"
#include "TierThreeLayout.h"
#include "TierFourLayout.h"
#include "Events/HeistEvents.h"
#include "Security/HeistSecurity.h"
#include "ShadyportTradeRules.h"
#include "Missions/HeistMissions.h"
#include "ShadyportCaseWatch.h"
#include "Net/UnrealNetwork.h"
#include "ShadyportCharacter.h"
#include "ShadyportConnection.h"
#include "ShadyportFieldCache.h"
#include "ShadyportGameMode.h"
#include "ShadyportGameState.h"
#include "ShadyportPlayerState.h"
#include "ShadyportCity.h"
#include "ShadyportMaps.h"
#include "EngineUtils.h"
#include "TimerManager.h"

AShadyportHouse::AShadyportHouse()
{
    bReplicates=true;
    bAlwaysRelevant=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
}

void AShadyportHouse::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(AShadyportHouse,SiteId,COND_InitialOnly);
    DOREPLIFETIME(AShadyportHouse,SitePoint);
    DOREPLIFETIME(AShadyportHouse,SiteStatus);
    DOREPLIFETIME(AShadyportHouse,SirenEnds);
}

void AShadyportHouse::BeginPlay()
{
    Super::BeginPlay();
    if (SiteId==37) return;
    TArray<FVector> Points;
    if (SiteId<BayHeists::TierOneCount) FTierOneLayout::Build(GetWorld(),SiteId,Points);
    else if (SiteId<=30) FTierTwoLayout::Build(GetWorld(),SiteId,Points);
    else if (SiteId<=34) FTierThreeLayout::Build(GetWorld(),SiteId,Points);
    else FTierFourLayout::Build(GetWorld(),SiteId,Points);
    if (!HasAuthority() || Points.Num()!=BayHeists::Containers(SiteId)) return;
    SitePoint=Points[0];
    if (SiteId>=31) Security=AHeistSecurity::Install(this);
    const TCHAR* Names[]={TEXT("Drawers"),TEXT("Double wardrobe"),TEXT("Small safe")};
    const TCHAR* Shop[]={TEXT("Cash register"),TEXT("Shop shelf"),TEXT("Small safe")};
    for (int32 I=0; I<Points.Num(); ++I)
    {
        FString Label=SiteId<6 ? Names[I] : SiteId>=15 ? TEXT("Street crate") : SiteId>=11 ? TEXT("ATM") :
            SiteId>=9 && I==2 ? TEXT("Workshop") : Shop[I];
        if (SiteId>=35) Label=UTF8_TO_TCHAR(BayHeists::TierFourName(SiteId,I));
        else if (SiteId>=31) Label=UTF8_TO_TCHAR(BayHeists::TierThreeName(SiteId,I));
        else if (SiteId>=25)
        {
            const TCHAR* Town[]={TEXT("Office desk"),TEXT("Wall safe"),TEXT("Double wardrobe"),TEXT("Alarm panel")};
            const TCHAR* Fabric[]={TEXT("Cash register"),TEXT("Silk rolls"),TEXT("Stockroom")};
            const TCHAR* Electronics[]={TEXT("Glass display"),TEXT("Phone cabinet"),TEXT("Camera server")};
            const TCHAR* Pawn[]={TEXT("Cash register"),TEXT("Glass display"),TEXT("Gun cabinet")};
            Label=SiteId<=27 ? Town[I] : SiteId==28 ? Fabric[I] : SiteId==29 ? Electronics[I] : Pawn[I];
        }
        if (SiteId>=6 && SiteId<9 && I==2) Label+=FString::Printf(TEXT(" %d"),SiteId-5);
        const auto Kind=SiteId>=11 ? AShadyportFieldCache::Crate :
            I==1 ? AShadyportFieldCache::Locker : AShadyportFieldCache::House;
        auto* Box=AShadyportFieldCache::Create(*GetWorld(),Kind,Points[I],Label,{},
            ShadyportMaps::Site(GetWorld(),SiteId,FVector::ZeroVector).Rotator());
        if (!Box) return;
        Box->SetOwner(this);
        Box->FurnitureIndex=I;
        Box->HeistSite=SiteId;
        Boxes.Add(Box);
    }
    Fill();
    for (const auto& Box : Boxes) if (Box.IsValid()) Box->SetNetDormancy(DORM_DormantAll);
    SetNetDormancy(DORM_DormantAll);
}

void AShadyportHouse::Publish(uint8 Status)
{
    if (SiteStatus==Status && Status!=2) return;
    if (Boxes.Num() && Boxes[0].IsValid() && BayHeists::HasSidePanel(SiteId,0))
        Boxes[0]->SetAlertLight(Status==2);
    FlushNetDormancy();
    SiteStatus=Status;
    SirenEnds=Status==2 && Cycle.Alert.State==BayHeists::Alarm::Loud ? AlertEnds : 0.;
    OnRep_Alarm();
    ForceNetUpdate();
}

void AShadyportHouse::Fill()
{
    static_assert(BayHeists::StockGrid::Stride==ShadyportFieldGrid::Columns &&
        BayHeists::StockGrid::Rows==ShadyportFieldGrid::Rows);
    auto* Game=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    if (!Game) return;
    ++LootCycle;
    OriginalUnits.Reset();
    KnownCodes.Reset();
    if (SiteId==33) RefreshCode();
    CloseAt=0;
    if (Security.IsValid()) Security->ResetSecurity();
    Cycle={};
    Cycle.HasSensor=SiteId<6 && FMath::RandRange(1,3)==1;
    const bool Vacant=SiteId>0 && SiteId<6 && FMath::RandRange(1,12)==1;
    AlertEnds=0;
    Publish(Vacant ? 1 : 0);
    if (Vacant) Cycle.RefillAt=GetWorld()->GetTimeSeconds()+BayHeists::Definition(SiteId).RefillSeconds;
    TArray<FShadyportFieldItem> Rolls[20];
    bool bWhole=true;
    for (int32 I=0; I<Boxes.Num(); ++I)
    {
        auto* Box=Boxes[I].Get();
        if (!Box) { bWhole=false; continue; }
        Box->Stock.Reset();
        Box->SetBare(false);
        Cycle.Locks[I].Open=Vacant;
        Box->SetFurnitureState(Vacant ? 2 : 0);
        if (Vacant) continue;
        const auto Rand=[](int Min,int Max){return FMath::RandRange(Min,Max);};
        const auto Put=[Game,&Roll=Rolls[I]](int Kind,int Count)
            {
                FShadyportFieldItem Item{Game->AllocateFieldItem(),uint8(Kind),0,false};
                Item.Count=Count;
                if (ShadyportFieldGrid::IsWeapon(Item.Kind))
                    Item.Rarity=ShadyportFieldGrid::LowestRarity(Item.Kind-ShadyportFieldGrid::WeaponBase);
                Roll.Add(Item);
            };
        if (SiteId<BayHeists::TierOneCount) BayHeists::RollTierOne(SiteId,I,Rand,Put);
        else if (SiteId<=30) BayHeists::RollTierTwo(SiteId,I,Rand,Put);
        else if (SiteId<=34) BayHeists::RollTierThree(SiteId,I,Rand,Put);
        else BayHeists::RollTierFour(SiteId,I,Rand,Put);
    }
    int32 Bare=Vacant || !bWhole ? INDEX_NONE :
        BayHeists::DrawBare(SiteId,[](int Min,int Max){return FMath::RandRange(Min,Max);});
#if !UE_BUILD_SHIPPING
    // Game tests count on every piece holding its own roll.
    if (FParse::Param(FCommandLine::Get(),TEXT("FullHouses"))) Bare=INDEX_NONE;
#endif
    if (Bare!=INDEX_NONE && !BayHeists::HandOver(SiteId,Bare,Rolls,ShadyportFieldGrid::Describe,ShadyportFieldGrid::StackLimit))
        Bare=INDEX_NONE;
    for (int32 I=0; I<Boxes.Num() && !Vacant; ++I)
    {
        auto* Box=Boxes[I].Get();
        if (!Box) continue;
        Box->Stock=MoveTemp(Rolls[I]);
        Box->SetBare(I==Bare);
        const int32 Cells=BayHeists::ContainerAt(SiteId,I).Cells;
        if (!ensure(BayHeists::ArrangeRoll(Cells,Box->Stock,ShadyportFieldGrid::Describe)))
        {
            Box->Stock.Reset();
            continue;
        }
        for (const auto& Item : Box->Stock) OriginalUnits.Add(Item.Id,Item.Count);
    }
    if (Vacant) GetWorldTimerManager().SetTimer(Maintenance,this,&AShadyportHouse::Check,5.f,true);
}

void AShadyportHouse::Crime(AShadyportCharacter& Runner,bool bTaken)
{
    auto* State=Runner.GetPlayerState<AShadyportPlayerState>();
    if (!HasAuthority() || !State) return;
    State->bWanted=true;
    if (SiteId==37) return;
    const double Now=GetWorld()->GetTimeSeconds();
    Cycle.Crime(State->GetPlayerId(),Now);
    Cycle.RefillAt=Now+BayHeists::Location(SiteId).RefillSeconds;
    if (SiteStatus==0) Publish(1);
    if (Cycle.Alert.State==BayHeists::Alarm::Idle && SiteId>=6 && SiteId<15 && (bTaken || SiteId>=11))
        Cycle.Alert={BayHeists::Alarm::Pending,Now+(SiteId>=11 ? 0. : 20.),State->GetPlayerId()};
    if (Cycle.Alert.State==BayHeists::Alarm::Idle && SiteId>=25 && SiteId<=30 && (SiteId<=27 || SiteId==29 || bTaken))
        Cycle.Alert={BayHeists::Alarm::Pending,Now+(SiteId<=27 ? 30. : SiteId==29 ? 0. : 20.),State->GetPlayerId()};
    const auto* Events=AHeistEvents::Find(GetWorld());
    const bool Offline=Events && Events->Blackout(SitePoint);
    if (!Offline && Security.IsValid()) Security->Observe(Runner);
    if (Cycle.Alert.State==BayHeists::Alarm::Idle && SiteId>=31 && SiteId<=36 &&
        (SiteId!=31 || Opening[0].Get()==Runner.GetController()))
        Cycle.Alert={BayHeists::Alarm::Pending,Now+(SiteId==31 || SiteId==34 ? 15. : 0.),State->GetPlayerId()};
    if (Offline) Cycle.Alert={};
    if (!GetWorldTimerManager().IsTimerActive(Maintenance))
        GetWorldTimerManager().SetTimer(Maintenance,this,&AShadyportHouse::Check,1.f,true);
}

bool AShadyportHouse::AdminCommand(int32 Action,AShadyportCharacter& Runner)
{
    const auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
    if (!HasAuthority() || !PC || !PC->AdminMode() || PC->GetWorld()!=GetWorld() ||
        SiteId<0 || SiteId>=37 || Action<0 || Action>2) return false;
    if (Action==0)
    {
        const auto* Events=AHeistEvents::Find(GetWorld());
        if (Events && Events->Protects(SiteId)) return false;
        for (const auto& User : Opening) if (User.IsValid()) return false;
        GetWorldTimerManager().ClearTimer(Maintenance);
        CamerasOffUntil=0;
        Fill();
        return true;
    }
    const double Now=GetWorld()->GetTimeSeconds();
    Cycle.Alert={};
    Cycle.Alert.State=Action==1 ? BayHeists::Alarm::Loud : BayHeists::Alarm::Closed;
    AlertEnds=Action==1 ? Now+90 : 0;
    CloseAt=Action==1 && SiteId>=31 ? Now+60 : 0;
    Publish(Action==1 ? 2 : 1);
    Cycle.RefillAt=FMath::Max(double(Cycle.RefillAt),Now+BayHeists::Location(SiteId).RefillSeconds);
    if (!GetWorldTimerManager().IsTimerActive(Maintenance))
        GetWorldTimerManager().SetTimer(Maintenance,this,&AShadyportHouse::Check,1.f,true);
    return true;
}

bool AShadyportHouse::Emptied() const
{
    for (const auto& Box : Boxes) if (!Box.IsValid() || Box->Stock.Num()) return false;
    return true;
}

void AShadyportHouse::DisableControl()
{
    if (SiteId==29)
    {
        for (TActorIterator<AShadyportHouse> It(GetWorld());It;++It)
            if (FVector::DistSquared(SitePoint,It->SitePoint)<=FMath::Square(20000.))
                It->CamerasOffUntil=GetWorld()->GetTimeSeconds()+180;
    }
    else if (Cycle.Alert.State==BayHeists::Alarm::Pending || Cycle.Alert.State==BayHeists::Alarm::Idle)
        Cycle.Alert.State=BayHeists::Alarm::Closed;
}

void AShadyportHouse::Check()
{
    const double Now=GetWorld()->GetTimeSeconds();
    if (!Boxes.Num() || !Boxes[0].IsValid()) return;
    const FVector Point=Boxes[0]->GetActorLocation();
    for (int32 Index=0;Index<Boxes.Num();++Index)
    {
        auto* Box=Boxes[Index].Get();
        if (!Box || !Box->bDrilling || Now<Box->OpeningUntil) continue;
        auto& Lock=Cycle.Locks[Index];
        Lock.Open=true;
        Lock.Progress=BayHeists::ContainerAt(SiteId,Index).OpenSeconds;
        Lock.Release(Now);
        Box->SetFurnitureState(Box->Stock.IsEmpty() ? 2 : 1);
    }
    const auto* Events=AHeistEvents::Find(GetWorld());
    if (Events && Events->Blackout(SitePoint))
    {
        Cycle.Alert={};
        CloseAt=0;
        if (SiteStatus==2) Publish(1);
    }
    if (Cycle.NotifyPolice(Now))
    {
        AlertEnds=Now+90;
        if (SiteId==32 || SiteId==35) Cycle.Alert.State=BayHeists::Alarm::Loud;
        if (SiteId>=31) CloseAt=Now+60;
        Publish(2);
        UShadyportCaseWatch::Raised(*this);
        for (TActorIterator<AShadyportPlayerController> It(GetWorld());It;++It)
        {
            const auto* Officer=It->GetPlayerState<AShadyportPlayerState>();
            if (!Officer || Officer->Profile!=ShadyportCity::Police) continue;
            CloseAt=0;
            if (auto* Missions=It->FindComponentByClass<UHeistMissions>()) Missions->Alarm(SiteId);
            if (SiteId<31 || It->ReportUntil<=Now || FVector::DistSquared(It->Report,SitePoint)>FMath::Square(2000.))
            {
                It->Report=Point;
                It->ReportUntil=GetWorld()->GetGameState<AShadyportGameState>()->GetServerWorldTimeSeconds()+30;
            }
            It->CityNotice(SiteId<6 ? TEXT("Silent alarm / Small House") : SiteId<9 ?
                TEXT("Alarm / Corner Store") : SiteId<11 ? TEXT("Alarm / Gas Station") : SiteId<15 ? TEXT("Alarm / ATM") :
                SiteId<=27 ? TEXT("Alarm / Townhouse") : SiteId==28 ? TEXT("Alarm / Fabric Shop") :
                SiteId==29 ? TEXT("Alarm / Electronics Store") : SiteId==30 ? TEXT("Alarm / Pawn Shop") :
                SiteId==31 ? TEXT("Alarm / Hospital") : SiteId==32 ? TEXT("Alarm / Jewelry Store") :
                SiteId==33 ? TEXT("Alarm / Dock Warehouse") : SiteId==34 ? TEXT("Alarm / Marina Yacht") :
                SiteId==35 ? TEXT("Alarm / Police Station") : TEXT("Alarm / Bay Bank"));
        }
    }
    if (SiteId==36 && SiteStatus==2 && Cycle.Alert.State==BayHeists::Alarm::Silent &&
        Now>=Cycle.Alert.Due+15)
    {
        FlushNetDormancy();
        Cycle.Alert.State=BayHeists::Alarm::Loud;
        AlertEnds=Now+90;
        SirenEnds=AlertEnds;
        OnRep_Alarm();
        ForceNetUpdate();
    }
    if (CloseAt>0 && Now>=CloseAt)
    {
        CloseAt=0;
        if (Security.IsValid()) Security->Lockdown();
    }
    if (SiteStatus==2 && Now>=AlertEnds)
    {
        Cycle.Alert.State=BayHeists::Alarm::Closed;
        Publish(1);
    }
    if (Now<Cycle.RefillAt || (Events && Events->Protects(SiteId))) return;
    for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
        if (It->IsPlayerControlled() && !Cycle.CanRefill(Now,FVector::Dist(It->GetActorLocation(),Point))) return;
    GetWorldTimerManager().ClearTimer(Maintenance);
    Fill();
}

bool AShadyportHouse::Permitted(AShadyportCharacter& Runner) const
{
    return SiteId<31 || SiteId==37 || (Security.IsValid() && Security->Permitted(Runner));
}

bool AShadyportHouse::Resolve(AShadyportCharacter& Officer)
{
    auto* PC=Cast<AShadyportPlayerController>(Officer.GetController());
    const auto* PS=Officer.GetPlayerState<AShadyportPlayerState>();
    if (!HasAuthority() || !PC || !PC->bHasBase || !PS || PS->Profile!=ShadyportCity::Police ||
        SiteStatus!=2 || Cycle.Alert.Offender<0 || PS->GetPlayerId()==Cycle.Alert.Offender) return false;
    for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
    {
        const auto* Suspect=It->GetPlayerState<AShadyportPlayerState>();
        if (Suspect && Suspect->Profile==ShadyportCity::Thief && Suspect->bWanted && !It->Out() &&
            FVector::DistSquared(It->GetActorLocation(),SitePoint)<FMath::Square(2000.)) return false;
    }
    Cycle.Alert.State=BayHeists::Alarm::Closed;
    CloseAt=0;
    Publish(1);
    PC->Wallet.Credits+=FMath::Min(200,ShadyportTrade::Limit-PC->Wallet.Credits);
    PC->ClientStatement(PC->Wallet.Encode(),-2,0);
    return true;
}

#if !UE_BUILD_SHIPPING
void AShadyportHouse::TestLockdown()
{
    if (HasAuthority() && CloseAt>0 && SiteStatus==2)
    {
        CloseAt=GetWorld()->GetTimeSeconds();
        Check();
    }
}
#endif

void AShadyportHouse::OnRep_Alarm()
{
    GetWorldTimerManager().ClearTimer(SirenTimer);
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    const double Remaining=SirenEnds-(GS ? GS->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds());
    if (Remaining<=0)
    {
        BayHeists::Audio::StopAlarm(Siren.Get());
        Siren.Reset();
        return;
    }
    SetActorLocation(SitePoint);
    if (!Siren.IsValid()) Siren=BayHeists::Audio::StartAlarm(this);
    GetWorldTimerManager().SetTimer(SirenTimer,this,&AShadyportHouse::OnRep_Alarm,float(Remaining+.02),false);
}

void AShadyportHouse::EndPlay(const EEndPlayReason::Type Reason)
{
    GetWorldTimerManager().ClearTimer(SirenTimer);
    BayHeists::Audio::StopAlarm(Siren.Get());
    Siren.Reset();
    Super::EndPlay(Reason);
}

void AShadyportHouse::RefreshCode()
{
    if (!HasAuthority() || SiteId!=33) return;
    KnownCodes.Reset();
    DispatchCode=1000+(FMath::Max(0,DispatchCode-1000)+FMath::RandRange(1,8999))%9000;
}

bool AShadyportHouse::GrantCode(AShadyportCharacter& Runner)
{
    auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
    const auto* PS=Runner.GetPlayerState<AShadyportPlayerState>();
    if (!HasAuthority() || SiteId!=33 || !PC || !PS || !DispatchCode) return false;
    KnownCodes.Add(PS->GetPlayerId(),DispatchCode);
    PC->CityNotice(FString::Printf(TEXT("Shipping code %04d"),DispatchCode));
    return true;
}

bool AShadyportHouse::AddEventLoot(int32 Index,uint8 Kind,int32 Count)
{
    if (!HasAuthority() || !Boxes.IsValidIndex(Index) || Count<=0 ||
        Count>ShadyportFieldGrid::StackLimit(Kind)) return false;
    auto* Box=Boxes[Index].Get();
    auto* Game=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    if (!Box || !Game) return false;
    const auto Shape=ShadyportFieldGrid::Describe(Kind);
    BayHeists::StockGrid Grid{BayHeists::ContainerAt(SiteId,Index).Cells};
    if (!Grid.Read(Box->Stock,ShadyportFieldGrid::Describe)) return false;
    const int32 At=Grid.FirstFit(Shape.Width,Shape.Height);
    if (At<0) return false;
    FShadyportFieldItem Item{Game->AllocateFieldItem(),Kind,0,false};
    Item.Count=Count;
    if (!ShadyportFieldGrid::Insert(Box->Stock,Item,At)) return false;
    OriginalUnits.Add(Item.Id,Count);
    // A mission prop brings a bare piece back into play.
    Box->SetBare(false);
    if (Cycle.Locks[Index].Open) Box->SetFurnitureState(1);
    return true;
}
