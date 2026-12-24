#if !UE_BUILD_SHIPPING
#include "ShadyportGallery.h"
#include "ShadyportCrosshair.h"
#include "ShadyportSettingsPanel.h"
#include "Engine/World.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Math/RandomStream.h"
#include "Misc/ConfigCacheIni.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
    using namespace ShadyportCrosshair;

    // Codes survive the round trip and a chat message. Damaged ones are refused.
    bool CodesPass()
    {
        FRandomStream Random(1512);
        const auto Colour=[&]{ return FColor(uint8(Random.RandRange(0,255)),uint8(Random.RandRange(0,255)),
            uint8(Random.RandRange(0,255)),uint8(Random.RandRange(0,255))); };
        for (int32 N=0;N<500;++N)
        {
            FStyle S;
            S.Shape=EShape(Random.RandRange(0,int32(EShape::Count)-1));
            S.Motion=EMotion(Random.RandRange(0,int32(EMotion::Count)-1));
            S.Outline=EOutline(Random.RandRange(0,int32(EOutline::Count)-1));
            S.bCentreDot=Random.RandRange(0,1)!=0;
            S.bTee=Random.RandRange(0,1)!=0;
            S.bAllyWarning=Random.RandRange(0,1)!=0;
            S.bAimCross=Random.RandRange(0,1)!=0;
            S.Length=Random.RandRange(0,MaxLength);
            S.Thickness=Random.RandRange(1,MaxThickness);
            S.Gap=Random.RandRange(MinGap,MaxGap);
            S.DotSize=Random.RandRange(MinSize/SizeStep,MaxSize/SizeStep)*SizeStep;
            S.AimSize=Random.RandRange(MinSize/SizeStep,MaxSize/SizeStep)*SizeStep;
            S.Color=Colour();
            S.OutlineColor=Colour();
            S.AimColor=Colour();
            const FString Code=S.Encode();
            FStyle Back;
            if (Code.Len()!=40 || !FStyle::Decode(TEXT("Usa a minha do Shadyport: ")+Code.ToLower()+TEXT(" :)"),Back)) return false;
            if (Back.Shape!=S.Shape || Back.Motion!=S.Motion || Back.Outline!=S.Outline || Back.bCentreDot!=S.bCentreDot ||
                Back.bTee!=S.bTee || Back.bAllyWarning!=S.bAllyWarning || Back.bAimCross!=S.bAimCross ||
                Back.Length!=S.Length || Back.Thickness!=S.Thickness || Back.Gap!=S.Gap || Back.DotSize!=S.DotSize ||
                Back.AimSize!=S.AimSize || Back.Color!=S.Color || Back.OutlineColor!=S.OutlineColor || Back.AimColor!=S.AimColor) return false;
            FString Broken=Code;
            const int32 At=Random.RandRange(4,38);
            Broken[At]=Broken[At]=='7' ? TCHAR('8') : TCHAR('7');
            if (FStyle::Decode(Broken,Back) || FStyle::Decode(Code.LeftChop(1),Back)) return false;
        }
        FStyle None;
        return !FStyle::Decode(TEXT(""),None) && !FStyle::Decode(TEXT("CSGO-O4Jsi-V36wY-rTMGK-9w7qF-jQ8WB"),None);
    }
}

// -ShadyportCrosshairProbe=<path>: edits the crosshair through the real regions of the Mira page, checks
// the saved file and captures each state. Needs its own -UserDir. Never touches the clipboard.
void AShadyportGallery::CrosshairProbe(const FString& Path)
{
    using namespace ShadyportCrosshairPage;
    struct FStep { float At; TFunction<void(AShadyportGallery&)> Run; };
    const auto Shot=[Path](const TCHAR* Name){ FScreenshotRequest::RequestScreenshot(Path+TEXT(".")+Name+TEXT(".png"),true,false); };
    const auto Report=[](const TCHAR* Name,bool bPass){ UE_LOG(LogTemp,Display,TEXT("SHADYPORT_CROSSHAIR %s %s"),Name,bPass ? TEXT("PASS") : TEXT("FAIL")); };
    const auto Click=[](AShadyportGallery& G,int32 Item,float Across=.5f)
    {
        G.SettingsTouch(G.SettingsPanel.Crosshair.Spot(Item,Across),true);
    };
    const TArray<FStep> Steps={
        {1.5f,[Report](AShadyportGallery& G){
            Report(TEXT("codes"),CodesPass());
            Report(TEXT("default"),Current()==FStyle());
            G.ProbeSettings();
            using namespace ShadyportSettingsPanel;
            G.SettingsTouch(SectionArea(EPage::Crosshair).GetCenter(),true);
            Report(TEXT("tab"),G.SettingsPanel.OnCrosshair());
        }},
        {2.f,[Shot](AShadyportGallery&){ Shot(TEXT("original")); }},
        {2.4f,[Report,Click](AShadyportGallery& G){
            Click(G,Shape,.25f);     // second of the five knob positions
            Report(TEXT("shape"),Current().Shape==EShape::Cross);
            Click(G,Motion,.95f);
            Report(TEXT("motion"),Current().Motion==EMotion::Dynamic);
            // Press on the slider, drag far past the end and back to the middle.
            Click(G,Length,.6f);
            const bool bDrag=G.SettingsPanel.Dragging();
            G.SettingsTouch(FVector2D(1900,40),false);
            const bool bEnd=Current().Length==MaxLength;
            G.SettingsTouch(G.SettingsPanel.Crosshair.Spot(Length,20.f/MaxLength),false);
            G.SettingsRelease();
            G.SettingsTouch(FVector2D(600,G.SettingsPanel.Crosshair.Area(Thickness).GetCenter().Y),false);
            Report(TEXT("slider"),bDrag && bEnd && Current().Length==20 && !G.SettingsPanel.Dragging());
            // The pointer now rests on Espessura.
            G.Action(EKeys::Right);
            Report(TEXT("keyboard"),Current().Thickness==3 && Current().Length==20);
            Click(G,CentreDot);
            Report(TEXT("toggle"),Current().bCentreDot);
        }},
        {3.f,[Shot](AShadyportGallery&){ Shot(TEXT("cruz")); }},
        {3.4f,[Report,Click](AShadyportGallery& G){
            Click(G,Colour);
            Report(TEXT("picker"),G.SettingsPanel.Crosshair.Picking());
            for (const FKey& Key : {EKeys::F,EKeys::F,EKeys::Three,EKeys::D,EKeys::NumPadZero,EKeys::Zero}) G.Action(Key);
            Report(TEXT("hex"),Current().Color==FColor(0xff,0x3d,0));
            const FBox2D R=G.SettingsPanel.Crosshair.Area(Plane);
            G.SettingsTouch(R.Min+FVector2D(1,1),true);
            G.SettingsTouch(FVector2D(R.Max.X+200,R.Min.Y-200),false);
            G.SettingsRelease();
            const FColor C=Current().Color;
            Report(TEXT("plane"),C.R==255 && C.B==0);
            G.SettingsTouch(FVector2D(R.Min.X+R.GetSize().X*.8,R.Min.Y+30),true);
            G.SettingsRelease();
        }},
        {4.f,[Shot](AShadyportGallery&){ Shot(TEXT("cor")); }},
        {4.4f,[Report,Click](AShadyportGallery& G){
            G.Action(EKeys::Escape);
            Report(TEXT("escape"),G.bSettings && !G.SettingsPanel.Crosshair.Picking());
            const FStyle Mine=Current();
            Click(G,Stored);
            FStyle Saved;
            Report(TEXT("store"),ReadSlot(0,Saved) && Saved==Mine);
            Click(G,Preset+1);
            Report(TEXT("preset"),Current()==Presets()[1].Style);
            Click(G,Undo);
            Report(TEXT("undo"),Current()==Mine);
            Click(G,Preset+1);
            auto& Editor=G.SettingsPanel.Crosshair;
            const bool bRefused=!Editor.Import(TEXT("Shadyport nada de jeito")) && Current()==Presets()[1].Style && Editor.bWarning;
            Report(TEXT("import"),bRefused && Editor.Import(TEXT("toma: ")+Mine.Encode()) && Current()==Mine);
            Click(G,Stored);
            Click(G,Preset+1);
            Click(G,ShadyportCrosshairPage::Zoom);
            FString Code;
            GConfig->GetString(ShadyportSettings::Section,TEXT("Crosshair"),Code,GGameUserSettingsIni);
            Report(TEXT("saved"),Code==Presets()[1].Style.Encode());
        }},
        {5.4f,[Shot](AShadyportGallery&){ Shot(TEXT("quadrante")); }},
        {5.8f,[Click](AShadyportGallery& G){ Click(G,Shape,.95f); Click(G,Outline,.95f); Click(G,Backdrop); }},
        {6.4f,[Shot](AShadyportGallery&){ Shot(TEXT("quadrado")); }},
        {6.8f,[Report,Click](AShadyportGallery& G){
            Click(G,ShadyportCrosshairPage::Reset);
            Report(TEXT("reset"),Current()==FStyle());
            // The crosshair at the wheel starts on, switches from its row and is written to the file.
            int32 Row=INDEX_NONE;
            for (int32 I=0;I<ShadyportSettingsPanel::SettingCount;++I)
                if (ShadyportSettingsPanel::General[I]==EShadyportSetting::DrivingCrosshair) { Row=I; break; }
            bool bSaved=true;
            const bool bStart=ShadyportSettings::DrivingCrosshair();
            const bool bOff=Row!=INDEX_NONE && G.Prefs.Step(ShadyportSettingsPanel::General[Row],1,G.GetWorld()) && !ShadyportSettings::DrivingCrosshair();
            GConfig->GetBool(ShadyportSettings::Section,TEXT("DrivingCrosshair"),bSaved,GGameUserSettingsIni);
            Report(TEXT("driving"),bStart && bOff && !bSaved && G.Prefs.Step(EShadyportSetting::DrivingCrosshair,1,G.GetWorld()) &&
                ShadyportSettings::DrivingCrosshair());
        }},
        {7.6f,[Report](AShadyportGallery& G){
            G.Action(EKeys::Tab);
            Report(TEXT("next"),!G.SettingsPanel.OnCrosshair());
            using namespace ShadyportSettingsPanel;
            G.SettingsTouch(SectionArea(EPage::Audio).GetCenter(),true);
            G.Action(EKeys::PageDown);
            const int32 Id=G.SettingsPanel.Setting(0);
            const bool bDefault=Id!=INDEX_NONE && General[Id]==EShadyportSetting::VisualSoundEffects &&
                !G.Prefs.Enabled(EShadyportSetting::VisualSoundEffects);
            if (bDefault)
            {
                G.SettingsTouch(ShadyportSettingsPlane::RowArea(G.SettingsPanel.RowY(0)).GetCenter(),true);
                // Off, crosshair, compass and icons, one step per press, and back to off.
                bool bGood=true;
                const auto Press=[&](const FKey& Key,int32 Style)
                {
                    G.Action(Key);
                    int32 Saved=INDEX_NONE;
                    GConfig->GetInt(ShadyportSettings::Section,TEXT("VisualSoundStyle"),Saved,GGameUserSettingsIni);
                    bGood&=int32(ShadyportSettings::SoundStyle())==Style && Saved==Style;
                };
                for (int32 Style : {1,2,3,3}) Press(EKeys::Right,Style);
                for (int32 Style : {2,1,0}) Press(EKeys::Left,Style);
                Report(TEXT("visualSoundEffects"),bGood && !ShadyportSettings::VisualSoundEffects());
            }
            else Report(TEXT("visualSoundEffects"),false);
        }},
        {8.1f,[Shot](AShadyportGallery&){ Shot(TEXT("audio-accessibility")); }},
        {8.6f,[Report](AShadyportGallery& G){
            G.Action(EKeys::Escape);
            Report(TEXT("closed"),!G.bSettings);
        }},
        {9.f,[](AShadyportGallery& G){ UKismetSystemLibrary::QuitGame(&G,&G,EQuitPreference::Quit,false); }},
    };
    for (const FStep& Step : Steps)
    {
        FTimerHandle Handle;
        GetWorldTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(this,[this,Run=Step.Run](){ Run(*this); }),Step.At,false);
    }
}
#endif
