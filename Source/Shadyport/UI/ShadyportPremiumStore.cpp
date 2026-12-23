#include "ShadyportPremiumStore.h"
#include "ShadyportShipyard.h"
#include "ShadyportConnection.h"

#include "../Commerce/ShadyportLocalCommerce.h"
#include "../Commerce/ShadyportSCOutfits.h"
#include "ShadyportText.h"
#include "Engine/Texture2D.h"
#include "ShadyportSCView.h"
#include "ShadyportSfx.h"
#include "ShadyportDrumMenu.h"
#include "ShadyportTide.h"
#include "GameFramework/PlayerController.h"
#include "Widgets/Layout/SBox.h"

namespace ShadyportPremiumStore
{
    static TWeakObjectPtr<UShadyportPremiumStore> Active;

    bool IsOpen() { return Active.IsValid() && Active->IsInViewport(); }

    void Open(APlayerController& PC, int32 Page)
    {
        if (IsOpen() || !PC.IsLocalController()) return;
        Active = CreateWidget<UShadyportPremiumStore>(&PC, UShadyportPremiumStore::StaticClass());
        if (Active.IsValid()) Active->BeginStore(Page);
    }

    void Close(APlayerController& PC)
    {
        if (IsOpen() && Active->GetOwningPlayer() == &PC) Active->RemoveFromParent();
    }

    static float StoreScale(const FGeometry& G)
    {
        const auto Size = G.GetLocalSize();
        return FMath::Max(.01f, float(FMath::Min(Size.X / 1280., Size.Y / 720.)));
    }

    static FVector2D Position(const FGeometry& G, const FPointerEvent& E)
    {
        return (G.AbsoluteToLocal(E.GetScreenSpacePosition()) - G.GetLocalSize() * .5) / StoreScale(G) + FVector2D(640, 360);
    }

    static FString Credits(int32 N) { return FString::Printf(TEXT("%d SC"), N); }
    static FString Euros(int32 Cents)
    {
        return FString::Printf(TEXT("%d%c%02d €"), Cents / 100, ShadyportText::Portuguese() ? ',' : '.', Cents % 100);
    }
}

TSharedRef<SWidget> UShadyportPremiumStore::RebuildWidget() { return SNew(SBox); }

void UShadyportPremiumStore::BeginStore(int32 InitialPage)
{
    auto* PC = GetOwningPlayer();
    PriorFocus = FSlateApplication::Get().GetKeyboardFocusedWidget();
    bPriorCursor = PC->bShowMouseCursor;
    PC->bShowMouseCursor = true;
    SetIsFocusable(true);
    ShadyportDrumMenu::Warm();
    Bay = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Shadyport/Art/Menu/T_Bay.T_Bay"));
    for (int32 I = 0; I < ShadyportSC::CosmeticCount; ++I)
    {
        const TCHAR* Name = Shipyard::IdForName(ShadyportSC::Products()[I].Weapon);
        const FString Path = FString::Printf(TEXT("/Game/Shadyport/Art/HUD/Hotbar/V3Adaptive/T_Hotbar_%s.T_Hotbar_%s"), Name, Name);
        Icons.Add(LoadObject<UTexture2D>(nullptr, *Path));
    }
    Page = FMath::Clamp(InitialPage, 0, 5);
    if (InitialPage >= 10) { Page = 0; Item = FMath::Clamp(InitialPage-10,0,ShadyportSC::CosmeticCount-1); }
    if (InitialPage == 6) { Page = 0; bStandalone = true; Dialog = EDialog::Packs; }
    SetVisibility(ESlateVisibility::Visible);
    AddToViewport(500);
    PC->SetInputMode(FInputModeGameAndUI().SetWidgetToFocus(TakeWidget())
        .SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock).SetHideCursorDuringCapture(false));
    SetKeyboardFocus();
    ShadyportSfx::Menu(PC, ShadyportSfx::EMenu::Tab);
}

void UShadyportPremiumStore::NativeDestruct()
{
    CancelHold();
    if (Dialog == EDialog::Inspect) ShadyportSCView::Clear();
    if (auto* PC = GetOwningPlayer())
    {
        PC->bShowMouseCursor = bPriorCursor;
        if (!bPriorCursor) PC->SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
        else if (Cast<AShadyportPlayerController>(PC))
            PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        else if (PriorFocus.IsValid())
            PC->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(PriorFocus.Pin()).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    }
    if (ShadyportPremiumStore::Active.Get() == this) ShadyportPremiumStore::Active.Reset();
    Super::NativeDestruct();
    if (bPriorCursor && FSlateApplication::IsInitialized() && PriorFocus.IsValid())
        FSlateApplication::Get().SetKeyboardFocus(PriorFocus.Pin(), EFocusCause::SetDirectly);
}

void UShadyportPremiumStore::CancelHold()
{
    HoldTime = 0;
    Held = FKey();
}

void UShadyportPremiumStore::ChangeDialog(EDialog Next)
{
    if (Dialog == EDialog::Inspect && Next != Dialog)
    {
        Inspection = nullptr;
        ShadyportSCView::Clear();
    }
    CancelHold();
    Dialog = Next;
    bDragging = false;
    Targets.Reset();
    FocusIndex = INDEX_NONE;
}

void UShadyportPremiumStore::Back()
{
    ShadyportSfx::Menu(GetOwningPlayer(), ShadyportSfx::EMenu::Back);
    if (Dialog == EDialog::None) { RemoveFromParent(); return; }
    const bool bReturnToPacks = Dialog == EDialog::Confirm && (Order == EOrder::Pack || Order == EOrder::Exact);
    ChangeDialog(bReturnToPacks ? EDialog::Packs : EDialog::None);
}

void UShadyportPremiumStore::Submit()
{
    using namespace ShadyportSC;
    auto& Wallet = ShadyportSC::Get();
    EResult Result = EResult::Invalid;
    switch (Order)
    {
    case EOrder::Buy: Result = Wallet.Buy(Item); break;
    case EOrder::Gift: Result = Wallet.Gift(Item); break;
    case EOrder::Refund: Result = Wallet.Refund(Item); break;
    case EOrder::Pack: Result = Wallet.LoadPack(PackIndex); break;
    case EOrder::Exact: Result = Wallet.LoadExact(Item, Quote); break;
    }
    Message = ResultText(Result);
    ChangeDialog(Result == EResult::Ok ? EDialog::Receipt : EDialog::Message);
    ShadyportSfx::Menu(GetOwningPlayer(), Result == EResult::Ok ? ShadyportSfx::EMenu::Fire : ShadyportSfx::EMenu::Back);
}

void UShadyportPremiumStore::Activate(EAction Action, int32 Index)
{
    using namespace ShadyportSC;
    auto& Wallet = ShadyportSC::Get();
    auto* PC = GetOwningPlayer();
    if (!PC) return;
    if (Action == EAction::Back) { Back(); return; }
    ShadyportSfx::Menu(PC, Action == EAction::Page ? ShadyportSfx::EMenu::Tab : ShadyportSfx::EMenu::Latch);
    CancelHold();
    EResult Result = EResult::Ok;
    switch (Action)
    {
    case EAction::Page:
        ChangeDialog(EDialog::None);
        if (Index == 6) { bStandalone = true; ChangeDialog(EDialog::Packs); break; }
        bSetView = false;
        Page = Index;
        HistoryPage = 0;
        if (Page == 0 && Item >= CosmeticCount) Item = 0;
        break;
    case EAction::Item:
        Item = Index;
        Page = 0;
        ChangeDialog(EDialog::None);
        break;
    case EAction::Previous:
    case EAction::Next:
        Item = (Item + CosmeticCount + (Action == EAction::Next ? 1 : -1)) % CosmeticCount;
        Spin += Action == EAction::Next ? ShadyportDrumMenu::Notch : -ShadyportDrumMenu::Notch;
        break;
    case EAction::Buy:
    case EAction::Gift:
    case EAction::Refund:
        Item = Index;
        bStandalone = false;
        Order = Action == EAction::Gift ? EOrder::Gift : Action == EAction::Refund ? EOrder::Refund : EOrder::Buy;
        bGiftPacks = Order == EOrder::Gift;
        ChangeDialog((bGiftPacks ? Wallet.Balance(EOrigin::Paid) < Products()[Item].PriceSC :
            Order == EOrder::Buy && Wallet.Shortfall(Item) > 0) ? EDialog::Packs : EDialog::Confirm);
        break;
    case EAction::Favorite: Result = Wallet.ToggleFavorite(Item); break;
    case EAction::Equip:
        Result = Wallet.SetEquipped(Item, !Wallet.Equipped(Item));
        ChangeDialog(EDialog::None);
        break;
    case EAction::Inspect:
        Yaw = 0;
        Zoom = 1;
        bOriginal = false;
        ChangeDialog(EDialog::Inspect);
        break;
    case EAction::Original: bOriginal = !bOriginal; break;
    case EAction::Trial:
        RemoveFromParent();
        ShadyportSCView::Trial(*PC, Item);
        return;
    case EAction::SetView:
        bSetView = Index != 0;
        SetPage = 0;
        ChangeDialog(EDialog::None);
        break;
    case EAction::Profession:
        Result = Outfits().Select(static_cast<EProfession>(Index));
        SetPage = 0;
        ChangeDialog(EDialog::None);
        break;
    case EAction::SetPage:
        SetPage = Index;
        ChangeDialog(EDialog::None);
        break;
    case EAction::SetEquip:
        Result = Wallet.SetEquipped(Index,!Wallet.Equipped(Index));
        break;
    case EAction::ApplySet:
        Result = Outfits().Apply(Outfits().CurrentProfession(),Index);
        break;
    case EAction::CaptureSet:
        EditSetId = INDEX_NONE;
        EditSetName.Reset();
        ChangeDialog(EDialog::NameSet);
        break;
    case EAction::UpdateSet:
    case EAction::RenameSet:
    case EAction::DeleteSet:
        for (const auto& Entry : Outfits().List(Outfits().CurrentProfession()))
            if (Entry.Id == Index)
            {
                EditSetId = Index;
                EditSetName = Entry.Name;
                ChangeDialog(Action == EAction::RenameSet ? EDialog::NameSet :
                    Action == EAction::UpdateSet ? EDialog::UpdateSet : EDialog::DeleteSet);
                break;
            }
        break;
    case EAction::SaveName:
    case EAction::DuplicateSet:
    case EAction::ConfirmUpdate:
    case EAction::ConfirmDelete:
    {
        auto& Sets = Outfits();
        const auto Role = Sets.CurrentProfession();
        const bool bNew = Action == EAction::DuplicateSet || (Action == EAction::SaveName && EditSetId == INDEX_NONE);
        if (Action == EAction::ConfirmDelete) Result = Sets.Remove(Role,EditSetId);
        else if (Action == EAction::ConfirmUpdate) Result = Sets.Update(Role,EditSetId);
        else if (Action == EAction::DuplicateSet) Result = Sets.Duplicate(Role,Index);
        else if (bNew) Result = Sets.Capture(Role,EditSetName.TrimStartAndEnd());
        else Result = Sets.Rename(Role,EditSetId,EditSetName.TrimStartAndEnd());
        if (Result == EResult::Ok)
        {
            const int32 LastPage = FMath::Max(0,(Sets.List(Role).Num()-1)/5);
            SetPage = bNew ? LastPage : FMath::Min(SetPage,LastPage);
            ChangeDialog(EDialog::None);
        }
        break;
    }
    case EAction::RotationFavorite:
        Result = Outfits().ToggleRotationFavorite(Outfits().CurrentProfession(),Index);
        break;
    case EAction::AutoRotate:
    {
        const auto Role = Outfits().CurrentProfession();
        Result = Outfits().SetRotationEnabled(Role,!Outfits().RotationEnabled(Role));
        break;
    }
    case EAction::RotateNow:
    {
        const auto Role = Outfits().CurrentProfession();
        if (!Outfits().RotationEnabled(Role) || !Outfits().RotationMask(Role))
        {
            Message = TEXT("Choose a favorite and enable auto rotation.");
            ChangeDialog(EDialog::Message);
            return;
        }
        Result = Outfits().Rotate(Role);
        break;
    }
    case EAction::RestoreSet: Result = Outfits().Restore(Outfits().CurrentProfession()); break;
    case EAction::Filter: Filter = Index; break;
    case EAction::HistoryPage: HistoryPage = Index; break;
    case EAction::Pack:
    case EAction::Exact:
        PackIndex = Index;
        Order = Action == EAction::Pack ? EOrder::Pack : EOrder::Exact;
        Quote = Order == EOrder::Exact ? Wallet.Shortfall(Item) : Packs()[Index].Credits;
        ChangeDialog(EDialog::Confirm);
        break;
    case EAction::Claim:
        Result = Wallet.ClaimPass();
        if (Result == EResult::Ok) ChangeDialog(EDialog::Receipt);
        break;
    case EAction::Continue:
        Filter = 0;
        Page = 1;
        ChangeDialog(EDialog::None);
        break;
    default: break;
    }
    if (Result != EResult::Ok)
    {
        Message = ResultText(Result);
        if (Action == EAction::SaveName || Action == EAction::DuplicateSet)
        {
            if (Result == EResult::Owned) Message = TEXT("This set name is already in use.");
            if (Result == EResult::Invalid) Message = TEXT("Enter a valid set name.");
            if (Result == EResult::Ineligible) Message = TEXT("This profession already has 20 sets.");
        }
        ChangeDialog(EDialog::Message);
    }
}

int32 UShadyportPremiumStore::Hit(FVector2D Pos) const
{
    for (int32 I = Targets.Num() - 1; I >= 0; --I)
    {
        const auto& T = Targets[I];
        if (ShadyportHaze::In(Pos,T.X,T.Y,T.W,T.H)) return I;
    }
    return INDEX_NONE;
}

void UShadyportPremiumStore::NativeTick(const FGeometry& G, float Dt)
{
    Super::NativeTick(G, Dt);
    Elapsed += Dt;
    Spin = FMath::FInterpTo(Spin, 0.f, Dt, 8.f);
    if (Held == EKeys::LeftMouseButton && !HasMouseCapture()) CancelHold();
    if (Dialog == EDialog::Inspect && GetOwningPlayer())
        Inspection = ShadyportSCView::Preview(*GetOwningPlayer(), Item, Yaw, Zoom, bOriginal);
    if (!Held.IsValid() || Dialog != EDialog::Confirm) return;
    if (!HasKeyboardFocus() || !FSlateApplication::Get().IsActive()) { CancelHold(); return; }
    HoldTime += FMath::Min(.1f, Dt);
    if (HoldTime >= 1.f) Submit();
}

void UShadyportPremiumStore::NativeOnFocusLost(const FFocusEvent& E)
{
    CancelHold();
    bDragging = false;
    Super::NativeOnFocusLost(E);
}

FReply UShadyportPremiumStore::NativeOnMouseMove(const FGeometry& G, const FPointerEvent& E)
{
    const FVector2D P = ShadyportPremiumStore::Position(G,E);
    if (!P.Equals(Pointer,.01))
    {
        if (bDragging) Yaw += float(P.X - Pointer.X) * .5f;
        Pointer = P;
        bKeyboard = false;
        if (Held == EKeys::LeftMouseButton)
        {
            const int32 I = Hit(P);
            if (!Targets.IsValidIndex(I) || Targets[I].Action != EAction::Confirm) CancelHold();
        }
    }
    return FReply::Handled();
}

FReply UShadyportPremiumStore::NativeOnMouseButtonDown(const FGeometry& G, const FPointerEvent& E)
{
    SetKeyboardFocus();
    Pointer = ShadyportPremiumStore::Position(G,E);
    bKeyboard = false;
    if (E.GetEffectingButton() == EKeys::RightMouseButton) Back();
    else if (E.GetEffectingButton() == EKeys::LeftMouseButton)
    {
        const int32 I = Hit(Pointer);
        if (Targets.IsValidIndex(I))
        {
            const auto T = Targets[I];
            if (T.Action == EAction::Confirm) { CancelHold(); Held = EKeys::LeftMouseButton; }
            else Activate(T.Action,T.Index);
        }
        else if (Dialog == EDialog::Inspect && ShadyportHaze::In(Pointer,80,138,1120,430)) bDragging = true;
        if (bDragging || Held.IsValid()) return FReply::Handled().CaptureMouse(TakeWidget());
    }
    return FReply::Handled();
}

FReply UShadyportPremiumStore::NativeOnMouseButtonUp(const FGeometry& G, const FPointerEvent& E)
{
    if (E.GetEffectingButton() == Held) CancelHold();
    bDragging = false;
    return FReply::Handled().ReleaseMouseCapture();
}

FReply UShadyportPremiumStore::NativeOnMouseWheel(const FGeometry& G, const FPointerEvent& E)
{
    if (Dialog == EDialog::Inspect) Zoom = FMath::Clamp(Zoom + E.GetWheelDelta() * .1f,.7f,2.f);
    else if (Dialog == EDialog::None && Page == 0) Activate(E.GetWheelDelta() > 0 ? EAction::Previous : EAction::Next);
    else if (Dialog == EDialog::None && Page == 5)
        HistoryPage = FMath::Clamp(HistoryPage + (E.GetWheelDelta() < 0 ? 1 : -1),0,FMath::Max(0,(ShadyportSC::Get().History().Num()-1)/8));
    return FReply::Handled();
}

FReply UShadyportPremiumStore::NativeOnKeyChar(const FGeometry& G, const FCharacterEvent& E)
{
    if (Dialog != EDialog::NameSet) return Super::NativeOnKeyChar(G,E);
    const TCHAR Ch = E.GetCharacter();
    if (EditSetName.Len() < ShadyportSC::OutfitNameLimit && FChar::IsPrint(Ch)) EditSetName.AppendChar(Ch);
    return FReply::Handled();
}

FReply UShadyportPremiumStore::NativeOnKeyDown(const FGeometry& G, const FKeyEvent& E)
{
    const FKey K = E.GetKey();
    if (Dialog == EDialog::NameSet && K == EKeys::BackSpace)
    {
        if (!EditSetName.IsEmpty()) EditSetName.LeftChopInline(1);
        return FReply::Handled();
    }
    if (Dialog == EDialog::NameSet && K == EKeys::SpaceBar) return FReply::Handled();
    if (E.IsRepeat()) return FReply::Handled();
    if (K == EKeys::Escape) Back();
    else if (K == EKeys::Enter || K == EKeys::SpaceBar)
    {
        if (Dialog == EDialog::NameSet && !Targets.IsValidIndex(FocusIndex)) Activate(EAction::SaveName);
        else if (Dialog == EDialog::Confirm && (!Targets.IsValidIndex(FocusIndex) || Targets[FocusIndex].Action == EAction::Confirm))
        {
            if (!Held.IsValid()) Held = K;
        }
        else if (Targets.IsValidIndex(FocusIndex)) Activate(Targets[FocusIndex].Action,Targets[FocusIndex].Index);
        else if (Dialog == EDialog::None && Page == 0) Activate(ShadyportSC::Get().Owns(Item) ? EAction::Equip : EAction::Buy,Item);
    }
    else if (Dialog == EDialog::Inspect && (K == EKeys::Left || K == EKeys::Right))
        Yaw += K == EKeys::Left ? -15 : 15;
    else if (Dialog == EDialog::None && Page == 0 && (K == EKeys::Left || K == EKeys::Right))
        Activate(K == EKeys::Left ? EAction::Previous : EAction::Next);
    else if (Targets.Num() && (K == EKeys::Tab || K == EKeys::Up || K == EKeys::Down || K == EKeys::Left || K == EKeys::Right))
    {
        CancelHold();
        bKeyboard = true;
        const bool bReverse = K == EKeys::Up || K == EKeys::Left || E.IsShiftDown();
        FocusIndex = (Targets.Num() + FMath::Max(FocusIndex,bReverse ? 0 : -1) + (bReverse ? -1 : 1)) % Targets.Num();
        ShadyportSfx::Menu(GetOwningPlayer(),ShadyportSfx::EMenu::Move);
    }
    return FReply::Handled();
}

FReply UShadyportPremiumStore::NativeOnKeyUp(const FGeometry& G, const FKeyEvent& E)
{
    if (E.GetKey() == Held) CancelHold();
    return FReply::Handled();
}

int32 UShadyportPremiumStore::NativePaint(const FPaintArgs& Args, const FGeometry& G, const FSlateRect& Cull,
    FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const
{
    using namespace ShadyportSC;
    using namespace ShadyportPremiumStore;
    using ShadyportHaze::RGB;
    using ShadyportHaze::Fog;
    using ShadyportHaze::Ivory;
    using ShadyportDrumMenu::Gold;
    using ShadyportDrumMenu::Deep;
    using ShadyportText::Show;

    Layer = Super::NativePaint(Args,G,Cull,Out,Layer,Style,bEnabled);
    const auto& Wallet = ShadyportSC::Get();
    const auto Catalog = Products();
    const auto& Product = Catalog[Item];
    const auto Ledger = Wallet.History();
    const float S = StoreScale(G);
    ShadyportDrumMenu::FPen P(G,Out,Layer,S,nullptr);
    const FVector2f Size = FVector2f(G.GetLocalSize()) / S;
    const auto Night = RGB(0x0C1726);
    const auto LineColor = RGB(0x536479,.58f);
    const auto PanelColor = RGB(0x142337);
    static constexpr uint32 Tones[] = {0xBF7941,0x427EA0,0x9B4055,0x788353,0x77539D,0xB85C38};
    static constexpr uint32 Finishes[] = {0xFFBD73,0x89C9FF,0xFF868D,0x9CDA84,0xD4A2FF,0xE98B59};
    static const TCHAR* Tabs[] = {TEXT("Featured"),TEXT("Catalog"),TEXT("Favorites"),TEXT("Collection"),
        TEXT("Pass & Club"),TEXT("History")};
    const auto Texture = [&](UTexture* Tex,float X,float Y,float W,float H,FLinearColor Tint,float Angle = 0.f)
    {
        if (!Tex) return;
        FSlateBrush Brush;
        Brush.SetResourceObject(Tex);
        FSlateDrawElement::MakeRotatedBox(Out,++Layer,P.At(X,Y,W,H),&Brush,ESlateDrawEffect::None,
            Angle,TOptional<FVector2f>(),FSlateDrawElement::RelativeToElement,Tint);
    };
    const auto Model = [&](int32 Id,float X,float Y,float W,float H,float Angle)
    {
        if (!Icons.IsValidIndex(Id) || !Icons[Id]) return;
        UTexture2D* Tex = Icons[Id];
        const float K = FMath::Min(W / Tex->GetSizeX(),H / Tex->GetSizeY());
        const float IW = Tex->GetSizeX()*K, IH = Tex->GetSizeY()*K;
        X -= IW*.5f;
        Y -= IH*.5f;
        Texture(Tex,X,Y+H*.065f,IW,IH,RGB(0x03070F,.42f),Angle);
        auto Tint = RGB(Finishes[Id])*2.4f;
        Tint.A = 1.f;
        Texture(Tex,X,Y,IW,IH,Tint,Angle);
    };
    const auto Price = [&](int32 Id) -> FString
    {
        if (Wallet.Equipped(Id)) return Show(TEXT("Equipped"));
        if (Wallet.Owns(Id)) return Show(TEXT("Owned"));
        return Catalog[Id].PriceSC ? Credits(Catalog[Id].PriceSC) : Euros(Catalog[Id].PriceCents);
    };
    Targets.Reset();
    bool bModalLayer = false;
    const auto Target = [&](float X,float Y,float W,float H,EAction Action,int32 Index)
    {
        if (Dialog != EDialog::None && !bModalLayer) return false;
        const int32 N = Targets.Add(FTarget{X,Y,W,H,Action,Index});
        return bKeyboard ? N == FocusIndex : ShadyportHaze::In(Pointer,X,Y,W,H);
    };
    const auto Button = [&](float X,float Y,float W,float H,const FString& Name,EAction Action,int32 Index = 0,bool bPrimary = false)
    {
        const bool bHot = Target(X,Y,W,H,Action,Index);
        P.Box(X,Y,W,H,bHot ? Ivory : bPrimary ? Gold : LineColor);
        P.Box(X+1,Y+1,W-2,H-2,bPrimary ? (bHot ? RGB(0xFFDA69) : Gold) : bHot ? RGB(0x263F5F) : PanelColor);
        P.Label(X+W*.5f,Y+H*.5f,18,Show(Name).ToUpper(),bPrimary ? Deep : bHot ? Gold : Ivory,W-16,true);
    };
    const auto Card = [&](int32 Id,float X,float Y,float W,float H)
    {
        const bool bActive = Target(X,Y,W,H,EAction::Item,Id) || (Page == 0 && Id == Item);
        P.Box(X,Y,W,H,bActive ? Gold : LineColor);
        P.Shade(X+2,Y+2,W-4,H-4,RGB(Tones[Id],.84f),Night);
        Model(Id,X+W*.5f,Y+H*.41f,W*.85f,H*.55f,-.135f);
        P.Label(X+12,Y+H-22,18,Show(Catalog[Id].Name).ToUpper(),Ivory,W*.49f);
        P.Label(X+W*.77f,Y+H-22,16,Price(Id),Gold,W*.38f,true);
        if (Wallet.IsFavorite(Id)) P.Brass({X+W-16,Y+16},7);
        if (bActive) P.Box(X,Y+H-4,W,4,Gold);
    };
    const auto ReceiptRow = [&](const ShadyportSC::FReceipt& R,float X,float Y,float W)
    {
        const FString Name = Catalog.IsValidIndex(R.ProductId) ? Show(Catalog[R.ProductId].Name) : FString();
        P.Label(X,Y,17,FString::Printf(TEXT("#%lld"),R.Id),Gold,W*.10f);
        P.Note(X+W*.11f,Y,15,R.TimeUtc.ToString(TEXT("%Y-%m-%d %H:%M UTC")),Fog,W*.22f);
        P.Label(X+W*.35f,Y,17,Show(ReceiptText(R.Kind))+TEXT("  ")+Name,Ivory,W*.28f);
        P.Label(X+W*.65f,Y,17,(R.Delta > 0 ? TEXT("+") : TEXT(""))+Credits(R.Delta),Gold,W*.12f);
        if (R.PriceCents) P.Label(X+W*.78f,Y,16,Euros(R.PriceCents),Ivory,W*.1f);
        P.Label(X+W*.89f,Y,16,Credits(R.Balance),Fog,W*.11f);
    };

    P.Box(640-Size.X*.5f,360-Size.Y*.5f,Size.X,Size.Y,Deep);
    Texture(Bay,0,0,1280,720,FLinearColor::White);
    P.Shade(0,0,1280,720,RGB(0x071524,.78f),RGB(0x081423,.95f));
    P.Box(0,0,1280,64,RGB(0x091421,.97f));
    P.Title(50,32,23,TEXT("SHADYPORT"),Ivory,170);
    for (int32 I=0; I<6; ++I)
    {
        const float X = 240+I*120;
        const bool bHot = Target(X,0,120,64,EAction::Page,I);
        if (Page == I)
        {
            P.Shade(X,0,120,64,Gold.CopyWithNewOpacity(0),Gold.CopyWithNewOpacity(.14f));
            P.Box(X,61,120,3,Gold);
        }
        P.Label(X+60,32,17,Show(Tabs[I]).ToUpper(),bHot || Page==I ? Gold : Fog,110,true);
    }
    Button(1030,11,200,42,Credits(Wallet.Balance())+TEXT("    +"),EAction::Page,6);
    P.Brass({1052,32},11);
    P.Box(0,674,1280,46,Deep);
    P.Note(50,697,15,TEXT("Simulation only. No charges."),Gold,345);
    if (Wallet.HasPending()) P.Label(460,697,16,TEXT("Payment pending"),ShadyportHaze::Coral,260);
    static const ShadyportDrumMenu::FHint Keys[] = {{TEXT("Tab"),TEXT("Select")},{TEXT("Enter"),TEXT("Select")}};
    P.Hints(1064,697,Keys,true);
    Button(1080,680,150,34,TEXT("Close"),EAction::Back);
    if (Page == 0)
    {
        P.Box(50,84,1180,412,LineColor);
        P.Shade(51,85,1178,410,RGB(Tones[Item]),RGB(0x102039));
        P.Shade(51,85,1178,410,RGB(0x0B1829),RGB(0x0D1D32,.06f),true);
        P.Title(829,289,342,FString::Printf(TEXT("%02d"),Item+1),Ivory.CopyWithNewOpacity(.068f),391);
        Model(Item,862,284+4*FMath::Sin(Elapsed),644,248,-.205f);
        P.Wheel({107,162},16,Spin,255);
        P.Label(135,162,17,(FString(Product.Weapon)+TEXT("   /   ")+Show(TEXT("Weapon finish"))).ToUpper(),Gold,355);
        P.Title(89,221,65,Show(Product.Name).ToUpper(),Ivory,437);
        P.Note(90,276,16,TEXT("Cosmetic only. Weapon stats stay the same."),Fog,420);
        P.Label(90,333,35,Price(Item),Gold,165);
        if (!Wallet.Owns(Item)) P.Note(253,335,15,Show(TEXT("Reference"))+TEXT("  ")+Euros(Product.PriceSC),Fog,224);
        const bool bOwn = Wallet.Owns(Item);
        Button(90,366,119,46,bOwn ? Wallet.Equipped(Item) ? TEXT("Unequip") : TEXT("Equip") : TEXT("Buy"),
            bOwn ? EAction::Equip : EAction::Buy,Item,true);
        Button(218,366,114,46,TEXT("Inspect"),EAction::Inspect);
        Button(341,366,128,46,TEXT("Favorite"),EAction::Favorite,0,Wallet.IsFavorite(Item));
        if (!Wallet.RecipientOwns(Item)) Button(90,425,119,35,TEXT("Gift"),EAction::Gift,Item);
        if (bOwn) Button(218,425,114,35,TEXT("Refund"),EAction::Refund,Item);
        Button(1040,437,45,38,TEXT("<"),EAction::Previous);
        P.Label(1125,456,16,FString::Printf(TEXT("%02d / 06"),Item+1),Ivory,66,true);
        Button(1165,437,45,38,TEXT(">"),EAction::Next);
        for (int32 I=0; I<CosmeticCount; ++I) Card(I,50+I*198,511,190,147);
    }
    else
    {
        P.Wheel({74,121},23,Spin,255);
        P.Title(112,121,34,Show(Tabs[Page]).ToUpper(),Ivory,548);
        if (Page == 3)
        {
            Button(783,100,184,42,TEXT("Finishes"),EAction::SetView,0,!bSetView);
            Button(978,100,252,42,TEXT("Finish sets"),EAction::SetView,1,bSetView);
        }
        if (Page == 3 && bSetView)
        {
            const auto& Sets = Outfits();
            const auto Role = Sets.CurrentProfession();
            const auto Entries = Sets.List(Role);
            const uint32 Favorites = Sets.RotationMask(Role);
            static const TCHAR* Roles[] = {TEXT("Thief"),TEXT("Police"),TEXT("Civilian")};
            for (int32 I=0; I<3; ++I)
                Button(50+I*165,165,158,40,Roles[I],EAction::Profession,I,static_cast<int32>(Role)==I);
            P.Label(52,234,17,TEXT("Finishes"),Fog,210);
            P.Label(460,234,16,TEXT("Rotation favorites"),Gold,149,true);
            int32 Row = 0;
            for (int32 I=0; I<CosmeticCount; ++I)
            {
                if (!Wallet.Owns(I)) continue;
                const float Y = 251+Row++*48;
                P.Box(50,Y,488,45,Night);
                Model(I,100,Y+22,84,35,-.11f);
                P.Label(156,Y+22,17,Catalog[I].Name,Ivory,105);
                Button(267,Y+4,114,37,Wallet.Equipped(I) ? TEXT("Unequip") : TEXT("Equip"),EAction::SetEquip,I,Wallet.Equipped(I));
                Button(391,Y+4,140,37,TEXT("Favorite"),EAction::RotationFavorite,I,(Favorites & (1u<<I))!=0);
            }
            if (!Row) P.Note(51,281,17,TEXT("No matching items."),Fog,455);
            Button(50,550,238,41,TEXT("Auto rotation"),EAction::AutoRotate,0,Sets.RotationEnabled(Role));
            Button(298,550,240,41,TEXT("Rotate now"),EAction::RotateNow);
            Button(50,602,488,41,TEXT("Restore manual set"),EAction::RestoreSet);
            P.Note(566,185,16,TEXT("Save your equipped finishes for this profession."),Fog,435);
            Button(1010,165,220,40,TEXT("Save set"),EAction::CaptureSet,0,true);
            if (Entries.IsEmpty()) P.Note(568,274,18,TEXT("No saved sets for this profession."),Fog,627);
            for (int32 I=0; I<5 && SetPage*5+I<Entries.Num(); ++I)
            {
                const auto& Entry = Entries[SetPage*5+I];
                const float Y = 219+I*75;
                P.Box(565,Y,665,71,Night);
                P.Label(578,Y+20,18,Entry.Name,Ivory,223);
                FString Pieces;
                for (int32 N=0; N<CosmeticCount; ++N)
                    if ((Entry.EquippedMask & (1u<<N)) && Wallet.Owns(N))
                    {
                        if (!Pieces.IsEmpty()) Pieces += TEXT(" / ");
                        Pieces += Show(Catalog[N].Name);
                    }
                if (Pieces.IsEmpty()) Pieces = Show(TEXT("Original finishes"));
                P.Note(578,Y+51,15,Pieces,Fog,222);
                Button(810,Y+3,122,31,TEXT("Apply"),EAction::ApplySet,Entry.Id,Entry.EquippedMask==Sets.ActiveMask(Role));
                Button(940,Y+3,139,31,TEXT("Rename"),EAction::RenameSet,Entry.Id);
                Button(1087,Y+3,134,31,TEXT("Duplicate"),EAction::DuplicateSet,Entry.Id);
                Button(810,Y+37,202,31,TEXT("Update set"),EAction::UpdateSet,Entry.Id);
                Button(1020,Y+37,201,31,TEXT("Delete"),EAction::DeleteSet,Entry.Id);
            }
            P.Label(569,622,18,FString::Printf(TEXT("%d / %d"),Entries.Num(),OutfitsPerProfession),Fog,130);
            if (SetPage>0) Button(901,602,158,41,TEXT("Previous"),EAction::SetPage,SetPage-1);
            if ((SetPage+1)*5<Entries.Num()) Button(1072,602,158,41,TEXT("Next"),EAction::SetPage,SetPage+1);
        }
        else if (Page <= 3)
        {
            if (Page == 1)
            {
                static const TCHAR* Filters[] = {TEXT("All"),TEXT("Affordable"),TEXT("Unowned")};
                for (int32 I=0; I<3; ++I) Button(742+I*165,100,158,42,Filters[I],EAction::Filter,I,I==Filter);
            }
            int32 N=0;
            for (int32 I=0; I<CosmeticCount; ++I)
            {
                if ((Page==2 && !Wallet.IsFavorite(I)) || (Page==3 && !Wallet.Owns(I))) continue;
                if (Page==1 && ((Filter==1 && Wallet.Shortfall(I)>0) || (Filter==2 && Wallet.Owns(I)))) continue;
                Card(I,50+(N%3)*397,175+(N/3)*241,385,228);
                ++N;
            }
            if (!N)
            {
                P.Note(640,314,22,TEXT("No matching items."),Fog,600,true);
                Button(510,364,260,46,TEXT("Catalog"),EAction::Continue);
            }
        }
        else if (Page == 4)
        {
            static const TCHAR* Details[] = {TEXT("Earn up to 700 SC through progression."),
                TEXT("Monthly · 1000 SC and cosmetics."),TEXT("One-time pack · 1500 SC.")};
            for (int32 I=0; I<3; ++I)
            {
                const int32 Id = PassId+I;
                const float X = 50+397*I;
                P.Shade(X,175,385,459,RGB(Tones[I],.52f),Night);
                P.Wheel({X+193,286},74,Elapsed*.12f,255);
                P.Title(X+21,403,30,Show(Catalog[Id].Name).ToUpper(),Ivory,340);
                P.Note(X+21,446,16,Details[I],Fog,340);
                P.Label(X+21,488,23,Price(Id),Gold,340);
                if (Id==PassId)
                {
                    P.Note(X+21,529,16,Show(TEXT("Level"))+FString::Printf(TEXT("  %d / %d"),Wallet.PassLevel(),PassLevels),Ivory,320);
                    P.Box(X+21,548,340,4,PanelColor);
                    P.Box(X+21,548,340.f*Wallet.PassLevel()/PassLevels,4,Gold);
                    if (Wallet.PassLevel()>=PassLevels) Button(X+192,568,170,44,TEXT("Claim rewards"),EAction::Claim);
                }
                if (Id==ClubId && Wallet.Owns(Id))
                    P.Note(X+21,535,16,Show(TEXT("Active until"))+TEXT("  ")+Wallet.ClubUntil().ToString(TEXT("%Y-%m-%d UTC")),Ivory,340);
                if (!Wallet.Owns(Id)) Button(X+21,568,157,44,TEXT("Buy"),EAction::Buy,Id,true);
            }
        }
        else
        {
            if (Ledger.IsEmpty()) P.Note(640,321,22,TEXT("No transactions yet."),Fog,620,true);
            for (int32 I=0; I<8; ++I)
            {
                const int32 R = Ledger.Num()-1-HistoryPage*8-I;
                if (R<0) break;
                P.Box(50,170+I*52,1180,49,Night);
                ReceiptRow(Ledger[R],68,194+I*52,1144);
            }
            if (HistoryPage>0) Button(902,603,158,40,TEXT("Previous"),EAction::HistoryPage,HistoryPage-1);
            if ((HistoryPage+1)*8<Ledger.Num()) Button(1072,603,158,40,TEXT("Next"),EAction::HistoryPage,HistoryPage+1);
        }
    }

    static ShadyportTide::FEntrance Entrance;
    const float TideEntry=Entrance.Update(int32(Dialog));
    if (Dialog == EDialog::None) return Layer;
    bModalLayer = true;
    const bool bTide=Dialog==EDialog::Confirm || Dialog==EDialog::DeleteSet || Dialog==EDialog::UpdateSet;
    P.Box((1280-Size.X)*.5f,(720-Size.Y)*.5f,Size.X,Size.Y,bTide ? ShadyportTide::Dim : RGB(0x030916,.88f));
    const auto TideBox=[&](float X,float Y,float W,float H,FLinearColor Color,float Radius)
    {
        P.Box(X,Y,W,H,Color,Radius);
    };
    const auto TideText=[&](float X,float Y,float Px,const FString& Text,FLinearColor Color,bool bTitle)
    {
        const FString Label=Show(Text).ToUpper();
        if (bTitle) P.Title(X,Y,Px,Label,Color,820,true,true);
        else P.Label(X,Y,Px,Label,Color,302,true,true);
    };
    const auto TideAction=[&](const ShadyportTide::FLayout& Modal,const FString& Caption,bool bConfirm,EAction Action)
    {
        const auto B=Modal.Button(bConfirm);
        const bool bHot=Target(B.X,B.Y,B.W,B.H,Action,0);
        const auto ButtonText=[&](float X,float Y,float Px,const FString& Text,FLinearColor Color,bool)
        {
            P.Label(X,Y,Px,Show(Text).ToUpper(),Color,B.W-14,true);
        };
        ShadyportTide::Action(Modal,Caption,bConfirm,bHot,TideBox,ButtonText);
    };
    if (Dialog == EDialog::Inspect)
    {
        P.Box(63,57,1154,606,Night);
        P.Title(83,100,29,(FString(Product.Weapon)+TEXT("   /   ")+Show(Product.Name)).ToUpper(),Ivory,730);
        Button(1040,79,160,40,TEXT("Back"),EAction::Back);
        P.Shade(80,138,1120,430,RGB(Tones[Item],.5f),Deep);
        if (Inspection) Texture(Inspection,80,138,1120,430,FLinearColor::White);
        else Model(Item,640,353,780,365,0);
        P.Note(83,612,17,TEXT("Drag to rotate. Scroll to zoom."),Fog,486);
        Button(720,589,196,46,bOriginal ? TEXT("Finish##skin") : TEXT("Original"),EAction::Original);
        Button(928,589,272,46,TEXT("Try in TestZone"),EAction::Trial,0,true);
        return Layer;
    }

    if (Dialog == EDialog::DeleteSet || Dialog == EDialog::UpdateSet)
    {
        const bool bDelete=Dialog==EDialog::DeleteSet;
        auto Modal=ShadyportTide::Centered(1280,720);
        Modal.Entry=TideEntry;
        ShadyportTide::Heading(Modal,bDelete ? TEXT("Delete this set?") : TEXT("Replace this set with the equipped finishes?"),
            EditSetName,bDelete,TideBox,TideText);
        TideAction(Modal,TEXT("Cancel"),false,EAction::Back);
        TideAction(Modal,bDelete ? TEXT("Delete") : TEXT("Save"),true,bDelete ? EAction::ConfirmDelete : EAction::ConfirmUpdate);
        return Layer;
    }
    if (Dialog == EDialog::NameSet)
    {
        P.Box(270,202,740,316,Night);
        P.Title(304,266,31,TEXT("Set name"),Ivory,664);
        P.Box(304,311,671,65,PanelColor);
        const FString Caret=FMath::Fmod(Elapsed,1.f)<.5f ? TEXT("|") : TEXT("");
        P.Note(322,343,23,EditSetName+Caret,Ivory,525);
        P.Label(887,343,16,FString::Printf(TEXT("%d / %d"),EditSetName.Len(),OutfitNameLimit),Fog,75);
        Button(304,430,242,48,TEXT("Cancel"),EAction::Back);
        Button(560,430,415,48,TEXT("Save"),EAction::SaveName,0,true);
        return Layer;
    }
    const bool bPacks = Dialog == EDialog::Packs;
    const bool bLoading = Order == EOrder::Pack || Order == EOrder::Exact;
    const float Top = bPacks ? 62 : 163;
    if (Dialog != EDialog::Confirm)
    {
        P.Box(206,Top,868,720-2*Top,LineColor);
        P.Box(207,Top+1,866,718-2*Top,Night);
        P.Wheel({251,Top+43},20,Spin,255);
        P.Note(290,Top+43,16,TEXT("Simulation only. No charges."),Gold,451);
        P.Label(792,Top+43,21,Show(TEXT("Balance"))+TEXT("   ")+Credits(Wallet.Balance()),Ivory,248);
    }
    if (bPacks)
    {
        P.Title(242,164,32,Show(TEXT("Add SC")).ToUpper(),Ivory,372);
        const int32 Gap = bStandalone ? 0 : bGiftPacks ? FMath::Max(0,Product.PriceSC-Wallet.Balance(EOrigin::Paid)) : Wallet.Shortfall(Item);
        if (Gap)
        {
            P.Label(630,165,21,Show(Product.Name)+TEXT("    /    ")+Show(TEXT("Missing"))+TEXT("  ")+Credits(Gap),Ivory,402);
            if (bGiftPacks) P.Note(242,215,16,TEXT("Gifts use purchased SC only. Up to 5 per day."),Fog,760);
            else
            {
                Button(242,194,340,46,Show(TEXT("Exact"))+TEXT("   ")+Credits(Gap)+TEXT("    /    ")+Euros(Gap),EAction::Exact,0,true);
                for (const auto& Pack : Packs())
                    if (Pack.Credits >= Gap)
                    {
                        P.Note(612,204,16,Show(TEXT("Smallest sufficient pack"))+TEXT("   ")+Credits(Pack.Credits),Ivory,420);
                        P.Note(612,228,16,Show(TEXT("After purchase"))+TEXT("   ")+Credits(Pack.Credits-Gap),Gold,420);
                        break;
                    }
            }
        }
        else P.Note(242,217,16,TEXT("Top-up only. Confirm the item separately."),Fog,744);
        for (int32 I=0; I<Packs().Num(); ++I)
        {
            const auto& Pack = Packs()[I];
            const float X = 242+(I%3)*270, Y = 260+(I/3)*91;
            Button(X,Y,255,52,Credits(Pack.Credits)+TEXT("    /    ")+Euros(Pack.PriceCents),EAction::Pack,I);
            if (Pack.Credits>Pack.BaseCredits)
                P.Note(X+127,Y+67,14,Show(TEXT("Included bonus"))+TEXT("   ")+Credits(Pack.Credits-Pack.BaseCredits),Fog,247,true);
        }
        static const TCHAR* Origins[] = {TEXT("Test credits"),TEXT("Purchased"),TEXT("Bonus"),TEXT("Pass"),TEXT("Shady Club"),TEXT("Founder's Pack")};
        for (int32 I=0; I<OriginCount; ++I)
        {
            const float X = 242+(I%3)*270, Y = 467+(I/3)*40;
            P.Note(X,Y,15,Origins[I],Fog,137);
            P.Label(X+145,Y,17,Credits(Wallet.Balance(static_cast<EOrigin>(I))),Ivory,108);
        }
        Button(242,577,196,43,TEXT("Back"),EAction::Back);
    }
    else if (Dialog == EDialog::Confirm)
    {
        const int32 Cents = bLoading ? Order == EOrder::Exact ? Quote : Packs()[PackIndex].PriceCents : Product.PriceCents;
        const int32 Delta = bLoading ? Quote : Order == EOrder::Refund ? Product.PriceSC :
            Item == ClubId ? 1000 : Item == FounderId ? 1500 : -Product.PriceSC;
        const FString Name = bLoading ? TEXT("+")+Credits(Quote) : Show(Product.Name);
        const ShadyportTide::FLayout Modal{640,334,1,62,TideEntry};
        const TCHAR* Verb=bLoading ? TEXT("Add SC") : Order==EOrder::Gift ? TEXT("Gift") :
            Order==EOrder::Refund ? TEXT("Refund") : TEXT("Buy");
        if (!bLoading && Icons.IsValidIndex(Item) && Icons[Item])
        {
            UTexture2D* Icon=Icons[Item];
            const float K=FMath::Min(60.f/Icon->GetSizeX(),60.f/Icon->GetSizeY());
            const float W=Icon->GetSizeX()*K,H=Icon->GetSizeY()*K;
            Texture(Icon,Modal.X-W*.5f,277-H*.5f+17*(1-TideEntry),W,H,FLinearColor::White.CopyWithNewOpacity(TideEntry));
        }
        const FString PriceText=Cents ? Euros(Cents) : Credits(Product.PriceSC);
        ShadyportTide::Heading(Modal,Verb,Name+TEXT("  ·  ")+PriceText,false,TideBox,TideText);

        FString Detail;
        if (bLoading) Detail=TEXT("Top-up only. Confirm the item separately.");
        else if (Order == EOrder::Gift)
            Detail=Show(TEXT("Test recipient"))+TEXT("   /   ")+Show(TEXT("Gifts use purchased SC only. Up to 5 per day."));
        else if (Order == EOrder::Refund) Detail=TEXT("Within 7 days. Up to 3 per year.");
        else if (Item == ClubId) Detail=TEXT("Monthly · 1000 SC and cosmetics.");
        else if (Item == FounderId) Detail=TEXT("One-time pack · 1500 SC.");
        else if (Item == PassId) Detail=TEXT("Earn up to 700 SC through progression.");
        else Detail=TEXT("Cosmetic only. Weapon stats stay the same.");
        P.Note(640,361,18,Detail,Fog,780,true);
        P.Label(640,385,21,Show(TEXT("Balance"))+TEXT("   ")+
            Credits(Wallet.Balance())+TEXT("    >    ")+Credits(Wallet.Balance()+Delta),Ivory,768,true);
        P.Note(640,408,16,TEXT("Simulation only. No charges."),Gold,640,true);
        TideAction(Modal,TEXT("Back"),false,EAction::Back);
        TideAction(Modal,Show(TEXT("Hold to confirm"))+TEXT("  /  1 s"),true,EAction::Confirm);
        if (HoldTime>0)
        {
            const auto B=Modal.Button(true);
            P.Box(B.X,B.Y+B.H+5,B.W,4,RGB(0x101010,.68f),2);
            P.Box(B.X,B.Y+B.H+5,B.W*HoldTime,4,Gold,2);
            P.Label(B.X+B.W+30,B.Y+B.H+7,15,FString::Printf(TEXT("%.1f s"),1.f-HoldTime),Gold,55,true);
        }
    }
    else if (Dialog == EDialog::Receipt && !Ledger.IsEmpty())
    {
        const auto& Last = Ledger.Last();
        P.Title(242,276,34,Show(TEXT("Receipt")).ToUpper(),Ivory,728);
        ReceiptRow(Last,242,351,796);
        if (Last.Kind == EReceipt::TopUp)
            Button(242,455,354,55,bStandalone ? TEXT("Back") : TEXT("Return to item"),EAction::Back,0,true);
        else
        {
            Button(242,455,230,55,TEXT("View collection"),EAction::Page,3);
            Button(486,455,267,55,TEXT("Keep shopping"),EAction::Continue);
            if (Last.Kind == EReceipt::Purchase && Item < CosmeticCount)
                Button(767,455,272,55,TEXT("Equip now"),EAction::Equip,0,true);
            else Button(767,455,272,55,TEXT("Back"),EAction::Back,0,true);
        }
    }
    else
    {
        P.Note(242,332,22,Message,Ivory,790);
        Button(242,455,218,54,TEXT("Back"),EAction::Back,0,true);
    }
    return Layer;
}
