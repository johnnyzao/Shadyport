#include "ShadyportGallery.h"
#include "ShadyportMenu.h"
#include "ShadyportSettingsPanel.h"
#include "ShadyportDisplay.h"
#include "ShadyportSfx.h"
#include "Engine/World.h"
#include "RHI.h"
#include "ShadyportMenuScene.h"
#include "UnrealClient.h"

void AShadyportGallery::OpenSettings()
{
    bSettings=true;
    Prefs=ShadyportSettings::FValues();
    Prefs.Load();
    SettingsPanel.Open(ShadyportSettingsPanel::EContext::Menu);
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MENU settings=1 keys=%d"),ShadyportKeys::Count);
}

bool AShadyportGallery::SettingsStep(int32 StepRow,int32 Direction)
{
    return Prefs.Step(ShadyportSettingsPanel::General[StepRow],Direction,GetWorld());
}

void AShadyportGallery::SettingsAction(FKey Key)
{
    using ShadyportSettingsPanel::EResult;
    const EResult Result=SettingsPanel.Input(Key,false,Prefs,[this](int32 StepRow,int32 Direction){ return SettingsStep(StepRow,Direction); });
    if (Result==EResult::Back || Result==EResult::ExitToMenu)
    {
        bSettings=false;
        MenuRow=ShadyportMenu::Settings;
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Back);
        return;
    }
    ShadyportSettingsPanel::Sound(this,SettingsPanel,Result);
}

void AShadyportGallery::SettingsPoint(FVector2D Position,bool bClick)
{
    using ShadyportSettingsPanel::EResult;
    const EResult Result=SettingsPanel.Point(Position,bClick,Prefs,[this](int32 StepRow,int32 Direction){ return SettingsStep(StepRow,Direction); },
        [this](int32 StepRow,float Fraction){ return Prefs.Slide(ShadyportSettingsPanel::General[StepRow],Fraction,GetWorld()); });
    if (Result==EResult::Back)
    {
        bSettings=false;
        MenuRow=ShadyportMenu::Settings;
        ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Back);
        return;
    }
    ShadyportSettingsPanel::Sound(this,SettingsPanel,Result);
}

void AShadyportGallery::SettingsRelease() { ShadyportSettingsPanel::Sound(this,SettingsPanel,SettingsPanel.Release()); }

#if !UE_BUILD_SHIPPING
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Misc/Paths.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetSystemLibrary.h"

// -ShadyportMenuProbe=<folder>: walks the menu, Settings and the map, with its way back and a turn half way, and saves a frame every 50 ms, then quits.
// Use it with -UseFixedTimeStep -FPS=60 to review the movement.
void AShadyportGallery::MenuProbe(const FString& Folder)
{
    struct FStep { float At; TFunction<void(AShadyportGallery&)> Run; };
    const auto Press=[](FKey Key) { return [Key](AShadyportGallery& G) { G.Action(Key); }; };
    const auto Tab=[](ShadyportSettingsPanel::EPage Page)
    {
        return [Page](AShadyportGallery& G)
        {
            G.SettingsPoint(FVector2D(ShadyportSettingsPanel::TabLeft(Page)+40,ShadyportSettingsPanel::TabTop+20),true);
        };
    };
    using ShadyportSettingsPanel::EPage;
    const TArray<FStep> Steps={
        {1.2f,Press(EKeys::Down)},{1.6f,Press(EKeys::Down)},{2.f,Press(EKeys::Down)},{2.15f,Press(EKeys::Down)},
        {2.7f,Press(EKeys::Enter)},{3.8f,Press(EKeys::Down)},{4.2f,Tab(EPage::Graphics)},{4.8f,Tab(EPage::Controls)},
        {5.4f,Tab(EPage::Audio)},{6.f,Tab(EPage::Keys)},{6.6f,Tab(EPage::Crosshair)},{7.2f,Tab(EPage::General)},
        {7.6f,Press(EKeys::Escape)},{8.9f,[](AShadyportGallery& G){ G.MenuRow=ShadyportMenu::Map; }},
        {9.6f,Press(EKeys::Enter)},{12.2f,Press(EKeys::Down)},{12.9f,Press(EKeys::Down)},{13.6f,Press(EKeys::Four)},
        {14.4f,Press(EKeys::Escape)},{16.6f,Press(EKeys::Enter)},{17.6f,Press(EKeys::Escape)},{17.8f,Press(EKeys::Enter)},
        {19.4f,[](AShadyportGallery& G)
        {
            // With -ShadyportAudioProbe the recording goes on here, so the level cannot change.
            FString Audio;
            G.Action(FParse::Value(FCommandLine::Get(),TEXT("ShadyportAudioProbe="),Audio) ? EKeys::Escape : EKeys::Enter);
        }},
        {20.5f,[](AShadyportGallery&)
        {
            FString Audio;
            if (!FParse::Value(FCommandLine::Get(),TEXT("ShadyportAudioProbe="),Audio)) FPlatformMisc::RequestExit(false);
        }}
    };
    for (const FStep& Step : Steps)
    {
        FTimerHandle Timer;
        GetWorldTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(this,[this,Run=Step.Run]{ Run(*this); }),Step.At,false);
    }
    FTimerHandle Frames;
    GetWorldTimerManager().SetTimer(Frames,FTimerDelegate::CreateWeakLambda(this,[this,Folder]
    {
        FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder,FString::Printf(TEXT("%05d.png"),
            FMath::RoundToInt32(GetWorld()->GetTimeSeconds()*1000))),true,false);
    }),.05f,true);
}

// -ShadyportBasementProbe=<folder>: the five scenes behind the menu, three frames of each, then Settings, Guild, the map
// and the Wardrobe. It also writes the average frame time of each scene, then quits.
void AShadyportGallery::BasementProbe(const FString& Folder)
{
    constexpr float First=6,Each=7;
    const auto At=[this](float Time,TFunction<void(AShadyportGallery&)> Run)
    {
        FTimerHandle Timer;
        GetWorldTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(this,[this,Run]{ Run(*this); }),Time,false);
    };
    const auto Shot=[Folder](const FString& Name)
    {
        return [File=FPaths::Combine(Folder,Name+TEXT(".png"))](AShadyportGallery&) { FScreenshotRequest::RequestScreenshot(File,true,false); };
    };
    for (int32 I=0;I<AShadyportMenuScene::Scenes;++I)
    {
        const float Start=First+I*Each;
        const auto Clock=MakeShared<TPair<double,uint64>>();
        At(Start,[I](AShadyportGallery& G) { G.Basement->Enter(I); G.MenuRow=I; });
        At(Start+1.2f,Shot(FString::Printf(TEXT("%d-a"),I)));
        At(Start+1.8f,[Clock](AShadyportGallery&) { *Clock={FPlatformTime::Seconds(),GFrameCounter}; });
        At(Start+4.2f,[Clock,I](AShadyportGallery&)
        {
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_BASEMENT scene=%d ms=%.2f gpu=%.2f"),I,
                (FPlatformTime::Seconds()-Clock->Key)*1000./FMath::Max<uint64>(1,GFrameCounter-Clock->Value),
                FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
        });
        At(Start+4.6f,Shot(FString::Printf(TEXT("%d-b"),I)));
        At(Start+6.4f,Shot(FString::Printf(TEXT("%d-c"),I)));
    }
    At(First+2*Each+5,[](AShadyportGallery& G) { G.ConsoleCommand(TEXT("ProfileGPU")); });
    float Time=First+AShadyportMenuScene::Scenes*Each;
    const auto Page=[&](const TCHAR* Name,int32 Row)
    {
        At(Time,[Row](AShadyportGallery& G) { G.MenuRow=Row; G.Action(EKeys::Enter); });
        At(Time+2.2f,Shot(Name));
        At(Time+2.6f,[](AShadyportGallery& G) { G.Action(EKeys::Escape); });
        Time+=3.4f;
    };
    Page(TEXT("settings"),ShadyportMenu::Settings);
    Page(TEXT("guild"),ShadyportMenu::Guild);
    const auto MapClock=MakeShared<TPair<double,uint64>>();
    At(Time+2.8f,[MapClock](AShadyportGallery&) { *MapClock={FPlatformTime::Seconds(),GFrameCounter}; });
    At(Time+5.2f,[MapClock](AShadyportGallery&)
    {
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_BASEMENT map ms=%.2f gpu=%.2f"),(FPlatformTime::Seconds()-MapClock->Key)*1000./
            FMath::Max<uint64>(1,GFrameCounter-MapClock->Value),FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()));
    });
    At(Time,[](AShadyportGallery& G) { G.MenuRow=ShadyportMenu::Map; G.Action(EKeys::Enter); });
    At(Time+2.6f,Shot(TEXT("map")));
    for (int32 I=1;I<ShadyportWorldMap::PlaceCount;++I)
    {
        At(Time+5.4f+(I-1)*.8f,[](AShadyportGallery& G) { G.Action(EKeys::Down); });
        At(Time+6.f+(I-1)*.8f,Shot(FString::Printf(TEXT("map-%d"),I)));
    }
    At(Time+8.f,[](AShadyportGallery& G) { G.Action(EKeys::Escape); });
    Time+=10.4f;
    Page(TEXT("wardrobe"),ShadyportMenu::Outfit);
    At(Time+1.f,Shot(TEXT("back")));
    At(Time+2.f,[](AShadyportGallery&) { FPlatformMisc::RequestExit(false); });
}

// -ShadyportSettingsProbe=<path>: opens Settings from the menu row, binds a side button and
// the wheel, rejects a gamepad key, swaps two actions, captures both states and restores the defaults. The probe never
// writes the player's key map (automated switches use the default map).
void AShadyportGallery::SettingsProbe(const FString& Path)
{
    struct FStep { float At; TFunction<void(AShadyportGallery&)> Run; };
    const TArray<FStep> Steps={
        {1.5f,[](AShadyportGallery& G){
            G.MenuRow=0;
            for (int32 I=0;I<ShadyportMenu::Settings;++I) G.Action(EKeys::Down);
            G.Action(EKeys::Enter);
        }},
        {2.2f,[Path](AShadyportGallery& G){
            G.Action(EKeys::Down);
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".geral.png"),true,false);
        }},
        {2.45f,[Path](AShadyportGallery& G){
            using namespace ShadyportSettingsPanel;
            G.SettingsPoint(FVector2D(TabLeft(EPage::Graphics)+40,TabTop+20),true);
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".graficos.png"),true,false);
        }},
        {2.7f,[Path](AShadyportGallery& G){
            G.Action(EKeys::Tab);
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".controls.png"),true,false);
        }},
        {2.85f,[Path](AShadyportGallery& G){
            G.Action(EKeys::Tab);
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".audio.png"),true,false);
        }},
        {2.92f,[](AShadyportGallery& G){
            // Drags Volume geral through the real widget handlers: press at 80 %, move to 35 %, far past the end, then 60 %.
            using namespace ShadyportSettingsPanel;
            const TSharedRef<SWidget> Widget=G.Panel->TakeWidget();
            const FGeometry Geo=Widget->GetCachedGeometry();
            const FVector2D Size(Geo.GetLocalSize());
            const double Scale=FMath::Min(Size.X/1280.,Size.Y/720.);
            const TSet<FKey> Held={EKeys::LeftMouseButton};
            const auto Event=[&](float Fraction,float Y)
            {
                const FVector2D Local=(FVector2D(GeneralLeft+SliderLeft+SliderWidth*Fraction,Y)-FVector2D(640,360))*Scale+Size*.5;
                const FVector2D At(Geo.LocalToAbsolute(Local));
                return FPointerEvent(0,At,At,Held,EKeys::LeftMouseButton,0,FModifierKeysState());
            };
            const float Y=GeneralTop+19;
            FString Values;
            Widget->OnMouseButtonDown(Geo,Event(.8f,Y));
            Values+=FString::FromInt(G.Prefs.Volume);
            for (const FVector2f Move : {FVector2f(.35f,Y),FVector2f(1.6f,Y+200),FVector2f(-1.f,Y),FVector2f(.6f,Y+90)})
            {
                Widget->OnMouseMove(Geo,Event(Move.X,Move.Y));
                Values+=FString::Printf(TEXT(",%d"),G.Prefs.Volume);
            }
            Widget->OnMouseButtonUp(Geo,Event(.6f,Y+90));
            Widget->OnMouseMove(Geo,Event(.1f,Y));
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MENU_SLIDER %s values=%s after=%d row=%d"),
                Values==TEXT("80,35,100,0,60") && G.Prefs.Volume==60 && !G.SettingsPanel.Dragging() ? TEXT("PASS") : TEXT("FAIL"),
                *Values,G.Prefs.Volume,G.SettingsPanel.Row);
        }},
        {3.0f,[Path](AShadyportGallery& G){
            G.Action(EKeys::Tab);
            // Mouse buttons and the wheel go through the same widget handlers as the player's input.
            const TSharedRef<SWidget> Widget=G.Panel->TakeWidget();
            const FGeometry Geo=Widget->GetCachedGeometry();
            const auto Pointer=[](const FKey& Button,float Wheel)
            {
                return FPointerEvent(0,FVector2D::ZeroVector,FVector2D::ZeroVector,TSet<FKey>(),Button,Wheel,FModifierKeysState());
            };
            const auto Edit=[&](EShadyportAction Action) { G.SettingsPanel.Keys.Row=int32(Action); G.Action(EKeys::Enter); };
            Edit(EShadyportAction::Slow);
            Widget->OnMouseButtonDown(Geo,Pointer(EKeys::ThumbMouseButton2,0));
            if (G.SettingsPanel.Keys.bConfirm) G.Action(EKeys::Enter);
            Edit(EShadyportAction::Reload);
            Widget->OnMouseWheel(Geo,Pointer(EKeys::Invalid,-1));
            if (G.SettingsPanel.Keys.bConfirm) G.Action(EKeys::Enter);
            Edit(EShadyportAction::Map);
            G.Action(EKeys::One);
            if (G.SettingsPanel.Keys.bConfirm) G.Action(EKeys::Enter);
            Edit(EShadyportAction::Menu);
            G.Action(EKeys::F10);
            if (G.SettingsPanel.Keys.bConfirm) G.Action(EKeys::Enter);
            const bool bPass=ShadyportKeys::Get(EShadyportAction::Slow)==EKeys::ThumbMouseButton2 &&
                ShadyportKeys::Get(EShadyportAction::Crouch)==EKeys::LeftControl &&
                ShadyportKeys::Get(EShadyportAction::Reload)==EKeys::MouseScrollDown && ShadyportKeys::Get(EShadyportAction::NextItem)==EKeys::R &&
                ShadyportKeys::Get(EShadyportAction::Map)==EKeys::One && ShadyportKeys::Get(EShadyportAction::Slot1)==EKeys::M &&
                ShadyportKeys::Get(EShadyportAction::Menu)==EKeys::F10;
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MENU_KEYS any=%s"),bPass ? TEXT("PASS") : TEXT("FAIL"));
            Edit(EShadyportAction::Forward);
            G.Action(EKeys::Gamepad_FaceButton_Bottom);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MENU_KEYS reserved=%d capture=%d"),int32(G.SettingsPanel.Keys.bWarning),int32(G.SettingsPanel.Keys.bCapture));
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".reservada.png"),true,false);
        }},
        {3.8f,[Path](AShadyportGallery& G){
            G.Action(EKeys::S);
            if (G.SettingsPanel.Keys.bConfirm) G.Action(EKeys::Enter);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MENU_KEYS forward=%s backward=%s capture=%d"),
                *ShadyportKeys::Get(EShadyportAction::Forward).ToString(),*ShadyportKeys::Get(EShadyportAction::Backward).ToString(),int32(G.SettingsPanel.Keys.bCapture));
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".swap.png"),true,false);
        }},
        {4.6f,[](AShadyportGallery& G){
            G.SettingsPanel.Keys.ResetAll();
            const bool bPass=ShadyportKeys::IsDefault();
            G.Action(EKeys::Escape);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MENU_KEYS reset=%d settings=%d row=%d"),int32(bPass),int32(G.bSettings),G.MenuRow);
        }},
        {5.0f,[](AShadyportGallery& G){
            G.Action(EKeys::Enter);
            const bool bRemembered=G.SettingsPanel.Page==ShadyportSettingsPanel::EPage::Keys;
            G.SettingsPoint(FVector2D(120,58),true);
            const bool bTitleIgnored=G.bSettings;
            G.SettingsPoint(FVector2D(1140,58),true);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MENU_BACK titleIgnored=%d closed=%d row=%d remembered=%d"),
                int32(bTitleIgnored),int32(!G.bSettings),G.MenuRow,int32(bRemembered));
        }},
        {5.4f,[Path](AShadyportGallery& G){
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".menu.png"),true,false);
        }},
        {6.4f,[](AShadyportGallery& G){ UKismetSystemLibrary::QuitGame(&G,&G,EQuitPreference::Quit,false); }},
    };
    for (const FStep& Step : Steps)
    {
        FTimerHandle Handle;
        GetWorldTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(this,[this,Run=Step.Run](){ Run(*this); }),Step.At,false);
    }
}

// -ShadyportDisplayProbe=<path>: changes the resolution and the window mode with the real rows of
// Video and logs the window after each step. Needs a visible window and its own -UserDir.
// Rows are set directly because the pointer may hover another one after the window changes.
void AShadyportGallery::DisplayProbe(const FString& Path)
{
    const auto Report=[](const TCHAR* Step)
    {
        const auto* View=GEngine->GameViewport->Viewport;
        const FIntPoint Size=View ? View->GetSizeXY() : FIntPoint::ZeroValue,Choice=ShadyportDisplay::Resolution();
        const auto* Scale=IConsoleManager::Get().FindConsoleVariable(TEXT("r.SecondaryScreenPercentage.GameViewport"));
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_DISPLAY_PROBE %s borderless=%d viewport=%dx%d choice=%dx%d scale=%.2f"),Step,
            int32(ShadyportDisplay::Borderless()),Size.X,Size.Y,Choice.X,Choice.Y,Scale ? Scale->GetFloat() : -1.f);
    };
    struct FStep { float At; TFunction<void(AShadyportGallery&)> Run; };
    const TArray<FStep> Steps={
        {2.f,[Report](AShadyportGallery& G){
            Report(TEXT("start"));
            G.OpenSettings();
            G.SettingsPanel.Select(ShadyportSettingsPanel::EPage::Graphics);
        }},
        {2.5f,[Path](AShadyportGallery&){ FScreenshotRequest::RequestScreenshot(Path+TEXT(".native.png"),true,false); }},
        {3.f,[](AShadyportGallery& G){ G.SettingsPanel.Row=0; G.Action(EKeys::Left); }},
        {4.f,[Report,Path](AShadyportGallery&){
            Report(TEXT("lower"));
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".lower.png"),true,false);
        }},
        {4.5f,[](AShadyportGallery& G){ G.SettingsPanel.Row=1; G.Action(EKeys::Enter); }},
        {6.f,[Report,Path](AShadyportGallery&){
            Report(TEXT("window"));
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".window.png"),true,false);
        }},
        {6.5f,[](AShadyportGallery& G){ G.SettingsPanel.Row=0; G.Action(EKeys::Left); }},
        {7.5f,[Report](AShadyportGallery&){ Report(TEXT("window-lower")); }},
        {8.f,[](AShadyportGallery& G){ G.SettingsPanel.Row=1; G.Action(EKeys::Enter); }},
        {9.5f,[Report](AShadyportGallery&){ Report(TEXT("borderless")); }},
        {10.f,[](AShadyportGallery& G){
            G.SettingsPanel.Row=2;
            G.SettingsAction(EKeys::Enter);
            G.SettingsPanel.Row=3;
            G.SettingsAction(EKeys::Right);
            G.SettingsPanel.Row=4;
            G.SettingsAction(EKeys::Left);
            G.SettingsAction(EKeys::PageDown);
            G.SettingsAction(EKeys::Left);
        }},
        {11.f,[Path](AShadyportGallery& G){
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".quality.png"),true,false);
        }},
        {11.5f,[](AShadyportGallery& G){
            G.SettingsPoint(FVector2D(560,190),true);
            G.SettingsAction(EKeys::Left);
            G.SettingsPanel.Row=5;
            G.SettingsAction(EKeys::Right);
        }},
        {12.f,[Path](AShadyportGallery&){
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".image.png"),true,false);
        }},
        {12.5f,[](AShadyportGallery& G){
            G.SettingsAction(EKeys::PageDown);
            G.SettingsAction(EKeys::Right);
            for (const TCHAR* Name : {TEXT("r.VSync"),TEXT("t.MaxFPS"),TEXT("r.ScreenPercentage"),
                TEXT("sg.TextureQuality"),TEXT("r.AntiAliasingMethod"),TEXT("r.MotionBlur.Amount")})
                if (auto* Var=IConsoleManager::Get().FindConsoleVariable(Name))
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_VIDEO_PROBE %s=%g"),Name,Var->GetFloat());
        }},
        {13.f,[Path](AShadyportGallery&){
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".hud.png"),true,false);
        }},
        {14.f,[](AShadyportGallery& G){ UKismetSystemLibrary::QuitGame(&G,&G,EQuitPreference::Quit,false); }},
    };
    for (const FStep& Step : Steps)
    {
        FTimerHandle Handle;
        GetWorldTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(this,[this,Run=Step.Run](){ Run(*this); }),Step.At,false);
    }
}
#endif
