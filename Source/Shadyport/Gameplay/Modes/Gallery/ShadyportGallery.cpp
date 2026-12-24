#include "ShadyportGallery.h"
#include "ShadyportTrust.h"
#include "ShadyportFitting.h"
#include "ShadyportCar.h"
#include "UnrealClient.h"
#include "TimerManager.h"
#include "ShadyportMenu.h"
#include "ShadyportPremiumStore.h"
#include "../../../Commerce/ShadyportSCOutfits.h"
#include "ShadyportIntro.h"
#include "ShadyportMenuMusic.h"
#include "ShadyportMenuScene.h"
#include "ShadyportWardrobeSet.h"
#include "ShadyportBooking.h"
#include "ShadyportConnection.h"
#include "Engine/GameInstance.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "ShadyportSfx.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/IConsoleManager.h"
#include "InputKeyEventArgs.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

AShadyportGalleryMode::AShadyportGalleryMode()
{
    PlayerControllerClass=AShadyportGallery::StaticClass();
    DefaultPawnClass=nullptr;
    HUDClass=nullptr;
}

void AShadyportGallery::BeginPlay()
{
    Super::BeginPlay();
    // Disconnected headless clients also travel here. Skip the gallery's
    // render resources in a cooked game running with NullRHI.
    if (!IsLocalController() || !FApp::CanEverRender()) return;
    bAutoManageActiveCameraTarget=false;
    Lens=GetWorld()->SpawnActor<ACameraActor>();
    Lens->GetCameraComponent()->bConstrainAspectRatio=false;
    SetViewTarget(Lens);
    Catalog();
    ShadyportDrumMenu::Warm();
    ShadyportSfx::WarmMenu(GetWorld());
    NameArt=LoadObject<UTexture2D>(nullptr, TEXT("/Game/Shadyport/Art/Menu/Entry/T_EntryName.T_EntryName"), nullptr, LOAD_NoWarn);
    Panel=CreateWidget<UShadyportGalleryUI>(this,UShadyportGalleryUI::StaticClass());
    Panel->SetIsFocusable(true);
    Panel->AddToViewport();
    SwitchView(EGalleryView::Menu);
    auto* Link=GetGameInstance()->GetSubsystem<UShadyportConnection>();
    Address=Link->LastAddress;
    BaseProfile=Link->LastProfile;
    if (GetWorld()->URL.HasOption(TEXT("WorldMap"))) OpenMap(true);
    else if (GetWorld()->URL.HasOption(TEXT("Alpha")) || (Link->bAlpha && !Link->Notice.IsEmpty())) { MenuRow=ShadyportMenu::Map; Link->bAlpha=false; }
    else if (GetWorld()->URL.HasOption(TEXT("Base")) || !Link->Notice.IsEmpty())
    {
        FString Probe;
        int32 GarageProbe=0;
        if (!Link->Notice.IsEmpty() || FParse::Value(FCommandLine::Get(),TEXT("ShadyportBayProbe="),Probe) ||
            FParse::Value(FCommandLine::Get(),TEXT("ShadyportGarageTest="),GarageProbe)) EnterBase();
        else MapResult(ShadyportWorldMap::EResult::EnterHome);
    }
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("BayMenuTest")))
    {
        FTimerHandle PlayBay;
        GetWorldTimerManager().SetTimer(PlayBay,FTimerDelegate::CreateWeakLambda(this,[this](){
            MenuRow=ShadyportMenu::Map;
            UE_LOG(LogTemp,Display,TEXT("BAY_MENU row=%d"),MenuRow);
            Action(EKeys::Enter);
            if (bMap)
            {
                Action(EKeys::Two);
                // The first one skips the camera move.
                Action(EKeys::Enter);
                Action(EKeys::Enter);
            }
        }),4.f,false);
    }
    int32 GarageTest=0;
    if (bBase && FParse::Value(FCommandLine::Get(),TEXT("ShadyportGarageTest="),GarageTest))
    {
        FTimerHandle GarageTimer;
        GetWorldTimerManager().SetTimer(GarageTimer,FTimerDelegate::CreateWeakLambda(this,[this,GarageTest]()
        {
            const FKey Down=EKeys::Down, Enter=EKeys::Enter;
            const auto Check=[this](int32 Variant)
            {
                return GarageCar.IsValid() && GarageCarIndex==Variant && GarageCar->FleetIndex()==Variant &&
                    FString(GarageCar->FleetName())==AShadyportCar::FleetName(Variant);
            };
            constexpr int32 First=AShadyportCar::FirstGarageCar, Start=AShadyportCar::DefaultCar;
            bool OK=Check(Start) && !GarageCar->SelectFleetCar(0) && Check(Start) && !*AShadyportCar::FleetName(0);
            BaseRow=8;
            Action(Enter);
            OK=OK && bGarageMenu;
            Action(Down);
            Action(EKeys::Escape);
            OK=OK && Check(Start) && !bGarageMenu;
            Action(Enter);
            for (int32 Step=Start;Step>First;--Step) Action(EKeys::Up);
            Action(Enter);
            OK=OK && Check(First) && !bGarageMenu;
            for (int32 Variant:AShadyportCar::GarageCars)
            {
                if (!OK || Variant==First) continue;
                Action(Enter);
                Action(Down);
                Action(Enter);
                OK=!bGarageMenu && Check(Variant);
            }
            if (GarageTest!=GarageCarIndex)
            {
                Action(Enter);
                for (int32 Step=GarageCarIndex;Step>GarageTest;--Step) if (AShadyportCar::IsGarageCar(Step)) Action(EKeys::Up);
                Action(Enter);
                OK=OK && Check(GarageTest);
            }
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_GARAGE_TEST menu=%d selected=%d"),int32(OK),GarageTest);
            if (!OK) { FPlatformMisc::RequestExit(false); return; }
            FString Shot;
            if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportGarageShot="),Shot))
            {
                BaseRow=8;
                Action(Enter);
                FTimerHandle Photo, Leave;
                GetWorldTimerManager().SetTimer(Photo,FTimerDelegate::CreateLambda([Shot]{ FScreenshotRequest::RequestScreenshot(Shot,true,false); }),4.f,false);
                GetWorldTimerManager().SetTimer(Leave,FTimerDelegate::CreateLambda([]{ FPlatformMisc::RequestExit(false); }),6.f,false);
                return;
            }
            BaseRow=3;
            Action(Enter);
        }),1.2f,false);
    }
#endif
    if (bBase && Status.IsEmpty() && !Link->LastSale.IsEmpty())
        Status=MoveTemp(Link->LastSale);
#if !UE_BUILD_SHIPPING
    FString BayProbe;
    if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportBlockTest")) &&
        FParse::Value(FCommandLine::Get(),TEXT("ShadyportBayProbe="),BayProbe) && !BayProbe.IsEmpty())
    {
        if (Link->LastProbeCommand.IsEmpty())
        {
            FTimerHandle SelectBlock;
            Link->LastProbeCommand=TEXT("starting");
            GetWorldTimerManager().SetTimer(SelectBlock,FTimerDelegate::CreateWeakLambda(this,[this,BayProbe](){
                MenuRow=0;
                Action(EKeys::Enter);
                Action(EKeys::Four);
                // The camera goes to the bench first.
                FTimerHandle Picture,EnterBlock;
                GetWorldTimerManager().SetTimer(Picture,FTimerDelegate::CreateWeakLambda(this,[BayProbe](){
                    FScreenshotRequest::RequestScreenshot(BayProbe+TEXT(".menu.png"),true,false);
                }),2.6f,false);
                GetWorldTimerManager().SetTimer(EnterBlock,FTimerDelegate::CreateWeakLambda(this,[this](){
                    // On a busy machine the camera is still moving: the first one skips the move.
                    if (!WorldMap.There()) Action(EKeys::Enter);
                    Action(EKeys::Enter);
                }),3.f,false);
            }),1.2f,false);
        }
        else UE_LOG(LogTemp,Display,TEXT("SHADYPORT_BLOCK menu_return=1"));
    }
    if (bBase && FParse::Value(FCommandLine::Get(),TEXT("ShadyportBayProbe="),BayProbe) && !BayProbe.IsEmpty())
    {
        FTimerHandle Capture;
        int32 ProbePort=0;
        if (Link->LastProbeCommand.IsEmpty() && FParse::Value(FCommandLine::Get(),TEXT("ShadyportBayFirst="),ProbePort)
            && ProbePort>0 && ProbePort<65536)
        {
            Link->LastProbeCommand=TEXT("starting");
            GetWorldTimerManager().SetTimer(Capture,FTimerDelegate::CreateWeakLambda(this,[this,ProbePort](){
                Address=FString::Printf(TEXT("127.0.0.1:%d"),ProbePort);
                int32 FleetTestCar=0;
                if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportBayGarage="),FleetTestCar))
                    ChooseGarageCar(FleetTestCar);
                FParse::Value(FCommandLine::Get(),TEXT("ShadyportBayCoat="),GetGameInstance()->GetSubsystem<UShadyportConnection>()->LastGarageCoat);
                Action(EKeys::Enter);
                Action(EKeys::Down);
                Action(EKeys::Down);
                Action(EKeys::Enter);
            }),1.2f,false);
        }
        else GetWorldTimerManager().SetTimer(Capture,FTimerDelegate::CreateWeakLambda(this,[BayProbe](){
            FScreenshotRequest::RequestScreenshot(BayProbe+TEXT(".home.png"),true,false);
        }),1.2f,false);
    }
#endif
#if !UE_BUILD_SHIPPING
    FString SettingsShots;
    if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportSettingsProbe="),SettingsShots) && !SettingsShots.IsEmpty())
        SettingsProbe(SettingsShots);
    if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportMenuProbe="),SettingsShots) && !SettingsShots.IsEmpty())
        MenuProbe(SettingsShots);
    if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportBasementProbe="),SettingsShots) && !SettingsShots.IsEmpty())
        BasementProbe(SettingsShots);
    if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportDisplayProbe="),SettingsShots) && !SettingsShots.IsEmpty())
        DisplayProbe(SettingsShots);
    if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportCrosshairProbe="),SettingsShots) && !SettingsShots.IsEmpty())
        CrosshairProbe(SettingsShots);
    // The garage with the Lambo in one of the colours, reached with the same keys as the player.
    int32 GarageCoat=0;
    if (FParse::Value(FCommandLine::Get(),TEXT("GarageCoatProbe="),GarageCoat))
    {
        FTimerHandle Enter,Shot;
        GetWorldTimerManager().SetTimer(Enter,FTimerDelegate::CreateWeakLambda(this,[this,GarageCoat]()
        {
            EnterBase();
            ChooseGarageCar(AShadyportCar::LamboVariant);
            BaseRow=8;
            BaseAction(EKeys::Enter);
            for (int32 I=0;I<GarageCoat;++I) BaseAction(EKeys::Right);
            UE_LOG(LogTemp,Display,TEXT("GARAGE_COAT %d on the car %d"),GarageCoat,GarageCar.IsValid() ? GarageCar->CoatIndex() : -1);
        }),3.f,false);
        GetWorldTimerManager().SetTimer(Shot,FTimerDelegate::CreateWeakLambda(this,[]()
        {
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectDir()/TEXT("output/lt-garage/garage.png"),true,false);
        }),20.f,false);
    }
#endif
    if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportWardrobe")))
    {
        MenuRow=ShadyportMenu::Outfit;
        Action(EKeys::Enter);
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_WARDROBE ready=%d"),int32(View==EGalleryView::Inspect && bFitting));
    }
#if !UE_BUILD_SHIPPING
    if (View==EGalleryView::Inspect)
    {
        FString Capture;
        if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportInspectCapture="),Capture) && !Capture.IsEmpty())
        {
            FTimerHandle Timer;
            GetWorldTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(this,[Capture]()
            {
                FScreenshotRequest::RequestScreenshot(Capture,true,false);
            }),8.f,false);
        }
    }
#endif
    auto& Looks=ShadyportSC::Outfits();
    Looks.Restore(Looks.CurrentProfession());
#if !UE_BUILD_SHIPPING
    extern void RunShadyportSCProbe(APlayerController&);
    RunShadyportSCProbe(*this);
#endif
    if (GetWorld()->URL.HasOption(TEXT("SCBack")))
    {
        MenuRow=ShadyportMenu::Premium;
        const int32 Id=FCString::Atoi(GetWorld()->URL.GetOption(TEXT("SCBack="),TEXT("0")));
        OpenStore(FMath::Clamp(Id,0,5),true);
    }
    UpdateCamera(0);
}

void AShadyportGallery::SetMenuIdleLimit(bool Enable)
{
    if (Enable==bMenuIdleLimit) return;
    static IConsoleVariable* const Limit=IConsoleManager::Get().FindConsoleVariable(TEXT("t.MaxFPS"));
    static const FName Tag(TEXT("Shadyport.IdleMenu"));
    if (!Limit) return;
    if (Enable)
    {
        // Keep explicit player, project, console and benchmark limits intact.
        if (Limit->GetFloat()!=0.f || (Limit->GetFlags() & ECVF_SetByMask)>ECVF_SetByGameSetting) return;
        Limit->Set(60.f,ECVF_SetByPluginLowPriority,Tag);
    }
    else Limit->Unset(ECVF_SetByPluginLowPriority,Tag);
    bMenuIdleLimit=Enable;
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MENU idle=%d limit=%.1f"),int32(Enable),Limit->GetFloat());
}

void AShadyportGallery::EndPlay(const EEndPlayReason::Type Reason)
{
    SetMenuIdleLimit(false);
    if (MenuAmbience) { MenuAmbience->Stop(); MenuAmbience=nullptr; }
    if (Music) Music->Stop();
    ShadyportSfx::SetBasement(false);
    if (UGameViewportClient* Screen=GetWorld()->GetGameViewport()) Screen->bDisableWorldRendering=false;
    Super::EndPlay(Reason);
}

void AShadyportGallery::SwitchView(EGalleryView Next)
{
    SetMenuIdleLimit(false);
    View=Next;
    if (View==EGalleryView::Menu)
    {
        MenuOpenedAt=FSlateApplication::Get().GetCurrentTime();
        MenuRow=ShadyportMenu::Map;
        const bool bAutoSkip=bMenuBootDone || GetWorld()->URL.HasOption(TEXT("WorldMap")) || GetWorld()->URL.HasOption(TEXT("SCBack")) || bBase ||
            FParse::Param(FCommandLine::Get(),TEXT("ShadyportBlockTest")) ||
            FParse::Param(FCommandLine::Get(),TEXT("GalleryTest")) ||
            FParse::Param(FCommandLine::Get(),TEXT("BayMenuTest")) ||
            FParse::Param(FCommandLine::Get(),TEXT("TideProbe")) ||
            FParse::Param(FCommandLine::Get(),TEXT("ShadyportWardrobe")) ||
            FCString::Strifind(FCommandLine::Get(),TEXT("-ShadyportSettingsProbe=")) ||
            FCString::Strifind(FCommandLine::Get(),TEXT("-ShadyportMenuProbe=")) ||
            FCString::Strifind(FCommandLine::Get(),TEXT("-ShadyportBasementProbe=")) ||
            FCString::Strifind(FCommandLine::Get(),TEXT("-ShadyportCrosshairProbe="));
        bMenuBootDone=bAutoSkip;
        // A profile's first entry passes through the custody room before the opening.
        if (!bMenuBootDone && !Intro && !Booking && FShadyportBooking::Wanted()) Booking=MakeShared<FShadyportBooking>(this);
        if (!Booking) StartOpening();
        if (!bBase)
        {
            // Another scene on every entry, with the look the player has now.
            if (!Basement) Basement=GetWorld()->SpawnActor<AShadyportMenuScene>();
            if (!bMap) WorldMap=ShadyportWorldMap::FMap();
            Phone=ShadyportPhone::FPhone();
            Dossier=ShadyportPoliceFile::FDossier();
            Shelf=ShadyportShelf::FShelf();
            Cabinet=ShadyportGuildCabinet::FCabinet();
            if (!Store.bOpen) Store=ShadyportStoreCase::FCase();
            SettingsWall=ShadyportSettingsWall::FWall();
            GuildPage=ShadyportGuildPage::FPage();
            ShadyportTrust::Reload();
            // The opening shows the character loading and brings the player in. Without it that happens here.
            if (Intro && !bMenuBootDone) Intro->Await(Basement,false);
            else Basement->Enter();
        }
    }
    UpdateBasement();
    SetCursorMode(View==EGalleryView::Menu || bFitting);
}

// On screen behind the menu, Settings, Guild and the map, which lies on its bench. The other places have their own light.
void AShadyportGallery::UpdateBasement()
{
    if (!Basement) return;
    const bool bOpened=!IsMenuLoading() || (Intro && Intro->Reveal()>=Intro->SceneAt());
    Basement->Map=WorldMap;
    Basement->Phone=Phone.View;
    Basement->Paper(Phone.Paper());
    Basement->Guild=Cabinet.View;
    Basement->GuildPaper(Cabinet.Paper());
    Basement->Store=Store.View;
    Basement->StorePaper(Store.Paper());
    Basement->Settings=SettingsWall.View;
    Basement->SettingsPaper(SettingsWall.Paper());
    Basement->Dossier=Dossier.View;
    Basement->FilePapers(Dossier);
    Basement->Shelf=Shelf.View;
    Basement->ShelfPapers(Shelf.Paper(),Shelf.Fresh);
    Basement->Show(View==EGalleryView::Menu && !bBase && !Booking && bOpened);
    if (Intro && Basement->Shown()) Intro->Behind(Basement->View());
}

void AShadyportGallery::StartOpening()
{
    if (View!=EGalleryView::Menu) return;
    if (!bMenuBootDone && !Intro)
    {
        Intro=GetWorld()->SpawnActor<AShadyportIntro>(FVector(-40000,0,12000),FRotator::ZeroRotator);
        Intro->Frame(Lens->GetCameraComponent(),FVector2D(1280,720));
        Intro->Beat=[this]{ return Music ? Music->ToSixteenth() : -1.f; };
        // After the custody room the character is already dressed.
        if (Basement) Intro->Await(Basement,true);
    }
    if (!MenuAmbience && ShadyportSfx::CanPlay(GetWorld())) ShadyportSfx::ApplyStoredMaster(GetWorld());
}

// Every page of the menu is the same basement, so its background never changes: it only steps back inside a page.
// My Base is outside and silent.
void AShadyportGallery::MenuSound(float Dt)
{
    if (!ShadyportSfx::CanPlay(GetWorld())) return;
    const EPlaceSound Place=Booking || (View!=EGalleryView::Menu && !bFitting) ? EPlaceSound::None : bBase ? EPlaceSound::Base : EPlaceSound::Basement;
    const bool bNear=!bFitting && !bSettings && !bMap && !Phone.bOpen && !Dossier.bOpen && !Shelf.bOpen && !GuildPage.bOpen && !Store.bOpen && !ShadyportPremiumStore::IsOpen();
    ShadyportSfx::SetBasement(Place==EPlaceSound::Basement);
    if (!Music) Music=MakeShared<FShadyportMenuMusic>();
    if (Place!=EPlaceSound::Basement) Music->Stop();
    else if (Music->Playing()) { if (Music->Opening() && (!Intro || Intro->Seated())) Music->Arrive(); }
    else if (Intro && !Intro->Seated()) Music->Open(this);
    else Music->Theme(this);
    Music->Tick(this,Dt,bNear);
    if (Place!=PlaceSound)
    {
        PlaceSound=Place;
        if (MenuAmbience) MenuAmbience->FadeOut(.6f,0.f);
        MenuAmbience=nullptr;
        if (auto* Wave=Place==EPlaceSound::Basement ? ShadyportSfx::Load(TEXT("Cave_Room")) : nullptr)
        {
            MenuAmbience=UGameplayStatics::CreateSound2D(this,Wave,1.68f);
            if (MenuAmbience) MenuAmbience->FadeIn(1.6f,bNear ? 1.f : .8f);
        }
    }
    else if (bNear!=bPlaceNear && MenuAmbience && Place==EPlaceSound::Basement) MenuAmbience->AdjustVolume(1.3f,bNear ? 1.f : .8f);
    bPlaceNear=bNear;
    if (Place!=EPlaceSound::Basement || (NextAbove-=Dt)>0) return;
    // These follow the Environment volume, whose default is a sixth of the Interface one.
    struct FAbove { const TCHAR* Name; float Gain; };
    static constexpr FAbove Building[]={{TEXT("Cave_Steps"),1.32f},{TEXT("Cave_Door"),1.14f},{TEXT("Cave_Street"),1.62f}};
    constexpr int32 Many=UE_ARRAY_COUNT(Building);
    LastAbove=LastAbove==INDEX_NONE ? FMath::RandHelper(Many) : (LastAbove+FMath::RandRange(1,Many-1))%Many;
    NextAbove=FMath::FRandRange(22.f,48.f);
    if (auto* Wave=ShadyportSfx::Load(Building[LastAbove].Name)) UGameplayStatics::PlaySound2D(this,Wave,Building[LastAbove].Gain*FMath::FRandRange(.75f,1.f));
}

void AShadyportGallery::OpenPhone()
{
    ShadyportPhone::Open(Phone);
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_PHONE open trust=%d taken=%d"),ShadyportTrust::Ksum().Trust,ShadyportTrust::Ksum().Taken);
}

void AShadyportGallery::PhoneTick(float Dt)
{
    if (bBase || View!=EGalleryView::Menu || Booking || IsMenuLoading()) return;
    const bool bNear=!bSettings && !bMap && !GuildPage.bOpen && !Store.bOpen && !ShadyportPremiumStore::IsOpen() && !Away();
    Phone.ToBar=Music ? Music->ToBar() : -1.f;
    ShadyportPhone::Tick(Phone,bNear,Dt);
    for (const auto& Cue : Phone.Cues) ShadyportSfx::PlayMenu(this,Cue.Name,Cue.Gain);
    Phone.Cues.Reset();
}

void AShadyportGallery::OpenFile()
{
    ShadyportPoliceFile::Open(Dossier);
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FILE open proven=%d fame=%d"),Dossier.File.ProvenCount(),Dossier.File.Fame);
}

void AShadyportGallery::FileTick(float Dt)
{
    if (bBase || View!=EGalleryView::Menu || Booking || IsMenuLoading()) return;
    ShadyportPoliceFile::Tick(Dossier,Dt);
    for (const auto& Cue : Dossier.Cues) ShadyportSfx::PlayMenu(this,Cue.Name,Cue.Gain);
    Dossier.Cues.Reset();
    if (Dossier.bBurn) { Dossier.bBurn=false; OpenShelf(true); }
}

void AShadyportGallery::OpenShelf(bool bKeep)
{
    ShadyportShelf::Open(Shelf,bKeep);
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_SHELF open has=%d new=%d burning=%d"),FMath::CountBits(Shelf.View.On),FMath::CountBits(Shelf.Fresh),int32(bKeep));
}

void AShadyportGallery::ShelfTick(float Dt)
{
    if (bBase || View!=EGalleryView::Menu || Booking || IsMenuLoading()) return;
    ShadyportShelf::Tick(Shelf,Dt);
    for (const auto& Cue : Shelf.Cues) ShadyportSfx::PlayMenu(this,Cue.Name,Cue.Gain);
    Shelf.Cues.Reset();
    if (Shelf.bMoved) ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Move);
    Shelf.bMoved=false;
}

void AShadyportGallery::SetCursorMode(bool bEnable)
{
    bShowMouseCursor=bEnable;
    if (!Panel) return;
    Panel->SetVisibility(bShowMouseCursor ? ESlateVisibility::Visible : ESlateVisibility::HitTestInvisible);
    if (bShowMouseCursor)
        SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Panel->TakeWidget()).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
    else SetInputMode(FInputModeGameOnly().SetConsumeCaptureMouseDown(false));
    FlushPressedKeys();
}

bool AShadyportGallery::InputKey(const FInputKeyEventArgs& Args)
{
    if (ShadyportPremiumStore::IsOpen()) return true;
    const bool Handled=Super::InputKey(Args);
    if (Panel && !bShowMouseCursor && Args.Event==IE_Pressed) Action(Args.Key);
    return Handled;
}

// The choice is heard before the level changes or the game closes.
void AShadyportGallery::LeaveMenu(TFunction<void(AShadyportGallery&)> Go)
{
    GetWorldTimerManager().SetTimer(Leaving,FTimerDelegate::CreateWeakLambda(this,[this,Go]{ Go(*this); }),.34f,false);
}

void AShadyportGallery::Action(FKey K)
{
    if (ShadyportPremiumStore::IsOpen()) return;
    if (GetWorldTimerManager().IsTimerActive(Leaving)) return;
    if (IsMenuLoading())
    {
        if (Intro) Intro->Skip();
        return;
    }
    if (bSettings && View==EGalleryView::Menu) { SettingsAction(K); return; }
    if (Store.bOpen && View==EGalleryView::Menu) { ShadyportStoreCase::Key(Store,K,false); return; }
    if (bFitting)
    {
        if (!StreetKey(K) && K==EKeys::SpaceBar) Play();
        return;
    }
    if (View==EGalleryView::Menu)
    {
        if (GuildPage.bOpen) { GuildAction(K); return; }
        if (bBase)
        {
            const int32 Row=BaseRow,Car=GarageFocus;
            const bool bGarage=bGarageMenu;
            const auto& Coat=GetGameInstance()->GetSubsystem<UShadyportConnection>()->LastGarageCoat;
            const int32 Shown=Coat;
            BaseAction(K);
            if (BaseRow!=Row || GarageFocus!=Car || Coat!=Shown) ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Move);
            else if (bGarage!=bGarageMenu || !bBase) ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Back);
            return;
        }
        if (bMap) { MapResult(ShadyportWorldMap::Key(WorldMap,K)); return; }
        if (Phone.bOpen) { ShadyportPhone::Key(Phone,K); return; }
        if (Dossier.bOpen) { ShadyportPoliceFile::Key(Dossier,K); return; }
        if (Shelf.bOpen) { ShadyportShelf::Key(Shelf,K); return; }
        // The camera is still coming back: only Enter counts, and turns it round.
        if (Away())
        {
            if (K==EKeys::Enter && SettingsWall.View.Fly>0) OpenSettings();
            else if (K==EKeys::Enter && Store.View.Fly>0) OpenStore();
            else if (K==EKeys::Enter && Cabinet.View.Fly>0) OpenGuild();
            else if (K==EKeys::Enter && Phone.View.Fly>0) OpenPhone();
            else if (K==EKeys::Enter && Dossier.View.Fly>0) OpenFile();
            else if (K==EKeys::Enter && Shelf.View.Fly>0) OpenShelf();
            else if (K==EKeys::Enter) OpenMap();
            return;
        }
        // The bar is a line: left and right. Up and down still work.
        const bool bNext=K==EKeys::Right || K==EKeys::Down;
        if (bNext || K==EKeys::Left || K==EKeys::Up)
        {
            MenuRow=(MenuRow+ShadyportMenu::Count+(bNext ? 1 : -1))%ShadyportMenu::Count;
            ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Move);
        }
        if (K==EKeys::Enter)
        {
            ShadyportSfx::Menu(this,MenuRow==ShadyportMenu::Map ? ShadyportSfx::EMenu::Fire : ShadyportSfx::EMenu::Latch,true);
            if (MenuRow==ShadyportMenu::Outfit) OpenWardrobe();
            else if (MenuRow==ShadyportMenu::Premium) OpenStore();
            else if (MenuRow==ShadyportMenu::Settings) OpenSettings();
            else if (MenuRow==ShadyportMenu::Guild) OpenGuild();
            else if (MenuRow==ShadyportMenu::Map) OpenMap();
            else if (MenuRow==ShadyportMenu::Phone) OpenPhone();
            else if (MenuRow==ShadyportMenu::File) OpenFile();
            else if (MenuRow==ShadyportMenu::Shelf) OpenShelf();
            else LeaveMenu([](AShadyportGallery& G) { UKismetSystemLibrary::QuitGame(&G,&G,EQuitPreference::Quit,false); });
        }
    }
}

void AShadyportGallery::UpdateCamera(float Dt)
{
    auto* Cam=Lens->GetCameraComponent();
    if (Booking)
    {
        Booking->Tick(Dt);
        if (Booking->Finished())
        {
            Booking.Reset();
            StartOpening();
#if !UE_BUILD_SHIPPING
            // The probe also shows the hand-over to the coin of the menu opening, then closes the game.
            FString Folder;
            if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportBookingProbe="),Folder))
            {
                FTimerHandle Shot,Quit;
                GetWorldTimerManager().SetTimer(Shot,FTimerDelegate::CreateLambda([Folder]{ FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder,TEXT("drum.png")),true,false); }),1.5f,false);
                GetWorldTimerManager().SetTimer(Quit,FTimerDelegate::CreateLambda([]{ FPlatformMisc::RequestExit(false); }),3.f,false);
            }
#endif
        }
        return;
    }
    if (Intro && IsMenuLoading())
    {
        int32 W=0,H=0;
        GetViewportSize(W,H);
        Intro->Advance(Dt);
        Intro->Frame(Cam,FVector2D(W,H));
        MenuTime+=Dt;
        bMenuBootDone=Intro->Reveal()>=Intro->EndAt();
#if !UE_BUILD_SHIPPING
        // -ShadyportIntroProbe=<folder> saves ten frames of the opening each second and the finished menu.
        FString Folder;
        if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportIntroProbe="),Folder))
        {
            static int32 Shot=0;
            if (!bMenuBootDone && FParse::Param(FCommandLine::Get(),TEXT("ShadyportIntroSkip")) && Intro->Elapsed()>.5f) Action(EKeys::Enter);
            if (bMenuBootDone || Intro->Elapsed()>=Shot*.1f)
                FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder,FString::Printf(TEXT("%03d.png"),Shot++)),true,false);
            if (bMenuBootDone)
            {
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_INTRO done time=%.2f loaded=%.2f"),Intro->Elapsed(),Intro->Progress());
                FTimerHandle Quit;
                GetWorldTimerManager().SetTimer(Quit,FTimerDelegate::CreateLambda([]{ FPlatformMisc::RequestExit(false); }),1.5f,false);
            }
        }
#endif
        return;
    }
    if (Intro)
    {
        Cam->bOverrideAspectRatioAxisConstraint=false;
        Intro->Destroy();
        Intro=nullptr;
    }
    if (View==EGalleryView::Menu)
    {
        if (FPlatformProperties::RequiresCookedData() && !FApp::IsBenchmarking())
        {
            const auto& Slate=FSlateApplication::Get();
            const double LastActivity=FMath::Max(MenuOpenedAt,Slate.GetLastUserInteractionTime());
            SetMenuIdleLimit(Slate.GetCurrentTime()-LastActivity>=12.);
        }
        MenuTime+=Dt;
        bMenuBootDone=true;
        const double Orbit=FMath::Sin(MenuTime*.19);
        const FVector Eye(-525+34*Orbit,-124-59*Orbit,161+11*Orbit);
        const FVector Centre(0,-430,93);
        auto Aim=(Centre-Eye).Rotation();
        Aim.Yaw-=13;
        if (bBase && GarageCar.IsValid())
        {
            const FVector CarAt=GarageCar->GetActorLocation();
            const double Frame=GarageCar->IsMotorcycle() ? .64 : FMath::Max(1.,GarageCar->GetComponentsBoundingBox(true).GetSize().Size2D()/570.);
            const FVector GarageEye=CarAt+(Eye-Centre)*Frame+FVector(0,0,85);
            const FVector GarageTarget=CarAt+FVector(0,0,GarageCar->IsMotorcycle() ? -8. : 32.);
            auto GarageAim=(GarageTarget-GarageEye).Rotation();
            GarageAim.Yaw-=11;
            Cam->SetFieldOfView(61);
            Lens->SetActorLocationAndRotation(GarageEye,GarageAim);
            return;
        }
        Cam->SetFieldOfView(61);
        Lens->SetActorLocationAndRotation(Eye,Aim);
        return;
    }
    // Raven uses the Blender bind pose for static portraits only. The idle tilts the jaw.
    const bool bStudyPose=Street[ShadyportStreet::Sex]==1 && RavenCloseUp() && ClipIndex<0;
    if (StreetRig && StreetRig->bForceRefpose!=bStudyPose)
        StreetRig->SetForceRefPose(bStudyPose);
    // The idle clip is barefoot. Hush stands on his soles, not through the floor.
    if (StreetRig && bFitting)
        StreetRig->SetRelativeLocation(FVector(0,0,!Street[ShadyportStreet::Sex] && ShadyportStreet::HushAvailable() ? 2.4 : 0));
    if (!WardrobeSet) return;
    WardrobeSet->Light(StreetChosen,WardrobeSet->Settled() ? StreetHover : INDEX_NONE,
        StreetSection==7 || StreetSection==9 || (StreetSection==2 && Street[ShadyportStreet::Sex]==1));
    int32 W=0,H=0;
    GetViewportSize(W,H);
    WardrobeSet->Advance(Dt,*Lens,Basement,FVector2D(W,H),Yaw);
}

void AShadyportGallery::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if (!Panel || !Lens) return;
    if (bFitting && StreetRig && (StreetPieces&StreetFitting::Jacket))
        StreetFitting::Update(*StreetRig);
    UpdateCamera(Dt);
    ShadyportSfx::Menu(this,WorldMap.TakeCue(),true);
    if (!bBase && View==EGalleryView::Menu && !IsMenuLoading()) MapResult(ShadyportWorldMap::Tick(WorldMap,bMap,Dt));
    PhoneTick(Dt);
    FileTick(Dt);
    ShelfTick(Dt);
    GuildTick(Dt);
    StoreTick(Dt);
    SettingsTick(Dt);
    UpdateBasement();
    MenuSound(Dt);
    // The Store covers the whole screen: the room behind it is neither drawn nor moved.
    const bool bCovered=ShadyportPremiumStore::IsOpen();
    if (UGameViewportClient* Screen=GetWorld()->GetGameViewport()) Screen->bDisableWorldRendering=bCovered;
    if (Basement && Basement->IsActorTickEnabled()==bCovered) Basement->SetActorTickEnabled(!bCovered);
    // The full-screen panel paints into a fixed SBox. Animation does not change its layout.
    if (const auto Widget=Panel->GetCachedWidget()) Widget->Invalidate(EInvalidateWidgetReason::Paint);
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("GalleryTest"))) Test();
    else StreetProbe();
#endif
}
