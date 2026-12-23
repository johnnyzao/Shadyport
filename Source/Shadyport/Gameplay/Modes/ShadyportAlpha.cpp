#include "ShadyportAlpha.h"
#include "ShadyportCombatKits.h"
#include "ShadyportBlock.h"
#include "ShadyportConnection.h"
#include "ShadyportFieldGrid.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "ShadyportSettings.h"
#include "ShadyportTradeRules.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "IPAddress.h"
#include "Misc/ConfigCacheIni.h"
#include "SocketSubsystem.h"

namespace
{
    constexpr TCHAR Section[]=TEXT("Shadyport.Alpha"), AddressKey[]=TEXT("Address");
}

bool ShadyportAlpha::Active(const UWorld* World)
{
    const auto* State=World ? World->GetGameState<AShadyportGameState>() : nullptr;
    return State && State->bAlpha;
}

bool ShadyportAlpha::IsPracticeTarget(const AShadyportCharacter& Runner)
{
    return Runner.BotNumber>=FShadyportBlock::LabFirst && Runner.BotNumber<=FShadyportBlock::RigLast && Active(Runner.GetWorld());
}

bool ShadyportAlpha::Equips(const UWorld* World)
{
    if (Active(World)) return true;
    const auto* State=World ? World->GetGameState<AShadyportGameState>() : nullptr;
    return State && State->Block && State->Block->Shop.bLab && World->GetNetMode()==NM_Standalone &&
        World->URL.HasOption(TEXT("Kit"));
}

void ShadyportAlpha::AssignSide(const UWorld& World,AShadyportPlayerState& Player,const FString& Side)
{
    int32 Balance=0;
    if (const auto* State=World.GetGameState<AShadyportGameState>())
        for (const auto& Other : State->PlayerArray)
            if (const auto* Rival=Cast<AShadyportPlayerState>(Other.Get()); Rival && Rival!=&Player && !Rival->IsInactive() && !Rival->IsABot())
                Balance+=Rival->bEast ? -1 : 1;
    Player.bEast=Side==TEXT("East") || (Side!=TEXT("West") && Balance>0);
    Player.Profile=Player.bEast ? ShadyportCity::Police : ShadyportCity::Thief;
}

FVector ShadyportAlpha::EntryCentre(bool bEast)
{
    // Mirror the two rings across the old shared entrance.
    return FShadyportBlock::Origin+FVector(-4200+(bEast ? 650 : -650),0,100);
}

FTransform ShadyportAlpha::Entry(bool bEast,int32 Index)
{
    // The ring leaves the capsule inside the circle and 250 cm between neighbours.
    const FVector Arm=FRotator(0,30+Index*360./EntryCount,0).Vector()*(EntryRadius-80);
    return FTransform(FRotator::ZeroRotator,EntryCentre(bEast)+Arm);
}

void AShadyportPlayerController::ClientChooseReturn_Implementation(int32 Team,int32 Kit)
{
    auto* State=GetWorld()->GetGameState<AShadyportGameState>();
    if (!State || !State->Block) return;
    CloseFieldInventory();
    RoomTeam=Team;
    RoomKit=Kit;
    bChoosingReturn=true;
    State->Block->Shop.OpenTeams(*this);
}

void AShadyportPlayerController::ServerChooseReturn_Implementation(int32 Team,int32 Kit)
{
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    auto* Identity=GetPlayerState<AShadyportPlayerState>();
    auto* Mode=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    if (!bAwaitingReturn || !Runner || !Runner->Out() || !Mode || !Identity ||
        !ShadyportAlpha::Equips(GetWorld()) || Team<0 || Team>=ShadyportCombatKits::TeamCount ||
        Kit<0 || Kit>=ShadyportCombatKits::Count) return;
    RoomTeam=Team;
    RoomKit=Kit;
    if (ShadyportAlpha::Active(GetWorld()))
    {
        ShadyportAlpha::AssignSide(*GetWorld(),*Identity,Team==1 ? TEXT("West") : Team==2 ? TEXT("East") : TEXT(""));
        Identity->ForceNetUpdate();
    }
    Mode->ResetRunner(Runner,true);
    if (Runner->Out()) return;
    ResetTestZoneInventory(*Runner);
    bAwaitingReturn=false;
    ClientReturnReady();
}

void AShadyportPlayerController::ClientReturnReady_Implementation()
{
    bChoosingReturn=false;
    auto* State=GetWorld()->GetGameState<AShadyportGameState>();
    if (!State || !State->Block) return;
    auto& Shop=State->Block->Shop;
    if (GetNetMode()==NM_Standalone) Shop.BeginCarDraw(*this);
    else Shop.SetView(*this,FShadyportBlockShop::EView::Closed);
}

void ShadyportAlpha::Step(AShadyportGameMode& Game)
{
    for (TActorIterator<AShadyportPlayerController> It(Game.GetWorld());It;++It)
    {
        auto* Runner=Cast<AShadyportCharacter>(It->GetPawn());
        if (!Runner) continue;
        const bool bArriving=!It->FieldReady();
        if (bArriving) It->EquipAlpha(*Runner);
        // The same opening protection as every return. It starts when the player takes control, not while their game loads.
        if (bArriving || It->AcknowledgedPawn!=Runner) Runner->ShieldUntil=Runner->Clock()+EntryProtection;
        if (Runner->GetActorLocation().Z<-500 && !Runner->Out()) Game.ResetRunner(Runner);
        It->TradeTick(Runner);
        It->FieldTick(*Runner);
    }
}

void AShadyportPlayerController::EquipAlpha(AShadyportCharacter& Runner)
{
    if (!HasAuthority() || !ShadyportAlpha::Equips(GetWorld())) return;
    using namespace ShadyportTrade;
    SaleStart=-1;
    PracticePoint=INDEX_NONE;
    Applying=FieldApplying=0;
    Runner.Consuming=0;
    // A room fills the kit again for every life. Alone in the TestZone, what a death took stays lost until a restart.
    const bool bFill=!bFieldReady || ShadyportAlpha::Active(GetWorld());
    const uint64 Left=Wallet.Carry;
    // This wallet only exists in this session. The player's vault is neither read nor written.
    Wallet={};
    // Lookout: the two-plate vest, so a plate change happens early in every duel.
    Wallet.Vest=Lookout;
    // The travel backpack opens all six hotbar keys, so the kit's supplies have room next to the weapons.
    Wallet.Pack=Duffel5;
    Wallet.Owned=1<<Lookout|1<<Duffel5;
    if (auto* Identity=GetPlayerState<AShadyportPlayerState>())
    {
        Identity->MarketPack=uint8(Duffel5);
        Identity->ForceNetUpdate();
    }
    const TPair<int32,int32> Kit[]={{Plate,ShadyportAlpha::Plates},{MedicKit,ShadyportAlpha::Kits},
        {Syringe,ShadyportAlpha::Syringes},{Cocaine,ShadyportAlpha::Cocaines},{RepairKit,ShadyportAlpha::RepairKits}};
    Wallet.Carry=Left;
    if (bFill)
    {
        Wallet.Carry=0;
        // What the pouch kept counts as part of the new kit.
        for (const auto& Supply : Kit)
            Wallet.Carry+=Unit(Supply.Key)*FMath::Max(0,Supply.Value-ShadyportFieldGrid::Units(FieldPouch,uint8(Supply.Key)));
    }
    // Weapons and shortcuts chosen by the player survive a knockout.
    const bool bFirstKit=!bFieldReady && (ShadyportAlpha::Active(GetWorld()) || bAwaitingReturn) && RoomKit!=INDEX_NONE;
    if (!bFieldReady) BeginField(Runner);
    UpdateMarketVest(Runner,Lookout,true);
    Runner.Armor=ShadyportRules::PlateCapacity(Runner.PlateVest);
    // A stack kept on the hotbar is filled there. Anything else added goes to the backpack and would split the supply in two.
    if (bFill)
        for (const auto& Supply : Kit)
            if (auto* Held=FieldPack.FindByPredicate([&](const FShadyportFieldItem& Entry)
                { return Entry.bPersonal && Entry.Kind==Supply.Key && Entry.Cell==ShadyportFieldGrid::HotbarCell; }))
                Held->Count=FMath::Max<int32>(Held->Count,FMath::Min<int32>(Amount(Wallet.Carry,uint8(Supply.Key)),ShadyportFieldGrid::StackLimit(uint8(Supply.Key))));
    SyncFieldPack(Runner);
    // Bind the kit's supplies to their keys, but never move a shortcut the player chose.
    for (const uint8 Kind : {uint8(Plate),uint8(MedicKit)})
    {
        const auto Bound=[&](const FShadyportFieldItem& Item){ return Item.Kind==Kind && FieldShortcuts.Contains(Item.Id); };
        const auto Carried=FieldCarried();
        const auto* Item=Carried.FindByPredicate([Kind](const FShadyportFieldItem& Entry){ return Entry.Kind==Kind; });
        const int32 Free=ShadyportFieldGrid::FreeShortcut(FieldShortcuts,Kind);
        if (Item && Free!=INDEX_NONE && !Carried.ContainsByPredicate(Bound))
        {
            FieldShortcuts[Free]=Item->Id;
            for (auto& Entry : FieldPack) if (Entry.Id==Item->Id) Entry.Cell=ShadyportFieldGrid::HotbarCell;
        }
    }
    FieldDefaultWeapon(Runner);
    if (bFirstKit && !ApplyCombatKit(Runner,RoomKit))
        UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_ALPHA failed to apply entry kit %d"),RoomKit);
    Runner.ForceNetUpdate();
    ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_ALPHA kit player=%d east=%d pack=%d equipment=%d armor=%d at=%s"),
        PlayerState ? PlayerState->GetPlayerId() : -1,int32(Runner.East()),FieldPack.Num(),FieldEquipment.Num(),
        Runner.Armor,*Runner.GetActorLocation().ToCompactString());
}

const TArray<FString>& ShadyportAlpha::HostAddresses()
{
    static const TArray<FString> Found=[]
    {
        TArray<FString> Result;
        TArray<TSharedPtr<FInternetAddr>> Adapters;
        auto* Sockets=ISocketSubsystem::Get(PLATFORM_SOCKETSUBSYSTEM);
        if (!Sockets || !Sockets->GetLocalAdapterAddresses(Adapters)) return Result;
        for (const auto& Adapter : Adapters)
        {
            uint32 Ip=0;
            if (!Adapter.IsValid() || Adapter->GetProtocolType()!=FNetworkProtocolTypes::IPv4) continue;
            Adapter->GetIp(Ip);
            // 100.64.0.0/10 is the range used by private mesh networks such as Tailscale.
            const bool bMesh=(Ip&0xFFC00000u)==0x64400000u;
            const bool bLocal=(Ip>>24)==10 || (Ip&0xFFF00000u)==0xAC100000u || (Ip>>16)==0xC0A8u;
            if (bMesh) Result.Insert(Adapter->ToString(false),0);
            else if (bLocal) Result.Add(Adapter->ToString(false));
        }
        return Result;
    }();
    return Found;
}

FString ShadyportAlpha::LoadAddress(const FString& Fallback)
{
    FString Value;
    return GConfig && !GGameUserSettingsIni.IsEmpty() &&
        GConfig->GetString(Section,AddressKey,Value,GGameUserSettingsIni) && !Value.IsEmpty() ? Value : Fallback;
}

void ShadyportAlpha::SaveAddress(const FString& Address)
{
    if (!GConfig || GGameUserSettingsIni.IsEmpty()) return;
    GConfig->SetString(Section,AddressKey,*Address,GGameUserSettingsIni);
    ShadyportSettings::Commit();
}
