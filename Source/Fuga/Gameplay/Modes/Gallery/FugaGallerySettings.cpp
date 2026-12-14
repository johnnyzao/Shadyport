#include "FugaGallery.h"
#include "FugaMenu.h"
#include "FugaSettingsPanel.h"
#include "FugaSfx.h"
#include "Engine/World.h"

void AFugaGallery::OpenSettings()
{
    bSettings=true;
    Prefs=FugaSettings::FValues();
    Prefs.Load();
    PingChoice=FugaSettings::LoadPing();
    SettingsPanel.Open(FugaSettingsPanel::EContext::Menu);
    UE_LOG(LogTemp,Display,TEXT("FUGA_MENU settings=1 keys=%d"),FugaKeys::Count);
}

FString AFugaGallery::PingName() const { return FugaSettings::PingName(PingChoice); }

bool AFugaGallery::SettingsStep(int32 StepRow,int32 Direction)
{
    if (StepRow==FugaSettingsPanel::PingRow)
    {
        PingChoice=(PingChoice+Direction+3)%3;
        FugaSettings::SavePing(PingChoice);
        return true;
    }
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
    const EResult Result=SettingsPanel.Point(Position,bClick,Prefs,[this](int32 StepRow,int32 Direction){ return SettingsStep(StepRow,Direction); });
    if (Result==EResult::Back)
    {
        bSettings=false;
        MenuRow=FugaMenu::Settings;
        FugaSfx::MenuCue(this,false);
        return;
    }
    Answer(*this,Result);
}

#if !UE_BUILD_SHIPPING
#include "TimerManager.h"
#include "UnrealClient.h"
#include "Kismet/KismetSystemLibrary.h"

// -FugaSettingsProbe=<path>: opens Definições from the menu row, rejects a reserved key,
// swaps two actions, captures both states and restores the defaults. The probe never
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
        {3.0f,[Path](AFugaGallery& G){
            G.Action(EKeys::Tab);
            G.Action(EKeys::Enter);
            G.Action(EKeys::M);
            UE_LOG(LogTemp,Display,TEXT("FUGA_MENU_KEYS reserved=%d capture=%d"),int32(G.SettingsPanel.Keys.bWarning),int32(G.SettingsPanel.Keys.bCapture));
            FScreenshotRequest::RequestScreenshot(Path+TEXT(".reservada.png"),true,false);
        }},
        {3.8f,[Path](AFugaGallery& G){
            G.Action(EKeys::S);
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
#endif
