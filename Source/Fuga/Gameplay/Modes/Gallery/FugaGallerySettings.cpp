#include "FugaGallery.h"
#include "FugaMenu.h"
#include "FugaSettingsPanel.h"
#include "FugaDisplay.h"
#include "FugaSfx.h"
#include "Engine/World.h"

void AFugaGallery::OpenSettings()
{
    bSettings=true;
    Prefs=FugaSettings::FValues();
    Prefs.Load();
    SettingsPanel.Open(FugaSettingsPanel::EContext::Menu);
    UE_LOG(LogTemp,Display,TEXT("FUGA_MENU settings=1 keys=%d"),FugaKeys::Count);
}

bool AFugaGallery::SettingsStep(int32 StepRow,int32 Direction)
{
    return Prefs.Step(FugaSettingsPanel::General[StepRow],Direction,GetWorld());
}

namespace
{
    void Answer(AFugaGallery& Gallery,FugaSettingsPanel::EResult Result)
    {
        using FugaSettingsPanel::EResult;
        if (Result==EResult::Moved) FugaSfx::MenuCue(&Gallery,false);
        else if (Result==EResult::Changed) FugaSfx::MenuCue(&Gallery,true);
    }
}

void AFugaGallery::SettingsAction(FKey Key)
{
    using FugaSettingsPanel::EResult;
    const EResult Result=SettingsPanel.Input(Key,false,Prefs,[this](int32 StepRow,int32 Direction){ return SettingsStep(StepRow,Direction); });
    if (Result==EResult::Back || Result==EResult::ExitToMenu)
    {
        bSettings=false;
        MenuRow=FugaMenu::Settings;
        FugaSfx::MenuCue(this,false);
        return;
    }
    Answer(*this,Result);
}

void AFugaGallery::SettingsPoint(FVector2D Position,bool bClick)
{
    using FugaSettingsPanel::EResult;
    const EResult Result=SettingsPanel.Point(Position,bClick,Prefs,[this](int32 StepRow,int32 Direction){ return SettingsStep(StepRow,Direction); },
        [this](int32 StepRow,float Fraction){ return Prefs.Slide(FugaSettingsPanel::General[StepRow],Fraction,GetWorld()); });
    if (Result==EResult::Back)
    {
        bSettings=false;
        MenuRow=FugaMenu::Settings;
        FugaSfx::MenuCue(this,false);
        return;
    }
    Answer(*this,Result);
}

void AFugaGallery::SettingsRelease() { Answer(*this,SettingsPanel.Release()); }

#if !UE_BUILD_SHIPPING
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/KismetSystemLibrary.h"

// -FugaSettingsProbe=<path>: opens Definições from the menu row, binds a side button and
// the wheel, rejects a gamepad key, swaps two actions, captures both states and restores the defaults. The probe never
// writes the player's key map (automated switches use the default map).
void AFugaGallery::SettingsProbe(const FString& Path)
{
    struct FStep { float At; TFunction<void(AFugaGallery&)> Run; };
    const TArray<FStep> Steps={
        {1.5f,[](AFugaGallery& G){
            G.MenuRow=0;
            for (int32 I=0;I<FugaMenu::Settings;++I) G.Action(EKeys::Down);
            G.Action(EKeys::Enter);
        }},
        {2.2f,[Path](AFugaGallery& G){
            G.Action(EKeys::Down);
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".geral.png"),true,false);
        }},
        {2.45f,[Path](AFugaGallery& G){
            using namespace FugaSettingsPanel;
            G.SettingsPoint(FVector2D(TabLeft(EPage::Graphics)+40,TabTop+20),true);
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".graficos.png"),true,false);
        }},
        {2.7f,[Path](AFugaGallery& G){
            G.Action(EKeys::Tab);
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".controlos.png"),true,false);
        }},
        {2.85f,[Path](AFugaGallery& G){
            G.Action(EKeys::Tab);
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".audio.png"),true,false);
        }},
        {2.92f,[](AFugaGallery& G){
            // Drags Volume geral through the real widget handlers: press at 80 %, move to 35 %, far past the end, then 60 %.
            using namespace FugaSettingsPanel;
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
            UE_LOG(LogTemp,Display,TEXT("FUGA_MENU_SLIDER %s values=%s after=%d row=%d"),
                Values==TEXT("80,35,100,0,60") && G.Prefs.Volume==60 && !G.SettingsPanel.Dragging() ? TEXT("PASS") : TEXT("FAIL"),
                *Values,G.Prefs.Volume,G.SettingsPanel.Row);
        }},
        {3.0f,[Path](AFugaGallery& G){
            G.Action(EKeys::Tab);
            // Mouse buttons and the wheel go through the same widget handlers as the player's input.
            const TSharedRef<SWidget> Widget=G.Panel->TakeWidget();
            const FGeometry Geo=Widget->GetCachedGeometry();
            const auto Pointer=[](const FKey& Button,float Wheel)
            {
                return FPointerEvent(0,FVector2D::ZeroVector,FVector2D::ZeroVector,TSet<FKey>(),Button,Wheel,FModifierKeysState());
            };
            const auto Edit=[&](EFugaAction Action) { G.SettingsPanel.Keys.Row=int32(Action); G.Action(EKeys::Enter); };
            Edit(EFugaAction::Slide);
            Widget->OnMouseButtonDown(Geo,Pointer(EKeys::ThumbMouseButton2,0));
            if (G.SettingsPanel.Keys.bConfirm) G.Action(EKeys::Enter);
            Edit(EFugaAction::Reload);
            Widget->OnMouseWheel(Geo,Pointer(EKeys::Invalid,-1));
            if (G.SettingsPanel.Keys.bConfirm) G.Action(EKeys::Enter);
            Edit(EFugaAction::Map);
            G.Action(EKeys::One);
            if (G.SettingsPanel.Keys.bConfirm) G.Action(EKeys::Enter);
            Edit(EFugaAction::Menu);
            G.Action(EKeys::F10);
            if (G.SettingsPanel.Keys.bConfirm) G.Action(EKeys::Enter);
            const bool bPass=FugaKeys::Get(EFugaAction::Slide)==EKeys::ThumbMouseButton2 &&
                FugaKeys::Get(EFugaAction::Crouch)==EKeys::LeftControl &&
                FugaKeys::Get(EFugaAction::Reload)==EKeys::MouseScrollDown && FugaKeys::Get(EFugaAction::NextItem)==EKeys::R &&
                FugaKeys::Get(EFugaAction::Map)==EKeys::One && FugaKeys::Get(EFugaAction::Slot1)==EKeys::M &&
                FugaKeys::Get(EFugaAction::Menu)==EKeys::F10;
            UE_LOG(LogTemp,Display,TEXT("FUGA_MENU_KEYS any=%s"),bPass ? TEXT("PASS") : TEXT("FAIL"));
            Edit(EFugaAction::Forward);
            G.Action(EKeys::Gamepad_FaceButton_Bottom);
            UE_LOG(LogTemp,Display,TEXT("FUGA_MENU_KEYS reserved=%d capture=%d"),int32(G.SettingsPanel.Keys.bWarning),int32(G.SettingsPanel.Keys.bCapture));
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".reservada.png"),true,false);
        }},
        {3.8f,[Path](AFugaGallery& G){
            G.Action(EKeys::S);
            if (G.SettingsPanel.Keys.bConfirm) G.Action(EKeys::Enter);
            UE_LOG(LogTemp,Display,TEXT("FUGA_MENU_KEYS forward=%s backward=%s capture=%d"),
                *FugaKeys::Get(EFugaAction::Forward).ToString(),*FugaKeys::Get(EFugaAction::Backward).ToString(),int32(G.SettingsPanel.Keys.bCapture));
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".troca.png"),true,false);
        }},
        {4.6f,[](AFugaGallery& G){
            G.SettingsPanel.Keys.ResetAll();
            const bool bPass=FugaKeys::IsDefault();
            G.Action(EKeys::Escape);
            UE_LOG(LogTemp,Display,TEXT("FUGA_MENU_KEYS reset=%d settings=%d row=%d"),int32(bPass),int32(G.bSettings),G.MenuRow);
        }},
        {5.0f,[](AFugaGallery& G){
            G.Action(EKeys::Enter);
            G.SettingsPoint(FVector2D(120,58),true);
            const bool bTitleIgnored=G.bSettings;
            G.SettingsPoint(FVector2D(1140,58),true);
            UE_LOG(LogTemp,Display,TEXT("FUGA_MENU_BACK titleIgnored=%d closed=%d row=%d"),
                int32(bTitleIgnored),int32(!G.bSettings),G.MenuRow);
        }},
        {5.4f,[Path](AFugaGallery& G){
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".menu.png"),true,false);
        }},
        {6.4f,[](AFugaGallery& G){ UKismetSystemLibrary::QuitGame(&G,&G,EQuitPreference::Quit,false); }},
    };
    for (const FStep& Step : Steps)
    {
        FTimerHandle Handle;
        GetWorldTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(this,[this,Run=Step.Run](){ Run(*this); }),Step.At,false);
    }
}

// -FugaDisplayProbe=<path>: changes the resolution and the window mode with the real rows of
// Vídeo and logs the window after each step. Needs a visible window and its own -UserDir.
// Rows are set directly because the pointer may hover another one after the window changes.
void AFugaGallery::DisplayProbe(const FString& Path)
{
    const auto Report=[](const TCHAR* Step)
    {
        const auto* View=GEngine->GameViewport->Viewport;
        const FIntPoint Size=View ? View->GetSizeXY() : FIntPoint::ZeroValue,Choice=FugaDisplay::Resolution();
        const auto* Scale=IConsoleManager::Get().FindConsoleVariable(TEXT("r.SecondaryScreenPercentage.GameViewport"));
        UE_LOG(LogTemp,Display,TEXT("FUGA_DISPLAY_PROBE %s borderless=%d viewport=%dx%d choice=%dx%d scale=%.2f"),Step,
            int32(FugaDisplay::Borderless()),Size.X,Size.Y,Choice.X,Choice.Y,Scale ? Scale->GetFloat() : -1.f);
    };
    struct FStep { float At; TFunction<void(AFugaGallery&)> Run; };
    const TArray<FStep> Steps={
        {2.f,[Report](AFugaGallery& G){
            Report(TEXT("start"));
            G.OpenSettings();
            G.SettingsPanel.Select(FugaSettingsPanel::EPage::Graphics);
        }},
        {2.5f,[Path](AFugaGallery&){ FScreenshotRequest::RequestScreenshot(Path+TEXT(".native.png"),true,false); }},
        {3.f,[](AFugaGallery& G){ G.SettingsPanel.Row=0; G.Action(EKeys::Left); }},
        {4.f,[Report,Path](AFugaGallery&){
            Report(TEXT("lower"));
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".lower.png"),true,false);
        }},
        {4.5f,[](AFugaGallery& G){ G.SettingsPanel.Row=1; G.Action(EKeys::Enter); }},
        {6.f,[Report,Path](AFugaGallery&){
            Report(TEXT("window"));
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".window.png"),true,false);
        }},
        {6.5f,[](AFugaGallery& G){ G.SettingsPanel.Row=0; G.Action(EKeys::Left); }},
        {7.5f,[Report](AFugaGallery&){ Report(TEXT("window-lower")); }},
        {8.f,[](AFugaGallery& G){ G.SettingsPanel.Row=1; G.Action(EKeys::Enter); }},
        {9.5f,[Report](AFugaGallery&){ Report(TEXT("borderless")); }},
        {10.f,[](AFugaGallery& G){
            G.SettingsPanel.Row=2;
            G.SettingsAction(EKeys::Enter);
            G.SettingsPanel.Row=3;
            G.SettingsAction(EKeys::Right);
            G.SettingsPanel.Row=4;
            G.SettingsAction(EKeys::Left);
            G.SettingsAction(EKeys::PageDown);
            G.SettingsAction(EKeys::Left);
        }},
        {11.f,[Path](AFugaGallery& G){
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".quality.png"),true,false);
        }},
        {11.5f,[](AFugaGallery& G){
            G.SettingsPoint(FVector2D(560,190),true);
            G.SettingsAction(EKeys::Left);
            G.SettingsPanel.Row=5;
            G.SettingsAction(EKeys::Right);
        }},
        {12.f,[Path](AFugaGallery&){
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".image.png"),true,false);
        }},
        {12.5f,[](AFugaGallery& G){
            G.SettingsAction(EKeys::PageDown);
            G.SettingsAction(EKeys::Right);
            for (const TCHAR* Name : {TEXT("r.VSync"),TEXT("t.MaxFPS"),TEXT("r.ScreenPercentage"),
                TEXT("sg.TextureQuality"),TEXT("r.AntiAliasingMethod"),TEXT("r.MotionBlur.Amount")})
                if (auto* Var=IConsoleManager::Get().FindConsoleVariable(Name))
                    UE_LOG(LogTemp,Display,TEXT("FUGA_VIDEO_PROBE %s=%g"),Name,Var->GetFloat());
        }},
        {13.f,[Path](AFugaGallery&){
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".hud.png"),true,false);
        }},
        {14.f,[](AFugaGallery& G){ UKismetSystemLibrary::QuitGame(&G,&G,EQuitPreference::Quit,false); }},
    };
    for (const FStep& Step : Steps)
    {
        FTimerHandle Handle;
        GetWorldTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(this,[this,Run=Step.Run](){ Run(*this); }),Step.At,false);
    }
}
#endif
