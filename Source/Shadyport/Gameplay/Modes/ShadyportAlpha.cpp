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
#include "TimerManager.h"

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

TArray<const AShadyportPlayerState*> ShadyportAlpha::Members(const UWorld* World,int32 Choice)
{
    TArray<const AShadyportPlayerState*> Found;
    const auto* State=World ? World->GetGameState<AShadyportGameState>() : nullptr;
    if (!State) return Found;
    for (const auto& Entry : State->PlayerArray)
        if (const auto* Player=Cast<AShadyportPlayerState>(Entry.Get()); Player && !Player->IsInactive() && !Player->IsABot() &&
            (Choice==SoloChoice ? Player->RoomTeam>=FirstSolo : Player->RoomTeam==FirstTeam+Choice)) Found.Add(Player);
    Found.Sort([](const AShadyportPlayerState& A,const AShadyportPlayerState& B){ return A.GetPlayerId()<B.GetPlayerId(); });
    return Found;
}

void ShadyportAlpha::JoinTeam(const UWorld& World,AShadyportPlayerState& Player,int32 Choice)
{
    if (Choice<0 || Choice>SoloChoice) return;
    int32 Team=FirstTeam+Choice;
    if (Choice==SoloChoice)
    {
        TSet<int32> Taken;
        for (const auto* Other : Members(&World,SoloChoice)) if (Other!=&Player) Taken.Add(Other->RoomTeam);
        Team=FMath::Max<int32>(Player.RoomTeam,FirstSolo);
        if (Taken.Contains(Team)) for (Team=FirstSolo;Taken.Contains(Team);++Team) {}
    }
    Player.RoomTeam=Team;
    // The two sides of the rest of the game stay valid: even teams are East.
    Player.bEast=Team%2==0;
    Player.Profile=Player.bEast ? ShadyportCity::Police : ShadyportCity::Thief;
    Player.ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_ALPHA team=%d player=%d solo=%d"),Team,Player.GetPlayerId(),int32(Team>=FirstSolo));
}

bool ShadyportAlpha::SameTeam(const AShadyportCharacter& A,const AShadyportCharacter& B)
{
    if (!Active(A.GetWorld())) return A.East()==B.East();
    const auto* Mine=A.GetPlayerState<AShadyportPlayerState>();
    const auto* Theirs=B.GetPlayerState<AShadyportPlayerState>();
    return Mine && Theirs && Mine->RoomTeam && Theirs->RoomTeam ? Mine->RoomTeam==Theirs->RoomTeam : A.SquadMate(B);
}

FVector ShadyportAlpha::EntryCentre(bool bEast)
{
    // Mirror the two rings across the old shared entrance.
    return FShadyportBlock::Origin+FVector(-4200+(bEast ? 650 : -650),0,100);
}

FTransform ShadyportAlpha::Entry(const AShadyportPlayerState& Player,int32 Index)
{
    // The ring leaves the capsule inside the circle and 250 cm between neighbours.
    const FVector Arm=FRotator(0,30+Index*360./EntryCount,0).Vector()*(EntryRadius-80);
    // Three rings for every team: one per side and the old shared entrance between them. Taken places are skipped.
    const bool bMiddle=(Player.RoomTeam-1)%4>=2;
    const FVector Centre=bMiddle ? (EntryCentre(false)+EntryCentre(true))*.5 : EntryCentre(Player.bEast);
    return FTransform(FRotator::ZeroRotator,Centre+Arm);
}

void AShadyportPlayerController::ClientChooseReturn_Implementation(int32 Kit)
{
    auto* State=GetWorld()->GetGameState<AShadyportGameState>();
    if (!State || !State->Block || !GetPawn())
    {
        // On arrival the room itself may still be loading.
        FTimerHandle Retry;
        GetWorldTimerManager().SetTimer(Retry,FTimerDelegate::CreateWeakLambda(this,[this,Kit]{ ClientChooseReturn_Implementation(Kit); }),.2f,false);
        return;
    }
    CloseFieldInventory();
    RoomKit=Kit;
    bChoosingReturn=true;
    // Alone in the TestZone there are no teams to choose.
    if (ShadyportAlpha::Active(GetWorld())) State->Block->Shop.OpenTeams(*this);
    else State->Block->Shop.OpenKits(*this);
}

void AShadyportPlayerController::ServerJoinTeam_Implementation(int32 Choice)
{
    auto* Identity=GetPlayerState<AShadyportPlayerState>();
    auto* Mode=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    if ((!bAwaitingReturn && !bArrivalChoice) || !Identity || !Mode || !ShadyportAlpha::Active(GetWorld())) return;
    const int32 Before=Identity->RoomTeam;
    ShadyportAlpha::JoinTeam(*GetWorld(),*Identity,Choice);
    // A squad never spans two rival teams.
    if (Identity->RoomTeam!=Before) Mode->LeaveSquad(Identity);
}

void AShadyportPlayerController::ServerChooseReturn_Implementation(int32 Kit)
{
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    auto* Mode=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    const bool bReturn=bAwaitingReturn && Runner && Runner->Out();
    if ((!bReturn && !bArrivalChoice) || !Runner || !Mode || !ShadyportAlpha::Equips(GetWorld()) ||
        Kit<0 || Kit>=ShadyportCombatKits::Count) return;
    RoomKit=Kit;
    Mode->ResetRunner(Runner,true);
    if (Runner->Out()) return;
    ResetTestZoneInventory(*Runner);
    bAwaitingReturn=bArrivalChoice=false;
    ClientReturnReady();
}

void AShadyportPlayerController::ClientReturnReady_Implementation()
{
    bChoosingReturn=false;
    auto* State=GetWorld()->GetGameState<AShadyportGameState>();
    if (!State || !State->Block) return;
    State->Block->Shop.BeginCarDraw(*this);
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
        // It also lasts while the player is still choosing a team.
        if (bArriving || It->AcknowledgedPawn!=Runner || It->bArrivalChoice) Runner->ShieldUntil=Runner->Clock()+EntryProtection;
        if (It->bArrivalChoice && !It->bArrivalAsked && !bArriving && It->AcknowledgedPawn==Runner)
        {
            It->bArrivalAsked=true;
            It->ClientChooseReturn(It->RoomKit);
        }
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
    for (const uint8 Kind : {uint8(Plate),uint8(MedicKit),uint8(Regenerator),uint8(ShadyportFieldGrid::UtilityBase+Caldera::Shock)})
    {
        const bool bUtility=ShadyportFieldGrid::IsUtility(Kind);
        const auto Bound=[&](const FShadyportFieldItem& Item)
        {
            return (bUtility ? ShadyportFieldGrid::IsUtility(Item.Kind) : Item.Kind==Kind) && FieldShortcuts.Contains(Item.Id);
        };
        const auto Carried=FieldCarried();
        const auto* Item=Carried.FindByPredicate([Kind](const FShadyportFieldItem& Entry){ return Entry.Kind==Kind; });
        const int32 Free=ShadyportFieldGrid::FreeShortcut(FieldShortcuts,Kind);
        if (Item && Free!=INDEX_NONE && !Carried.ContainsByPredicate(Bound))
        {
            FieldShortcuts[Free]=Item->Id;
            for (auto& Entry : FieldPack) if (Entry.Id==Item->Id) Entry.Cell=ShadyportFieldGrid::HotbarCell;
        }
    }
    if (bFill)
    {
        TArray<FShadyportFieldItem> Sorted,Bag;
        for (const auto& Entry : FieldPack)
            if (Entry.Cell==ShadyportFieldGrid::HotbarCell) Sorted.Add(Entry);
            else Bag.Add(Entry);
        bool bFit=true;
        for (auto& Entry : Bag) if (!ShadyportFieldGrid::Insert(Sorted,Entry)) { bFit=false; break; }
        if (bFit) FieldPack=MoveTemp(Sorted);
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
