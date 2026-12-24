#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "ShadyportCity.h"
#include "ShadyportGuildCabinet.h"
#include "ShadyportKeys.h"
#include "ShadyportSettings.h"
#include "ShadyportSettingsPanel.h"
#include "ShadyportSettingsWall.h"
#include "ShadyportStreet.h"
#include "ShadyportDrumMenu.h"
#include "ShadyportWardrobeSet.h"
#include "ShadyportPhone.h"
#include "ShadyportPoliceFile.h"
#include "ShadyportShelf.h"
#include "ShadyportStoreCase.h"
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
    friend struct FShadyportWardrobeShot;
    friend struct FShadyportAlphaNet;
    friend class UShadyportPlayTime;
    friend class UShadyportGuild;
    EGalleryView View=EGalleryView::Menu;
    TArray<FShadyportClip> Clips;
    // Wardrobe. See ShadyportGalleryStreet.cpp.
    bool bFitting=false;
    int32 StreetSection=0, StreetArea=INDEX_NONE;
    ShadyportStreet::FLook Street;
    struct FStreetEdit { ShadyportStreet::FLook Look; int32 Pieces; };
    TArray<FStreetEdit> StreetHistory;
    int32 StreetPieces=0;
    UPROPERTY(Transient) TObjectPtr<class USkeletalMeshComponent> StreetRig;
    // The corner of the basement with the photographs, while the Wardrobe is open.
    UPROPERTY(Transient) TObjectPtr<class AShadyportWardrobeSet> WardrobeSet;
    int32 StreetHover=INDEX_NONE;   // photograph under the cursor
    uint32 StreetChosen=0;          // one bit for each photograph with the gold ring
    // Both characters stand side by side until one is chosen. The other is hidden while the page of the chosen one is open.
    UPROPERTY(Transient) TObjectPtr<class USkeletalMeshComponent> StreetOther;
    ShadyportStreet::FLook StreetOtherLook;
    bool bStreetPair=false;
    int32 StreetFocus=0;            // 0 is Hush on the right, 1 is Raven on the left
    float StreetCut=-1;             // age of the set when the picture last went to black
    void OpenWardrobe();
    void PairStreet();
    void EnterStreet(int32 Card);
    void FocusStreet(int32 Card);
    double StreetSide() const;
    void FrameStreet();
    void AimStreet(float Seconds=.76f);
    bool RavenCloseUp() const;
    AShadyportWardrobeSet::FShot StreetShot;   // the picture the wall hangs for
    void HangStreet();
    void OpenStreetSection(int32 Section);
    void WearStreet(const ShadyportStreet::FLook& Next,int32 Pieces=INDEX_NONE);
    void ChooseStreet(int32 Field,int32 Choice);
    bool StreetKey(FKey Key);
    float MenuTime=0;
    // Clock of the menu page. Only the painting advances it.
    mutable ShadyportDrumMenu::FMenu Stage;
    FTimerHandle Leaving;
    void LeaveMenu(TFunction<void(AShadyportGallery&)> Go);
    bool bMenuBootDone=false;
    bool IsMenuLoading() const { return View==EGalleryView::Menu && !bBase && !bMenuBootDone; }
    bool bMenuIdleLimit=false;
    double MenuOpenedAt=0;
    void SetMenuIdleLimit(bool Enable);
    bool bBase=false;
    // Guild page: guild, squad and the squad's visit to the Bay. See ShadyportGuildPage.cpp. It is a key cabinet on the wall.
    ShadyportGuildPage::FPage GuildPage;
    ShadyportGuildCabinet::FCabinet Cabinet;
    void OpenGuild();
    void GuildAction(FKey Key);
    void GuildType(const FString& Typed);
    void GuildTick(float Dt);
    // Pointer over the cabinet. The left button does what Enter does and the right one what Delete does.
    void GuildPoint(FVector2D At,FKey Button);
    void GuildFollow(float Dt);
    void GuildGo();
    // World map: replaces "Play Bay" and "My base" in the menu.
    bool bMap=false;
    ShadyportWorldMap::FMap WorldMap;
    void OpenMap(bool bAtOnce=false);
    void MapResult(ShadyportWorldMap::EResult Result);
    // Ksum's calls and his page.
    ShadyportPhone::FPhone Phone;
    void OpenPhone();
    void PhoneTick(float Dt);
    // POLICE FILE: a folder on its bench. See UI/ShadyportPoliceFile.h.
    ShadyportPoliceFile::FDossier Dossier;
    void OpenFile();
    void FileTick(float Dt);
    // SHELF: rare objects, and what stays when the police file burns. See UI/ShadyportShelf.h.
    ShadyportShelf::FShelf Shelf;
    void OpenShelf(bool bKeep=false);
    void ShelfTick(float Dt);
    // STORE: a hard case on its bench. See UI/ShadyportStorePage.cpp.
    ShadyportStoreCase::FCase Store;
    void OpenStore(int32 Finish=INDEX_NONE,bool bAtOnce=false);
    void StoreTick(float Dt);
    // How much of the bar is in place, and whether the camera is far from the menu.
    float BarRows() const { return FMath::Min(FMath::Min3(WorldMap.Rows,Phone.Rows,Cabinet.Rows),FMath::Min3(Store.Rows,SettingsWall.Rows,FMath::Min(Dossier.Rows,Shelf.Rows))); }
    bool Away() const { return FMath::Max(FMath::Max3(WorldMap.Fly,Phone.View.Fly,Cabinet.View.Fly),FMath::Max3(Store.View.Fly,SettingsWall.View.Fly,FMath::Max(Dossier.View.Fly,Shelf.View.Fly)))>=ShadyportWorldMap::NearMenu; }
    void EnterBase();
    // SETTINGS: an electrical panel on the wall. See UI/ShadyportSettingsWall.h. Without the basement it is drawn flat, as in the match.
    bool bSettings=false;
    ShadyportSettingsWall::FWall SettingsWall;
    ShadyportSettingsWall::FScreen Flat;
    bool FlatSettings() const;
    void SettingsTick(float Dt);
    void CloseSettings();
    ShadyportSettingsPanel::FPanel SettingsPanel;
    ShadyportSettings::FValues Prefs;
    bool SettingsStep(int32 StepRow,int32 Direction);
    void OpenSettings();
    void SettingsAction(FKey Key);
    void SettingsPoint(FVector2D Position,bool bClick);
    // The same in units of the panel.
    void SettingsTouch(FVector2D Unit,bool bClick);
    void SettingsRelease();
#if !UE_BUILD_SHIPPING
    void SettingsProbe(const FString& Path);
    // Opens Settings with the camera already at the panel.
    void ProbeSettings() { OpenSettings(); SettingsWall.View.At=.99f; }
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
    // One background for the whole basement, and the building heard above it now and then.
    enum class EPlaceSound : uint8 { None, Basement, Base };
    EPlaceSound PlaceSound=EPlaceSound::None;
    bool bPlaceNear=true;
    float NextAbove=9;
    int32 LastAbove=INDEX_NONE;
    void MenuSound(float Dt);
    TSharedPtr<class FShadyportMenuMusic> Music;
    int32 MenuRow=0, ClipIndex=-1;
    FString Status;
    double Yaw=0, Zoom=1;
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
    virtual FReply NativeOnKeyUp(const FGeometry& Geometry, const FKeyEvent& Event) override;
    virtual void NativeOnFocusLost(const FFocusEvent& Event) override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseWheel(const FGeometry& Geometry, const FPointerEvent& Event) override;
private:
    friend struct FShadyportWardrobeShot;
    FVector2D HoverPos=FVector2D(-1,-1);
    bool bSpinning=false;
    int32 PaintStreet(const AShadyportGallery& P,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer) const;
    bool StreetClick(AShadyportGallery& P,FVector2D V);
    void StreetPoint(AShadyportGallery& P);
    int32 PaintMenu(const AShadyportGallery& Player, const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer) const;
};
