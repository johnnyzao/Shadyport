#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "FugaCity.h"
#include "FugaKeys.h"
#include "FugaSettings.h"
#include "FugaSettingsPanel.h"
#include "FugaGallery.generated.h"

UCLASS()
class AFugaGalleryMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AFugaGalleryMode();
};

enum class EGalleryView { Menu, Hall, Index, Inspect, Range, Track };
enum class EExhibit { Prop, Car, Person, Bag, Safe, Plate, Stall, Mesh, Material, Texture, Clip, Sound, Effect, Info };

struct FFugaEntry
{
    FString Name, Variant, Place;
    int32 Group;
    EExhibit Kind;
    FString Path, Audio;
    FVector Base = FVector::ZeroVector;
    double Width = 0, Height = 0;
    FString Title() const { return Group ? Name + TEXT("  /  ") + Variant : Name; }
};

UCLASS()
class AFugaGallery : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PlayerTick(float Dt) override;
    virtual bool InputKey(const FInputKeyEventArgs& Args) override;
private:
    friend class UFugaGalleryUI;
    friend class UFugaPlayTime;
    EGalleryView View=EGalleryView::Menu, ReturnView=EGalleryView::Hall;
    TArray<FFugaEntry> Items;
    TArray<FString> SearchKeys;
    TArray<int32> Results, Clips;
    TArray<int32> Outfit;
    int32 Slot=0;
    bool bFitting=false;
    bool bFaceMode=false;
    int32 FaceSlot=0;
    bool bSets=false;
    TArray<TArray<int32>> DressHistory;
    void RememberLook();
    void UndoLook();
    void DressCategory(int32 Id);
    int32 DressValue(int32 Id) const;
    void OpenCollection(int32 Mode);
    TArray<int32> FaceDraft,SavedFace;
    void ChooseFace(int32 Category,int32 Choice);
    void PreviewDraft(int32 ChangedSlot=INDEX_NONE);
    TMap<int32,TWeakObjectPtr<AActor>> Mannequins;
    TArray<int32> SavedOutfit;
    FString EquippedAvatar;
    void DressChoice(int32 InSlot,int32 Choice);
    void DressPreset(int32 Preset);
    void FrameWardrobe();
    void Dress(FKey Key);
    void Browse(int32 Group);
    int32 FilterGroup=0;
    float MenuTime=0;
    float MenuBootTime=0;
    bool bMenuBootDone=false;
    bool bMenuIdleLimit=false;
    double MenuOpenedAt=0;
    void SetMenuIdleLimit(bool Enable);
    bool bBase=false;
    // Definições of the main menu: general preferences and the key map.
    bool bSettings=false;
    FugaSettingsPanel::FPanel SettingsPanel;
    FugaSettings::FValues Prefs;
    int32 PingChoice=0;
    FString PingName() const;
    bool SettingsStep(int32 StepRow,int32 Direction);
    void OpenSettings();
    void SettingsAction(FKey Key);
    void SettingsPoint(FVector2D Position,bool bClick);
#if !UE_BUILD_SHIPPING
    void SettingsProbe(const FString& Path);
#endif
    int32 BaseRow=0;
    int32 BaseProfile=0;
    int32 GarageCarIndex=1;
    int32 GarageFocus=1;
    bool bGarageMenu=false;
    void EnterGarage();
    void LeaveGarage();
    bool ChooseGarageCar(int32 Variant);
    TWeakObjectPtr<class AFugaCar> GarageCar;
    FString Address=TEXT("127.0.0.1:7777");
    FugaCity::FBase Home;
    void BaseAction(FKey Key);
    void SetCursorMode(bool bEnable);
    bool Customizable() const;
    void Cycle(int32 Step);
    int32 MenuRow=0, Row=0, Focus=INDEX_NONE, Pin=INDEX_NONE, Selected=INDEX_NONE, ClipIndex=-1;
    FString Query, Status;
    FVector Walk=FVector::ZeroVector;
    FRotator Look=FRotator::ZeroRotator;
    double Radius=0, Lift=0, Yaw=0, Pitch=0, Zoom=1;
    bool bReduced=false, bCompare=false;
    UPROPERTY() TObjectPtr<class UFugaGalleryUI> Panel;
    UPROPERTY() TObjectPtr<class ACameraActor> Lens;
    UPROPERTY() TArray<TObjectPtr<AActor>> Display;
    UPROPERTY() TObjectPtr<class UAudioComponent> Sound;
    UPROPERTY() TObjectPtr<class UAudioComponent> MenuAmbience;
    UPROPERTY() TObjectPtr<class UNiagaraComponent> Effect;
    UPROPERTY() TObjectPtr<class UTexture2D> Image;
    UPROPERTY() TObjectPtr<class UTexture2D> MenuArt;
    UPROPERTY() TObjectPtr<class UTexture2D> LookoutArt;
    UPROPERTY() TObjectPtr<class UTexture2D> BootBubbleTex;
    UPROPERTY() TObjectPtr<class UTexture2D> BootSealLeftTex;
    UPROPERTY() TObjectPtr<class UTexture2D> BootSealRightTex;
    UPROPERTY() TObjectPtr<class UTexture2D> BootVignetteTex;
    UPROPERTY() TObjectPtr<class UTexture2D> ClothingArt;
    UPROPERTY() TObjectPtr<class UTexture2D> Portraits;
    UPROPERTY() TObjectPtr<class UTexture2D> CategoryArt;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> MareSheet;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> BrumaPoints;
    TSharedPtr<struct FFugaRange> Range;
    TSharedPtr<struct FFugaTrack> Track;
    void SetupTrack();
    void TrackAction(FKey Key);
    void TrackTick(float Dt);
#if !UE_BUILD_SHIPPING
    void TrackTest();
#endif
    void EnterRange(int32 Choice);
    void SetupRange();
    void RangeChoice(int32 Index);
    void RangeAction(FKey Key);
    void RangeTick(float Dt);
    void RangeFire(double At);
    void RangeReload();
    void RangeInterrupt();
    void RangeFixture();
    void RangeReset();
    void RangePose();
#if !UE_BUILD_SHIPPING
    void RangeTest(float Dt);
#endif
    FString RangeStudyLabel() const;
    void Catalog();
    void Filter();
    void Pavilion();
    AActor* Model(const FFugaEntry& Item, FVector Base, bool bDetail);
    void SwitchView(EGalleryView Next);
    void Jump(int32 Group);
    void Action(FKey Key);
    void Inspect(int32 Id, bool bPair);
    void ClearStage();
    void Play();
    void Cue(bool bFx);
    void UpdateCamera(float Dt);
#if !UE_BUILD_SHIPPING
    void Test();
#endif
};

UCLASS()
class UFugaGalleryUI : public UUserWidget
{
    GENERATED_BODY()
public:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull,
        FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool Enabled) const override;
    virtual FReply NativeOnKeyChar(const FGeometry& Geometry, const FCharacterEvent& Event) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
private:
    FVector2D HoverPos=FVector2D(-1,-1);
    bool bSpinning=false;
    int32 PaintWardrobe(const AFugaGallery& P,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer) const;
    bool WardrobeClick(AFugaGallery& P,FVector2D V);
    int32 PaintMenu(const AFugaGallery& Player, const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer) const;
};
