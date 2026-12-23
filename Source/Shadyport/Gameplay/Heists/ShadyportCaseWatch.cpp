#include "ShadyportCaseWatch.h"
#include "HeistCatalog.h"
#include "Security/HeistSecurity.h"
#include "ShadyportAlpha.h"
#include "ShadyportCar.h"
#include "ShadyportCharacter.h"
#include "ShadyportCity.h"
#include "ShadyportConnection.h"
#include "ShadyportFieldCache.h"
#include "ShadyportFieldGrid.h"
#include "ShadyportGameState.h"
#include "ShadyportHouse.h"
#include "ShadyportMaps.h"
#include "ShadyportPlayerState.h"
#include "ShadyportRecord.h"

namespace
{
    // Centimetres. Far from an alarm or a robbed place, and the two quays of Porto/Gaia: the river lies between them.
    constexpr double Clear=20000,PortoQuay=41800,GaiaQuay=63200,Island=-45000;
}

UShadyportCaseWatch::UShadyportCaseWatch()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.TickInterval=.5f;
    SetIsReplicatedByDefault(true);
}

void UShadyportCaseWatch::BeginPlay()
{
    Super::BeginPlay();
    SetComponentTickEnabled(GetOwner()->HasAuthority());
}

AShadyportPlayerController* UShadyportCaseWatch::Controller() const { return Cast<AShadyportPlayerController>(GetOwner()); }

UShadyportCaseWatch* UShadyportCaseWatch::Of(const AController* Player)
{
    const auto* PC=Cast<AShadyportPlayerController>(Player);
    if (!PC || !PC->HasAuthority() || !PC->bHasBase) return nullptr;
    const auto* PS=PC->GetPlayerState<AShadyportPlayerState>();
    const auto* GS=PC->GetWorld()->GetGameState<AShadyportGameState>();
    if (!PS || PS->Profile!=ShadyportCity::Thief || !GS || !GS->bCity || GS->Block || GS->bAlpha ||
        ShadyportAlpha::Equips(PC->GetWorld())) return nullptr;
    return PC->FindComponentByClass<UShadyportCaseWatch>();
}

UShadyportCaseWatch* UShadyportCaseWatch::Of(const AShadyportCharacter& Runner) { return Of(Runner.GetController()); }

void UShadyportCaseWatch::Raised(AShadyportHouse& Home)
{
    for (auto It=Home.GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        const auto* PC=It->Get();
        const auto* PS=PC ? PC->GetPlayerState<AShadyportPlayerState>() : nullptr;
        if (!PS || PS->GetPlayerId()!=Home.Cycle.Alert.Offender) continue;
        if (auto* Dossier=Of(PC))
        {
            Dossier->Night.Raise(Home.SiteId,Home.LootCycle);
            Dossier->Alarm=&Home;
        }
        return;
    }
}

void UShadyportCaseWatch::Took(AShadyportHouse& Home,AShadyportFieldCache& Box,uint8 Kind)
{
    if (Home.SiteId<0 || Home.SiteId>=BayHeists::SiteCount || Box.FurnitureIndex==INDEX_NONE) return;
    FTaken& Entry=Taken.AddDefaulted_GetRef();
    Entry.Home=&Home;
    Entry.Box=&Box;
    Entry.What.Site=Home.SiteId;
    Entry.What.Box=Box.FurnitureIndex;
    Entry.What.Kind=Kind;
    if (ShadyportRecord::TrophyOf(Kind,Home.SiteId)>=0) Places.Add(Home.SiteId,&Home);
    Entry.What.Cycle=Home.LootCycle;
    Entry.What.bAlarm=Home.SiteStatus==2;
    Entry.What.bCamerasOff=Home.CamerasOffUntil>GetWorld()->GetTimeSeconds();
    // A drilled box opens by itself: taking from it counts as opening it.
    Night.Open(Home.SiteId,Box.FurnitureIndex,Home.LootCycle);
    Entry.What.bAlone=Home.Security.IsValid() && Home.Security->Entered()==1;
}

int32 UShadyportCaseWatch::Gold() const
{
    int32 Count=0;
    for (const auto& Item : Controller()->SeizablePack()) if (Item.Kind==ShadyportRecord::GoldBar && !Item.bPersonal) Count+=Item.Count;
    return Count;
}

void UShadyportCaseWatch::Sold(int32 Credits)
{
    const auto* Runner=Cast<AShadyportCharacter>(Controller()->GetPawn());
    // Still wearing the vest, with nothing left in it.
    Night.Sell(Credits,Gold(),Runner && bHadArmour && Runner->PlateVest && !Runner->Armor);
}

void UShadyportCaseWatch::Stowed(const AShadyportCar& Car)
{
    // Not one small thing more fits, and all of it is loot.
    FShadyportFieldItem Small;
    Small.Kind=ShadyportFieldGrid::Watch;
    Small.Count=1;
    if (ShadyportFieldGrid::FirstFit(Car.FieldStock,Small)==INDEX_NONE &&
        !Car.FieldStock.ContainsByPredicate([](const FShadyportFieldItem& Item) { return !ShadyportFieldGrid::IsValuable(Item.Kind); })) Night.Trunk();
}

void UShadyportCaseWatch::Follow(AShadyportCar& Car,const AShadyportCharacter& Runner)
{
    if (Car.Driver!=&Runner) return;
    Night.Drive(Car.FleetIndex(),Car.CoatIndex());
    if (Car.IsMotorcycle() && Alarm.IsValid()) Night.Ride(FVector::DistSquared2D(Car.GetActorLocation(),Alarm->SitePoint)>FMath::Square(Clear));
}

void UShadyportCaseWatch::Look(AShadyportCharacter& Runner)
{
    if (Body!=&Runner) { Body=&Runner; Bank=0; bHadArmour=false; Night.Fall(); }
    if (Runner.Out()) { Bank=0; Night.Fall(); return; }
    bHadArmour|=Runner.Armor>0;
    if (Runner.Ride) Follow(*Runner.Ride,Runner);
    // Knocked down, the loot is not safe yet.
    if (!Runner.Downed()) Night.Escape([this,&Runner](int Site)
    {
        const auto* Home=Places.FindRef(Site).Get();
        return Home && FVector::DistSquared2D(Runner.GetActorLocation(),Home->SitePoint)>FMath::Square(Clear);
    });
    if (!ShadyportMaps::IsTwin(GetWorld())) return;
    const FVector Here=Runner.GetActorLocation();
    const int32 Now=Here.X<Island ? 0 : Here.Y<PortoQuay ? 1 : Here.Y>GaiaQuay ? 2 : INDEX_NONE;
    if (Now==INDEX_NONE) return;    // over the river: the side it came from stays
    if (Now && Bank && Now!=Bank)
        Night.Bridge(Gold(),Alarm.IsValid() && Alarm->SiteStatus==2 && Alarm->Cycle.Alert.Offender==Runner.GetPlayerState()->GetPlayerId());
    Bank=Now;
}

void UShadyportCaseWatch::TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta,Type,Tick);
    for (FTaken& Entry : Taken)
    {
        const auto* Home=Entry.Home.Get();
        const auto* Box=Entry.Box.Get();
        // A place filled again in the meantime says nothing about this robbery.
        if (Home && Box && Home->LootCycle==Entry.What.Cycle)
        {
            Entry.What.bBoxEmpty=Box->Stock.IsEmpty();
            Entry.What.bSiteEmpty=Entry.What.bBoxEmpty && Home->Emptied();
        }
        Night.Take(Entry.What);
    }
    Taken.Reset();
    if (Of(Controller()))
        if (auto* Runner=Cast<AShadyportCharacter>(Controller()->GetPawn());Runner && Runner->GetPlayerState()) Look(*Runner);
    if (Night.Notes.empty()) return;
    TArray<FIntPoint> Notes;
    for (const auto& Note : Night.Notes) Notes.Emplace(Note.What,Note.Value);
    Night.Notes.clear();
    ClientNotes(Notes);
}

void UShadyportCaseWatch::ClientNotes_Implementation(const TArray<FIntPoint>& Notes)
{
    const FDateTime Today=FDateTime::Now();
    const int32 Day=Today.GetMonth()*100+Today.GetDay();
    ShadyportRecord::Change([&Notes,Day](ShadyportRecord::FFile& File)
    {
        bool bChanged=false;
        for (const FIntPoint& Note : Notes) bChanged|=File.Write({Note.X,Note.Y},Day);
        return bChanged;
    });
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RECORD notes=%d proven=%d fame=%d"),Notes.Num(),ShadyportRecord::Current().ProvenCount(),ShadyportRecord::Current().Fame);
}
