#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "ShadyportCity.h"
#include "ShadyportKeys.h"
#include "ShadyportSettings.h"
#include "ShadyportSettingsPanel.h"
#include "ShadyportTambor.h"
#include "ShadyportWorldMap.h"
#include "ShadyportGallery.generated.h"

UCLASS()
class AShadyportGalleryMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AShadyportGalleryMode();
};

enum class EGalleryView { Menu, Inspect };
enum class EExhibit { Person, Clip };

struct FShadyportEntry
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
class AShadyportGallery : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void PlayerTick(float Dt) override;
    virtual bool InputKey(const FInputKeyEventArgs& Args) override;
private:
    friend class UShadyportGalleryUI;
    friend struct FShadyportAlphaNet;
    friend class UShadyportPlayTime;
    EGalleryView View=EGalleryView::Menu, ReturnView=EGalleryView::Menu;
    TArray<FShadyportEntry> Items;
    TArray<int32> Clips;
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
    TArray<int32> SavedOutfit;
    FString EquippedAvatar;
    void DressChoice(int32 InSlot,int32 Choice);
    void DressPreset(int32 Preset);
    void FrameWardrobe();
    void Dress(FKey Key);
    float MenuTime=0;
    // Cylinder, rounds and shots of the menu. Only the painting advances it.
    mutable ShadyportTambor::FMenu Stage;
    FTimerHandle Leaving;
    void FireRow();
    void LeaveMenu(TFunction<void(AShadyportGallery&)> Go);
    bool bMenuBootDone=false;
    bool IsMenuLoading() const { return View==EGalleryView::Menu && !bBase && !bMenuBootDone; }
    bool bMenuIdleLimit=false;
    double MenuOpenedAt=0;
    void SetMenuIdleLimit(bool Enable);
    bool bBase=false;
    // Alpha-Tester room page.
    bool bAlphaPage=false;
    int32 AlphaRow=0;
    void OpenAlpha();
    void AlphaAction(FKey Key);
    void TypeAddress(const FString& Typed);
    // Mapa do mundo: substitui «Jogar Bahia» e «A minha base» no menu.
    bool bMap=false;
    ShadyportWorldMap::FMap WorldMap;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> MapTerrain;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> MapFog;
    void OpenMap();
    void MapResult(ShadyportWorldMap::EResult Result);
    void EnterBase();
    // Definições of the main menu: general preferences and the key map.
    bool bSettings=false;
    ShadyportSettingsPanel::FPanel SettingsPanel;
    ShadyportSettings::FValues Prefs;
    bool SettingsStep(int32 StepRow,int32 Direction);
    void OpenSettings();
    void SettingsAction(FKey Key);
    void SettingsPoint(FVector2D Position,bool bClick);
    void SettingsRelease();
#if !UE_BUILD_SHIPPING
    void SettingsProbe(const FString& Path);
    void MenuProbe(const FString& Folder);
    void DisplayProbe(const FString& Path);
    void CrosshairProbe(const FString& Path);
#endif
    int32 BaseRow=0;
    int32 BaseProfile=0;
    int32 GarageCarIndex=1;
    int32 GarageFocus=1;
    bool bGarageMenu=false;
    void EnterGarage();
    void LeaveGarage();
    bool ChooseGarageCar(int32 Variant);
    TWeakObjectPtr<class AShadyportCar> GarageCar;
    FString Address=TEXT("127.0.0.1:7777");
    ShadyportCity::FBase Home;
    void BaseAction(FKey Key);
    void SetCursorMode(bool bEnable);
    bool Customizable() const;
    int32 MenuRow=0, Selected=INDEX_NONE, ClipIndex=-1;
    FString Status;
    double Radius=0, Lift=0, Yaw=0, Pitch=0, Zoom=1;
    UPROPERTY() TObjectPtr<class UShadyportGalleryUI> Panel;
    UPROPERTY() TObjectPtr<class ACameraActor> Lens;
    UPROPERTY() TArray<TObjectPtr<AActor>> Display;
    UPROPERTY() TObjectPtr<class UAudioComponent> MenuAmbience;
    UPROPERTY() TObjectPtr<class UTexture2D> MenuArt;
    UPROPERTY() TObjectPtr<class UTexture2D> NameArt;
    UPROPERTY() TObjectPtr<class AShadyportIntro> Intro;
    UPROPERTY() TObjectPtr<class UTexture2D> ClothingArt;
    UPROPERTY() TObjectPtr<class UTexture2D> Portraits;
    UPROPERTY() TObjectPtr<class UTexture2D> CategoryArt;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> MareSheet;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> BrumaPoints;
    void Catalog();
    AActor* Model(const FShadyportEntry& Item, FVector Base);
    void SwitchView(EGalleryView Next);
    void Action(FKey Key);
    void Inspect(int32 Id);
    void ClearStage();
    void Play();
    void UpdateCamera(float Dt);
#if !UE_BUILD_SHIPPING
    void Test();
    void WardrobeTest();
#endif
};

UCLASS()
class UShadyportGalleryUI : public UUserWidget
{
    GENERATED_BODY()
public:
    virtual TSharedRef<SWidget> RebuildWidget() override;
    virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull,
        FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& Style, bool Enabled) const override;
    virtual FReply NativeOnKeyChar(const FGeometry& Geometry, const FCharacterEvent& Event) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
private:
    FVector2D HoverPos=FVector2D(-1,-1);
    bool bSpinning=false;
    mutable ShadyportTambor::FClock ShotClock;
    int32 PaintWardrobe(const AShadyportGallery& P,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer) const;
    bool WardrobeClick(AShadyportGallery& P,FVector2D V);
    int32 PaintMenu(const AShadyportGallery& Player, const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer) const;
};
