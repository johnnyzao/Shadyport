#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "ShadyportCity.h"
#include "ShadyportGuildPage.h"
#include "ShadyportKeys.h"
#include "ShadyportSettings.h"
#include "ShadyportSettingsPanel.h"
#include "ShadyportStreet.h"
#include "ShadyportDrumMenu.h"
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
struct FShadyportClip { FString Name, Path; };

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
    friend struct FShadyportSCProbe;
    friend struct FShadyportAlphaNet;
    friend class UShadyportPlayTime;
    friend class UShadyportGuild;
    EGalleryView View=EGalleryView::Menu;
    TArray<FShadyportClip> Clips;
    // Wardrobe. See ShadyportGalleryStreet.cpp.
    bool bFitting=false;
    int32 StreetSection=0, StreetArea=INDEX_NONE;
    ShadyportStreet::FLook Street, StreetSaved;
    struct FStreetEdit { ShadyportStreet::FLook Look; int32 Pieces; };
    TArray<FStreetEdit> StreetHistory;
    int32 StreetPieces=0, StreetPiecesSaved=0;
    UPROPERTY(Transient) TObjectPtr<class USkeletalMeshComponent> StreetRig;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> StreetSheet;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> HushPortrait;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> RavenPortrait;
    void OpenWardrobe();
    void FrameStreet();
    bool RavenCloseUp() const;
    void SetPortraitLights(bool bEnable);
    TMap<TWeakObjectPtr<class UDirectionalLightComponent>,float> PortraitLights;
    UPROPERTY(Transient) TObjectPtr<class UPointLightComponent> StreetFill;
    void OpenStreetSection(int32 Section);
    void WearStreet(const ShadyportStreet::FLook& Next,int32 Pieces=INDEX_NONE);
    void ChooseStreet(int32 Field,int32 Choice);
    bool StreetKey(FKey Key);
    float MenuTime=0;
    // Cylinder, rounds and shots of the menu. Only the painting advances it.
    mutable ShadyportDrumMenu::FMenu Stage;
    FTimerHandle Leaving;
    void FireRow();
    void LeaveMenu(TFunction<void(AShadyportGallery&)> Go);
    bool bMenuBootDone=false;
    bool IsMenuLoading() const { return View==EGalleryView::Menu && !bBase && !bMenuBootDone; }
    bool bMenuIdleLimit=false;
    double MenuOpenedAt=0;
    void SetMenuIdleLimit(bool Enable);
    bool bBase=false;
    // Guild page: guild, squad and the squad's visit to the Bay. See ShadyportGuildPage.cpp.
    ShadyportGuildPage::FPage GuildPage;
    void OpenGuild();
    void GuildAction(FKey Key);
    void GuildType(const FString& Typed);
    void GuildTick(float Dt);
    void GuildGo();
    // World map: replaces "Play Bay" and "My base" in the menu.
    bool bMap=false;
    ShadyportWorldMap::FMap WorldMap;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> MapTerrain;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> MapFog;
    void OpenMap();
    void MapResult(ShadyportWorldMap::EResult Result);
    void EnterBase();
    // Settings of the main menu: general preferences and the key map.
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
    void BasementProbe(const FString& Folder);
    void DisplayProbe(const FString& Path);
    void CrosshairProbe(const FString& Path);
#endif
    int32 BaseRow=0;
    // City chosen on the world map. Empty means the Bay.
    FString CityMap;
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
    int32 MenuRow=0, ClipIndex=-1;
    FString Status;
    double Radius=0, Lift=0, Yaw=0, Pitch=0, Zoom=1;
    UPROPERTY() TObjectPtr<class UShadyportGalleryUI> Panel;
    UPROPERTY() TObjectPtr<class ACameraActor> Lens;
    UPROPERTY() TArray<TObjectPtr<AActor>> Display;
    UPROPERTY() TObjectPtr<class UAudioComponent> MenuAmbience;
    UPROPERTY() TObjectPtr<class UTexture2D> MenuArt;
    UPROPERTY() TObjectPtr<class UTexture2D> NameArt;
    UPROPERTY() TObjectPtr<class AShadyportIntro> Intro;
    // The basement with the player's character behind the menu.
    UPROPERTY() TObjectPtr<class AShadyportMenuScene> Basement;
    void UpdateBasement();
    // First-entry cinematic (UI/ShadyportBooking.cpp). It plays before the Drum menu opening and hands over to it.
    TSharedPtr<class FShadyportBooking> Booking;
    void StartOpening();
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> TideSheet;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> HazePoints;
    void Catalog();
    void SwitchView(EGalleryView Next);
    void Action(FKey Key);
    void ClearStage();
    void Play();
    void UpdateCamera(float Dt);
#if !UE_BUILD_SHIPPING
    void Test();
    void StreetProbe();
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
    mutable ShadyportDrumMenu::FClock ShotClock;
    int32 PaintStreet(const AShadyportGallery& P,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer) const;
    bool StreetClick(AShadyportGallery& P,FVector2D V);
    int32 PaintMenu(const AShadyportGallery& Player, const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer) const;
};
