#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ShadyportPremiumStore.generated.h"

namespace ShadyportPremiumStore
{
    void Open(APlayerController& PC, int32 Page = 0);
    bool IsOpen();
    void Close(APlayerController& PC);
}

UCLASS()
class UShadyportPremiumStore : public UUserWidget
{
    GENERATED_BODY()
public:
    void BeginStore(int32 InitialPage);
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;
    virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull,
        FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const override;
    virtual FReply NativeOnKeyChar(const FGeometry& Geometry, const FCharacterEvent& Event) override;
    virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual FReply NativeOnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual void NativeOnFocusLost(const FFocusEvent& Event) override;

private:
    friend struct FShadyportSCProbe;
    enum class EDialog { None, Inspect, Packs, Confirm, Receipt, Message, NameSet, DeleteSet, UpdateSet };
    enum class EOrder { Buy, Gift, Refund, Pack, Exact };
    enum class EAction { Page, Item, Back, Previous, Next, Buy, Favorite, Inspect, Gift, Refund, Equip,
        Filter, Pack, Exact, Confirm, Original, Trial, Claim, HistoryPage, Continue,
        SetView, Profession, SetPage, SetEquip, CaptureSet, ApplySet, RenameSet, DuplicateSet, DeleteSet,
        SaveName, ConfirmDelete, UpdateSet, ConfirmUpdate, RotationFavorite, AutoRotate, RotateNow, RestoreSet };
    struct FTarget
    {
        float X, Y, W, H;
        EAction Action;
        int32 Index;
    };
    void Activate(EAction Action, int32 Index = 0);
    void ChangeDialog(EDialog Next);
    void Submit();
    void Back();
    int32 Hit(FVector2D Position) const;
    void CancelHold();

    UPROPERTY(Transient) TObjectPtr<UTexture2D> Bay;
    UPROPERTY(Transient) TArray<TObjectPtr<UTexture2D>> Icons;
    UPROPERTY(Transient) TObjectPtr<UTexture> Inspection;
    TWeakPtr<SWidget> PriorFocus;
    bool bPriorCursor = false;
    mutable TArray<FTarget> Targets;
    int32 Page = 0, Item = 0, Filter = 0, HistoryPage = 0, FocusIndex = INDEX_NONE;
    int32 PackIndex = 0, Quote = 0;
    EDialog Dialog = EDialog::None;
    EOrder Order = EOrder::Buy;
    FKey Held;
    float HoldTime = 0, Yaw = 0, Zoom = 1, Spin = 0, Elapsed = 0;
    FVector2D Pointer = FVector2D(-1,-1);
    bool bOriginal = false, bDragging = false, bKeyboard = false, bStandalone = false, bGiftPacks = false;
    bool bSetView = false;
    int32 SetPage = 0, EditSetId = INDEX_NONE;
    FString EditSetName;
    FString Message;
};
