#include "FugaConnection.h"
#include "FugaBlock.h"
#include "FugaKeys.h"
#include "FugaFieldCache.h"
#include "FugaFieldInventoryUI.h"
#include "FugaGame.h"
#include "FugaCar.h"
#include "FugaEstaleiro.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "InputKeyEventArgs.h"

namespace
{
    using namespace FugaFieldGrid;
    using namespace FugaFieldInventoryUI;
    constexpr uint8 Mode(EMode Value) { return static_cast<uint8>(Value); }
    constexpr uint8 Zone(EZone Value) { return static_cast<uint8>(Value); }

    const FFugaFieldItem* Find(const TArray<FFugaFieldItem>& Items,int32 Id)
    {
        return Items.FindByPredicate([Id](const FFugaFieldItem& Item){return Item.Id==Id;});
    }

    UTexture2D* Icon(uint8 Kind)
    {
        if (IsWeapon(Kind) && Kind!=32 && Kind!=33 && Kind!=37) return FFugaBlockShop::Photo(false,Kind-WeaponBase);
        if (!FugaTrade::Valid(Kind) && Kind!=32 && Kind!=33 && Kind!=37 && Kind!=Silk && Kind!=Watch && Kind!=Case)
            return nullptr;
        static TMap<uint8,TWeakObjectPtr<UTexture2D>> Textures;
        auto& Entry=Textures.FindOrAdd(Kind);
        if (!Entry.IsValid())
        {
            if (Kind>=FugaTrade::Bica && Kind<=FugaTrade::Calafate)
            {
                const FString Path=FString::Printf(TEXT("/Game/Fuga/Pessoas/Ladrao1024/Cais/T_Mochila%02d"),Kind);
                Entry=LoadObject<UTexture2D>(nullptr,*Path);
                return Entry.Get();
            }
            const auto Asset=FString::Printf(TEXT("T_Field_%d"),Kind);
            Entry=LoadObject<UTexture2D>(nullptr,
                *FString::Printf(TEXT("/Game/Fuga/Art/Barro/HUD/Inventario/%s.%s"),*Asset,*Asset));
        }
        return Entry.Get();
    }

    FItem Card(const FFugaFieldItem& Item)
    {
        const auto Def=Describe(Item.Kind);
        return {Item.Id,Def.Name,Def.Detail,Def.Value,Def.Rarity,Def.Width,Def.Height,Item.Cell,Icon(Item.Kind),Item.Kind==Case};
    }

    int32 TargetCell(const FHit& Target,const FIntPoint& Offset)
    {
        if (Target.Zone!=EZone::Pack && Target.Zone!=EZone::External) return Target.Cell;
        const int32 X=Target.Cell%Columns-Offset.X,Y=Target.Cell/Columns-Offset.Y;
        return X<0 || Y<0 ? INDEX_NONE : Y*Columns+X;
    }
}

bool AFugaPlayerController::FieldMouse(FVector2D& Position,float& Width,float& Height) const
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

FugaFieldInventoryUI::FView AFugaPlayerController::FieldView() const
{
    FView V;
    V.Mode=static_cast<EMode>(FieldLocalMode);
    if (!bFieldReady) return V;
    if (GetWorld()->GetTimeSeconds()<MessageUntil && FieldOpen()) V.Notice=CityMessage;
    const auto* Runner=Cast<AFugaCharacter>(GetPawn());
    const int32 Active=Runner ? Runner->DesignIndex() : INDEX_NONE;
    for (int32 I=0;I<FieldShortcuts.Num();++I)
    {
        const FFugaFieldItem* Item=Find(FieldPack,FieldShortcuts[I]);
        if (!Item) Item=Find(FieldEquipment,FieldShortcuts[I]);
        if (!Item) continue;
        auto Shortcut=Card(*Item);
        Shortcut.Cell=I;
        if (Runner) Shortcut.Ammo=FFugaAmmoCard::For(*Runner,int32(Item->Kind)-WeaponBase);
        V.Hotbar.Add(MoveTemp(Shortcut));
        if (Runner && !Runner->Utility && Active>=0 && Item->Kind==WeaponBase+Active &&
            !Runner->Ride && !Runner->HasCase()) V.ActiveSlot=I;
    }
    if (!FieldOpen())
    {
        // An equipped model can have its shortcut removed or replaced.
        if (Runner && V.ActiveSlot==INDEX_NONE && !Runner->Utility && !Runner->Ride &&
            !Runner->HasCase() && Active>=0 && Active<Estaleiro::Count)
        {
            for (const auto& Item : FieldEquipment)
            {
                if (Item.Kind!=WeaponBase+Active) continue;
                auto Equipped=Card(Item);
                Equipped.Ammo=FFugaAmmoCard::For(*Runner,Active);
                V.Unbound=MoveTemp(Equipped);
                break;
            }
        }
        for (const auto& Item : FieldPack)
        {
            const auto Def=Describe(Item.Kind);
            if (Item.Id) V.UsedCells+=Def.Width*Def.Height;
        }
        return V;
    }

    for (const auto& Item : FieldPack) V.Pack.Add(Card(Item));
    for (const auto& Item : FieldEquipment) V.Equipment.Add(Card(Item));
    if (V.Mode!=EMode::Player)
        for (const auto& Item : FieldExternal) V.External.Add(Card(Item));
    V.SourceName=FieldTitle;
    V.SourceDetail=FieldSubtitle;

    const auto* InPack=Find(FieldPack,FieldSelected);
    const auto* Equipped=Find(FieldEquipment,FieldSelected);
    const auto* InSource=Find(FieldExternal,FieldSelected);
    const auto* Selected=InPack ? InPack : Equipped ? Equipped : InSource;
    if (Selected)
    {
        V.Selected=Selected->Id;
        V.bSelectedEquippable=IsWeapon(Selected->Kind) || IsVest(Selected->Kind);
        V.bSelectedBound=FieldShortcuts.Contains(Selected->Id);
        if (V.Mode==EMode::Loot) V.PrimaryAction=InPack ? TEXT("Devolver") : TEXT("Recolher");
        else if (V.Mode==EMode::Vehicle) V.PrimaryAction=InPack ? TEXT("Carregar") : TEXT("Retirar");
        else if (Equipped) V.PrimaryAction=TEXT("Guardar");
        else if (V.bSelectedEquippable) V.PrimaryAction=TEXT("Equipar");
        else if (Selected->Kind>=FugaTrade::Escuta && Selected->Kind<FugaTrade::Count) V.PrimaryAction=TEXT("Usar");
        if (V.Mode==EMode::Player && Selected->Kind!=Case)
            V.SecondaryAction=V.bSelectedBound ? TEXT("Retirar atalho") : TEXT("Criar atalho");
    }
    float Width=0,Height=0;
    if (FieldMouse(V.Cursor,Width,Height) && bFieldPointerDown && FieldPressed &&
        FVector2D::Distance(V.Cursor,FieldPressPoint)>5)
    {
        V.Dragged=FieldPressed;
        V.GrabOffset=FieldGrabOffset;
        const FHit Target=Hit(V,Width,Height,V.Cursor);
        const auto* Item=Find(FieldPack,FieldPressed);
        if (!Item) Item=Find(FieldEquipment,FieldPressed);
        if (!Item) Item=Find(FieldExternal,FieldPressed);
        if (Item)
        {
            const int32 Cell=TargetCell(Target,FieldGrabOffset);
            if (Target.Zone==EZone::Pack || Target.Zone==EZone::External)
            {
                const auto& Dest=Target.Zone==EZone::Pack ? FieldPack : FieldExternal;
                V.bCanDrop=Cell>=0 && CanPlace(Dest,*Item,Cell,Item->Id);
            }
            else if (Target.Zone==EZone::Equipment)
                V.bCanDrop=Target.Cell==2 ? IsVest(Item->Kind) : IsWeapon(Item->Kind);
            else if (Target.Zone==EZone::Hotbar)
                V.bCanDrop=Item->Kind!=Case && (Find(FieldPack,Item->Id) || Find(FieldEquipment,Item->Id));
        }
    }
    return V;
}

void AFugaPlayerController::ClientFieldAccess_Implementation(int32 Request,uint8 ModeValue)
{
    if (Request==FieldRequest) SetFieldMode(ModeValue);
}

void AFugaPlayerController::SetFieldMode(uint8 ModeValue)
{
    if (FieldLocalMode==ModeValue) return;
    FieldLocalMode=ModeValue;
    FieldPressed=FieldSelected=0;
    bFieldPointerDown=false;
    bShowMouseCursor=FieldOpen();
    if (FieldOpen())
    {
        if (auto* Runner=Cast<AFugaCharacter>(GetPawn())) Runner->SuspendFieldPointer();
        SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false)
            .SetLockMouseToViewportBehavior(EMouseLockMode::LockInFullscreen));
    }
    else SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
}

void AFugaPlayerController::RequestField(uint8 ModeValue,AActor* Target)
{
    SetFieldMode(ModeValue);
    ServerFieldAccess(++FieldRequest,ModeValue,Target);
}

void AFugaPlayerController::CloseFieldInventory()
{
    if (FieldOpen()) RequestField(0);
}

void AFugaPlayerController::FieldButton(int32 Action)
{
    const auto* Item=Find(FieldPack,FieldSelected);
    const bool InPack=Item!=nullptr;
    if (!Item) Item=Find(FieldEquipment,FieldSelected);
    if (!Item && FieldLocalMode!=Mode(EMode::Player)) Item=Find(FieldExternal,FieldSelected);
    if (!Item) return;
    if (Action==1)
    {
        const bool Bound=FieldShortcuts.Contains(FieldSelected);
        const int32 Slot=Bound ? INDEX_NONE : FieldShortcuts.IndexOfByKey(0);
        if (Bound || Slot!=INDEX_NONE) ServerFieldMove(FieldRequest,FieldSelected,Zone(EZone::Hotbar),Slot);
        else CityNotice(TEXT("Hotbar cheia. Arrasta para o número que queres substituir."));
        return;
    }
    if (FieldLocalMode!=Mode(EMode::Player))
        ServerFieldMove(FieldRequest,FieldSelected,Zone(InPack ? EZone::External : EZone::Pack),INDEX_NONE);
    else if (!InPack)
        ServerFieldMove(FieldRequest,FieldSelected,Zone(EZone::Pack),INDEX_NONE);
    else if (IsWeapon(Item->Kind) || IsVest(Item->Kind))
        ServerFieldMove(FieldRequest,FieldSelected,Zone(EZone::Equipment),INDEX_NONE);
    else
        ServerFieldUse(FieldSelected);
}

bool AFugaPlayerController::FieldInput(const FInputKeyEventArgs& Args,AFugaCharacter& Runner)
{
    const auto* State=GetWorld()->GetGameState<AFugaGameState>();
    if (!State || !State->bCity || (State->Block && !State->Block->Shop.bLab) || !bFieldReady || Trading() || SettingsOpen() || MapOpen())
        return false;
    const FKey& Key=Args.Key;
    const bool Press=Args.Event==IE_Pressed || Args.Event==IE_DoubleClick;
    if (FieldSelected && !Find(FieldPack,FieldSelected) && !Find(FieldEquipment,FieldSelected) &&
        !Find(FieldExternal,FieldSelected)) FieldSelected=0;
    const bool DirectMove=FieldLocalMode>Mode(EMode::Player) &&
        (Key.IsMouseButton() || Key==EKeys::MouseScrollUp || Key==EKeys::MouseScrollDown) &&
        FugaKeys::Is(EFugaAction::FastMove,Key);
    if (!DirectMove && Press && FugaKeys::Is(EFugaAction::Inventory,Key) && !Runner.Out())
    {
        RequestField(FieldLocalMode==Mode(EMode::Player) ? 0 : Mode(EMode::Player));
        return true;
    }
    if (!DirectMove && Press && FugaKeys::Is(EFugaAction::Use,Key))
    {
        if (FieldLocalMode>Mode(EMode::Player)) return true;
        if (auto* Box=AFugaFieldCache::Nearby(Runner))
        {
            RequestField(Mode(EMode::Loot),Box);
            return true;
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
            const auto* Supply=FieldPack.FindByPredicate([](const FFugaFieldItem& Item)
                { return Item.Kind>=FugaTrade::Escuta && Item.Kind<FugaTrade::Count; });
            if (Supply) { FieldSelected=Supply->Id; ServerFieldUse(Supply->Id); }
        }
        return true;
    }
    if (const int32 I=FugaKeys::SlotOf(Key); I!=INDEX_NONE)
    {
        if (!FieldOpen() && Runner.Utility) return false;
        if (Press && FieldShortcuts.IsValidIndex(I))
        {
            if (!FieldOpen() && FieldShortcuts[I]) ServerFieldUse(FieldShortcuts[I]);
            else if (FieldLocalMode==Mode(EMode::Player) && FieldSelected)
                ServerFieldMove(FieldRequest,FieldSelected,Zone(EZone::Hotbar),I);
        }
        return true;
    }
    if (!FieldOpen()) return false;
    if (Key!=EKeys::LeftMouseButton && Key!=EKeys::RightMouseButton &&
        !DirectMove && (FugaKeys::Is(EFugaAction::Fire,Key) || FugaKeys::Is(EFugaAction::Aim,Key))) return true;
    if (Key!=EKeys::LeftMouseButton && Key!=EKeys::RightMouseButton &&
        Key!=EKeys::MouseScrollUp && Key!=EKeys::MouseScrollDown &&
        Key!=EKeys::MiddleMouseButton && Key!=EKeys::ThumbMouseButton && Key!=EKeys::ThumbMouseButton2)
        return false;
    FVector2D Position;
    float Width=0,Height=0;
    if (!FieldMouse(Position,Width,Height)) { bFieldPointerDown=false; return true; }
    const FView V=FieldView();
    const FHit Target=Hit(V,Width,Height,Position);
    if (Press && FieldLocalMode>Mode(EMode::Player) && !bFieldPointerDown &&
        Target.Id && (Target.Zone==EZone::Pack || Target.Zone==EZone::External))
    {
        for (bool Alt : {false,true})
        {
            const FKey Shortcut=FugaKeys::Get(EFugaAction::FastMove,Alt);
            if (!Shortcut.IsValid()) continue;
            const bool Direct=Shortcut.IsMouseButton() || Shortcut==EKeys::MouseScrollUp || Shortcut==EKeys::MouseScrollDown;
            if (Direct ? Key!=Shortcut : (Key!=EKeys::LeftMouseButton || !IsInputKeyDown(Shortcut))) continue;
            FieldSelected=FieldPressed=0;
            const EZone Destination=Target.Zone==EZone::Pack ? EZone::External : EZone::Pack;
            ServerFieldMove(FieldRequest,Target.Id,Zone(Destination),INDEX_NONE);
            return true;
        }
    }
    if (Key==EKeys::RightMouseButton && Press && Target.Zone==EZone::Hotbar && Target.Id)
        ServerFieldMove(FieldRequest,Target.Id,Zone(EZone::Hotbar),INDEX_NONE);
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
        const int32 Cell=TargetCell(Target,FieldGrabOffset);
        if (Cell>=0) ServerFieldMove(FieldRequest,Pressed,Zone(Target.Zone),Cell);
        return true;
    }
    if (Target.Zone==EZone::Action) FieldButton(Target.Cell);
    else if (Target.Zone==EZone::Hotbar && FieldSelected)
        ServerFieldMove(FieldRequest,FieldSelected,Zone(EZone::Hotbar),Target.Cell);
    else if (Target.Id) FieldSelected=Target.Id;
    else if (FieldSelected && Target.Cell>=0) ServerFieldMove(FieldRequest,FieldSelected,Zone(Target.Zone),Target.Cell);
    return true;
}
