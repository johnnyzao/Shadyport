#include "ShadyportConnection.h"
#include "ShadyportBlock.h"
#include "ShadyportKeys.h"
#include "ShadyportFieldCache.h"
#include "ShadyportInteraction.h"
#include "Heists/HeistCapacity.h"
#include "ShadyportLootReveal.h"
#include "ShadyportRoles.h"
#include "ShadyportFieldInventoryUI.h"
#include "ShadyportTide.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportCar.h"
#include "ShadyportWeaponAccess.h"
#include "ShadyportShipyard.h"
#include "ShadyportSfx.h"
#include "ShadyportTrade.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "InputKeyEventArgs.h"
#include "Components/AudioComponent.h"

namespace
{
    using namespace ShadyportFieldGrid;
    using namespace ShadyportFieldInventoryUI;
    constexpr uint8 Mode(EMode Value) { return static_cast<uint8>(Value); }
    constexpr uint8 Zone(EZone Value) { return static_cast<uint8>(Value); }

    const FShadyportFieldItem* Find(const TArray<FShadyportFieldItem>& Items,int32 Id)
    {
        return Items.FindByPredicate([Id](const FShadyportFieldItem& Item){return Item.Id==Id;});
    }

    UTexture2D* Icon(uint8 Kind,uint8 Rarity)
    {
        if (IsWeapon(Kind)) return WeaponCard(Kind-WeaponBase,Rarity);
        if (IsUtility(Kind)) return GrenadePicture(Kind-UtilityBase);
        if (IsAmmo(Kind)) return AmmoPicture(Kind-AmmoBase);
        if (IsPouch(Kind)) return PouchPicture();
        if (!ShadyportTrade::Valid(Kind) && !ShadyportTrade::TrialKit(Kind) && !HasLootIcon(Kind))
            return nullptr;
        static TMap<uint8,TWeakObjectPtr<UTexture2D>> Textures;
        auto& Entry=Textures.FindOrAdd(IsVest(Kind) ? uint8(ShadyportTrade::Harbor) : Kind);
        if (!Entry.IsValid())
        {
            if (IsVest(Kind))
            {
                Entry=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Shadyport/Equipment/Vest/T_Vest.T_Vest"));
                return Entry.Get();
            }
            if (Kind>=ShadyportTrade::Duffel1 && Kind<=ShadyportTrade::Duffel5)
            {
                Entry=LoadObject<UTexture2D>(nullptr,TEXT("/Game/Shadyport/Equipment/Duffel/T_Duffel_Icon2D.T_Duffel_Icon2D"));
                return Entry.Get();
            }
            Entry=LoadObject<UTexture2D>(nullptr,
                Kind==ShadyportTrade::Pills ? TEXT("/Game/Shadyport/Equipment/Pills/Icons2D/T_Supply_Painkillers.T_Supply_Painkillers") :
                Kind==ShadyportTrade::MedicKit ? TEXT("/Game/Shadyport/Equipment/MedicKit/Icons2D/V3Adaptive/T_Supply_MedicKit.T_Supply_MedicKit") :
                Kind==ShadyportTrade::Plate ? TEXT("/Game/Shadyport/Equipment/ArmorPlate/V3Adaptive/T_Field_19.T_Field_19") :
                Kind==ShadyportTrade::RepairKit ? TEXT("/Game/Shadyport/Equipment/RepairKit/HD/T_Field_13.T_Field_13") :
                *FieldIconPath(Kind));
        }
        return Entry.Get();
    }

    FItem Card(const FShadyportFieldItem& Item)
    {
        const auto Def=Describe(Item.Kind);
        const uint8 Rarity=IsWeapon(Item.Kind) ? ClampRarity(Item.Kind-WeaponBase,Item.Rarity) : Def.Rarity;
        FItem Result{Item.Id,Def.Name,Def.Detail,Def.Value,Rarity,Def.Width,Def.Height,Item.Cell,Icon(Item.Kind,Rarity),Item.Kind==Case};
        Result.Count=Item.Count;
        // Principal axes measured from the V3 alpha silhouettes.
        if (Def.Width!=Def.Height && !IsWeapon(Item.Kind))
        {
            if (ShadyportTrade::TrialKit(Item.Kind)) Result.IconAxis=26.f;
            else if (Item.Kind==ShadyportTrade::Syringe) Result.IconAxis=59.f;
            else if (Item.Kind==101) Result.IconAxis=47.f;
            else if (Item.Kind==Watch) Result.IconAxis=49.f;
            else if (Item.Kind==ShadyportTrade::RepairKit) Result.IconAxis=32.f;
            else if (Item.Kind==ShadyportTrade::MedicKit) Result.IconAxis=36.f;
            else if (Item.Kind==133) Result.IconAxis=41.f;
            else if (Item.Kind>=132 && Item.Kind<=137) Result.IconAxis=34.f;
            else Result.IconAxis=38.f;
        }
        if (Item.Kind==Cash)
        {
            Result.bCash=true;
            Result.Icon=CashPicture(Item.Count);
        }
        if (IsUtility(Item.Kind)) Result.UtilityIndex=Item.Kind-UtilityBase;
        if (IsWeapon(Item.Kind)) Result.Cutout=HotbarCutout(Item.Kind-WeaponBase);
        Result.bPistol=IsPistol(Item.Kind);
        return Result;
    }

    // Seconds between two objects of a sweep or of "Take all".
    constexpr double QueuePace=.15;

    // Transfer click of inventory study 01 (Som 5): Assets/Interface/Inventory/Audio/InventoryTransfer.wav.
    void TransferCue(const UObject* Owner)
    {
        if (!Owner || !ShadyportSfx::CanPlay(Owner->GetWorld())) return;
        if (auto* Cue=ShadyportSfx::Load(TEXT("InventoryTransfer")))
            UGameplayStatics::PlaySound2D(Owner,Cue,.2f,FMath::FRandRange(.97f,1.03f));
    }

    int32 TargetCell(const FHit& Target,const FIntPoint& Offset)
    {
        if (Target.Zone!=EZone::Pack && Target.Zone!=EZone::External) return Target.Cell;
        const int32 X=Target.Cell%Columns-Offset.X,Y=Target.Cell/Columns-Offset.Y;
        return X<0 || Y<0 ? INDEX_NONE : Y*Columns+X;
    }
}

ShadyportFieldInventoryUI::FItem ShadyportFieldInventoryUI::KitCard(uint8 Kind,int32 Count)
{
    FShadyportFieldItem Item{1,Kind,0,true};
    Item.Rarity=ShadyportFieldGrid::Legendary;
    Item.Count=Count;
    return Card(Item);
}

bool AShadyportPlayerController::FieldMouse(FVector2D& Position,float& Width,float& Height) const
{
    int32 W=0,H=0;
    float X=0,Y=0;
    GetViewportSize(W,H);
    const float Scale=FMath::Min(W/1152.f,H/684.f);
    if (Scale<=0 || !GetMousePosition(X,Y)) return false;
    Width=W/Scale;
    Height=H/Scale;
    Position={X/Scale,Y/Scale};
    return true;
}

static constexpr double FieldPulseSeconds=.55;

void AShadyportPlayerController::ClientFieldResult_Implementation(int32 Request,int32 ItemId,bool bAccepted)
{
    if (Request==FieldRequest && FieldOpen()) PulseFieldItem(ItemId,bAccepted);
}

void AShadyportPlayerController::PulseFieldItem(int32 ItemId,bool bAccepted)
{
    if (!ItemId) return;
    const double Now=GetWorld()->GetRealTimeSeconds();
    for (auto It=FieldPulses.CreateIterator();It;++It)
        if (Now-It.Value().Started>=FieldPulseSeconds) It.RemoveCurrent();
    FieldPulses.Add(ItemId,FFieldPulse{Now,bAccepted});
}

ShadyportFieldInventoryUI::FView AShadyportPlayerController::FieldView() const
{
    FView V;
    V.PendingDelete=FieldPendingDelete;
    V.Queued=FieldQueue;
    V.Mode=static_cast<EMode>(FieldLocalMode);
    if (!bFieldReady) return V;
    const auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    const double Age=GetWorld()->GetTimeSeconds()-InterruptedAt;
    if (InterruptedKind && Age>=0. && Age<.55)
    {
        V.ReturnProgress=float(Age/.55);
        V.ReturnedItem=Card({InterruptedItemId,InterruptedKind});
    }
    V.SlotCount=FMath::Clamp(FieldShortcuts.Num(),2,6);
    V.UtilityCapacity=FMath::Min(3,V.SlotCount-2);
    const auto* State=GetWorld()->GetGameState();
    const double Now=State ? State->GetServerWorldTimeSeconds() : 0.;
    const bool ShowWeapon=Runner && (!Runner->Ride || Runner->Ride->IsMotorcycle() ||
        (!Runner->bHolstered && ShadyportWeaponAccess::CanPrepare(*Runner)));
    const int32 Active=ShowWeapon ? Runner->DesignIndex() : INDEX_NONE;
    const bool bUsing=Runner && !Runner->Downed() && Runner->Consuming && Runner->ConsumeEnd>Runner->ConsumeStart;
    const double UseNow=bUsing ? Runner->Clock() : 0.;
    const float UseFrac=bUsing ? FMath::Clamp(float((UseNow-Runner->ConsumeStart)/(Runner->ConsumeEnd-Runner->ConsumeStart)),0.f,1.f) : -1.f;
    const float UseLeft=bUsing ? FMath::Max(0.f,float(Runner->ConsumeEnd-UseNow)) : 0.f;
    bool bUseBound=false;
    for (int32 I=0;I<FieldShortcuts.Num();++I)
    {
        const FShadyportFieldItem* Item=FindCarried(FieldShortcuts[I]);
        if (!Item) Item=Find(FieldEquipment,FieldShortcuts[I]);
        if (!Item) continue;
        auto Shortcut=Card(*Item);
        Shortcut.Cell=I;
        if (State && Item->Kind==ShadyportTrade::Cocaine)
        {
            Shortcut.Wait=FMath::Max(0.f,float(CocaineReady-Now));
            Shortcut.WaitDuration=float(ShadyportTrade::CocaineWait);
        }
        else if (State && Runner)
            Shortcut.Wait=float(Runner->RecoveryWait(Item->Kind,Now,Shortcut.WaitDuration));
        if (bUsing && !bUseBound && Item->Kind==Runner->Consuming)
        {
            Shortcut.UseProgress=UseFrac;
            Shortcut.UseRemaining=UseLeft;
            bUseBound=true;
        }
        if (IsUtility(Item->Kind))
        {
            ++V.UtilityCount;
            if (Runner && !Runner->Ride && Runner->Utility==Shortcut.UtilityIndex+1) V.ActiveSlot=I;
        }
        else if (Runner && IsWeapon(Item->Kind)) Shortcut.Ammo=FShadyportAmmoCard::For(*Runner,int32(Item->Kind)-WeaponBase);
        V.Hotbar.Add(MoveTemp(Shortcut));
        // In a seat the weapon that R reloads stays marked, with its rounds.
        if (Runner && (!Runner->Utility || Runner->Ride) && Active>=0 && Item->Kind==WeaponBase+Active &&
            !Runner->HasCase()) V.ActiveSlot=I;
    }
    if (!FieldOpen())
    {
        if (bUsing && !bUseBound)
        {
            V.UnboundUse=Card({0,Runner->Consuming});
            V.UnboundUse.UseProgress=UseFrac;
            V.UnboundUse.UseRemaining=UseLeft;
        }
        // An equipped model can have its shortcut removed or replaced.
        if (Runner && V.ActiveSlot==INDEX_NONE && (!Runner->Utility || Runner->Ride) &&
            !Runner->HasCase() && Active>=0 && Active<Shipyard::Count)
        {
            for (const auto& Item : FieldEquipment)
            {
                if (Item.Kind!=WeaponBase+Active) continue;
                auto Equipped=Card(Item);
                Equipped.Ammo=FShadyportAmmoCard::For(*Runner,Active);
                V.Unbound=MoveTemp(Equipped);
                break;
            }
        }
        V.UsedCells=Used(FieldPack);
        return V;
    }

    const double PulseNow=GetWorld()->GetRealTimeSeconds();
    for (const auto& Entry : FieldPulses)
    {
        const float Left=1.f-float((PulseNow-Entry.Value.Started)/FieldPulseSeconds);
        if (Left>0) V.Pulses.Add(Entry.Key,Entry.Value.bAccepted ? Left : -Left);
    }
    for (const auto& Item : FieldPack) V.Pack.Add(Card(Item));
    for (const auto& Item : FieldEquipment) V.Equipment.Add(Card(Item));
    for (const auto& Item : FieldPouch) V.Pouch.Add(Card(Item));
    V.PouchSpaces=FieldPouchSpaces();
    if (V.Mode!=EMode::Player)
        for (const auto& Item : FieldExternal) V.External.Add(Card(Item));
    V.bTakingAll=bFieldTakeAll;
    if (V.Mode==EMode::Loot)
    {
        namespace Rules=ShadyportLootReveal;
        for (int32 I=0;I<V.External.Num();++I)
            if (const double* At=FieldArrivals.Find(V.External[I].Id))
            {
                V.External[I].Arrival=float(PulseNow-*At);
                V.External[I].Price=SaleValue(FieldExternal[I]);
            }
        const double Pace=FMath::Max(.01f,FieldPace);
        for (const auto& Entry:FieldClosed)
        {
            const auto* Spin=FieldSpins.Find(Entry.Id);
            if (!Spin) continue;
            auto& Reel=V.Reels.AddDefaulted_GetRef();
            Reel.Cell=Entry.Cell;
            Reel.Width=Entry.Width;
            Reel.Height=Entry.Height;
            Reel.Turn=float(Spin->Turn);
            if (Spin->Dropped>0) Reel.Fall=float((PulseNow-Spin->Dropped)/Pace);
            if (!Entry.Lit || Spin->Counting<=0) continue;
            const auto At=Rules::Climb((PulseNow-Spin->Counting)/(Rules::WaitFor(Entry.Lit-1)*Pace),Entry.Lit-1);
            Reel.Step=At.Step;
            Reel.Ease=float(At.Ease);
            Reel.Price=Rules::PriceAt(At,Entry.Lit-1,Entry.Price);
        }
        if (V.Reels.Num())
        {
            // Phone, gold, perfume, diamonds, cutlery, ring, liquor, necklace, laptop and statuette.
            static constexpr uint8 Kinds[ReelPictures]={115,130,114,125,110,117,112,120,121,127};
            for (int32 I=0;I<ReelPictures;++I) V.ReelArt[I]=Icon(Kinds[I],0);
        }
    }
    V.SourceName=FieldTitle;
    V.SourceDetail=FieldSubtitle;
    BayHeists::StockGrid ContainerGrid{FieldContainerCells};
    if (V.Mode==EMode::Loot && FieldContainerCells<Columns*Rows)
    {
        for (const auto& Entry:V.External)
            ContainerGrid.Occupied|=ContainerGrid.Mask(Entry.Cell,Entry.Width,Entry.Height);
        for (const auto& Entry:FieldClosed)
            ContainerGrid.Occupied|=ContainerGrid.Mask(Entry.Cell,Entry.Width,Entry.Height);
        V.ExternalMask=ContainerGrid.Slots();
    }
    V.SourceOwnerTag=FieldOwnerTag;
    V.SourceOwner=FieldOwner;
    // Inventory study 01 shows the rounds of each weapon, the protection left in each vest and the backpack worn.
    const auto Detail=[&](TArray<FItem>& Cards,const TArray<FShadyportFieldItem>& Items,bool bWorn)
    {
        for (int32 I=0;I<Cards.Num() && I<Items.Num();++I)
        {
            const auto& Item=Items[I];
            if (Runner && IsWeapon(Item.Kind))
            {
                auto& Ammo=Cards[I].Ammo;
                Ammo=FShadyportAmmoCard::For(*Runner,int32(Item.Kind)-WeaponBase);
                // A stored weapon keeps its own rounds.
                if (!bWorn) { Ammo.Loaded=Item.Loaded<0 ? Ammo.Capacity : Item.Loaded; Ammo.Reload=-1.f; }
            }
            if (IsVest(Item.Kind)) Cards[I].Armor=bWorn && Runner ? Runner->Armor : Item.StoredArmor;
        }
    };
    Detail(V.Pack,FieldPack,false);
    Detail(V.Equipment,FieldEquipment,true);
    Detail(V.External,FieldExternal,false);
    V.Pack.RemoveAll([](const FItem& Entry){return Entry.Cell==HotbarCell;});
    V.UsedCells=Used(FieldPack);
    V.PackName=ShadyportTrade::ItemName(Wallet.Pack);
    if (ShadyportTrade::Valid(Wallet.Pack))
    {
        FShadyportFieldItem Worn;
        Worn.Kind=uint8(Wallet.Pack);
        V.PackItem=Card(Worn);
        V.PackItem.Id=INDEX_NONE;
    }

    const auto* InPack=Find(FieldPack,FieldSelected);
    const auto* Equipped=Find(FieldEquipment,FieldSelected);
    const auto* InSource=Find(FieldExternal,FieldSelected);
    const auto* Pouched=Find(FieldPouch,FieldSelected);
    const auto* Selected=InPack ? InPack : Equipped ? Equipped : Pouched ? Pouched : InSource;
    if (Selected)
    {
        V.Selected=Selected->Id;
        V.bSelectedEquippable=IsWeapon(Selected->Kind) || IsVest(Selected->Kind) || IsPouch(Selected->Kind);
        V.bSelectedBound=FieldShortcuts.Contains(Selected->Id);
        if (V.Mode==EMode::Loot) V.PrimaryAction=InPack ? TEXT("Return") : TEXT("Take");
        else if (V.Mode==EMode::Vehicle) V.PrimaryAction=InPack ? TEXT("Load") : TEXT("Remove");
        else if (Equipped) V.PrimaryAction=TEXT("Store");
        else if (V.bSelectedEquippable) V.PrimaryAction=TEXT("Equip");
        else if (IsUtility(Selected->Kind) || ShadyportTrade::TrialKit(Selected->Kind)) V.PrimaryAction=TEXT("Use");
        else if (Selected->Kind>=ShadyportTrade::FirstStock && Selected->Kind<ShadyportTrade::Count &&
            Selected->Kind!=ShadyportTrade::RepairKit) V.PrimaryAction=TEXT("Use");
        if (V.Mode==EMode::Player && Selected->Kind!=Case &&
            (V.bSelectedBound || ((!IsWeapon(Selected->Kind) || Equipped) && FreeShortcut(FieldShortcuts,Selected->Kind)!=INDEX_NONE)))
            V.SecondaryAction=V.bSelectedBound ? TEXT("Remove shortcut") : TEXT("Create shortcut");
    }
    float Width=0,Height=0;
    if (FieldMouse(V.Cursor,Width,Height) && bFieldPointerDown && FieldPressed &&
        FVector2D::Distance(V.Cursor,FieldPressPoint)>5)
    {
        V.Dragged=FieldPressed;
        if (V.Mode==EMode::Loot && FieldContainerCells==2)
            if (const auto* Held=Find(FieldPack,FieldPressed))
                V.ExternalMask=ContainerGrid.Slots(Describe(Held->Kind).Height);
        V.GrabOffset=FieldGrabOffset;
        const FHit Target=Hit(V,Width,Height,V.Cursor);
        const auto* Item=Find(FieldPack,FieldPressed);
        if (!Item) Item=Find(FieldEquipment,FieldPressed);
        if (!Item) Item=Find(FieldPouch,FieldPressed);
        if (!Item) Item=Find(FieldExternal,FieldPressed);
        if (Item)
        {
            const int32 Cell=TargetCell(Target,FieldGrabOffset);
            if (Target.Zone==EZone::Pack || Target.Zone==EZone::External)
            {
                const auto& Dest=Target.Zone==EZone::Pack ? FieldPack : FieldExternal;
                const bool Seat=Target.Zone==EZone::External && V.Mode==EMode::Vehicle && FieldTitle==TEXT("Underseat storage");
                // Whatever goes into a container stops being personal, so it joins the stacks there.
                FShadyportFieldItem Moving=*Item;
                if (Target.Zone==EZone::External) Moving.bPersonal=false;
                V.bCanDrop=Cell>=0 && (!Seat || FitsUnderSeat(Item->Kind,Cell)) && (CanPlace(Dest,*Item,Cell,Item->Id) || FindStack(Dest,Moving,Cell)!=INDEX_NONE);
                if (Target.Zone==EZone::External && V.Mode==EMode::Loot && FieldContainerCells<Columns*Rows)
                    V.bCanDrop=Cell>=0 && BayHeists::PlanDeposit(FieldContainerCells,Dest,*Item,Cell,
                        Find(FieldExternal,Item->Id)!=nullptr,Describe,StackLimit,FindStack).Allowed;
                // Never over an item still closed.
                if (V.bCanDrop && Target.Zone==EZone::External)
                {
                    const auto Def=Describe(Item->Kind);
                    const int32 X=Cell%Columns,Y=Cell/Columns;
                    V.bCanDrop=!FieldClosed.ContainsByPredicate([&](const FShadyportClosedItem& Entry)
                    {
                        const int32 EX=Entry.Cell%Columns,EY=Entry.Cell/Columns;
                        return X<EX+Entry.Width && EX<X+Def.Width && Y<EY+Entry.Height && EY<Y+Def.Height;
                    });
                }
            }
            // Equipping only works with the backpack alone (the server refuses it with a container open).
            else if (Target.Zone==EZone::Equipment)
                V.bCanDrop=V.Mode==EMode::Player && (Target.Cell==2 ? IsVest(Item->Kind) :
                    Target.Cell==PouchMount ? IsPouch(Item->Kind) && FitsPouchLimits(FieldPouch,PouchSpaces(Item->Kind)) : IsWeapon(Item->Kind));
            else if (Target.Zone==EZone::Pouch) V.bCanDrop=CanPouch(FieldPouch,V.PouchSpaces,*Item,Target.Cell);
            else if (Target.Zone==EZone::Hotbar)
                V.bCanDrop=Find(FieldExternal,FieldPressed) ? CanTakeToShortcut(FieldShortcuts,FieldPack,*Item,Target.Cell) :
                    CanBindShortcut(FieldShortcuts,FieldCarried(),FieldEquipment,*Item,Target.Cell);
        }
    }
    return V;
}

void AShadyportPlayerController::ClientFieldAccess_Implementation(int32 Request,uint8 ModeValue)
{
    if (Request==FieldRequest) bHoldingFurniture=false;
    if (Request!=FieldRequest) return;
    SetFieldMode(ModeValue);
    // On a slow connection the window was already open: what arrives with the answer was already there.
    FieldOpenedAt=GetWorld()->GetRealTimeSeconds();
}

void AShadyportPlayerController::SetFieldMode(uint8 ModeValue)
{
    if (FieldLocalMode==ModeValue) return;
    FieldLocalMode=ModeValue;
    FieldPendingDelete=FieldPressed=FieldSelected=0;
    bFieldPointerDown=false;
    EndFieldSweep();
    FieldQueue.Reset();
    FieldArrivals.Reset();
    FieldPulses.Reset();
    FieldKnown.Reset();
    EndFieldCues();
    bFieldTakeAll=false;
    FieldOpenedAt=GetWorld()->GetRealTimeSeconds();
    bShowMouseCursor=FieldOpen();
    if (FieldOpen())
    {
        if (auto* Runner=Cast<AShadyportCharacter>(GetPawn())) Runner->SuspendFieldPointer();
        SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
            .SetLockMouseToViewportBehavior(EMouseLockMode::LockInFullscreen));
    }
    else SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
}

void AShadyportPlayerController::RequestField(uint8 ModeValue,AActor* Target)
{
    const auto* Box=Cast<AShadyportFieldCache>(Target);
    FieldSource=ModeValue==Mode(EMode::Loot) ? Target : nullptr;
    bHoldingFurniture=Box && (!Box->HoldsLoot() || (!Box->FurnitureState && Box->OpenSeconds()>0));
    // The window opens at the press. Whoever may not rob waits for the server, which refuses or resolves the alarm.
    const auto* Runner=Cast<AShadyportCharacter>(GetPawn());
    const bool bAsk=Box && Box->FurnitureIndex!=INDEX_NONE && (!Runner || !ShadyportRoles::CanRob(*Runner));
    if (!bHoldingFurniture && !bAsk) SetFieldMode(ModeValue);
    ServerFieldAccess(++FieldRequest,ModeValue,Target);
}

void AShadyportPlayerController::CloseFieldInventory()
{
    if (FieldOpen()) RequestField(0);
}

void AShadyportPlayerController::FieldButton(int32 Action)
{
    const auto* Item=Find(FieldPack,FieldSelected);
    const bool InPack=Item!=nullptr;
    if (!Item) Item=Find(FieldEquipment,FieldSelected);
    if (!Item) Item=Find(FieldPouch,FieldSelected);
    if (!Item && FieldLocalMode!=Mode(EMode::Player)) Item=Find(FieldExternal,FieldSelected);
    if (!Item) return;
    if (Action==1)
    {
        const bool Bound=FieldShortcuts.Contains(FieldSelected);
        const int32 Slot=Bound ? INDEX_NONE : FreeShortcut(FieldShortcuts,Item->Kind);
        if (Bound || Slot!=INDEX_NONE) ServerFieldMove(FieldRequest,FieldSelected,Zone(EZone::Hotbar),Slot);
        else PulseFieldItem(FieldSelected,false);
        return;
    }
    if (FieldLocalMode!=Mode(EMode::Player))
    {
        TransferCue(this);
        ServerFieldMove(FieldRequest,FieldSelected,Zone(InPack ? EZone::External : EZone::Pack),INDEX_NONE);
    }
    // A consumable of the pouch is used from there, like one of the backpack.
    else if (!InPack && !Find(FieldPouch,FieldSelected))
    {
        TransferCue(this);
        ServerFieldMove(FieldRequest,FieldSelected,Zone(EZone::Pack),INDEX_NONE);
    }
    else if (IsWeapon(Item->Kind) || IsVest(Item->Kind) || IsPouch(Item->Kind))
    {
        TransferCue(this);
        ServerFieldMove(FieldRequest,FieldSelected,Zone(EZone::Equipment),INDEX_NONE);
    }
    else
    {
        if (Item->Kind==ShadyportTrade::RepairKit) return;
        const bool Throw=IsUtility(Item->Kind);
        SelectFieldItem(FieldSelected);
        if (Throw) CloseFieldInventory();
    }
}

void AShadyportPlayerController::SelectFieldItem(int32 Id)
{
    const auto* Item=FindCarried(Id);
    if (Item && Item->Kind==ShadyportTrade::RepairKit)
    {
        if (!FieldOpen() && !Applying && FieldShortcuts.Contains(Id)) ServerFieldUse(Id);
        return;
    }
    // Every supply is used at once, without a second click. The selected weapon stays selected and comes back after the use.
    if (Item && Item->Kind>ShadyportTrade::RepairKit && (Item->Kind<ShadyportTrade::Count || ShadyportTrade::TrialKit(Item->Kind)) && FieldOpen()) CloseFieldInventory();
    const auto* UserPawn=Cast<AShadyportCharacter>(GetPawn());
    ServerFieldUse(Id,UserPawn && UserPawn->ReloadUntil>UserPawn->Clock() ? UserPawn->ReloadUntil : 0.);
}

void AShadyportPlayerController::PlayerTick(float DeltaTime)
{
    Super::PlayerTick(DeltaTime);
    if (IsLocalController())
    {
        if (auto* State=GetWorld() ? GetWorld()->GetGameState<AShadyportGameState>() : nullptr;
            State && State->Block && State->Block->Shop.bLab)
            State->Block->Shop.TickCarDraw(*this,DeltaTime);
    }
    FieldRevealTick();
    FieldSweepTick();
    FieldQueueTick();
}

UAudioComponent* AShadyportPlayerController::FieldCue(const TCHAR* Name,float Pitch)
{
    if (!ShadyportSfx::CanPlay(GetWorld())) return nullptr;
    auto* Cue=ShadyportSfx::Load(Name);
    auto* Voice=Cue ? UGameplayStatics::SpawnSound2D(this,Cue,.14f,Pitch) : nullptr;
    FieldVoices.RemoveAll([](const TWeakObjectPtr<UAudioComponent>& Entry){return !Entry.IsValid() || !Entry->IsPlaying();});
    if (Voice) FieldVoices.Add(Voice);
    return Voice;
}

void AShadyportPlayerController::EndFieldCues()
{
    // Closing the window silences the loot, so a long jackpot never follows the player out.
    for (const auto& Voice:FieldVoices) if (Voice.IsValid()) Voice->FadeOut(.05f,0.f);
    FieldVoices.Reset();
    FieldSpins.Reset();
    FieldLandAt=0;
    FieldReel.Reset();
    FieldStage=FieldPlace=0;
}

void AShadyportPlayerController::FieldRevealTick()
{
    const auto* Box=Cast<AShadyportFieldCache>(FieldSource.Get());
    if (!Box || FieldLocalMode!=Mode(EMode::Loot)) return;
    namespace Rules=ShadyportLootReveal;
    const double Now=GetWorld()->GetRealTimeSeconds(), Pace=FMath::Max(.01f,FieldPace);
    // What had already appeared when the window opened is simply there.
    const bool bFresh=Now-FieldOpenedAt<.25;
    bool bLocking=false;
    for (const auto& Item:FieldExternal)
    {
        const bool bNew=!FieldKnown.Contains(Item.Id);
        const int32 Rarity=IsWeapon(Item.Kind) ? ClampRarity(Item.Kind-WeaponBase,Item.Rarity) : Describe(Item.Kind).Rarity;
        if (bNew && !bFresh)
        {
            FieldArrivals.Add(Item.Id,Now);
            // The sound of the reel stops with it.
            if (FieldReel.IsValid()) FieldReel->FadeOut(.015f,0.f);
            FieldReel.Reset();
            if (FieldStage!=Box->StagesOpen()) { FieldStage=Box->StagesOpen(); FieldPlace=0; }
            const int32 Rise=Rarity<2 ? ShadyportLootReveal::Semitones(FieldStage-1,FieldPlace) : 0;
            ++FieldPlace;
            FieldCue(*FString::Printf(TEXT("Loot_Rarity%d"),FMath::Clamp(Rarity,0,5)),FMath::Pow(2.f,Rise/12.f));
        }
        else if (bNew && bFieldTakeAll && !FieldSwept.Contains(Item.Id))
        {
            FieldSwept.Add(Item.Id);
            FieldQueue.Add(Item.Id);
        }
        FieldKnown.Add(Item.Id);
        const double* At=FieldArrivals.Find(Item.Id);
        if (!At) continue;
        // "Take all" lets each item be seen before it goes.
        if (Now-*At<Rules::Lock) bLocking=true;
        else if (bFieldTakeAll && !FieldSwept.Contains(Item.Id))
        {
            FieldSwept.Add(Item.Id);
            FieldQueue.Add(Item.Id);
        }
    }
    // The reels of the items still closed. Whatever was closed before this window opened is already in its cell.
    const double Delta=FMath::Clamp(Now-FieldSpunAt,0.,.1);
    FieldSpunAt=Now;
    bool bCounting=false;
    for (const auto& Entry:FieldClosed)
    {
        auto* Spin=FieldSpins.Find(Entry.Id);
        if (!Spin)
        {
            Spin=&FieldSpins.Add(Entry.Id);
            Spin->Turn=FMath::Fmod(Entry.Id*1.7,double(ReelPictures));
            if (Entry.bFalling)
            {
                Spin->Dropped=Now+Rules::Drop*Pace;
                FieldLandAt=Now+Rules::Ready*Pace;
            }
        }
        int32 Step=INDEX_NONE;
        if (Entry.Lit)
        {
            bCounting=true;
            const int32 Rarity=FMath::Min(Entry.Lit-1,5);
            if (Spin->Counting<=0) Spin->Counting=Now;
            const double Length=Rules::WaitFor(Rarity)*Pace, Done=Now-Spin->Counting;
            Step=Rules::Climb(Done/Length,Rarity).Step;
            if (Rarity>=Rules::FirstReel && !Spin->bHeard && Length-Done<=Rules::ReelSound[Rarity])
            {
                Spin->bHeard=true;
                FieldReel=FieldCue(*FString::Printf(TEXT("Loot_Reel%d"),Rarity));
            }
        }
        Spin->Turn=FMath::Fmod(Spin->Turn+Delta*Rules::Spin(Step),double(ReelPictures));
    }
    for (auto It=FieldSpins.CreateIterator();It;++It)
        if (!FieldClosed.ContainsByPredicate([&](const FShadyportClosedItem& Entry){return Entry.Id==It.Key();})) It.RemoveCurrent();
    // One landing for the whole drawer, always the low one: it says nothing about what is inside.
    if (FieldLandAt>0 && Now>=FieldLandAt)
    {
        FieldLandAt=0;
        FieldCue(TEXT("Loot_Land"));
    }
    // The count went away with no item: nobody is searching any more.
    if (!bCounting && FieldReel.IsValid())
    {
        FieldReel->FadeOut(.05f,0.f);
        FieldReel.Reset();
    }
    // Items put inside by hand were in the backpack before, so no reel stops for them.
    for (const auto* Grid:{&FieldPack,&FieldPouch}) for (const auto& Item:*Grid) FieldKnown.Add(Item.Id);
    // The furniture and the items reach a client apart, so the last one may still be on its way.
    if (bLocking || Box->bSearching || FieldQueue.Num()) FieldTakeAt=Now;
    else if (Now-FieldTakeAt>.6) bFieldTakeAll=false;
}

void AShadyportPlayerController::EndFieldSweep()
{
    // Letting go keeps whatever has not passed yet where it was. "Take all" holds no button and goes on.
    if (!FieldSweepKey.IsValid()) return;
    FieldSweepKey=FKey();
    FieldQueue.Reset();
}

void AShadyportPlayerController::FieldQueueTick()
{
    if (FieldQueue.IsEmpty()) return;
    if (!FieldOpen() || !bFieldReady || Trading() || SettingsOpen() || MapOpen())
    {
        FieldQueue.Reset();
        return;
    }
    const double Now=GetWorld()->GetRealTimeSeconds();
    if (Now<FieldQueueNext) return;
    const auto& Source=FieldSweepFrom==Zone(EZone::Pack) ? FieldPack :
        FieldSweepFrom==Zone(EZone::Pouch) ? FieldPouch : FieldExternal;
    while (FieldQueue.Num())
    {
        const int32 Id=FieldQueue[0];
        FieldQueue.RemoveAt(0);
        // Gone already: another player took it, or it was moved by hand.
        const auto* Item=Find(Source,Id);
        if (!Item) continue;
        auto Pack=FieldPack;
        if (FieldSweepFrom!=Zone(EZone::External) ||
            AddUnits(Pack,Item->Kind,Item->Count,Item->bPersonal,[Id](){ return Id; })) TransferCue(this);
        ServerFieldMove(FieldRequest,Id,FieldSweepTo,INDEX_NONE);
        // Carry the frame remainder over, so the pace does not depend on the frame rate.
        FieldQueueNext=(Now-FieldQueueNext<QueuePace ? FieldQueueNext : Now)+QueuePace;
        return;
    }
}

void AShadyportPlayerController::FieldSweepTick()
{
    if (!FieldSweepKey.IsValid()) return;
    FVector2D Position;
    float Width=0,Height=0;
    if (!FieldOpen() || !bFieldReady || FieldPendingDelete || Trading() || SettingsOpen() || MapOpen() ||
        !IsInputKeyDown(FieldSweepKey) || !FieldMouse(Position,Width,Height))
    {
        EndFieldSweep();
        return;
    }
    // A quick click with a slight slip is still one object, as in a drag.
    if (FVector2D::Distance(Position,FieldPressPoint)<=5 || Position.Equals(FieldSweepPoint,.5)) return;
    // Follow the whole path since the last frame, so a fast stroke does not skip cells.
    const FVector2D From=FieldSweepPoint;
    const int32 Steps=FMath::Clamp(FMath::CeilToInt32(FVector2D::Distance(From,Position)/12.),1,96);
    FieldSweepPoint=Position;
    const FView V=FieldView();
    for (int32 I=1;I<=Steps;++I)
    {
        const FHit Over=Hit(V,Width,Height,FMath::Lerp(From,Position,double(I)/Steps));
        // Only the grid where the stroke began, and each object once: a refused one is not asked for again.
        if (!Over.Id || Zone(Over.Zone)!=FieldSweepFrom || FieldSwept.Contains(Over.Id)) continue;
        FieldSwept.Add(Over.Id);
        const bool bToPouch=FieldSweepTo==Zone(EZone::Pouch);
        if (bToPouch)
        {
            const auto* Item=Find(FieldPack,Over.Id);
            if (!Item || !FitsPouch(Item->Kind)) continue;
        }
        FieldQueue.Add(Over.Id);
    }
}

bool AShadyportPlayerController::FieldInput(const FInputKeyEventArgs& Args,AShadyportCharacter& Runner)
{
    if (Args.Event==IE_Released && Args.Key==EKeys::LeftMouseButton) EndFieldSweep();
    if (bHoldingFurniture && Args.Event==IE_Released && ShadyportKeys::Is(EShadyportAction::Use,Args.Key))
    {
        RequestField(0);
        return true;
    }
    const auto* State=GetWorld()->GetGameState<AShadyportGameState>();
    if (!State || !State->bCity || (State->Block && !State->Block->Shop.bLab) || !bFieldReady || Trading() || SettingsOpen() || MapOpen())
        return false;
    const FKey& Key=Args.Key;
    const bool Press=Args.Event==IE_Pressed || Args.Event==IE_DoubleClick;
    if (FieldSelected && !Find(FieldPack,FieldSelected) && !Find(FieldEquipment,FieldSelected) &&
        !Find(FieldPouch,FieldSelected) && !Find(FieldExternal,FieldSelected)) FieldSelected=0;
    if (FieldPendingDelete && !Find(FieldPack,FieldPendingDelete) && !Find(FieldEquipment,FieldPendingDelete) &&
        !Find(FieldPouch,FieldPendingDelete)) FieldPendingDelete=0;
    if (FieldPendingDelete && FieldOpen())
    {
        FVector2D Position;
        float Width=0,Height=0;
        const bool bClickedConfirm=Key==EKeys::LeftMouseButton && Args.Event==IE_Pressed &&
            FieldMouse(Position,Width,Height) && ShadyportTide::Centered(Width,Height).Button(true).Contains(Position);
        const bool Confirm=(Key==EKeys::E && Args.Event==IE_Pressed) || bClickedConfirm;
        if (Confirm || (Press && (Key==EKeys::Escape || Key==EKeys::RightMouseButton || Key==EKeys::LeftMouseButton)))
        {
            if (Confirm) ServerFieldDelete(FieldRequest,FieldPendingDelete);
            FieldPendingDelete=FieldSelected=0;
            ShadyportSfx::Menu(this,Confirm ? ShadyportSfx::EMenu::Fire : ShadyportSfx::EMenu::Back);
        }
        return true;
    }
    const bool DirectMove=FieldLocalMode>Mode(EMode::Player) &&
        (Key.IsMouseButton() || Key==EKeys::MouseScrollUp || Key==EKeys::MouseScrollDown) &&
        ShadyportKeys::Is(EShadyportAction::FastMove,Key);
    if (!DirectMove && Press && ShadyportKeys::Is(EShadyportAction::Inventory,Key) && !Runner.Out())
    {
        RequestField(FieldLocalMode==Mode(EMode::Player) ? 0 : Mode(EMode::Player));
        return true;
    }
    if (!Runner.Downed() && !DirectMove && Press && ShadyportKeys::Is(EShadyportAction::Use,Key))
    {
        if (FieldLocalMode>Mode(EMode::Player))
        {
            RequestField(0);
            return true;
        }
        if (auto* Box=AShadyportFieldCache::Nearby(Runner))
        {
            if (Box->InSight() && !FieldOpen())
            {
                if (Box->Shown().Num())
                {
                    if (Box->IsCart()) PileAsked=GetWorld()->GetTimeSeconds();
                    else ServerEmptyShelf(Box);
                }
                return true;
            }
            RequestField(Mode(EMode::Loot),Box);
            return true;
        }
        if (!FieldOpen() && !Runner.HasCase())
        {
            if (!State->Block && ShadyportRoles::CanRob(Runner))
                if (auto* Goods=AShadyportConsignment::Nearby(&Runner))
                {
                    ServerUseLoose(State->Revision,Goods);
                    return true;
                }
            if (!State->Cargo && State->Carrier<0 &&
                FVector::DistSquared(Runner.GetActorLocation(),State->Bag)<=FMath::Square(235.) &&
                FShadyportInteractionRay(Runner).Score(State->Bag,FVector(32,25,24))<DBL_MAX)
            {
                ServerUseLoose(State->Revision,GetWorld()->GetGameState<AShadyportGameState>());
                return true;
            }
        }
        if (auto* Car=FieldNearbyBoot(Runner))
        {
            RequestField(Mode(EMode::Vehicle),Car);
            return true;
        }
        if (FieldOpen()) return true;
    }
    if (FieldOpen() && Press && Key==EKeys::Escape)
    {
        RequestField(0);
        return true;
    }
    if (FieldOpen() && Press && Key==EKeys::Enter)
    {
        if (FieldSelected) FieldButton(0);
        else if (FieldLocalMode==Mode(EMode::Player))
        {
            const auto Carried=FieldCarried();
            const auto* Supply=Carried.FindByPredicate([](const FShadyportFieldItem& Item)
                { return Item.Kind>=ShadyportTrade::FirstStock && Item.Kind<ShadyportTrade::Count && Item.Kind!=ShadyportTrade::RepairKit; });
            if (Supply) { FieldSelected=Supply->Id; SelectFieldItem(Supply->Id); }
        }
        return true;
    }
    if (const int32 I=ShadyportKeys::SlotOf(Key); I!=INDEX_NONE)
    {
        if (Press && FieldShortcuts.IsValidIndex(I))
        {
            if (!FieldOpen() && FieldShortcuts[I]) SelectFieldItem(FieldShortcuts[I]);
            else if (FieldOpen())
            {
                // The key binds the object under the pointer; without one, the last object clicked.
                int32 Chosen=FieldSelected;
                FVector2D Point;
                float Width=0,Height=0;
                if (FieldMouse(Point,Width,Height))
                {
                    const FHit Over=Hit(FieldView(),Width,Height,Point);
                    if (Over.Id && (Over.Zone==EZone::Pack || Over.Zone==EZone::Equipment ||
                        Over.Zone==EZone::External || Over.Zone==EZone::Pouch)) Chosen=Over.Id;
                }
                if (Chosen) ServerFieldMove(FieldRequest,Chosen,Zone(EZone::Hotbar),I);
            }
        }
        return true;
    }
    if (!FieldOpen()) return false;
    if (Key!=EKeys::LeftMouseButton && Key!=EKeys::RightMouseButton &&
        !DirectMove && (ShadyportKeys::Is(EShadyportAction::Fire,Key) || ShadyportKeys::Is(EShadyportAction::Aim,Key))) return true;
    if (Key!=EKeys::LeftMouseButton && Key!=EKeys::RightMouseButton &&
        Key!=EKeys::MouseScrollUp && Key!=EKeys::MouseScrollDown &&
        Key!=EKeys::MiddleMouseButton && Key!=EKeys::ThumbMouseButton && Key!=EKeys::ThumbMouseButton2)
        return false;
    FVector2D Position;
    float Width=0,Height=0;
    if (!FieldMouse(Position,Width,Height)) { bFieldPointerDown=false; return true; }
    const FView V=FieldView();
    const FHit Target=Hit(V,Width,Height,Position);
    // With only the backpack open, the fast move goes in and out of the pouch.
    const bool bPouchMove=Target.Zone==EZone::Pouch ||
        (FieldLocalMode==Mode(EMode::Player) && Target.Zone==EZone::Pack && V.PouchSpaces>0);
    if (Press && !bFieldPointerDown && Target.Id && (bPouchMove || (FieldLocalMode>Mode(EMode::Player) &&
        (Target.Zone==EZone::Pack || Target.Zone==EZone::External))))
    {
        for (bool Alt : {false,true})
        {
            const FKey Shortcut=ShadyportKeys::Get(EShadyportAction::FastMove,Alt);
            if (!Shortcut.IsValid()) continue;
            const bool Direct=Shortcut.IsMouseButton() || Shortcut==EKeys::MouseScrollUp || Shortcut==EKeys::MouseScrollDown;
            if (Direct ? Key!=Shortcut : (Key!=EKeys::LeftMouseButton || !IsInputKeyDown(Shortcut))) continue;
            FieldSelected=FieldPressed=0;
            const EZone Destination=Target.Zone!=EZone::Pack ? EZone::Pack : bPouchMove ? EZone::Pouch : EZone::External;
            if (bPouchMove || !Direct) TransferCue(this);
            ServerFieldMove(FieldRequest,Target.Id,Zone(Destination),INDEX_NONE);
            if (!Direct)
            {
                FieldSweepKey=Shortcut;
                FieldSweepFrom=Zone(Target.Zone);
                FieldSweepTo=Zone(Destination);
                FieldPressPoint=FieldSweepPoint=Position;
                FieldSwept.Reset();
                FieldSwept.Add(Target.Id);
                FieldQueue.Reset();
                bFieldTakeAll=false;
                FieldQueueNext=GetWorld()->GetRealTimeSeconds()+QueuePace;
            }
            return true;
        }
    }
    if (Key==EKeys::RightMouseButton && Press && Target.Zone==EZone::Hotbar && Target.Id)
        ServerFieldMove(FieldRequest,Target.Id,Zone(EZone::Hotbar),INDEX_NONE);
    // The right button runs the object's own action: use a consumable or a utility, or the same move as a click.
    else if (Key==EKeys::RightMouseButton && Press && !bFieldPointerDown && Target.Id &&
        (Target.Zone==EZone::Pack || Target.Zone==EZone::External || Target.Zone==EZone::Equipment ||
        Target.Zone==EZone::Pouch))
    {
        FieldSelected=Target.Id;
        FieldButton(0);
        return true;
    }
    if (Key!=EKeys::LeftMouseButton) return true;
    if (Press)
    {
        bFieldPointerDown=true;
        FieldPressPoint=Position;
        FieldPressed=Target.Id;
        FieldGrabOffset=FIntPoint::ZeroValue;
        if (Target.Zone==EZone::Pack || Target.Zone==EZone::External)
        {
            const auto* Item=Find(Target.Zone==EZone::Pack ? FieldPack : FieldExternal,FieldPressed);
            if (Item) FieldGrabOffset={Target.Cell%Columns-Item->Cell%Columns,Target.Cell/Columns-Item->Cell/Columns};
        }
        return true;
    }
    if (Args.Event!=IE_Released || !bFieldPointerDown) return true;
    bFieldPointerDown=false;
    const int32 Pressed=FieldPressed;
    FieldPressed=0;
    if (Pressed && FVector2D::Distance(Position,FieldPressPoint)>5)
    {
        FieldSelected=Pressed;
        if (Target.Zone==EZone::Ground && (Find(FieldPack,Pressed) || Find(FieldEquipment,Pressed) || Find(FieldPouch,Pressed)))
        {
            if (Runner.bConfirmDelete)
            {
                FieldPendingDelete=Pressed;
                ShadyportSfx::Menu(this,ShadyportSfx::EMenu::DeleteWarning);
            }
            else
            {
                ServerFieldDelete(FieldRequest,Pressed);
                FieldSelected=0;
            }
            return true;
        }
        const int32 Cell=TargetCell(Target,FieldGrabOffset);
        if (Cell>=0)
        {
            // A drop into another zone sounds like a click transfer; a move inside the same grid stays quiet.
            const EZone From=Find(FieldPack,Pressed) ? EZone::Pack : Find(FieldEquipment,Pressed) ? EZone::Equipment :
                Find(FieldPouch,Pressed) ? EZone::Pouch : EZone::External;
            if (From!=Target.Zone && (Target.Zone!=EZone::Hotbar || From==EZone::External)) TransferCue(this);
            ServerFieldMove(FieldRequest,Pressed,Zone(Target.Zone),Cell);
        }
        else PulseFieldItem(Pressed,false);
        return true;
    }
    if (FieldLocalMode==Mode(EMode::Loot) && Target.Zone==EZone::External && (Pressed || Target.Id))
    {
        // Another player may have emptied or replaced the stack between press and release.
        if (!Pressed || Pressed!=Target.Id) return true;
        const auto* Loot=Find(FieldExternal,Pressed);
        if (!Loot) return true;
        FieldSelected=0;
        // Auto-placement can merge only part of a stack when there is no free footprint.
        auto Pack=FieldPack;
        if (!AddUnits(Pack,Loot->Kind,Loot->Count,Loot->bPersonal,[Pressed](){ return Pressed; }))
        {
            PulseFieldItem(Pressed,false);
            return true;
        }
        TransferCue(this);
        ServerFieldMove(FieldRequest,Pressed,Zone(EZone::Pack),INDEX_NONE);
        return true;
    }
    if (Target.Zone==EZone::Action)
    {
        // Footer buttons of inventory study 01: Take all (container footer) and Close (equipment footer).
        const auto* Box=Cast<AShadyportFieldCache>(FieldSource.Get());
        if (Target.Cell==0 && (bFieldTakeAll || FieldQueue.Num()))
        {
            bFieldTakeAll=false;
            FieldQueue.Reset();
        }
        else if (Target.Cell==0 && FieldLocalMode!=Mode(EMode::Player) && (FieldExternal.Num() || Box))
        {
            FieldSweepFrom=Zone(EZone::External);
            FieldSweepTo=Zone(EZone::Pack);
            FieldSwept.Reset();
            bFieldTakeAll=Box!=nullptr;
            const double Now=FieldTakeAt=GetWorld()->GetRealTimeSeconds();
            for (const auto& Item : FieldExternal)
            {
                const double* At=FieldArrivals.Find(Item.Id);
                if (!Item.Id || (At && Now-*At<ShadyportLootReveal::Lock)) continue;
                FieldQueue.Add(Item.Id);
                FieldSwept.Add(Item.Id);
            }
        }
        else if (Target.Cell==1) CloseFieldInventory();
    }
    else if (Target.Zone==EZone::Hotbar && FieldSelected)
        ServerFieldMove(FieldRequest,FieldSelected,Zone(EZone::Hotbar),Target.Cell);
    else if (Target.Id)
    {
        if (FieldLocalMode==Mode(EMode::Player) && bPouchMove)
        {
            const auto* InPack=Find(FieldPack,Target.Id);
            if (Target.Zone==EZone::Pouch || (InPack && FitsPouch(InPack->Kind)))
            {
                FieldSelected=0;
                TransferCue(this);
                ServerFieldMove(FieldRequest,Target.Id,Zone(InPack ? EZone::Pouch : EZone::Pack),INDEX_NONE);
                return true;
            }
        }
        FieldSelected=Target.Id;
        const auto* Packed=FindCarried(Target.Id);
        const bool Moves=FieldLocalMode!=Mode(EMode::Player) || !Packed || IsWeapon(Packed->Kind) || IsVest(Packed->Kind) ||
            IsPouch(Packed->Kind);
        if (Moves && Target.Zone!=EZone::Hotbar)
        {
            FieldButton(0);
            FieldSelected=0;
        }
    }
    else if (FieldSelected && Target.Cell>=0) ServerFieldMove(FieldRequest,FieldSelected,Zone(Target.Zone),Target.Cell);
    return true;
}
