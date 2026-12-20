#include "ShadyportGallery.h"
#include "ShadyportFitting.h"
#include "ShadyportCar.h"
#include "UnrealClient.h"
#include "TimerManager.h"
#include "ShadyportMenu.h"
#include "ShadyportPremiumStore.h"
#include "../../../Commerce/ShadyportSCOutfits.h"
#include "ShadyportIntro.h"
#include "ShadyportFicha.h"
#include "ShadyportConnection.h"
#include "Engine/GameInstance.h"
#include "Components/AudioComponent.h"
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
    ShadyportTambor::Warm();
    ShadyportSfx::WarmMenu(GetWorld());
    MenuArt=LoadObject<UTexture2D>(nullptr, TEXT("/Game/Shadyport/Art/Menu/T_Baia.T_Baia"), nullptr, LOAD_NoWarn);
    NameArt=LoadObject<UTexture2D>(nullptr, TEXT("/Game/Shadyport/Art/Menu/Tambor/T_Shadyport.T_Shadyport"), nullptr, LOAD_NoWarn);
    Panel=CreateWidget<UShadyportGalleryUI>(this,UShadyportGalleryUI::StaticClass());
    Panel->SetIsFocusable(true);
    Panel->AddToViewport();
    SwitchView(EGalleryView::Menu);
    auto* Link=GetGameInstance()->GetSubsystem<UShadyportConnection>();
    Address=Link->LastAddress;
    BaseProfile=Link->LastProfile;
    if (GetWorld()->URL.HasOption(TEXT("WorldMap"))) OpenMap();
    else if (GetWorld()->URL.HasOption(TEXT("Alpha")) || (Link->bAlpha && !Link->Notice.IsEmpty())) OpenAlpha();
    else if (GetWorld()->URL.HasOption(TEXT("Base")) || !Link->Notice.IsEmpty())
    {
        FString Probe;
        int32 GarageProbe=0;
        if (!Link->Notice.IsEmpty() || FParse::Value(FCommandLine::Get(),TEXT("ShadyportBayProbe="),Probe) ||
            FParse::Value(FCommandLine::Get(),TEXT("ShadyportGarageTest="),GarageProbe)) EnterBase();
        else MapResult(ShadyportWorldMap::EResult::EnterHome);
    }
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("BahiaMenuTest")))
    {
        FTimerHandle PlayBahia;
        GetWorldTimerManager().SetTimer(PlayBahia,FTimerDelegate::CreateWeakLambda(this,[this](){
            MenuRow=ShadyportMenu::Map;
            UE_LOG(LogTemp,Display,TEXT("BAHIA_MENU row=%d"),MenuRow);
            Action(EKeys::Enter);
            if (bMap)
            {
                Action(EKeys::One);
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
            bool OK=Check(1) && !GarageCar->SelectFleetCar(0) && Check(1) && !*AShadyportCar::FleetName(0);
            BaseRow=8;
            Action(Enter);
            OK=OK && bGarageMenu;
            Action(Down);
            Action(EKeys::Escape);
            OK=OK && Check(1) && !bGarageMenu;
            for (int32 Variant:AShadyportCar::GarageCars)
            {
                if (!OK || Variant==1) continue;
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
                for (int32 I=0;I<ShadyportMenu::Lab;++I) Action(EKeys::Down);
                FScreenshotRequest::RequestScreenshot(BayProbe+TEXT(".menu.png"),true,false);
                FTimerHandle EnterBlock;
                GetWorldTimerManager().SetTimer(EnterBlock,FTimerDelegate::CreateWeakLambda(this,[this](){
                    Action(EKeys::Enter);
                }),.65f,false);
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
    if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportDisplayProbe="),SettingsShots) && !SettingsShots.IsEmpty())
        DisplayProbe(SettingsShots);
    if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportCrosshairProbe="),SettingsShots) && !SettingsShots.IsEmpty())
        CrosshairProbe(SettingsShots);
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
            FParse::Param(FCommandLine::Get(),TEXT("BahiaMenuTest")) ||
            FParse::Param(FCommandLine::Get(),TEXT("MareProbe")) ||
            FParse::Param(FCommandLine::Get(),TEXT("ShadyportWardrobe")) ||
            FCString::Strifind(FCommandLine::Get(),TEXT("-ShadyportSettingsProbe=")) ||
            FCString::Strifind(FCommandLine::Get(),TEXT("-ShadyportMenuProbe=")) ||
            FCString::Strifind(FCommandLine::Get(),TEXT("-ShadyportCrosshairProbe="));
        bMenuBootDone=bAutoSkip;
        // A profile's first entry passes through the custody room before the opening.
        if (!bMenuBootDone && !Intro && !Ficha && FShadyportFicha::Wanted()) Ficha=MakeShared<FShadyportFicha>(this);
        if (!Ficha) StartOpening();
    }
    else if (MenuAmbience)
    {
        MenuAmbience->Stop();
        MenuAmbience=nullptr;
    }
    SetCursorMode(View==EGalleryView::Menu || bFitting);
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

void AShadyportGallery::FireRow()
{
    const float Middle=ShadyportMenu::RowMiddle(MenuRow);
    Stage.Shot.Fire(ShadyportMenu::RowLeft(MenuRow)-14,Middle-24,FMath::Max(150.f,Stage.PlateW.X),48);
    Stage.Fired=MenuRow;
}

// The shot is seen before the level changes or the game closes.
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
    if (K==EKeys::F6 && !bMap && !bAlphaPage && !GuildPage.bOpen)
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
        if (bAlphaPage) { AlphaAction(K); return; }
        if (GuildPage.bOpen) { GuildAction(K); return; }
        if (bBase)
        {
            const int32 Row=BaseRow,Car=GarageFocus;
            const bool bGarage=bGarageMenu;
            BaseAction(K);
            if (BaseRow!=Row || GarageFocus!=Car) ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Move);
            else if (bGarage!=bGarageMenu || !bBase) ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Back);
            return;
        }
        if (bMap) { MapResult(ShadyportWorldMap::Key(WorldMap,K)); return; }
        if (K==EKeys::Down || K==EKeys::Up)
        {
            MenuRow=(MenuRow+ShadyportMenu::Count+(K==EKeys::Down ? 1 : -1))%ShadyportMenu::Count;
            ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Move);
        }
        if (K==EKeys::Enter)
        {
            FireRow();
            ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Fire,true);
            if (MenuRow==ShadyportMenu::Outfit) OpenWardrobe();
            else if (MenuRow==ShadyportMenu::Premium) ShadyportPremiumStore::Open(*this);
            else if (MenuRow==ShadyportMenu::Settings) OpenSettings();
            else if (MenuRow==ShadyportMenu::Lab)
            {
                UE_LOG(LogTemp,Display,TEXT("SHADYPORT_BLOCK menu=1"));
                LeaveMenu([](AShadyportGallery& G)
                {
                    UGameplayStatics::OpenLevel(&G,TEXT("/Game/Shadyport/Maps/TestZone"),true,
                        TEXT("Admin?Parque?Profile=1?Kit"));
                });
            }
            else if (MenuRow==ShadyportMenu::Alpha) OpenAlpha();
            else if (MenuRow==ShadyportMenu::Guild) OpenGuild();
            else if (MenuRow==ShadyportMenu::Map) OpenMap();
            else LeaveMenu([](AShadyportGallery& G) { UKismetSystemLibrary::QuitGame(&G,&G,EQuitPreference::Quit,false); });
        }
    }
}

void AShadyportGallery::UpdateCamera(float Dt)
{
    auto* Cam=Lens->GetCameraComponent();
    if (Ficha)
    {
        Ficha->Tick(Dt);
        if (Ficha->Finished())
        {
            Ficha.Reset();
            StartOpening();
#if !UE_BUILD_SHIPPING
            // The probe also shows the hand-over to the Tambor opening, then closes the game.
            FString Folder;
            if (FParse::Value(FCommandLine::Get(),TEXT("ShadyportFichaProbe="),Folder))
            {
                FTimerHandle Shot,Quit;
                GetWorldTimerManager().SetTimer(Shot,FTimerDelegate::CreateLambda([Folder]{ FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder,TEXT("tambor.png")),true,false); }),1.5f,false);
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
            if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportIntroSkip")) && Intro->Elapsed()>.5f) Action(EKeys::Enter);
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
    Cam->SetFieldOfView(54);
    Pitch=FMath::Clamp(Pitch,1.,76.);
    for (AActor* A : Display) A->SetActorRotation(FRotator(0,Yaw,0));
    const FRotator Rot(-Pitch,0,0);
    int32 W=0,H=0;
    GetViewportSize(W,H);
    const double Aspect=W>0 && H>0 ? double(W)/H : 16./9.;
    const double Frame=FMath::Max(1.,Aspect/(16./9.));
    const double Distance=Radius*Zoom*Frame;
    const double Centre=-Distance*.191/Frame;
    Lens->SetActorLocationAndRotation(FVector(12000,Centre,Lift)-Rot.Vector()*Distance,Rot);
}

void AShadyportGallery::PlayerTick(float Dt)
{
    Super::PlayerTick(Dt);
    if (!Panel || !Lens) return;
    if (bFitting && StreetRig && (StreetPieces&StreetFitting::Jacket))
        StreetFitting::Update(*StreetRig,Street[ShadyportStreet::Sex]);
    UpdateCamera(Dt);
    ShadyportSfx::Menu(this,WorldMap.TakeCue(),true);
    if (bMap && !bBase && View==EGalleryView::Menu) MapResult(ShadyportWorldMap::Tick(WorldMap,Dt));
    GuildTick(Dt);
    // The full-screen panel paints into a fixed SBox. Animation does not change its layout.
    if (const auto Widget=Panel->GetCachedWidget()) Widget->Invalidate(EInvalidateWidgetReason::Paint);
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("GalleryTest"))) Test();
    else StreetProbe();
#endif
}
