#include "ShadyportGallery.h"
#include "ShadyportFitting.h"
#include "ShadyportCar.h"
#include "UnrealClient.h"
#include "TimerManager.h"
#include "ShadyportMenu.h"
#include "ShadyportPremiumStore.h"
#include "../../../Commerce/ShadyportSCOutfits.h"
#include "ShadyportIntro.h"
#include "ShadyportMenuScene.h"
#include "ShadyportBooking.h"
#include "ShadyportConnection.h"
#include "Engine/GameInstance.h"
#include "Components/AudioComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "ShadyportSfx.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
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
    MenuArt=LoadObject<UTexture2D>(nullptr, TEXT("/Game/Shadyport/Art/Menu/T_Bay.T_Bay"), nullptr, LOAD_NoWarn);
    NameArt=LoadObject<UTexture2D>(nullptr, TEXT("/Game/Shadyport/Art/Menu/Drum/T_Shadyport.T_Shadyport"), nullptr, LOAD_NoWarn);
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
        ShadyportPremiumStore::Open(*this,10+FMath::Clamp(Id,0,5));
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
    SetPortraitLights(false);
    SetMenuIdleLimit(false);
    if (MenuAmbience) { MenuAmbience->Stop(); MenuAmbience=nullptr; }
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
            Basement->Enter();
        }
    }
    else if (MenuAmbience)
    {
        MenuAmbience->Stop();
        MenuAmbience=nullptr;
    }
    UpdateBasement();
    SetCursorMode(View==EGalleryView::Menu || bFitting);
}

// On screen behind the menu, Settings, Guild and the map, which lies on its bench. The other places have their own light.
void AShadyportGallery::UpdateBasement()
{
    if (!Basement) return;
    const bool bOpened=!IsMenuLoading() || (Intro && Intro->Reveal()>=ShadyportMenu::SceneAt);
    Basement->Map=WorldMap;
    Basement->Show(View==EGalleryView::Menu && !bBase && !Booking && bOpened);
}

void AShadyportGallery::StartOpening()
{
    if (View!=EGalleryView::Menu) return;
    if (!bMenuBootDone && !Intro)
    {
        Intro=GetWorld()->SpawnActor<AShadyportIntro>(FVector(-40000,0,12000),FRotator::ZeroRotator);
        Intro->Frame(Lens->GetCameraComponent(),FVector2D(1280,720));
    }
    if (!MenuAmbience && ShadyportSfx::CanPlay(GetWorld()))
    {
        ShadyportSfx::ApplyStoredMaster(GetWorld());
        if (auto* Waves=ShadyportSfx::Load(TEXT("SFX_Harbour")))
        {
            // Calm, soft coastal harbour ambience on menu entry
            MenuAmbience=UGameplayStatics::SpawnSound2D(this,Waves,.1f);
        }
    }
}

void AShadyportGallery::SetCursorMode(bool bEnable)
{
    bShowMouseCursor=bEnable;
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
    if (K==EKeys::F6 && !bMap && !GuildPage.bOpen)
    {
        ShadyportPremiumStore::Open(*this,bFitting ? 3 : 0);
        return;
    }
    if (bFitting)
    {
        if (!StreetKey(K))
        {
            if (K==EKeys::MouseScrollUp) Zoom=FMath::Max(.135,Zoom/1.12);
            else if (K==EKeys::MouseScrollDown) Zoom=FMath::Min(2.6,Zoom*1.12);
            else if (K==EKeys::SpaceBar) Play();
        }
        return;
    }
#if WITH_EDITOR
    // Refresh the menu after a Live Coding update without restarting the editor.
    if (K==EKeys::F5 && !bFitting && GetNetMode()==NM_Standalone && !GIsEditor)
    {
        UGameplayStatics::OpenLevel(this,TEXT("/Game/Shadyport/Maps/Menu"));
        return;
    }
#endif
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
        // The camera is still coming back from the map: only Enter counts, and turns it round.
        if (WorldMap.Fly>=ShadyportWorldMap::NearMenu)
        {
            if (K==EKeys::Enter) OpenMap();
            return;
        }
        if (K==EKeys::Down || K==EKeys::Up)
        {
            MenuRow=(MenuRow+ShadyportMenu::Count+(K==EKeys::Down ? 1 : -1))%ShadyportMenu::Count;
            ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Move);
        }
        if (K==EKeys::Enter)
        {
            ShadyportSfx::Menu(this,MenuRow==ShadyportMenu::Map ? ShadyportSfx::EMenu::Fire : ShadyportSfx::EMenu::Latch,true);
            if (MenuRow==ShadyportMenu::Outfit) OpenWardrobe();
            else if (MenuRow==ShadyportMenu::Premium) ShadyportPremiumStore::Open(*this);
            else if (MenuRow==ShadyportMenu::Settings) OpenSettings();
            else if (MenuRow==ShadyportMenu::Guild) OpenGuild();
            else if (MenuRow==ShadyportMenu::Map) OpenMap();
            else LeaveMenu([](AShadyportGallery& G) { UKismetSystemLibrary::QuitGame(&G,&G,EQuitPreference::Quit,false); });
        }
    }
}

void AShadyportGallery::UpdateCamera(float Dt)
{
    auto* Cam=Lens->GetCameraComponent();
    const bool bPortrait=RavenCloseUp();
    // Lift deep facial shadows without changing the selected skin tint.
    auto& Grade=Cam->PostProcessSettings;
    Grade.bOverride_ColorContrast=Grade.bOverride_ColorGamma=bPortrait;
    Grade.bOverride_ColorGammaShadows=Grade.bOverride_AmbientOcclusionIntensity=bPortrait;
    if (bPortrait)
    {
        Grade.ColorContrast=FVector4(1,1,1,.86);
        Grade.ColorGamma=FVector4(1,1,1,1.04);
        Grade.ColorGammaShadows=FVector4(1,1,1,1.065);
        Grade.AmbientOcclusionIntensity=.16f;
    }
    if (Booking)
    {
        Booking->Tick(Dt);
        if (Booking->Finished())
        {
            Booking.Reset();
            StartOpening();
#if !UE_BUILD_SHIPPING
            // The probe also shows the hand-over to the Drum menu opening, then closes the game.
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
        bMenuBootDone=Intro->Reveal()>=1.75f;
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
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_INTRO done time=%.2f rounds=%d"),Intro->Elapsed(),Intro->Rounds());
                FTimerHandle Quit;
                GetWorldTimerManager().SetTimer(Quit,FTimerDelegate::CreateLambda([]{ FPlatformMisc::RequestExit(false); }),1.5f,false);
            }
        }
#endif
        return;
    }
    if (Intro)
    {
        Cam->PostProcessSettings.bOverride_MotionBlurAmount=false;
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
    // Use the Blender bind pose for static portraits only. The idle tilts the jaw.
    const bool bStudyPose=bPortrait && ClipIndex<0;
    if (StreetRig && StreetRig->bForceRefpose!=bStudyPose)
        StreetRig->SetForceRefPose(bStudyPose);
    // Keep the framing and ease back to the standard lens when zooming out.
    const double Dolly=bPortrait ? FMath::Clamp(.95/Zoom,1.,3.5) : 1.;
    const float LensAngle=bPortrait ? FMath::RadiansToDegrees(2.*FMath::Atan(FMath::Tan(FMath::DegreesToRadians(10.))/Dolly)) : 54.f;
    Cam->SetFieldOfView(LensAngle);
    Pitch=FMath::Clamp(Pitch,bPortrait ? -18. : 1.,76.);
    if (StreetFill)
    {
        const float Intensity=bPortrait ? 2.85f : 2.25f;
        if (StreetFill->Intensity!=Intensity)
        {
            SetPortraitLights(bPortrait);
            StreetFill->SetWorldLocation(bPortrait ? FVector(11882,-8,172) : FVector(11888,52,157));
            StreetFill->SetIntensity(Intensity);
            StreetFill->SetSourceRadius(bPortrait ? 56.f : 26.f);
            StreetFill->SetSpecularScale(bPortrait ? .14f : .45f);
        }
    }
    for (AActor* A : Display) A->SetActorRotation(FRotator(0,Yaw,0));
    const FRotator Rot(-Pitch,0,0);
    int32 W=0,H=0;
    GetViewportSize(W,H);
    const double Aspect=W>0 && H>0 ? double(W)/H : 16./9.;
    const double Frame=FMath::Max(1.,Aspect/(16./9.));
    const double Distance=Radius*Zoom*Frame;
    // Preserve the space reserved for the wardrobe controls at either focal length.
    const double Centre=-Distance*.191/Frame*(bPortrait ? FMath::Tan(FMath::DegreesToRadians(10.))/FMath::Tan(FMath::DegreesToRadians(27.)) : 1.);
    Lens->SetActorLocationAndRotation(FVector(12000,Centre,Lift)-Rot.Vector()*Distance*Dolly,Rot);
}

void AShadyportGallery::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if (!Panel || !Lens) return;
    if (bFitting && StreetRig && (StreetPieces&StreetFitting::Jacket))
        StreetFitting::Update(*StreetRig,Street[ShadyportStreet::Sex]);
    UpdateCamera(Dt);
    ShadyportSfx::Menu(this,WorldMap.TakeCue(),true);
    if (!bBase && View==EGalleryView::Menu && !IsMenuLoading()) MapResult(ShadyportWorldMap::Tick(WorldMap,bMap,Dt));
    UpdateBasement();
    GuildTick(Dt);
    // The full-screen panel paints into a fixed SBox. Animation does not change its layout.
    if (const auto Widget=Panel->GetCachedWidget()) Widget->Invalidate(EInvalidateWidgetReason::Paint);
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("GalleryTest"))) Test();
    else StreetProbe();
#endif
}
