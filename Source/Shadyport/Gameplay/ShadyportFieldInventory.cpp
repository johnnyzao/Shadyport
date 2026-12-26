#include "ShadyportConnection.h"
#include "ShadyportMaps.h"
#include "ShadyportRules.h"
#include "ShadyportRoles.h"
#include "Heists/ShadyportHouse.h"
#include "Heists/HouseRules.h"
#include "Heists/Security/HeistSecurity.h"
#include "Heists/Events/HeistEvents.h"
#include "Heists/Missions/HeistMissions.h"
#include "Heists/ShadyportCaseWatch.h"
#include "TimerManager.h"
#include "ShadyportAlpha.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ShadyportBlock.h"
#include "ShadyportCombatKits.h"
#include "ShadyportFieldCache.h"
#include "ShadyportLootReveal.h"
#include "ShadyportBay.h"
#include "ShadyportFieldInventoryUI.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "ShadyportCar.h"
#include "ShadyportShipyard.h"
#include "ShadyportFpsRules.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Misc/ScopeExit.h"

namespace
{
    using namespace ShadyportFieldGrid;
    using ShadyportFieldInventoryUI::EMode;
    using ShadyportFieldInventoryUI::EZone;
    constexpr int32 MissionId=MAX_int32;
    // Everyone starts with the KA-47 and the PX9-S. Other weapons come from the shop, loot or the administrator.
    constexpr uint8 StartRifle=4, StartPistol=1;
    constexpr uint8 Mode(EMode Value) { return static_cast<uint8>(Value); }

    FShadyportFieldItem NewItem(AShadyportGameMode& Game,uint8 Kind,bool bPersonal=false)
    {
        FShadyportFieldItem Item{Game.AllocateFieldItem(),Kind,0,bPersonal};
        // A new weapon starts at the lowest rarity its class allows; loot and the admin menu can raise it.
        if (IsWeapon(Kind)) Item.Rarity=LowestRarity(Kind-WeaponBase);
        return Item;
    }

    FShadyportFieldItem* Find(TArray<FShadyportFieldItem>& Items,int32 Id)
    {
        return Items.FindByPredicate([Id](const FShadyportFieldItem& Item){return Item.Id==Id;});
    }

    const FShadyportFieldItem* Find(const TArray<FShadyportFieldItem>& Items,int32 Id)
    {
        return Items.FindByPredicate([Id](const FShadyportFieldItem& Item){return Item.Id==Id;});
    }

    void Remove(TArray<FShadyportFieldItem>& Items,int32 Id)
    {
        Items.RemoveAll([Id](const FShadyportFieldItem& Item){return Item.Id==Id;});
    }

    TArray<FShadyportFieldItem>* Stock(AActor* Source)
    {
        if (auto* Box=Cast<AShadyportFieldCache>(Source)) return &Box->Stock;
        if (auto* Car=Cast<AShadyportCar>(Source)) return &Car->FieldStock;
        return nullptr;
    }

    void SyncCase(TArray<FShadyportFieldItem>& Grid,bool bHasCase)
    {
        if (!bHasCase) Remove(Grid,MissionId);
        else if (!Find(Grid,MissionId)) Insert(Grid,{MissionId,Case,0,false});
    }

    void GiveTestZoneGrenades(UWorld& World,TArray<FShadyportFieldItem>& Pack)
    {
        const auto* State=World.GetGameState<AShadyportGameState>();
        auto* Game=World.GetAuthGameMode<AShadyportGameMode>();
        if (!Game || !State || State->bAlpha || !State->Block || !State->Block->Shop.bLab) return;
        for (const auto Type:Caldera::Active)
        {
            auto Item=NewItem(*Game,UtilityBase+Type,true);
            Item.Count=StackLimit(Item.Kind);
            Insert(Pack,Item);
        }
    }

    int32 TestZonePackOrder(uint8 Kind,uint8 PrimaryAmmo)
    {
        using namespace ShadyportTrade;
        if (IsUtility(Kind))
        {
            for (int32 I=0;I<UE_ARRAY_COUNT(Caldera::Active);++I)
                if (Kind==uint8(UtilityBase+Caldera::Active[I])) return I;
            return 9;
        }
        if (Kind==Plate) return 10;
        if (Kind==Adrenaline) return 20;
        if (Kind==Regenerator) return 21;
        if (Kind==Pills) return 22;
        if (Kind==MedicKit) return 23;
        if (Kind==Syringe) return 24;
        if (Kind==RepairKit) return 25;
        if (Kind==Cocaine) return 30;
        if (IsAmmo(Kind)) return Kind==PrimaryAmmo ? 40 : 41 + int32(Kind-AmmoBase);
        return 100 + int32(Kind);
    }

    void SortTestZonePack(TArray<FShadyportFieldItem>& Pack,int32 PrimaryDesign)
    {
        const uint8 PrimaryAmmo=AmmoOf(PrimaryDesign);
        TArray<FShadyportFieldItem> Sorted,Bag;
        Sorted.Reserve(Pack.Num());
        Bag.Reserve(Pack.Num());
        for (const auto& Item : Pack)
            if (Item.Cell==HotbarCell) Sorted.Add(Item);
            else Bag.Add(Item);
        Bag.StableSort([PrimaryAmmo](const FShadyportFieldItem& A,const FShadyportFieldItem& B)
        {
            const int32 OA=TestZonePackOrder(A.Kind,PrimaryAmmo),OB=TestZonePackOrder(B.Kind,PrimaryAmmo);
            if (OA!=OB) return OA<OB;
            return A.Count>B.Count;
        });
        for (auto& Item : Bag)
            if (!Insert(Sorted,Item)) return;
        Pack=MoveTemp(Sorted);
    }

    bool Bay(const UWorld* World)
    {
        const auto* State=World ? World->GetGameState<AShadyportGameState>() : nullptr;
        return State && State->bCity && (!State->Block || State->Block->Shop.bLab);
    }

    bool CanUseCar(const AShadyportCharacter& Runner,const AShadyportCar& Car)
    {
        if (Runner.Out() || !Car.Running()) return false;
        if (Car.IsMotorcycle() && (Runner.Ride || Car.Driver)) return false;
        if (Runner.Ride) return Runner.Ride==&Car;
        if (!Runner.OnFootNow() || FMath::Abs(Car.Speed)>=60 ||
            FVector::DistSquared(Runner.GetActorLocation(),Car.Boot())>FMath::Square(225.)) return false;
        if (FVector::DotProduct(Runner.GetActorLocation()-Car.GetActorLocation(),Car.GetActorForwardVector())*Car.EngineEnd()>=(Car.IsMotorcycle() ? 0. : -55.))
            return false;
        FHitResult Hit;
        FCollisionQueryParams Trace(SCENE_QUERY_STAT(FieldBootUse),false,&Runner);
        return !Runner.GetWorld()->LineTraceSingleByChannel(Hit,Runner.GetPawnViewLocation(),Car.Boot(),
            ECC_Visibility,Trace) || Hit.GetActor()==&Car;
    }

    bool Supplies(uint8 Kind)
    {
        return Kind>=ShadyportTrade::FirstStock && ShadyportTrade::Valid(Kind);
    }

    TArray<FShadyportFieldItem> Seed(AShadyportGameMode& Game,const TArray<uint8>& Kinds)
    {
        TArray<FShadyportFieldItem> Result;
        for (const uint8 Kind : Kinds) Insert(Result,NewItem(Game,Kind));
        return Result;
    }
}

void AShadyportGameMode::SpawnFieldCaches()
{
    using namespace ShadyportTrade;
    using namespace ShadyportFieldGrid;
    const TArray<uint8> House={Cocaine,Pills,Silk,Duffel5,Silk,MedicKit,Duffel1,Pills};
#if !UE_BUILD_SHIPPING
    if (GetNetMode()==NM_Standalone && FParse::Param(FCommandLine::Get(),TEXT("ShadyportFieldTest")))
    {
        if (auto* Fixture=AShadyportFieldCache::Create(*GetWorld(),AShadyportFieldCache::House,
            ShadyportMaps::IsTwin(GetWorld()) ? FVector(8000,83100,425) : FVector(13500,900,23),TEXT("Balcony"),Seed(*this,House)))
            Fixture->Tags.Add(TEXT("FieldTestHouse"));
    }
#endif
    if (const auto* GS=GetWorld()->GetGameState<AShadyportGameState>(); GS && GS->bCity && !GS->Block
#if !UE_BUILD_SHIPPING
        && !(FParse::Param(FCommandLine::Get(),TEXT("HeistPerf")) && FParse::Param(FCommandLine::Get(),TEXT("HeistBaseline")))
#endif
        )
    {
        for (int32 Site=0;Site<BayHeists::SiteCount;++Site)
        {
            if (!ShadyportMaps::HasSite(GetWorld(),Site)) continue;
            auto* Home=GetWorld()->SpawnActorDeferred<AShadyportHouse>(AShadyportHouse::StaticClass(),
                FTransform::Identity,nullptr,nullptr,ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
            if (!Home) continue;
            Home->SiteId=Site;
            Home->FinishSpawning(FTransform::Identity);
        }
        if (!AHeistEvents::Find(GetWorld())) GetWorld()->SpawnActor<AHeistEvents>();
        return;
    }
    const TArray<uint8> Locker={Harbor,Pills,Duffel5,Pills,Silk,Cocaine,MedicKit,Pills,Pills};
    const TArray<uint8> Crate={Duffel1,Pills,Duffel2,Silk,Cocaine,Pills,Watch,Pills,Silk,Pills};
    for (const auto& Entry:ShadyportMaps::Entries(GetWorld()).LootSites)
    {
        FVector Box=Entry.Loot();
        FHitResult Floor;
        if (GetWorld()->LineTraceSingleByObjectType(Floor,Box+FVector(0,0,100),Box-FVector(0,0,80),
            FCollisionObjectQueryParams(ECC_WorldStatic))) Box.Z=Floor.ImpactPoint.Z+22.;
        AShadyportFieldCache::Create(*GetWorld(),AShadyportFieldCache::Crate,Box,Entry.Name,Seed(*this,Crate));
    }
    const auto& City=ShadyportCity::Raids;
    AShadyportFieldCache::Create(*GetWorld(),AShadyportFieldCache::House,City[0]+FVector(-120,-255,-50),
        TEXT("Balcony"),Seed(*this,House));
    AShadyportFieldCache::Create(*GetWorld(),AShadyportFieldCache::Locker,
        ShadyportCity::Dispatch+FVector(-280,-230,-35),TEXT("Bay Bank"),Seed(*this,Locker));
    AShadyportFieldCache::Create(*GetWorld(),AShadyportFieldCache::Crate,
        ShadyportCity::Exchange+FVector(-390,-275,-52),TEXT("Unloading Dock"),Seed(*this,Crate));

}

bool AShadyportPlayerController::CanSelectUtility(uint8 Slot) const
{
    if (!Caldera::IsActive(Slot-1)) return false;
    if (!bFieldReady) return AdminMode() && !Bay(GetWorld());
    return FieldPack.ContainsByPredicate([&](const FShadyportFieldItem& Item)
    {
        return Item.Kind==UtilityBase+Slot-1 && Item.Count>0 &&
            (AdminMode() || FieldAuthorityMode==Mode(EMode::Player) || FieldShortcuts.Contains(Item.Id));
    });
}

void AShadyportPlayerController::ResetTestZoneInventory(AShadyportCharacter& Runner)
{
    if (!HasAuthority() || (!AdminMode() && !ShadyportAlpha::Active(GetWorld())) ||
        !GetWorld()->GetGameState<AShadyportGameState>()->Block) return;
    CloseFieldInventory();
    FieldPack.Reset();
    FieldEquipment.Reset();
    FieldPouch.Reset();
    FieldShortcuts.Init(0,HotbarSize(Wallet.Pack));
    if (ShadyportAlpha::Equips(GetWorld()))
    {
        bFieldReady=false;
        EquipAlpha(Runner);
        return;
    }
    GiveTestZoneGrenades(*GetWorld(),FieldPack);
    bFieldReady=true;
    SyncFieldPack(Runner);
}

bool AShadyportPlayerController::ChooseCombatKit(AShadyportCharacter& Runner,int32 Choice)
{
    auto* Shop=FShadyportBlockShop::For(Runner);
    if (!Shop || !Shop->bLab || Shop->View!=FShadyportBlockShop::EView::CombatKits ||
        GetNetMode()!=NM_Standalone || !AdminMode() || !ApplyCombatKit(Runner,Choice)) return false;
    RoomKit=Choice;
    return true;
}

bool AShadyportPlayerController::ApplyCombatKit(AShadyportCharacter& Runner,int32 Choice)
{
    namespace Kits=ShadyportCombatKits;
    auto* Game=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    if (!Game || GetPawn()!=&Runner || !bFieldReady ||
        Choice<0 || Choice>=Kits::Count || FieldShortcuts.Num()<2) return false;

    // Stage against the actual entry pack. Keep grenade stacks, supplies, vest and shortcut IDs.
    const auto Pair=Kits::Choices[Choice];
    auto Gear=FieldEquipment;
    auto Pack=FieldPack;
    auto Carry=Wallet.Carry;
    Pack.RemoveAll([](const FShadyportFieldItem& Item){return IsAmmo(Item.Kind);});
    const auto Allocate=[Game]{return Game->AllocateFieldItem();};
    for (const uint8 Kind:Kits::Supplies)
    {
        const int32 Target=Kits::SupplyCount(Kind);
        const int32 Missing=Target-Units(Pack,Kind);
        const bool Trial=ShadyportTrade::TrialKit(Kind);
        if (Missing<0 || (Missing && !AddUnits(Pack,Kind,Missing,!Trial,Allocate))) return false;
        if (!Trial) Carry=Carry-ShadyportTrade::Unit(Kind)*ShadyportTrade::Amount(Carry,Kind)+ShadyportTrade::Unit(Kind)*Target;
    }
    // Every kit carries a full stack of each grenade, online rooms included. Stacks already in the pack are topped up.
    for (const auto Type:Caldera::Active)
    {
        const uint8 Kind=uint8(UtilityBase+Type);
        const int32 Missing=Kits::SupplyCount(Kind)-Units(Pack,Kind);
        if (Missing>0 && !AddUnits(Pack,Kind,Missing,true,Allocate)) return false;
    }
    for (int32 Slot=0;Slot<2;++Slot)
    {
        const int32 Design=Slot ? Pair.Sidearm : Pair.Primary;
        auto* Weapon=Find(Gear,FieldShortcuts[Slot]);
        if (!Weapon || Weapon->Cell!=Slot || !IsWeapon(Weapon->Kind)) return false;
        Weapon->Kind=uint8(WeaponBase+Design);
        Weapon->Loaded=INDEX_NONE;
        if (!AddUnits(Pack,AmmoOf(Design),Kits::Reserve(Design),false,Allocate)) return false;
    }
    FieldEquipment=MoveTemp(Gear);
    FieldPack=MoveTemp(Pack);
    Wallet.Carry=Carry;
    MagazineItem[0]=MagazineItem[1]=0;
    Runner.PrimaryDesign=Pair.Primary;
    Runner.SidearmDesign=Pair.Sidearm;
    Runner.SelectDesign(Pair.Primary);
    SyncMagazines(Runner);
    SyncFieldPack(Runner);
    for (const uint8 Kind : {uint8(ShadyportTrade::Plate),uint8(ShadyportTrade::MedicKit),
        uint8(ShadyportTrade::Regenerator),uint8(UtilityBase+Caldera::Shock)})
    {
        const bool bUtility=IsUtility(Kind);
        const auto Bound=[&](const FShadyportFieldItem& Item)
        {
            return (bUtility ? IsUtility(Item.Kind) : Item.Kind==Kind) && FieldShortcuts.Contains(Item.Id);
        };
        const auto Carried=FieldCarried();
        const auto* Item=Carried.FindByPredicate([Kind](const FShadyportFieldItem& Entry){ return Entry.Kind==Kind; });
        const int32 Free=FreeShortcut(FieldShortcuts,Kind);
        if (Item && Free!=INDEX_NONE && !Carried.ContainsByPredicate(Bound))
        {
            FieldShortcuts[Free]=Item->Id;
            for (auto& Entry : FieldPack) if (Entry.Id==Item->Id) Entry.Cell=HotbarCell;
        }
    }
    SortTestZonePack(FieldPack,Pair.Primary);
    Runner.ForceNetUpdate();
    ForceNetUpdate();
    return true;
}

bool AShadyportPlayerController::EquipTestZoneItem(AShadyportCharacter& Runner,int32 Design,int32 Rarity)
{
    if (!GetWorld()->GetGameState<AShadyportGameState>()->Block || !IsWeapon(WeaponBase+Design)) return false;
    if (!HasAuthority())
    {
        // The pack belongs to the server. It answers with a notice when the pack is full.
        if (!AdminMode() || !bFieldReady) return false;
        ServerTestZoneEquip(Design,Rarity);
        return true;
    }
    bool Allowed=AdminMode();
#if !UE_BUILD_SHIPPING
    if (HasAuthority() && GetPawn()==&Runner && GetNetMode()==NM_DedicatedServer &&
        (FParse::Param(FCommandLine::Get(),TEXT("ShadyportDamageNet")) || FParse::Param(FCommandLine::Get(),TEXT("ShadyportGestureNet"))))
    {
        if (!bFieldReady) BeginField(Runner);
        Allowed=true;
    }
    if (HasAuthority() && GetPawn()==&Runner && FParse::Param(FCommandLine::Get(),TEXT("ShadyportWalkthrough")) &&
        FParse::Param(FCommandLine::Get(),TEXT("ShadyportDuel")))
    {
        if (!bFieldReady) BeginField(Runner);
        Allowed=true;
    }
#endif
    if (!Allowed || !bFieldReady) return false;
    SyncMagazines(Runner);
    const uint8 Kind=WeaponBase+Design;
    const auto Same=[Kind](const FShadyportFieldItem& Item){return Item.Kind==Kind;};
    // A requested rarity (admin menu) applies to the equipped copy; the shop keeps the copy's own rarity.
    const auto Grade=[&](FShadyportFieldItem& Item){if (Rarity!=INDEX_NONE) Item.Rarity=ClampRarity(Design,uint8(Rarity));};
    if (auto* Worn=FieldEquipment.FindByPredicate(Same)) Grade(*Worn);
    else
    {
        // Stage the swap so a full pack never loses the previous item.
        auto Pack=FieldPack;
        auto* Existing=Pack.FindByPredicate(Same);
        FShadyportFieldItem Next=Existing ? *Existing : NewItem(*GetWorld()->GetAuthGameMode<AShadyportGameMode>(),Kind,true);
        if (Existing) Remove(Pack,Next.Id);
        Grade(Next);
        Next.Cell=IsPistol(Kind) ? 1 : 0;
        auto* Old=FieldEquipment.FindByPredicate([&](const FShadyportFieldItem& Item){return Item.Cell==Next.Cell;});
        if (Old && !Insert(Pack,*Old))
        {
            // Change only a personal admin model in place, never overwrite loot.
            if (!AdminMode() || Same(*Old) || !Old->bPersonal || !IsWeapon(Old->Kind) || Find(FieldPack,Next.Id)) return false;
            Next=*Old;
            Next.Kind=Kind;
            Next.Loaded=INDEX_NONE;
            MagazineItem[Next.Cell]=0;
            Next.Rarity=LowestRarity(Design);
            Grade(Next);
        }
        if (Old)
        {
            const bool AlreadyBound=Old->Id!=Next.Id && FieldShortcuts.Contains(Next.Id);
            for (auto& Slot:FieldShortcuts) if (Slot==Old->Id) Slot=AlreadyBound ? 0 : Next.Id;
            *Old=Next;
        }
        else FieldEquipment.Add(Next);
        FieldPack=MoveTemp(Pack);
        if (!FieldShortcuts.Contains(Next.Id))
        {
            const int32 Free=FieldShortcuts[Next.Cell] ? FreeShortcut(FieldShortcuts,Next.Kind) : Next.Cell;
            if (Free!=INDEX_NONE) FieldShortcuts[Free]=Next.Id;
        }
    }
    if (Runner.Utility) Runner.ServerUtility(0);
    Runner.ReloadUntil=Runner.EquipUntil=0;
    Runner.SelectDesign(Design);
    SyncMagazines(Runner);
    return true;
}

void AShadyportPlayerController::BeginField(AShadyportCharacter& Runner)
{
    auto* Game=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    const auto* Identity=Runner.GetPlayerState<AShadyportPlayerState>();
    if (!Game || !Identity) return;
    FieldShortcuts.Init(0,HotbarSize(Wallet.Pack));
    GiveTestZoneGrenades(*GetWorld(),FieldPack);
    if (Identity->Profile!=ShadyportCity::Civil)
    {
        FShadyportFieldItem Primary=NewItem(*Game,WeaponBase+StartRifle,true);
        FShadyportFieldItem Secondary=NewItem(*Game,WeaponBase+StartPistol,true);
        Secondary.Cell=1;
        Primary.Rarity=Secondary.Rarity=Legendary;
        FieldEquipment={Primary,Secondary};
        FieldShortcuts[0]=Primary.Id;
        FieldShortcuts[1]=Secondary.Id;
    }
    if (Wallet.Vest)
    {
        FShadyportFieldItem Vest=NewItem(*Game,uint8(Wallet.Vest),true);
        Vest.Cell=2;
        FieldEquipment.Add(Vest);
    }
    const auto Plan=Wallet.RestoreQuickSlots();
    uint64 RemainingStock=Wallet.Carry;
    for (int32 Key=0;Key<FieldShortcuts.Num();++Key)
    {
        const uint8 Kind=uint8(Plan.Keys[Key]);
        if (!Kind) continue;
        auto Held=NewItem(*Game,Kind,true);
        Held.Cell=HotbarCell;
        Held.Count=FMath::Min(ShadyportTrade::Amount(RemainingStock,Kind),StackLimit(Kind));
        RemainingStock-=ShadyportTrade::Unit(Kind)*Held.Count;
        FieldShortcuts[Key]=Held.Id;
        FieldPack.Add(Held);
    }
    bFieldReady=true;
    SyncFieldPack(Runner);
    DeliverReservedPicks(Runner);
    RestockFieldAmmo();
    Runner.ReloadUntil=Runner.EquipUntil=0;
    FieldDefaultWeapon(Runner);
    ForceNetUpdate();
}

void AShadyportPlayerController::UpdateMarketVest(AShadyportCharacter& Runner,uint8 Vest,bool bResetArmor)
{
    if (Vest && (Vest<ShadyportTrade::Harbor || Vest>ShadyportTrade::Riverside)) return;
    Wallet.Vest=Vest;
    Runner.SetPlateVest(Vest,bResetArmor);
    if (!bFieldReady) return;
    FieldEquipment.RemoveAll([](const FShadyportFieldItem& Item){ return IsVest(Item.Kind); });
    if (Vest)
    {
        FieldPack.RemoveAll([Vest](const FShadyportFieldItem& Item){ return Item.bPersonal && Item.Kind==Vest; });
        if (auto* Game=GetWorld()->GetAuthGameMode<AShadyportGameMode>())
            FieldEquipment.Add({Game->AllocateFieldItem(),Vest,2,true});
    }
}

void AShadyportPlayerController::SyncFieldPack(AShadyportCharacter& Runner)
{
    auto* Game=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    if (!Game) return;
    const int32 Slots=HotbarSize(Wallet.Pack);
    // When downsizing, keep occupied keys reachable until their stacks fit again.
    for (int32 I=FieldShortcuts.Num()-1;I>=Slots;--I)
    {
        if (auto* Held=Find(FieldPack,FieldShortcuts[I]); Held && Held->Cell==HotbarCell)
        {
            const int32 Free=FirstFit(FieldPack,*Held,Held->Id);
            if (Free==INDEX_NONE) break;
            Held->Cell=uint8(Free);
        }
        FieldShortcuts.Pop();
    }
    if (FieldShortcuts.Num()<Slots) FieldShortcuts.SetNumZeroed(Slots);
    const auto Sync=[&](uint8 Kind,int32 Count)
    {
        int32 Present=0;
        for (int32 I=FieldPack.Num()-1;I>=0;--I)
        {
            if (!FieldPack[I].bPersonal || FieldPack[I].Kind!=Kind) continue;
            const int32 Keep=FMath::Min<int32>(FieldPack[I].Count,Count-Present);
            Present+=Keep;
            if (Keep>0) { FieldPack[I].Count=Keep; continue; }
            for (int32& Key : FieldShortcuts) if (Key==FieldPack[I].Id) Key=0;
            FieldPack.RemoveAt(I);
        }
        while (Present<Count)
        {
            FShadyportFieldItem Extra{0,Kind,0,true};
            if (const int32 Stack=FindStack(FieldPack,Extra); Stack!=INDEX_NONE)
            {
                const int32 Added=FMath::Min(Count-Present,StackLimit(Kind)-FieldPack[Stack].Count);
                FieldPack[Stack].Count+=Added;
                Present+=Added;
                continue;
            }
            Extra.Id=1;
            if (FirstFit(FieldPack,Extra)==INDEX_NONE) break;
            Extra=NewItem(*Game,Kind,true);
            Extra.Count=FMath::Min(Count-Present,StackLimit(Kind));
            Insert(FieldPack,Extra);
            Present+=Extra.Count;
        }
    };
    for (uint8 Kind=ShadyportTrade::FirstStock;Kind<ShadyportTrade::Count;++Kind)
        if (ShadyportTrade::Valid(Kind)) Sync(Kind,ShadyportTrade::Amount(Wallet.Carry,Kind));
    Sync(Watch,Watches);
    Sync(Silk,Cloth);
    SyncCase(FieldPack,Runner.HasCase());
}

bool AShadyportCar::AllowsStorage(const AShadyportCharacter& Runner) const
{
    if (AllowsOccupant(Runner)) return true;
    const auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
    return Runner.OnFootNow() && PC && PC->FieldCarries(BayHeists::PickKind);
}

bool AShadyportCar::CanAccessBoot(const AShadyportCharacter& Runner) const
{
    return CanUseCar(Runner,*this);
}

AShadyportCar* AShadyportPlayerController::FieldNearbyBoot(AShadyportCharacter& Runner)
{
    bool bBoot=false;
    auto* Car=AShadyportCar::UnderCrosshair(Runner,bBoot);
    return bBoot && Car && CanUseCar(Runner,*Car) ? Car : nullptr;
}

bool AShadyportPlayerController::CanAccessFieldTarget(const AShadyportCharacter& Runner) const
{
    if (const auto* Box=Cast<AShadyportFieldCache>(FieldTarget.Get()))
    {
        if (Box->FurnitureIndex!=INDEX_NONE)
        {
            const auto* Home=Cast<AShadyportHouse>(Box->GetOwner());
            auto* Controlled=Cast<AShadyportCharacter>(GetPawn());
            if (Home && Home->SiteId==36 && Box->FurnitureIndex==15 &&
                (!Home->Security.IsValid() || !Home->Security->GoldReady())) return false;
            if (!Home || Controlled!=&Runner || !Home->Permitted(*Controlled) || !Home->Cycle.Locks[Box->FurnitureIndex].Open || !ShadyportRoles::CanRob(Runner)) return false;
        }
        return Box->CanReach(Runner);
    }
    if (const auto* Car=Cast<AShadyportCar>(FieldTarget.Get())) return CanUseCar(Runner,*Car) && Car->AllowsStorage(Runner);
    return false;
}

void AShadyportPlayerController::SyncFieldTarget(AShadyportCharacter& Runner)
{
    AActor* Target=FieldTarget.Get();
    if (Runner.Out())
    {
        FieldAuthorityMode=0;
        FieldTarget.Reset();
        FieldExternal.Reset();
        FieldClosed.Reset();
        ClientFieldAccess(FieldAuthorityRequest,0);
        return;
    }
    if (!CanAccessFieldTarget(Runner))
    {
        FieldExternal.Reset();
        FieldClosed.Reset();
        FieldSubtitle=TEXT("Out of reach");
        return;
    }
    if (auto* Box=Cast<AShadyportFieldCache>(Target))
    {
        FieldSubtitle=Box->Title;
        const uint8 Status=Box->Stock.IsEmpty() ? 2 : 1;
        if ((Box->FurnitureIndex!=INDEX_NONE || Box->HeistSite<=-2) && Box->FurnitureState!=Status) Box->SetFurnitureState(Status);
        Box->Search();
        // Only what has already appeared leaves the server. Of the rest of an open drawer, just its place and size.
        auto Closed=Box->Closed();
        const auto Seen=Box->Stock.FilterByPredicate([Box](const FShadyportFieldItem& Item){return !Box->IsHidden(Item.Id);});
        if (Seen!=FieldExternal || Closed!=FieldClosed)
        {
            FieldExternal=Seen;
            FieldClosed=MoveTemp(Closed);
            FieldPace=Box->Tempo();
            ForceNetUpdate();
        }
        return;
    }
    if (auto* Car=Cast<AShadyportCar>(Target))
    {
        FieldSubtitle=Car->FleetName();
        FieldCarOwner(*Car);
        const auto* State=GetWorld()->GetGameState<AShadyportGameState>();
        SyncCase(Car->FieldStock,State && State->Cargo==Car);
    }
    if (const auto* Items=Stock(Target); Items && *Items!=FieldExternal) FieldExternal=*Items;
}

void AShadyportPlayerController::TickPracticeSale(AShadyportCharacter& Runner)
{
    const FVector Local=Runner.GetActorLocation()-FShadyportBlock::Origin;
    int32 Point=INDEX_NONE;
    if (Runner.OnFootNow() && !Runner.Downed() && !Runner.Out() &&
        Runner.GetCharacterMovement()->IsMovingOnGround() && FMath::Abs(Local.Z-90)<80)
        for (int32 I=0;I<UE_ARRAY_COUNT(ShadyportAlpha::SalePoints);++I)
            if (FMath::Max(FMath::Abs(Local.X-ShadyportAlpha::SalePoints[I].X),FMath::Abs(Local.Y-ShadyportAlpha::SalePoints[I].Y))<=ShadyportAlpha::SaleRadius) { Point=I; break; }
    const int32 Value=Point==INDEX_NONE ? 0 : FieldLootValue(false);
    if (Value<=0 || Value>ShadyportTrade::Limit-PracticeCredits)
    {
        if (Value>0 && SaleStart!=-2) CityNotice(TEXT("Balance limit reached. You kept the loot."));
        SaleStart=Value>0 ? -2 : -1;
        PracticePoint=INDEX_NONE;
        return;
    }
    const double Now=GetWorld()->GetGameState()->GetServerWorldTimeSeconds();
    if (Point!=PracticePoint || SaleStart<0) SaleStart=Now;
    PracticePoint=Point;
    if ((Now-SaleStart)*1000<ShadyportRules::CaseState::Hold) return;

    // Match FieldLootValue exactly. Keep the kit, personal items and the secure pouch.
    FieldPack.RemoveAll([this](const FShadyportFieldItem& Item)
    {
        if (Item.bPersonal || !ShadyportFieldGrid::IsValuable(Item.Kind)) return false;
        for (int32& Key:FieldShortcuts) if (Key==Item.Id) Key=0;
        return true;
    });
    PracticeCredits+=Value;
    SaleStart=-1;
    PracticePoint=INDEX_NONE;
    ForceNetUpdate();
}

void AShadyportPlayerController::FieldTick(AShadyportCharacter& Runner)
{
    if (!HasAuthority() || !Bay(GetWorld())) return;
    if (bFieldReady && ShadyportAlpha::Equips(GetWorld())) TickPracticeSale(Runner);
    if (!bHasBase && !ShadyportAlpha::Active(GetWorld()) &&
        !(AdminMode() && GetWorld()->GetGameState<AShadyportGameState>()->Block)) return;
    if (!bFieldReady) BeginField(Runner);
    if (!bFieldReady) return;
    SyncFieldPack(Runner);
    SyncMagazines(Runner);
    if (FieldAuthorityMode>Mode(EMode::Player)) SyncFieldTarget(Runner);
    else if (FieldAuthorityMode && Runner.Out())
    {
        FieldAuthorityMode=0;
        ClientFieldAccess(FieldAuthorityRequest,0);
    }
}

void AShadyportPlayerController::ServerFieldAccess_Implementation(int32 Request,uint8 Wanted,AActor* Target)
{
    ReleaseFurniture();
    FieldAuthorityRequest=Request;
    if (FieldAuthorityMode==Mode(EMode::Vehicle))
    {
        if (auto* Car=Cast<AShadyportCar>(FieldTarget.Get()); Car && Car->bOpen)
        {
            bool OtherViewer=false;
            for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
            {
                const auto* Other=Cast<AShadyportPlayerController>(It->Get());
                if (Other && Other!=this && Other->FieldTarget.Get()==Car &&
                    Other->FieldAuthorityMode==Mode(EMode::Vehicle))
                {
                    OtherViewer=true;
                    break;
                }
            }
            if (!OtherViewer)
            {
                Car->bOpen=false;
                Car->ForceNetUpdate();
            }
        }
    }
    FieldAuthorityMode=0;
    FieldTarget.Reset();
    FieldExternal.Reset();
    FieldClosed.Reset();
    FieldTitle.Reset();
    FieldSubtitle.Reset();
    FieldContainerCells=Columns*Rows;
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    if (!Wanted || !Runner || Runner->Out() || bVaultRejected || !bFieldReady || !Bay(GetWorld()))
    {
        ClientFieldAccess(Request,0);
        return;
    }
    if (Wanted==Mode(EMode::Player)) FieldAuthorityMode=Wanted;
    else if (Wanted==Mode(EMode::Loot))
    {
        if (auto* Box=Cast<AShadyportFieldCache>(Target); Box && Box->CanReach(*Runner))
        {
            if (Box->FurnitureIndex!=INDEX_NONE)
            {
                auto* Home=Cast<AShadyportHouse>(Box->GetOwner());
                if (Home && (BayHeists::IsControl(Home->SiteId,Box->FurnitureIndex) ||
                    BayHeists::HasSidePanel(Home->SiteId,Box->FurnitureIndex)))
                {
                    if (Home->Resolve(*Runner))
                    {
                        CityNotice(TEXT("Incident resolved"));
                        ClientFieldAccess(Request,0);
                        return;
                    }
                    if (Home->SiteId>=31)
                    {
                        ClientFieldAccess(Request,0);
                        return;
                    }
                }
                if (!Home || !Home->Permitted(*Runner) || !ShadyportRoles::CanRob(*Runner))
                {
                    ClientFieldAccess(Request,0);
                    return;
                }
                if (Home->Cycle.Locks[Box->FurnitureIndex].Open && BayHeists::IsControl(Home->SiteId,Box->FurnitureIndex))
                {
                    ClientFieldAccess(Request,0);
                    return;
                }
                if (Home->SiteId==36)
                {
                    const int32 Index=Box->FurnitureIndex;
                    if (Index==13 || Index==14 || Index>=17)
                    {
                        if (Home->Security.IsValid()) Home->Security->UseVault(*Runner,Box);
                        ClientFieldAccess(Request,0);
                        return;
                    }
                    if (Index==15 && (!Home->Security.IsValid() || !Home->Security->GoldReady()))
                    {
                        ClientFieldAccess(Request,0);
                        return;
                    }
                }
                if (Home->Cycle.Locks[Box->FurnitureIndex].Open)
                {
                    auto* Events=AHeistEvents::Find(GetWorld());
                    if (Events) Events->ReadCode(*Runner,*Box);
                    if (Home->SiteId==33 && Box->FurnitureIndex==0 && (!Events || !Events->ShipmentActive()))
                        Home->GrantCode(*Runner);
                }
                if (!Home->Cycle.Locks[Box->FurnitureIndex].Open)
                {
                    OpeningFurniture=Box;
                    OpeningRunner=Runner;
                    OpeningHealth=Runner->HP+Runner->Armor;
                    GetWorldTimerManager().SetTimer(FurnitureTimer,this,&AShadyportPlayerController::AdvanceFurniture,.05f,true);
                    AdvanceFurniture();
                    return;
                }
            }
            else if (!Box->FurnitureState && Box->OpenSeconds()>0)
            {
                OpeningFurniture=Box;
                OpeningRunner=Runner;
                OpeningHealth=Runner->HP+Runner->Armor;
                GetWorldTimerManager().SetTimer(FurnitureTimer,this,&AShadyportPlayerController::AdvanceFurniture,.05f,true);
                AdvanceFurniture();
                return;
            }
            FieldAuthorityMode=Wanted;
            FieldTarget=Target;
            FieldTitle=AShadyportFieldCache::Label(static_cast<AShadyportFieldCache::EKind>(Box->Kind));
            FieldSubtitle=Box->Title;
            if (Box->FurnitureIndex!=INDEX_NONE)
                FieldContainerCells=BayHeists::ContainerAt(Box->HeistSite,Box->FurnitureIndex).Cells;
            FieldOwnerTag.Reset();
            FieldOwner.Reset();
        }
    }
    else if (Wanted==Mode(EMode::Vehicle))
    {
        if (auto* Car=Cast<AShadyportCar>(Target); Car && Runner->OnFootNow() && CanUseCar(*Runner,*Car))
        {
            if (!Car->AllowsStorage(*Runner))
            {
                CityNotice(TEXT("Lockpick required"),true);
                ClientFieldAccess(Request,0);
                return;
            }
            FieldAuthorityMode=Wanted;
            FieldTarget=Target;
            FieldTitle=Car->IsMotorcycle() ? TEXT("Underseat storage") : TEXT("Trunk");
            FieldSubtitle=Car->FleetName();
            FieldCarOwner(*Car);
            if (GetWorld()->GetGameState<AShadyportGameState>()->Cargo!=Car)
            {
                Car->bOpen=true;
                Car->ForceNetUpdate();
            }
        }
    }
    if (FieldAuthorityMode>Mode(EMode::Player)) SyncFieldTarget(*Runner);
    if (!FieldAuthorityMode) CityNotice(TEXT("Source out of reach"),true);
    ForceNetUpdate();
    ClientFieldAccess(Request,FieldAuthorityMode);
}

bool AShadyportPlayerController::FieldFitsCase() const
{
    return !bFieldReady || FirstFit(FieldPack,{MissionId,Case,0,false},MissionId)!=INDEX_NONE;
}

bool AShadyportPlayerController::FieldFitsTradeItem(uint8 Kind) const
{
    if (!Supplies(Kind) || ShadyportTrade::Amount(Wallet.Carry,Kind)>=ShadyportTrade::StockMask(Kind)) return false;
    if (!bFieldReady)
    {
        auto Trial=Wallet;
        Trial.Carry+=ShadyportTrade::Unit(Kind);
        return Trial.Used()+Goods().Load()<=Capacity;
    }
    return FindStack(FieldPack,{0,Kind,0,true})!=INDEX_NONE || FirstFit(FieldPack,{1,Kind,0,true})!=INDEX_NONE;
}

bool AShadyportPlayerController::FieldOwnsDesign(uint8 Design) const
{
    return !bFieldReady || FieldEquipment.ContainsByPredicate([Design](const FShadyportFieldItem& Item)
        { return Item.Kind==WeaponBase+Design; });
}

bool AShadyportPlayerController::ConsumeFieldSupply(int32 Kind)
{
    const bool bGrenade=Kind>=UtilityBase && Kind<UtilityBase+Caldera::Count && IsUtility(uint8(Kind));
    int32 Id=FieldApplying;
    if (bGrenade)
    {
        // Throws are independent of any medical item being applied.
        const auto Matches=[Kind](const FShadyportFieldItem& Item){ return Item.Kind==Kind && Item.Count>0; };
        const auto* Stack=FieldPack.FindByPredicate([&](const FShadyportFieldItem& Item)
            { return Matches(Item) && FieldShortcuts.Contains(Item.Id); });
        if (!Stack) Stack=FieldPack.FindByPredicate(Matches);
        if (!Stack) return false;
        Id=Stack->Id;
    }
    auto& Holder=Find(FieldPouch,Id) ? FieldPouch : FieldPack;
    auto* P=Find(Holder,Id);
    if (!P || P->Kind!=Kind) return false;
    if (!bGrenade) FieldApplying=0;
    if (P->Count>1)
    {
        --P->Count;
        ForceNetUpdate();
        return true;
    }
    // Keep the countdown on the same shortcut while another stack is carried.
    const auto Carried=FieldCarried();
    const FShadyportFieldItem* Next=FieldShortcuts.Contains(Id) ? Carried.FindByPredicate([&](const FShadyportFieldItem& Item)
        { return Item.Kind==Kind && Item.Id!=Id && !FieldShortcuts.Contains(Item.Id); }) : nullptr;
    const int32 NextId=Next ? Next->Id : 0;
    for (int32& Key : FieldShortcuts) if (Key==Id) Key=NextId;
    if (NextId && FieldShortcuts.Contains(NextId))
        if (auto* Spare=Find(FieldPack,NextId)) Spare->Cell=HotbarCell;
    Remove(Holder,Id);
    ForceNetUpdate();
    return true;
}

TArray<FShadyportFieldItem> AShadyportPlayerController::FieldCarried() const
{
    auto Items=FieldPack;
    Items.Append(FieldPouch);
    return Items;
}

const FShadyportFieldItem* AShadyportPlayerController::FindCarried(int32 Id) const
{
    const auto* Item=Find(FieldPack,Id);
    return Item ? Item : Find(FieldPouch,Id);
}

int32 AShadyportPlayerController::FieldLootValue(bool IncludeSaleBonus) const
{
    ShadyportTrade::Goods Loot;
    int32 Money=0;
    const auto* Events=AHeistEvents::Find(GetWorld());
    for (const auto& Item : FieldPack)
    {
        if (Item.bPersonal) continue;
        if (IncludeSaleBonus && Events && IsValuable(Item.Kind)) Money+=Events->Bonus(Item.Kind,Describe(Item.Kind).Value*Item.Count);
        if (Item.Kind==Silk) ++Loot.Cloth;
        if (Item.Kind==Watch) ++Loot.Watches;
        if (Item.Kind==Cash) Money+=Item.Count;
        if (Item.Kind>=110 && IsValuable(Item.Kind)) Money+=Describe(Item.Kind).Value*Item.Count;
    }
    return Loot.Value()+Money;
}

bool AShadyportPlayerController::HasHeistGold() const
{
    return FieldPack.ContainsByPredicate([](const FShadyportFieldItem& Item){return Item.Kind==130 && Item.Count>0;});
}

bool AShadyportPlayerController::GrantHeistItem(uint8 Kind)
{
    const bool bKit=ShadyportTrade::TrialKit(Kind) && AdminMode() && GetWorld()->GetMapName().EndsWith(TEXT("TestZone"));
    if (!HasAuthority() || !bFieldReady || (Kind<100 && !bKit && !IsUtility(Kind) && Kind!=ShadyportFieldGrid::Silk && Kind!=ShadyportFieldGrid::Watch) || Kind==109 || Kind>137) return false;
    auto* Game=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    // A partially used TestZone starter stack keeps its ownership when topped up from K.
    const bool bTopUpKit=IsUtility(Kind) && FindStack(FieldPack,{0,Kind,0,true})!=INDEX_NONE;
    if (!Game || !AddUnits(FieldPack,Kind,1,bTopUpKit,[Game]{return Game->AllocateFieldItem();})) return false;
    ForceNetUpdate();
    return true;
}

bool AShadyportPlayerController::GrantMissionPicks(int32 Count)
{
    if (!HasAuthority() || !bHasBase || Count<=0 || Count>ShadyportTrade::Limit-Wallet.MissionPicks) return false;
    Wallet.MissionPicks+=Count;
    return true;
}

bool AShadyportPlayerController::GrantFieldCash(int32 Amount)
{
    auto* Game=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    if (!Game || !bFieldReady || Amount>CashStack*Capacity ||
        !AddUnits(FieldPack,Cash,Amount,false,[Game]{return Game->AllocateFieldItem();})) return false;
    ForceNetUpdate();
    return true;
}

bool AShadyportPlayerController::GrantFieldAmmo(int32 Ammo)
{
    auto* Game=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    if (!Game || !bFieldReady || Ammo<0 || Ammo>=AmmoCount) return false;
    const uint8 Kind=uint8(AmmoBase+Ammo);
    if (!AddUnits(FieldPack,Kind,StackLimit(Kind),false,[Game]{return Game->AllocateFieldItem();})) return false;
    ForceNetUpdate();
    return true;
}

bool AShadyportPlayerController::BuyTestZoneAmmo(int32 Ammo)
{
    const auto* State=GetWorld()->GetGameState<AShadyportGameState>();
    if (!State || !State->Block || !AdminMode() || !bFieldReady || Ammo<0 || Ammo>=AmmoCount) return false;
    if (HasAuthority()) return GrantFieldAmmo(Ammo);
    ServerTestZoneAmmo(Ammo);
    return true;
}

int32 AShadyportPlayerController::FieldReserve(int32 Design) const
{
    return Units(FieldPack,AmmoOf(Design))+Units(FieldPouch,AmmoOf(Design));
}

int32 AShadyportPlayerController::TakeFieldAmmo(int32 Design,int32 Rounds)
{
    if (!HasAuthority()) return 0;
    ReloadReceipt.End=0;
    auto* PlayerPawn=Cast<AShadyportCharacter>(GetPawn());
    if (PlayerPawn && PlayerPawn->ReloadUntil>0 && PlayerPawn->DesignIndex()==Design &&
        !ShadyportFps::LoadsByShell(Design) && !IsLocalController() && Rounds>0)
    {
        ReloadReceipt.Owner=PlayerPawn;
        ReloadReceipt.End=PlayerPawn->ReloadUntil;
        ReloadReceipt.Weapon=MagazineItem[PlayerPawn->bCompact ? 1 : 0];
        ReloadReceipt.Loaded=PlayerPawn->Ammo();
        ReloadReceipt.Pack=FieldPack;
        ReloadReceipt.Pouch=FieldPouch;
    }
    // The rounds at risk go first. The pouch only gives what the backpack does not have.
    int32 Taken=TakeUnits(FieldPack,AmmoOf(Design),Rounds);
    Taken+=TakeUnits(FieldPouch,AmmoOf(Design),Rounds-Taken);
    ReloadReceipt.Taken=Taken;
    if (Taken) ForceNetUpdate();
    return Taken;
}

void AShadyportPlayerController::SyncMagazines(AShadyportCharacter& Runner)
{
    if (!HasAuthority() || !bFieldReady) return;
    for (int32 Cell=0;Cell<2;++Cell)
    {
        const int32 Design=Cell ? Runner.SidearmDesign : Runner.PrimaryDesign;
        int32& Pool=Cell ? Runner.SpareCharge : Runner.Charge;
        auto* Item=FieldEquipment.FindByPredicate([&](const FShadyportFieldItem& Entry)
            { return Entry.Cell==Cell && Entry.Kind==WeaponBase+Design; });
        if (!Item) { MagazineItem[Cell]=0; continue; }
        if (MagazineItem[Cell]!=Item->Id)
        {
            const int32 Limit=ShadyportFps::Magazine(Design);
            MagazineItem[Cell]=Item->Id;
            Pool=Item->Loaded<0 ? Limit : FMath::Min(Item->Loaded,Limit);
        }
        Item->Loaded=Pool;
    }
}

void AShadyportPlayerController::RestockFieldAmmo()
{
    auto* Game=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    if (!Game || !bFieldReady) return;
    for (const auto& Item : FieldEquipment)
    {
        if (!IsWeapon(Item.Kind)) continue;
        const uint8 Kind=AmmoOf(Item.Kind-WeaponBase);
        AddUnits(FieldPack,Kind,StackLimit(Kind)-FieldReserve(Item.Kind-WeaponBase),false,[Game]{return Game->AllocateFieldItem();});
    }
    ForceNetUpdate();
}

bool AShadyportPlayerController::GrantFieldPouch(int32 Pouch)
{
    auto* Game=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
    if (!Game || !bFieldReady || Pouch<0 || Pouch>=PouchCount) return false;
    if (!AddUnits(FieldPack,uint8(PouchBase+Pouch),1,false,[Game]{return Game->AllocateFieldItem();})) return false;
    ForceNetUpdate();
    return true;
}

int32 AShadyportPlayerController::FieldPouchSpaces() const
{
    const auto* Worn=FieldEquipment.FindByPredicate([](const FShadyportFieldItem& Item){ return IsPouch(Item.Kind); });
    return Worn ? PouchSpaces(Worn->Kind) : 0;
}

// The pouch is a row of spaces, limited by the pouch worn. What is inside belongs to the pouch, not to the wallet.
int32 AShadyportPlayerController::MoveToFieldPouch(AShadyportCharacter& Runner,TArray<FShadyportFieldItem>& Source,
    FShadyportFieldItem Item,int32 Cell)
{
    const int32 Spaces=FieldPouchSpaces();
    const bool bInside=&Source==&FieldPouch;
    if (!Spaces) return 0;
    if (!FitsPouch(Item.Kind)) return 0;
    if (Cell<INDEX_NONE || Cell>=Spaces || (bInside && Cell==INDEX_NONE)) return 0;
    const auto* Current=Find(Source,Item.Id);
    if (!Current || !(*Current==Item) || Item.Count<1 || Item.Count>StackLimit(Item.Kind) ||
        !FitsPouchLimits(FieldPouch,Spaces) || (!bInside && Find(FieldPouch,Item.Id))) return 0;
    const bool bOwned=Item.bPersonal;
    const int32 Whole=Item.Count;
    if (bOwned && ShadyportTrade::Amount(Wallet.Carry,Item.Kind)<Whole) return 0;
    Item.bPersonal=false;
    int32 Into=0;
    for (int32 Stack=FindPouchStack(FieldPouch,Item,Cell);Stack!=INDEX_NONE && Item.Count;
        Stack=Cell==INDEX_NONE ? FindPouchStack(FieldPouch,Item) : INDEX_NONE)
    {
        const int32 Added=FMath::Min<int32>(Item.Count,StackLimit(Item.Kind)-FieldPouch[Stack].Count);
        FieldPouch[Stack].Count+=Added;
        Item.Count-=Added;
        Into=FieldPouch[Stack].Id;
    }
    const bool bJoined=Item.Count<Whole;
    if (bJoined)
    {
        if (Item.Count) Find(Source,Item.Id)->Count=Item.Count;
        else
        {
            // The key follows the units to the stack that took them.
            const int32 Key=FieldShortcuts.Contains(Into) ? 0 : Into;
            for (int32& Slot : FieldShortcuts) if (Slot==Item.Id) Slot=Key;
            Remove(Source,Item.Id);
        }
    }
    int32 Left=Item.Count;
    if (Left && (!bJoined || Cell==INDEX_NONE))
    {
        if (PlaceInPouch(FieldPouch,Spaces,Item,Cell))
        {
            if (!bInside) Remove(Source,Item.Id);
            Left=0;
        }
        else if (!bJoined)
            return 0;
    }
    if (bOwned && Whole>Left)
    {
        Wallet.Carry-=ShadyportTrade::Unit(Item.Kind)*(Whole-Left);
        ClientStatement(Wallet.Encode(),-2,0);
    }
    if (FieldAuthorityMode>Mode(EMode::Player)) SyncFieldTarget(Runner);
    ForceNetUpdate();
    return Left || !Find(FieldPouch,Item.Id) ? Into : Item.Id;
}

void AShadyportPlayerController::ClearFieldLoot(AShadyportCharacter* Runner,bool bDrop,bool bDeath)
{
    if (!HasAuthority() || !bFieldReady) return;
    if (Runner) SyncMagazines(*Runner);
    TArray<FShadyportFieldItem> Loss;
    for (const auto& Item : FieldPack)
        if (Item.Kind!=Case && (!Item.bPersonal || (bDeath && Supplies(Item.Kind)))) Loss.Add_GetRef(Item).bPersonal=false;
    TArray<FShadyportFieldItem> Overflow;
    for (auto& Drop : Loss)
    {
        if (Drop.Cell!=HotbarCell) continue;
        const int32 Free=FirstFit(Loss,Drop,Drop.Id);
        if (Free!=INDEX_NONE) Drop.Cell=uint8(Free);
        else Insert(Overflow,Drop);
    }
    Loss.RemoveAll([](const auto& Drop){return Drop.Cell==HotbarCell;});
    if (bDeath)
    {
        // Supplies are lost like any other object. The next sync takes them out of the backpack.
        Wallet.Carry=0;
        FieldPack.RemoveAll([](const FShadyportFieldItem& Item){ return Item.bPersonal && Supplies(Item.Kind); });
        ClientStatement(Wallet.Encode(),-2,0);
    }
    // The pouch worn stays on, with everything inside.
    for (const auto& Item : FieldEquipment)
        if (!Item.bPersonal && !IsPouch(Item.Kind))
        {
            FShadyportFieldItem Dropped=Item;
            if (Runner && IsVest(Item.Kind)) Dropped.StoredArmor=Runner->Armor;
            if (!Insert(Loss,Dropped)) Insert(Overflow,Dropped);
        }
    if (bDrop && Runner && !Loss.IsEmpty())
    {
        const FVector Origin=Runner->GetActorLocation();
        FCollisionQueryParams Trace(SCENE_QUERY_STAT(FieldDropFloor),false,Runner);
        FHitResult Floor;
        if (GetWorld()->LineTraceSingleByChannel(Floor,Origin,Origin-FVector(0,0,350),ECC_WorldStatic,Trace))
        {
            AShadyportFieldCache::Create(*GetWorld(),AShadyportFieldCache::Person,Floor.ImpactPoint,
                PlayerState ? PlayerState->GetPlayerName() : TEXT("Operator"),Loss,
                FRotationMatrix::MakeFromZX(Floor.ImpactNormal,Runner->GetActorForwardVector()).Rotator());
            if (!Overflow.IsEmpty())
                AShadyportFieldCache::Create(*GetWorld(),AShadyportFieldCache::Person,Floor.ImpactPoint+FVector(45,0,0),
                    PlayerState ? PlayerState->GetPlayerName() : TEXT("Operator"),Overflow,
                    FRotationMatrix::MakeFromZX(Floor.ImpactNormal,Runner->GetActorForwardVector()).Rotator());
        }
    }
    for (int32& Key : FieldShortcuts) if (Find(Loss,Key) || Find(Overflow,Key)) Key=0;
    // A sale or a new job takes the goods, not the ammunition or a spare pouch. Only a knockout drops them.
    FieldPack.RemoveAll([bDrop](const FShadyportFieldItem& Item)
        { return !Item.bPersonal && (bDrop || (!IsAmmo(Item.Kind) && !IsPouch(Item.Kind))); });
    if (Runner && FieldEquipment.ContainsByPredicate([](const FShadyportFieldItem& Item)
        { return !Item.bPersonal && IsVest(Item.Kind); }))
        Runner->SetPlateVest(0,true);
    FieldEquipment.RemoveAll([](const FShadyportFieldItem& Item){ return !Item.bPersonal && !IsPouch(Item.Kind); });
    FieldApplying=0;
    if (Runner) FieldDefaultWeapon(*Runner);
    ForceNetUpdate();
}

void AShadyportPlayerController::FieldDefaultWeapon(AShadyportCharacter& Runner)
{
    const int32 Current=Runner.DesignIndex();
    if (FieldOwnsDesign(uint8(Current))) return;
    if (const auto* Weapon=FieldEquipment.FindByPredicate([](const FShadyportFieldItem& Item){return IsWeapon(Item.Kind);}))
        Runner.SelectDesign(Weapon->Kind-WeaponBase);
}

void AShadyportPlayerController::ServerFieldDelete_Implementation(int32 Request,int32 ItemId)
{
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    if (!ItemId || Request!=FieldAuthorityRequest || !FieldAuthorityMode || !Runner || Runner->Out() ||
        bVaultRejected || !bFieldReady || !Bay(GetWorld())) return;
    SyncFieldPack(*Runner);
    SyncMagazines(*Runner);
    auto* Source=Find(FieldPack,ItemId) ? &FieldPack : Find(FieldEquipment,ItemId) ? &FieldEquipment :
        Find(FieldPouch,ItemId) ? &FieldPouch : nullptr;
    if (!Source) return;
    const auto Item=*Find(*Source,ItemId);
    const bool Worn=Source==&FieldEquipment;
    if (FieldApplying==ItemId)
    {
        Applying=FieldApplying=0;
        Runner->ConsumeEnd=0;
    }
    if (Item.Kind==Case)
    {
        if (auto* Game=GetWorld()->GetAuthGameMode<AShadyportGameMode>()) Game->RecoverInventoryCase(Runner);
    }
    if (Item.bPersonal)
    {
        if (Item.Kind==Silk && Cloth) --Cloth;
        else if (Item.Kind==Watch && Watches) --Watches;
        else if (Item.Kind>=ShadyportTrade::FirstStock && Item.Kind<ShadyportTrade::Count)
        {
            const int32 UnitsHeld=ShadyportTrade::Amount(Wallet.Carry,Item.Kind);
            Wallet.Carry-=ShadyportTrade::Unit(Item.Kind)*FMath::Min<int32>(UnitsHeld,Item.Count);
        }
    }
    Remove(*Source,ItemId);
    for (int32& Slot : FieldShortcuts) if (Slot==ItemId) Slot=0;
    if (IsUtility(Item.Kind) && Runner->Utility==Item.Kind-UtilityBase+1) Runner->ServerUtility(0);
    if (Worn && IsPouch(Item.Kind))
    {
        // Keep overflow available when another pouch is equipped.
        for (int32 I=FieldPouch.Num()-1;I>=0;--I)
            if (Insert(FieldPack,FieldPouch[I])) FieldPouch.RemoveAt(I);
    }
    if (Worn && IsVest(Item.Kind))
    {
        Wallet.Vest=0;
        Runner->SetPlateVest(0,true);
    }
    if (Worn && IsWeapon(Item.Kind) && Runner->DesignIndex()==Item.Kind-WeaponBase)
    {
        Runner->bHolstered=true;
        Runner->ReloadUntil=Runner->EquipUntil=0;
        FieldDefaultWeapon(*Runner);
        Runner->ForceNetUpdate();
    }
    ClientStatement(Wallet.Encode(),-2,0);
    ForceNetUpdate();
}

// No client ever asks with this number, so its window stays closed.
static constexpr int32 QuietRequest=-1;

void AShadyportPlayerController::ServerEmptyShelf_Implementation(AShadyportFieldCache* Shelf)
{
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    if (!Shelf || !Shelf->InSight() || Shelf->Stock.IsEmpty() || !Runner || FieldAuthorityMode || EmptyingShelf.IsValid() ||
        !Shelf->CanReach(*Runner) || (Shelf->IsCart() && Runner->GetVelocity().Size()>ShadyportLootReveal::DragMoves)) return;
    // What will really go, tried on a copy of the backpack in the same order. The gesture shows exactly these objects.
    const bool bThief=ShadyportRoles::CanRob(*Runner);
    bool bForbidden=false,bLoot=false;
    auto Pack=FieldPack;
    TArray<int32> Plan;
    TArray<uint8> Places;
    for (const int32 Id:Shelf->Sweep(Runner->LeftHold()))
    {
        // Decoration needs no room.
        if (Id<0)
        {
            Plan.Add(Id);
            Places.Add(uint8(Shelf->PlaceOf(Id)));
            continue;
        }
        const auto* Lying=Find(Shelf->Stock,Id);
        if (!Lying) continue;
        auto Item=*Lying;
        if (!bThief && IsValuable(Item.Kind)) { bForbidden=true; continue; }
        // Something smaller may still fit.
        if (FirstFit(Pack,Item)==INDEX_NONE)
        {
            int32 Room=0;
            for (const auto& Entry:Pack)
                if (Entry.Cell!=HotbarCell && Entry.Kind==Item.Kind && Entry.bPersonal==Item.bPersonal)
                    Room+=FMath::Max(0,StackLimit(Entry.Kind)-Entry.Count);
            if (Room<Item.Count) continue;
        }
        for (int32 Stack=FindStack(Pack,Item);Stack!=INDEX_NONE && Item.Count;Stack=FindStack(Pack,Item))
        {
            const int32 Added=FMath::Min<int32>(Item.Count,StackLimit(Item.Kind)-Pack[Stack].Count);
            Pack[Stack].Count+=Added;
            Item.Count-=Added;
        }
        if (Item.Count) Insert(Pack,Item);
        bLoot=true;
        Plan.Add(Id);
        Places.Add(uint8(Shelf->PlaceOf(Id)));
    }
    if (!bLoot)
    {
        CityNotice(bForbidden ? TEXT("Only the thief can collect valuables to extract") : TEXT("The item does not fit there"),true);
        return;
    }
    ServerFieldAccess_Implementation(QuietRequest,Mode(EMode::Loot),Shelf);
    const bool bAllowed=FieldAuthorityMode==Mode(EMode::Loot) && FieldTarget.Get()==Shelf;
    ServerFieldAccess_Implementation(QuietRequest,0,nullptr);
    if (!bAllowed) return;
    EmptyingShelf=Shelf;
    ShelfRunner=Runner;
    ShelfPlan=MoveTemp(Plan);
    ShelfNext=0;
    ShelfSince=Runner->Clock();
    // A single object goes in the hand, like the money on a desk.
    if (ShelfPlan.Num()==1) { AdvanceShelf(); return; }
    Runner->ShowSweep(Shelf,Places);
    GetWorldTimerManager().SetTimer(ShelfTimer,this,&AShadyportPlayerController::AdvanceShelf,
        float(Shelf->IsCart() ? ShadyportLootReveal::DragGap(ShelfPlan.Num()) : ShadyportLootReveal::SweepGap(ShelfPlan.Num())),true,float(ShadyportLootReveal::SweepFirst));
}

void AShadyportPlayerController::ReleaseShelf()
{
    GetWorldTimerManager().ClearTimer(ShelfTimer);
    EmptyingShelf.Reset();
    ShelfRunner.Reset();
    ShelfPlan.Reset();
}

void AShadyportPlayerController::AdvanceShelf()
{
    auto* Shelf=EmptyingShelf.Get();
    auto* Runner=ShelfRunner.Get();
    const auto Interrupt=[&]()
    {
        if (Runner) Runner->StopSweep();
        ReleaseShelf();
    };
    // Walking away, a shot, the inventory or another piece of furniture ends it. What was taken stays taken.
    if (!Shelf || !Runner || GetPawn()!=Runner || Runner->Out() || Runner->Downed() || FieldAuthorityMode || !ShelfPlan.IsValidIndex(ShelfNext) ||
        OpeningFurniture.IsValid() || Runner->ShotAge()<Runner->Clock()-ShelfSince || !Shelf->CanReach(*Runner) ||
        (Shelf->IsCart() && Runner->GetVelocity().Size()>ShadyportLootReveal::DragMoves))
    {
        Interrupt();
        return;
    }
    const int32 Id=ShelfPlan[ShelfNext++];
    if (Id<0) Shelf->Undress(AShadyportFieldCache::BoardOf(Id));
    // Somebody else may have been quicker.
    else if (Find(Shelf->Stock,Id))
    {
        // The same steps as the window, in one go: reach, permission, alarm, space and records.
        const TGuardValue<bool> Hush(bShelfQuiet,ShelfPlan.Num()>1);
        ServerFieldAccess_Implementation(QuietRequest,Mode(EMode::Loot),Shelf);
        const bool bAllowed=FieldAuthorityMode==Mode(EMode::Loot) && FieldTarget.Get()==Shelf;
        if (bAllowed)
        {
            ServerFieldMove_Implementation(QuietRequest,Id,uint8(EZone::Pack),INDEX_NONE);
            if (Shelf->Stock.IsEmpty() && Shelf->FurnitureState!=2) Shelf->SetFurnitureState(2);
        }
        Shelf->Expose();
        ServerFieldAccess_Implementation(QuietRequest,0,nullptr);
        if (!bAllowed) { Interrupt(); return; }
    }
    if (ShelfPlan.IsValidIndex(ShelfNext)) return;
    // The boards are bare now, except for the loot that did not fit.
    if (Shelf->Stock.Num())
    {
        const bool bForbidden=!ShadyportRoles::CanRob(*Runner) &&
            Shelf->Stock.ContainsByPredicate([](const FShadyportFieldItem& Item) { return IsValuable(Item.Kind); });
        CityNotice(bForbidden ? TEXT("Only the thief can collect valuables to extract") : TEXT("The item does not fit there"),true);
    }
    ReleaseShelf();
}

void AShadyportPlayerController::ServerFieldMove_Implementation(int32 Request,int32 ItemId,uint8 RawZone,int32 Cell)
{
    const int32 Received=MoveFieldItem(Request,ItemId,RawZone,Cell);
    if (Request!=QuietRequest && Request==FieldAuthorityRequest && FieldAuthorityMode)
        ClientFieldResult(Request,Received ? Received : ItemId,Received!=0);
}

int32 AShadyportPlayerController::MoveFieldItem(int32 Request,int32 ItemId,uint8 RawZone,int32 Cell)
{
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    if (Request!=FieldAuthorityRequest || !FieldAuthorityMode || !Runner || Runner->Out() ||
        bVaultRejected || !bFieldReady || !Bay(GetWorld())) return 0;
    if (FieldAuthorityMode>Mode(EMode::Player) && !CanAccessFieldTarget(*Runner))
    {
        SyncFieldTarget(*Runner);
        return 0;
    }
    if (Applying && FieldApplying==ItemId) return 0;
    SyncFieldPack(*Runner);
    SyncMagazines(*Runner);
    if (FieldAuthorityMode>Mode(EMode::Player)) SyncFieldTarget(*Runner);
    auto* External=Stock(FieldTarget.Get());
    auto* Source=Find(FieldPack,ItemId) ? &FieldPack : Find(FieldEquipment,ItemId) ? &FieldEquipment :
        Find(FieldPouch,ItemId) ? &FieldPouch : External && Find(*External,ItemId) ? External : nullptr;
    if (!Source) return 0;
    auto* Searched=Cast<AShadyportFieldCache>(FieldTarget.Get());
    if (Source==External && Searched && Searched->IsHidden(ItemId)) return 0;
    FShadyportFieldItem Item=*Find(*Source,ItemId);
    const uint8 LootKind=Item.Kind;
    const int32 LootCount=Item.Count;
    if (Source==&FieldEquipment && IsVest(Item.Kind)) Item.StoredArmor=Runner->Armor;
    const EZone Zone=static_cast<EZone>(RawZone);
    // Whatever really leaves the drawer flies to the backpack. The hotbar goes through the backpack move above.
    FVector LootFrom=FVector::ZeroVector;
    const auto* Drawer=Source==External && Zone!=EZone::External && Zone!=EZone::Hotbar ? Cast<AShadyportFieldCache>(FieldTarget.Get()) : nullptr;
    const bool bFromDrawer=Drawer && Drawer->LootPoint(LootFrom,ItemId);
    ON_SCOPE_EXIT
    {
        if (!bFromDrawer || bShelfQuiet) return;
        const auto* Left=Find(*External,ItemId);
        if (!Left || Left->Count<LootCount) Runner->ShowLoot(LootKind,LootCount>=CashStack,LootFrom,!Drawer->InSight());
    };
    if (Source==External && (IsValuable(Item.Kind) || Item.Kind==Case))
    {
        const auto* Identity=Runner->GetPlayerState<AShadyportPlayerState>();
        if (!Identity || !ShadyportRoles::CanRob(*Runner))
            return 0;
    }

    bool Reported=false;
    const auto Transferred=[&,this,Kind=Item.Kind](int32 Count,int32 IntoId,bool Withdraw)
    {
        if (Count<=0) return;
        auto* Missions=FindComponentByClass<UHeistMissions>();
        int32 Original=0;
        if (Withdraw)
        {
            if (auto* Box=Cast<AShadyportFieldCache>(FieldTarget.Get()))
                if (auto* Home=Cast<AShadyportHouse>(Box->GetOwner()))
                {
                    if (!Reported) Home->Crime(*Runner,true);
                    if (int32* Left=Home->OriginalUnits.Find(ItemId); Left && *Left>0)
                    {
                        Original=FMath::Min(Count,*Left);
                        *Left-=Original;
                        if (auto* Dossier=UShadyportCaseWatch::Of(this)) Dossier->Took(*Home,*Box,Kind);
                        if (Missions && Home->SiteId<BayHeists::SiteCount)
                            Missions->Record(Home->SiteId,Kind,Original,IsValuable(Kind) ? Describe(Kind).Value*Original : 0,ItemId,IntoId);
                    }
                }
            if (!Reported)
                if (auto* Identity=Runner->GetPlayerState<AShadyportPlayerState>();
                    Identity && Identity->Profile==ShadyportCity::Thief && ShadyportRoles::CanRob(*Runner))
                    Identity->bWanted=true;
            Reported=true;
        }
        if (Missions && IntoId!=ItemId && Count>Original) Missions->MoveUnits(ItemId,IntoId,Count-Original);
    };
    if (Zone==EZone::Pouch)
    {
        auto* Box=Source==External ? Cast<AShadyportFieldCache>(FieldTarget.Get()) : nullptr;
        if (Box && Box->HeistSite==37) return 0;
        const auto Before=FieldPouch;
        const int32 Received=MoveToFieldPouch(*Runner,*Source,Item,Cell);
        for (const auto& Entry:FieldPouch)
        {
            if (Entry.Kind!=Item.Kind) continue;
            const auto* Previous=Before.FindByPredicate([&](const auto& Old){return Old.Id==Entry.Id;});
            Transferred(Entry.Count-(Previous ? Previous->Count : 0),Entry.Id,Box && Box->FurnitureIndex!=INDEX_NONE);
        }
        return Received;
    }

    if (Zone==EZone::Hotbar)
    {
        if (Item.Kind==Case) return 0;
        const int32 BoundId=FieldShortcuts.IsValidIndex(Cell) ? FieldShortcuts[Cell] : 0;
        if (Source==External)
        {
            if (auto* BoundPack=BoundId ? Find(FieldPack,BoundId) : nullptr;
                BoundPack && BoundPack->Kind==Item.Kind && !BoundPack->bPersonal && BoundPack->Count<StackLimit(Item.Kind))
            {
                const auto* Box=Cast<AShadyportFieldCache>(FieldTarget.Get());
                const bool FromHouse=Box && Box->FurnitureIndex!=INDEX_NONE;
                const int32 Added=FMath::Min<int32>(Item.Count,StackLimit(Item.Kind)-BoundPack->Count);
                BoundPack->Count+=Added;
                Item.Count-=Added;
                Transferred(Added,BoundPack->Id,FromHouse || IsValuable(Item.Kind));
                if (Item.Count) Find(*External,ItemId)->Count=Item.Count;
                else Remove(*External,ItemId);
                SyncFieldTarget(*Runner);
                ForceNetUpdate();
                return BoundPack->Id;
            }
            if (!CanTakeToShortcut(FieldShortcuts,FieldPack,Item,Cell)) return 0;
            const int32 TakenId=MoveFieldItem(Request,ItemId,uint8(EZone::Pack),INDEX_NONE);
            const auto* Taken=TakenId ? Find(FieldPack,TakenId) : nullptr;
            if (!Taken) return 0;
            if (FieldShortcuts.IndexOfByKey(TakenId)==Cell) return TakenId;
            Item=*Taken;
            ItemId=Item.Id;
            Source=&FieldPack;
        }
        const int32 Previous=FieldShortcuts.IndexOfByKey(ItemId);
        if (Cell==INDEX_NONE)
        {
            if (Previous==INDEX_NONE) return 0;
            if (auto* Held=Find(FieldPack,ItemId))
            {
                const int32 Free=FirstFit(FieldPack,*Held,ItemId);
                if (Free==INDEX_NONE) return 0;
                Held->Cell=uint8(Free);
            }
            FieldShortcuts[Previous]=0;
        }
        else
        {
            if (!CanBindShortcut(FieldShortcuts,FieldCarried(),FieldEquipment,Item,Cell)) return 0;
            if (BoundId && BoundId!=ItemId)
            {
                if (auto* BoundPack=Find(FieldPack,BoundId);
                    BoundPack && BoundPack->Kind==Item.Kind && BoundPack->Count<StackLimit(Item.Kind) &&
                    ((Source==&FieldPack && BoundPack->bPersonal==Item.bPersonal) || (Source==&FieldPouch && !BoundPack->bPersonal)))
                {
                    const int32 Added=FMath::Min<int32>(Item.Count,StackLimit(Item.Kind)-BoundPack->Count);
                    BoundPack->Count+=Added;
                    Item.Count-=Added;
                    Transferred(Added,BoundPack->Id,false);
                    if (Item.Count) Find(*Source,ItemId)->Count=Item.Count;
                    else
                    {
                        if (Previous!=INDEX_NONE) FieldShortcuts[Previous]=0;
                        Remove(*Source,ItemId);
                    }
                    ForceNetUpdate();
                    return BoundPack->Id;
                }
                if (auto* BoundPouch=Find(FieldPouch,BoundId);
                    BoundPouch && BoundPouch->Kind==Item.Kind && BoundPouch->Count<StackLimit(Item.Kind))
                {
                    if (const int32 Joined=MoveToFieldPouch(*Runner,*Source,Item,BoundPouch->Cell)) return Joined;
                    return 0;
                }
            }
            if (Previous!=INDEX_NONE) Swap(FieldShortcuts[Previous],FieldShortcuts[Cell]);
            else
            {
                if (auto* Old=Find(FieldPack,FieldShortcuts[Cell]))
                {
                    if (Applying && FieldApplying==Old->Id) return 0;
                    const int32 Free=FirstFit(FieldPack,*Old,ItemId);
                    if (Free==INDEX_NONE) return 0;
                    Old->Cell=uint8(Free);
                }
                FieldShortcuts[Cell]=ItemId;
            }
            if (auto* Held=Find(FieldPack,ItemId)) Held->Cell=HotbarCell;
        }
        ForceNetUpdate();
        return ItemId;
    }

    auto* Destination=Zone==EZone::Pack ? &FieldPack :
        Zone==EZone::Equipment && FieldAuthorityMode==Mode(EMode::Player) ? &FieldEquipment :
        Zone==EZone::External ? External : nullptr;
    if (!Destination || Cell<INDEX_NONE || Cell>=Capacity) return 0;
    // A drop never joins a stack that is still closed.
    if (Destination==External && Searched && Cell!=INDEX_NONE && Searched->HidesCell(Cell)) return 0;
    if (Destination==External && Item.bPersonal && !Supplies(Item.Kind) && Item.Kind!=Silk && Item.Kind!=Watch)
        return 0;

    if (IsVest(Item.Kind) && Source!=Destination &&
        (Source==&FieldEquipment || Destination==&FieldEquipment))
    {
        if (Applying) return 0;
    }

    if (Zone==EZone::Equipment)
    {
        if (Cell==INDEX_NONE)
        {
            if (IsVest(Item.Kind)) Cell=2;
            else if (IsPouch(Item.Kind)) Cell=PouchMount;
            else Cell=IsPistol(Item.Kind) ? 1 : 0;
        }
        // Primary mount: any weapon but a pistol. Secondary mount: pistols only.
        if ((Cell!=2 || !IsVest(Item.Kind)) && (Cell!=PouchMount || !IsPouch(Item.Kind)) && (!IsWeapon(Item.Kind) || Cell!=(IsPistol(Item.Kind) ? 1 : 0)))
            return 0;
        if (Item.Cell==Cell && Source==Destination) return ItemId;
        const auto* Identity=Runner->GetPlayerState<AShadyportPlayerState>();
        if (!Identity || (Identity->Profile==ShadyportCity::Civil && IsWeapon(Item.Kind))) return 0;
        if (IsPouch(Item.Kind) && !FitsPouchLimits(FieldPouch,PouchSpaces(Item.Kind)))
            return 0;
        auto* Occupied=FieldEquipment.FindByPredicate([Cell](const FShadyportFieldItem& P){return P.Cell==Cell;});
        int32 ReplacedWeapon=0;
        if (Occupied)
        {
            if (Source==Destination)
            {
                if (IsVest(Item.Kind)!=IsVest(Occupied->Kind)) return 0;
                Occupied->Cell=Item.Cell;
                Find(FieldEquipment,Item.Id)->Cell=uint8(Cell);
            }
            else
            {
                if (!CanPlace(*Source,*Occupied,Item.Cell,Item.Id))
                    return 0;
                FShadyportFieldItem Replaced=*Occupied;
                if (IsWeapon(Replaced.Kind)) ReplacedWeapon=Replaced.Id;
                if (IsVest(Replaced.Kind)) Replaced.StoredArmor=Runner->Armor;
                Replaced.Cell=Item.Cell;
                *Find(*Source,Item.Id)=Replaced;
                Item.Cell=uint8(Cell);
                *Occupied=Item;
            }
        }
        else
        {
            Remove(*Source,Item.Id);
            Item.Cell=uint8(Cell);
            FieldEquipment.Add(Item);
        }
        if (!IsWeapon(Item.Kind))
            for (int32& Key : FieldShortcuts) if (Key==Item.Id) Key=0;
        if (IsPouch(Item.Kind))
        {
            // A smaller pouch closes up the gaps between the objects.
            const int32 Spaces=PouchSpaces(Item.Kind);
            if (FieldPouch.ContainsByPredicate([Spaces](const FShadyportFieldItem& P){return P.Cell>=Spaces;}))
                CompactPouch(FieldPouch);
        }
        if (IsVest(Item.Kind))
        {
            // Keep the moved item and its identity, including for personal vests.
            Wallet.Vest=Item.bPersonal ? Item.Kind : 0;
            Runner->Armor=Item.StoredArmor;
            Runner->SetPlateVest(Item.Kind,false);
            Find(FieldEquipment,Item.Id)->StoredArmor=0;
            ClientStatement(Wallet.Encode(),-2,0);
        }
        if (IsWeapon(Item.Kind) && Source!=Destination)
        {
            // The equipped weapon inherits the hotbar key of the weapon it replaced.
            const int32 Inherited=ReplacedWeapon ? FieldShortcuts.IndexOfByKey(ReplacedWeapon) : INDEX_NONE;
            if (Inherited!=INDEX_NONE)
            {
                for (int32& Key : FieldShortcuts) if (Key==Item.Id) Key=0;
                FieldShortcuts[Inherited]=Item.Id;
            }
            else if (!FieldShortcuts.Contains(Item.Id))
            {
                const int32 Free=FieldShortcuts.IsValidIndex(Cell) && !FieldShortcuts[Cell] ? Cell : FreeShortcut(FieldShortcuts,Item.Kind);
                if (Free!=INDEX_NONE) FieldShortcuts[Free]=Item.Id;
            }
        }
        if (IsWeapon(Item.Kind))
        {
            // A swap cancels the reload of the weapon that leaves, or its rounds would go into the new one.
            if (Source!=Destination) Runner->ReloadUntil=Runner->EquipUntil=0;
            Runner->SelectDesign(Item.Kind-WeaponBase);
            SyncMagazines(*Runner);
        }
        ForceNetUpdate();
        return ItemId;
    }

    const auto* Vehicle=Destination==External ? Cast<AShadyportCar>(FieldTarget.Get()) : nullptr;
    const bool bUnderSeat=Vehicle && Vehicle->IsMotorcycle();
    if (bUnderSeat && !FitsUnderSeat(Item.Kind,Cell==INDEX_NONE ? 0 : Cell)) return 0;
    if (Source==&FieldEquipment && IsPouch(Item.Kind) && FieldPouch.Num())
        return 0;
    const auto* FurnitureBox=Cast<AShadyportFieldCache>(FieldTarget.Get());
    const bool FromHouse=FurnitureBox && FurnitureBox->FurnitureIndex!=INDEX_NONE && Source==External;
    int32 FurnitureCell=INDEX_NONE;
    if (Destination==External && FurnitureBox && FurnitureBox->FurnitureIndex!=INDEX_NONE)
    {
        if (FurnitureBox->HeistSite==37 && Source!=Destination) return 0;
        const int32 Cells=BayHeists::ContainerAt(FurnitureBox->HeistSite,FurnitureBox->FurnitureIndex).Cells;
        const auto Plan=BayHeists::PlanDeposit(Cells,*Destination,Item,Cell,Source==Destination,
            Describe,StackLimit,FindStack);
        if (!Plan.Allowed)
            return 0;
        if (Source==Destination && Plan.Cell==INDEX_NONE)
            if (const auto* Home=Cast<AShadyportHouse>(FurnitureBox->GetOwner());
                Home && Home->OriginalUnits.FindRef(ItemId)>0) return 0;
        FurnitureCell=Plan.Cell;
    }
    // Equal supplies join: a quick transfer fills the open stacks first, a drop fills the stack under the pointer.
    const bool bGivesUp=Destination==External && Item.bPersonal && Supplies(Item.Kind);
    if (bGivesUp && ShadyportTrade::Amount(Wallet.Carry,Item.Kind)<Item.Count) return 0;
    const int32 Ignored=Source==Destination ? ItemId : 0;
    if (Cell==INDEX_NONE ? Source!=Destination : !CanPlace(*Destination,Item,Cell,Ignored))
    {
        FShadyportFieldItem Arriving=Item;
        if (Destination==External) Arriving.bPersonal=false;
        // A click must leave the entire stack untouched if the remainder cannot fit.
        if (Source==External && Destination==&FieldPack && Cell==INDEX_NONE &&
            FirstFit(*Destination,Arriving)==INDEX_NONE)
        {
            int32 Room=0;
            for (const auto& Entry : *Destination)
                if (Entry.Cell!=HotbarCell && Entry.Kind==Arriving.Kind && Entry.bPersonal==Arriving.bPersonal && Entry.Id!=Arriving.Id)
                    Room+=FMath::Max(0,StackLimit(Entry.Kind)-Entry.Count);
            if (Room<Arriving.Count)
                return 0;
        }
        int32 Joined=0,Into=0;
        for (int32 Stack=FindStack(*Destination,Arriving,Cell);Stack!=INDEX_NONE && Arriving.Count;
            Stack=Cell==INDEX_NONE ? FindStack(*Destination,Arriving) : INDEX_NONE)
        {
            auto& Open=(*Destination)[Stack];
            const int32 Added=FMath::Min<int32>(Arriving.Count,StackLimit(Item.Kind)-Open.Count);
            Open.Count+=Added;
            Arriving.Count-=Added;
            Joined+=Added;
            Into=Open.Id;
            // Units that join a stack still to appear bring it into view, or they would seem lost.
            if (Destination==External && Searched) Searched->Reveal(Into);
            Transferred(Added,Into,Source!=Destination && (FromHouse || (Source==External && IsValuable(Item.Kind))));
        }
        if (Joined)
        {
            if (bGivesUp)
            {
                Wallet.Carry-=ShadyportTrade::Unit(Item.Kind)*Joined;
                ClientStatement(Wallet.Encode(),-2,0);
            }
            Item.Count=Arriving.Count;
            if (Item.Count) Find(*Source,ItemId)->Count=Item.Count;
            else
            {
                // Only a protected pouch shortcut follows a merge into the backpack.
                const int32 Key=Source==&FieldPouch && Destination==&FieldPack && !FieldShortcuts.Contains(Into) ? Into : 0;
                if (Key && FieldShortcuts.Contains(ItemId)) Find(FieldPack,Key)->Cell=HotbarCell;
                for (int32& Slot : FieldShortcuts) if (Slot==ItemId) Slot=Key;
                Remove(*Source,ItemId);
            }
            if (!Item.Count || Cell!=INDEX_NONE || FirstFit(*Destination,Item)==INDEX_NONE)
            {
                if (FieldAuthorityMode>Mode(EMode::Player)) SyncFieldTarget(*Runner);
                ForceNetUpdate();
                return Into;
            }
        }
    }
    if (Cell==INDEX_NONE) Cell=FurnitureCell!=INDEX_NONE ? FurnitureCell : FirstFit(*Destination,Item,Ignored);
    if ((bUnderSeat && !FitsUnderSeat(Item.Kind,Cell)) || !CanPlace(*Destination,Item,Cell,Ignored))
        return 0;
    if (Source==Destination)
    {
        if (Item.Cell==HotbarCell)
            for (int32& Key : FieldShortcuts) if (Key==ItemId) Key=0;
        Find(*Source,ItemId)->Cell=uint8(Cell);
        if (Source==External) SyncFieldTarget(*Runner);
        ForceNetUpdate();
        return ItemId;
    }
    if (Source==&FieldEquipment && IsWeapon(Item.Kind) &&
        !FieldEquipment.ContainsByPredicate([ItemId](const FShadyportFieldItem& P){return P.Id!=ItemId && IsWeapon(P.Kind);}))
        return 0;

    if (Item.Kind==Case)
    {
        auto* Car=Cast<AShadyportCar>(FieldTarget.Get());
        auto* Game=GetWorld()->GetAuthGameMode<AShadyportGameMode>();
        const auto* State=GetWorld()->GetGameState<AShadyportGameState>();
        if (!Car || !Game || !State) return 0;
        if (Source==&FieldPack && Runner->HasCase()) Game->Store(Car);
        else if (Source==External && State->Cargo==Car)
        {
            Runner->UseRevision=State->Revision;
            Game->AssignCargo(Runner);
        }
        const bool bMoved=Destination==&FieldPack ? Runner->HasCase() : State->Cargo==Car;
        if (!bMoved) return 0;
        Remove(*Source,Item.Id);
        Item.Cell=uint8(Cell);
        Destination->Add(Item);
    }
    else
    {
        if (Destination==External && Item.bPersonal)
        {
            if (Item.Kind==Silk) { if (!Cloth) return 0; --Cloth; }
            else if (Item.Kind==Watch) { if (!Watches) return 0; --Watches; }
            else
            {
                if (ShadyportTrade::Amount(Wallet.Carry,Item.Kind)<Item.Count) return 0;
                Wallet.Carry-=ShadyportTrade::Unit(Item.Kind)*Item.Count;
                ClientStatement(Wallet.Encode(),-2,0);
            }
            Item.bPersonal=false;
        }
        Remove(*Source,Item.Id);
        Item.Cell=uint8(Cell);
        if (Destination==&FieldPack && Source==&FieldPouch && FieldShortcuts.Contains(Item.Id)) Item.Cell=HotbarCell;
        Destination->Add(Item);
        if (Destination==External || (Source==&FieldEquipment && IsWeapon(Item.Kind)))
            for (int32& Key : FieldShortcuts) if (Key==Item.Id) Key=0;
    }
    if (Source!=Destination && (FromHouse || (Source==External && IsValuable(Item.Kind)))) Transferred(Item.Count,ItemId,true);
    if (Source==&FieldEquipment && IsVest(Item.Kind))
    {
        if (Item.bPersonal) UpdateMarketVest(*Runner,0,true);
        else
        {
            Wallet.Vest=0;
            Runner->SetPlateVest(0,true);
        }
        ClientStatement(Wallet.Encode(),-2,0);
    }
    if (Vehicle && !bUnderSeat) if (auto* Dossier=UShadyportCaseWatch::Of(this)) Dossier->Stowed(*Vehicle);
    if (FieldAuthorityMode>Mode(EMode::Player)) SyncFieldTarget(*Runner);
    FieldDefaultWeapon(*Runner);
    ForceNetUpdate();
    return ItemId;
}

void AShadyportPlayerController::ServerFieldUse_Implementation(int32 ItemId,double ObservedReloadEnd)
{
    auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    if (bVaultRejected || !bFieldReady || !Bay(GetWorld()) || !Runner || Runner->Out() || Runner->HasCase()) return;
    const FShadyportFieldItem* Item=Find(FieldEquipment,ItemId);
    if (!Item) Item=FindCarried(ItemId);
    if (!Item) return;
    // Knocked: only the syringe.
    if (Runner->Downed() && Item->Kind!=ShadyportTrade::Syringe) return;
    const bool Portable=(Item->Kind>ShadyportTrade::RepairKit && Item->Kind<ShadyportTrade::Count) ||
        ShadyportTrade::TrialKit(Item->Kind) || IsWeapon(Item->Kind);
    if (Runner->Ride && !Portable) return;
    if (Item->Kind<ShadyportTrade::RepairKit && !FieldShortcuts.Contains(ItemId) && FieldAuthorityMode!=Mode(EMode::Player)) return;
    if (IsUtility(Item->Kind))
    {
        const uint8 Slot=Item->Kind-UtilityBase+1;
        Runner->ServerUtility(Runner->Utility==Slot ? 0 : Slot);
        return;
    }
    if (IsWeapon(Item->Kind))
    {
        if (FieldOwnsDesign(Item->Kind-WeaponBase))
        {
            const int32 From=Runner->DesignIndex();
            const bool Sidearm=Runner->bCompact;
            const bool WasReloading=Runner->ReloadUntil>0;
            Runner->SelectDesign(Item->Kind-WeaponBase,true);
            if (Runner->DesignIndex()==From) return;

            // A reliable shortcut can arrive after the server filled the magazine.
            // Match the exact replicated cycle once, only after an accepted swap.
            auto& Receipt=ReloadReceipt;
            const double End=Receipt.End;
            Receipt.End=0;
            int32& Loaded=Sidearm ? Runner->SpareCharge : Runner->Charge;
            if (WasReloading || End<=0 || End!=ObservedReloadEnd || Runner->Clock()-End>1. ||
                Receipt.Owner.Get()!=Runner || Receipt.Weapon==0 || Receipt.Weapon!=MagazineItem[Sidearm ? 1 : 0] ||
                Receipt.Taken<=0 || Loaded!=Receipt.Loaded+Receipt.Taken) return;

            // Replay the debit on copies. Never overwrite an intervening inventory change.
            auto Pack=Receipt.Pack;
            auto Pouch=Receipt.Pouch;
            const int32 Spent=TakeUnits(Pack,AmmoOf(From),Receipt.Taken);
            TakeUnits(Pouch,AmmoOf(From),Receipt.Taken-Spent);
            if (Pack!=FieldPack || Pouch!=FieldPouch) return;
            FieldPack=MoveTemp(Receipt.Pack);
            FieldPouch=MoveTemp(Receipt.Pouch);
            Loaded=Receipt.Loaded;
            SyncMagazines(*Runner);
            Runner->ForceNetUpdate();
            ForceNetUpdate();
            UE_LOG(LogTemp,Display,TEXT("Interrupted completed reload design=%d delay=%.3f"),From,Runner->Clock()-End);
        }
        else if (FieldAuthorityMode) ClientFieldResult(FieldAuthorityRequest,ItemId,false);
        else CityNotice(TEXT("Equip the weapon before using it"),true);
        return;
    }
    if (Applying) return;
    if (ShadyportTrade::TrialKit(Item->Kind))
    {
        if (Item->bPersonal || !AdminMode() || !GetWorld()->GetMapName().EndsWith(TEXT("TestZone"))) return;
        StartUse(*Runner,Item->Kind);
        FieldApplying=Applying ? ItemId : 0;
        return;
    }
    if (!Supplies(Item->Kind)) return;
    if (Item->Kind==ShadyportTrade::RepairKit && (FieldAuthorityMode || !FieldShortcuts.Contains(ItemId))) return;
    if (Item->bPersonal && !GetWorld()->GetGameState<AShadyportGameState>()->Block)
    {
        ProcessTrade(Item->Kind,false,true,ItemId);
        return;
    }
    // TestZone uses a temporary wallet, independent of the city account.
    if (Item->bPersonal && ((!AdminMode() && !ShadyportAlpha::Active(GetWorld())) || !ShadyportTrade::Amount(Wallet.Carry,Item->Kind))) return;
    StartUse(*Runner,Item->Kind);
    FieldApplying=Applying ? ItemId : 0;
}


// The inventory shows whose car it is: the garage owner's guild tag and name, as the nametag reads them.
void AShadyportPlayerController::FieldCarOwner(const AShadyportCar& Car)
{
    const auto* CarController=Cast<APlayerController>(Car.GetOwner());
    const auto* State=CarController ? CarController->GetPlayerState<AShadyportPlayerState>() : nullptr;
    FieldOwnerTag=State && !State->GuildTag.IsEmpty() ? FString::Printf(TEXT("[%s]"),*State->GuildTag) : FString();
    FieldOwner=State ? State->GetPlayerName() : FString();
}

bool AShadyportPlayerController::SpendHeistTool(uint8 Kind)
{
    if (!HasAuthority() || !bFieldReady || Kind<100 || Kind>108) return false;
    const int32 Slot=FieldPack.IndexOfByPredicate([Kind](const FShadyportFieldItem& Item)
        {return Item.Kind==Kind && Item.Count>0;});
    if (Slot==INDEX_NONE) return false;
    if (Kind==BayHeists::CrowbarKind) return true;
    if (Kind!=BayHeists::DrillKind || ++FieldPack[Slot].DrillUses>=3)
    {
        if (auto* Board=FindComponentByClass<UHeistMissions>()) Board->MoveUnits(FieldPack[Slot].Id,0,1);
        if (--FieldPack[Slot].Count==0)
        {
            for (auto& Shortcut:FieldShortcuts) if (Shortcut==FieldPack[Slot].Id) Shortcut=0;
            FieldPack.RemoveAt(Slot);
        }
    }
    ForceNetUpdate();
    return true;
}
