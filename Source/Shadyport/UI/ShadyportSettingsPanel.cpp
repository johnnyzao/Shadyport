#include "ShadyportSettingsPanel.h"
#include "ShadyportFonts.h"
#include "ShadyportText.h"
#include "ShadyportSfx.h"
#include "ShadyportDrumMenu.h"
#include "ShadyportTide.h"
#include "ShadyportNametags.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

namespace ShadyportSettingsPanel
{
    namespace
    {
        constexpr float BackWidth=128,BackHeight=56,BackTop=30;
        constexpr float BackLeft=GeneralLeft+GeneralWidth-BackWidth;
        struct FSection
        {
            const TCHAR* Name;
            int32 Rows[8]={-1,-1,-1,-1,-1,-1,-1,-1};
        };
        constexpr FSection Sections[]={
            {TEXT("General"),{3,4,34,35,46,-1,-1,-1}},
            {TEXT("VIDEO"),{12,13,14,15,16,-1,-1,-1}},
            {TEXT("Controls"),{1,45,4,34,-1,-1,-1,-1}},
            {TEXT("Audio"),{0,5,6,7,8,9,10,3}},
            {TEXT("Keys"),{-1,-1,-1,-1,-1,-1,-1,-1}},
            {TEXT("Crosshair"),{-1,-1,-1,-1,-1,-1,-1,-1}}
        };
        constexpr FSection Video[]={
            Sections[int32(EPage::Graphics)],
            {TEXT("Quality"),{18,19,20,21,22,23,24,25}},
            {TEXT("Image"),{28,27,33,29,26,30,31,32}},
            {TEXT("HUD and camera"),{17,11,-1,-1,-1,-1,-1,-1}}
        };
        // Settings → General also holds the nametags and the guild emblem.
        constexpr FSection Match[]={
            Sections[int32(EPage::General)],
            {TEXT("Nametags"),{36,37,38,39,-1,-1,-1,-1}},
            {TEXT("Guild emblem"),{40,41,42,43,44,-1,-1,-1}}
        };
        TConstArrayView<FSection> Groups(EPage Page)
        {
            if (Page==EPage::Graphics) return Video;
            if (Page==EPage::General) return Match;
            return {};
        }
        const TCHAR* GroupName(EPage Page,int32 I)
        {
            return I ? Groups(Page)[I].Name : Page==EPage::Graphics ? TEXT("Display") : TEXT("General");
        }
        constexpr float GroupWidth=220;
        EPage LastPage=EPage::General;
        uint8 LastVideoGroup=0;
        int32 InfoHover=INDEX_NONE;
        int32 InfoPin=INDEX_NONE;
        void ClearInfo() { InfoHover=INDEX_NONE; InfoPin=INDEX_NONE; }

        const TCHAR* InfoText(EShadyportSetting Setting)
        {
            switch (Setting)
            {
            case EShadyportSetting::Confirmation:
                return TEXT("Plays a short audio cue when a shot hits or confirms an elimination.");
            case EShadyportSetting::AimBehavior:
                return TEXT("Hold keeps aiming while the button is pressed. Toggle switches aim on and off with each press.");
            case EShadyportSetting::AutoReload:
                return TEXT("Starts reloading automatically when you try to fire with an empty magazine.");
            case EShadyportSetting::NametagNames:
                return TEXT("Shows the player's name and guild tag when you aim at them. Without aim, only a dot is shown.");
            case EShadyportSetting::ColorVision:
                return TEXT("Adjusts friend and enemy palettes for colour blindness, turns the enemy dot into a triangle and the friend dot into a ring.");
            case EShadyportSetting::Guild:
                return TEXT("Chooses the guild tag and emblem shown on your nametag. Press Enter here to paste a shared CLA1 code.");
            case EShadyportSetting::Borderless:
                return TEXT("Fills the screen in a borderless window, making Alt-Tab faster than exclusive fullscreen.");
            case EShadyportSetting::VSync:
                return TEXT("Syncs frames to your monitor refresh rate to prevent screen tearing, at the cost of slight input latency.");
            case EShadyportSetting::FrameCap:
                return TEXT("Caps frame rate to steady frame pacing and reduce GPU heat and noise. Unlimited runs freely.");
            case EShadyportSetting::RenderScale:
                return TEXT("Changes the internal 3D resolution without blurring menus or the HUD. Lower values improve FPS.");
            case EShadyportSetting::Texture:
                return TEXT("Detail of world and character surfaces. Higher levels use more video memory (VRAM) with little FPS cost.");
            case EShadyportSetting::Shadow:
                return TEXT("Controls shadow sharpness and draw distance. Lowering it is one of the best ways to gain FPS.");
            case EShadyportSetting::ViewDistance:
                return TEXT("Sets how far objects and world details remain visible before simplifying or disappearing.");
            case EShadyportSetting::Shading:
                return TEXT("Controls global illumination and surface shading detail. Has a major impact on GPU performance.");
            case EShadyportSetting::Method:
                return TEXT("Smooths jagged edges. FXAA is lightest, TAA is smoother, and TSR reconstructs more detail at a higher GPU cost.");
            case EShadyportSetting::AntiAliasing:
                return TEXT("Adjusts the precision and temporal stability of the chosen anti-aliasing method.");
            case EShadyportSetting::Anisotropy:
                return TEXT("Keeps textures sharp when viewed at shallow angles, like roads and walls, with minimal performance cost.");
            case EShadyportSetting::Sharpness:
                return TEXT("Enhances edges and fine detail after anti-aliasing. High values can create halos around outlines.");
            case EShadyportSetting::PostProcessing:
                return TEXT("Controls final image effects such as ambient occlusion, auto-exposure, and colour grading.");
            case EShadyportSetting::Blur:
                return TEXT("Blurs the image during fast camera turns. Turning it off improves clarity in combat.");
            case EShadyportSetting::Bloom:
                return TEXT("Adds a soft glow around bright lights and intense reflections.");
            case EShadyportSetting::Dof:
                return TEXT("Blurs areas outside the camera's focal plane for a cinematic look.");
            case EShadyportSetting::HudScale:
                return TEXT("Scales on-screen match elements such as health, ammo, and alerts without affecting menus.");
            case EShadyportSetting::Shoulder:
                return TEXT("Sets your default over-the-shoulder camera side. You can still swap sides mid-match with the switch shoulder key.");
            case EShadyportSetting::ScopeSensitivity:
                return TEXT("Mouse multiplier when looking through a sniper scope. At 1.00, aim slows down in proportion to the zoom.");
            default:
                return nullptr;
            }
        }

        struct FInfoBox { float X,Y,Size; };
        FInfoBox InfoRect(int32 Index,int32 Count,EShadyportSetting Setting)
        {
            const bool Compact=Count>5;
            const float Top=Compact ? GeneralTop+Index*40.f : GeneralRowTop(Index,Count);
            const float Y=Top+(Compact ? -2.f : Count>4 ? 13.f : Count>3 ? 18.f : 26.f);
            const float FontSize=Compact ? 15.f : 17.f;
            const FString Label=ShadyportText::Show(ShadyportSettings::FValues::Label(Setting));
            const auto Face=ShadyportType::Face(FName("Bold"));
            const auto Font=ShadyportType::Font(Face,FontSize);
            const float LabelW=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Label,Font).X;
            const float Size=Compact ? 17.f : 19.f;
            const float LabelY=Compact ? Top+7.f : Y+6.f;
            return {GeneralLeft+28.f+LabelW+10.f,LabelY+(Compact ? 2.f : 3.f),Size};
        }

        TArray<FString> WrapLines(const FString& Text,const FSlateFontInfo& Font,float MaxWidth)
        {
            auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
            TArray<FString> Words;
            Text.ParseIntoArrayWS(Words);
            TArray<FString> Lines;
            FString Line;
            for (const FString& Word : Words)
            {
                const FString Candidate=Line.IsEmpty() ? Word : Line+TEXT(" ")+Word;
                if (!Line.IsEmpty() && Measure->Measure(Candidate,Font).X>MaxWidth)
                {
                    Lines.Add(Line);
                    Line=Word;
                }
                else Line=Candidate;
            }
            if (!Line.IsEmpty()) Lines.Add(Line);
            return Lines;
        }
        const FSection& Current(const FPanel& Panel)
        {
            const auto List=Groups(Panel.Page);
            return Panel.VideoGroup<List.Num() ? List[Panel.VideoGroup] : Sections[int32(Panel.Page)];
        }
        static_assert(UE_ARRAY_COUNT(Sections)==int32(EPage::Count));
        static_assert(General[11]==EShadyportSetting::Shoulder && General[12]==EShadyportSetting::Resolution && General[13]==EShadyportSetting::Borderless);
        static_assert(General[34]==EShadyportSetting::AutoReload && General[35]==EShadyportSetting::Language);
        static_assert(General[36]==EShadyportSetting::NametagNames && General[40]==EShadyportSetting::Guild && General[44]==EShadyportSetting::GuildColor);
        static_assert(General[45]==EShadyportSetting::ScopeSensitivity);
        // Rows drawn as choice buttons: Ombro (Right, Left).
        bool IsChoice(int32 Row)
        {
            return Row>=0 && Row<SettingCount && General[Row]==EShadyportSetting::Shoulder;
        }
        int32 Chosen(const ShadyportSettings::FValues& Prefs)
        {
            return int32(Prefs.ShoulderMode);
        }
        EResult Result(ShadyportCrosshairPage::EAnswer Answer)
        {
            using ShadyportCrosshairPage::EAnswer;
            switch (Answer)
            {
            case EAnswer::Moved: return EResult::Moved;
            case EAnswer::Changed: return EResult::Changed;
            case EAnswer::Slid: return EResult::Slid;
            case EAnswer::Exit: return EResult::ExitToMenu;
            default: return EResult::None;
            }
        }
    }

    bool IsToggle(int32 Row)
    {
        if (Row<0 || Row>=SettingCount) return false;
        const EShadyportSetting Setting=General[Row];
        return Setting==EShadyportSetting::ConfirmDelete || Setting==EShadyportSetting::Confirmation || Setting==EShadyportSetting::AimBehavior ||
            Setting==EShadyportSetting::AutoReload || Setting==EShadyportSetting::Borderless ||
            Setting==EShadyportSetting::VSync || Setting==EShadyportSetting::Bloom || Setting==EShadyportSetting::Dof ||
            Setting==EShadyportSetting::NametagNames;
    }

    bool IsSlider(int32 Row)
    {
        return Row>=0 && Row<SettingCount && ShadyportSettings::FValues::IsRange(General[Row]);
    }

    EResult FPanel::Release()
    {
        if (Crosshair.Release()) return EResult::Changed;
        if (!Dragging()) return EResult::None;
        DragRow=INDEX_NONE;
        ShadyportSettings::Save();
        return EResult::Changed;
    }

    void FPanel::Select(EPage InPage)
    {
        Release();
        ClearInfo();
        Crosshair.Dismiss();
        Page=InPage;
        VideoGroup=0;
        Row=0;
        LastPage=Page;
        LastVideoGroup=VideoGroup;
    }

    int32 FPanel::Count() const
    {
        int32 N=0;
        for (int32 Id : Current(*this).Rows) if (Id>=0) ++N;
        return N;
    }

    void FPanel::Open(EContext InContext)
    {
        Release();
        ClearInfo();
        Crosshair.Dismiss();
        Context=InContext;
        Page=LastPage;
        VideoGroup=LastVideoGroup<Groups(Page).Num() ? LastVideoGroup : 0;
        Row=0;
        Scroll=0;
        bResetPrompt=false;
        Keys.Open();
        Crosshair.Open();
    }

    EResult FPanel::Input(const FKey& Key,bool bRepeat,const ShadyportSettings::FValues& Prefs,FStep Step)
    {
        Release();
        if (bResetPrompt)
        {
            if (bRepeat) return EResult::None;
            if (Key==EKeys::Escape) { bResetPrompt=false; return EResult::Moved; }
            if (Key!=EKeys::Enter) return EResult::None;
            bResetPrompt=false;
            Keys.ResetAll();
            return EResult::Changed;
        }
        if (Keys.bCapture)
        {
            if (bRepeat) return EResult::None;
            const bool bCancel=Key==EKeys::Escape && Keys.Action()!=EShadyportAction::Menu;
            Keys.Capture(Key);
            return bCancel || Keys.bCapture || Keys.bWarning ? EResult::Moved : EResult::Changed;
        }
        const bool bArrow=Key==EKeys::Up || Key==EKeys::Down || Key==EKeys::Left || Key==EKeys::Right;
        if (bRepeat && !bArrow) return EResult::None;
        const bool bConfirm=Key==EKeys::Enter || Key==EKeys::SpaceBar;
        if (Key==EKeys::Escape)
        {
            if (InfoPin!=INDEX_NONE) { InfoPin=INDEX_NONE; return EResult::Moved; }
            return OnCrosshair() && Crosshair.Dismiss() ? EResult::Moved : EResult::Back;
        }
        if (Groups(Page).Num()>1 && (Key==EKeys::PageUp || Key==EKeys::PageDown))
        {
            const int32 N=Groups(Page).Num();
            VideoGroup=(VideoGroup+N+(Key==EKeys::PageDown ? 1 : -1))%N;
            LastVideoGroup=VideoGroup;
            ClearInfo();
            Row=0;
            return EResult::Moved;
        }
        if (Key==EKeys::Tab)
        {
            Select(EPage((int32(Page)+1)%int32(EPage::Count)));
            return EResult::Moved;
        }
        if (OnCrosshair()) return Result(Crosshair.Input(Key,bRepeat,Context==EContext::Match));
        if (OnKeys())
        {
            if (Key==EKeys::MouseScrollDown || Key==EKeys::MouseScrollUp)
            {
                Scroll=FMath::Clamp(Scroll+(Key==EKeys::MouseScrollDown ? 2 : -2),0,MaxScroll);
                if (Keys.IsAction() && (KeyLine(Keys.Row)<Scroll || KeyLine(Keys.Row)>=Scroll+16))
                {
                    Keys.Row=Scroll>=15 ? 30 : Scroll;
                    Keys.bAlt=false;
                }
                return EResult::Moved;
            }
            if (bArrow)
            {
                Keys.Move(Key,KeyExtras);
                if (Keys.IsAction()) Scroll=FMath::Clamp(Scroll,KeyLine(Keys.Row)-15,FMath::Min(MaxScroll,KeyLine(Keys.Row)));
                return EResult::Moved;
            }
            if (bConfirm)
            {
                if (Keys.IsAction()) { Keys.Begin(); return EResult::Moved; }
                if (Keys.Row==ShadyportKeys::Count) { bResetPrompt=!ShadyportKeys::IsDefault(); return EResult::Moved; }
                return EResult::Back;
            }
            if ((Key==EKeys::BackSpace || Key==EKeys::Delete) && Keys.IsAction())
            {
                if (Key==EKeys::Delete) Keys.Clear();
                else Keys.ResetRow();
                return EResult::Changed;
            }
            return EResult::None;
        }
        if (Key==EKeys::Up || Key==EKeys::Down)
        {
            const int32 Total=Count()+(Context==EContext::Match ? 1 : 0);
            Row=(Row+Total+(Key==EKeys::Down ? 1 : -1))%Total;
            ClearInfo();
            return EResult::Moved;
        }
        if (ExitSelected()) return bConfirm ? EResult::ExitToMenu : EResult::None;
        const int32 Id=Current(*this).Rows[Row];
        if (Key==EKeys::I && Id>=0 && Id<SettingCount && InfoText(General[Id]))
        {
            InfoPin=InfoPin==Row ? INDEX_NONE : Row;
            return EResult::Moved;
        }
        const bool bToggle=IsToggle(Id);
        // Enter on Guild pastes a CLA1 code shared by another player.
        if (bConfirm && Id>=0 && Id<SettingCount && General[Id]==EShadyportSetting::Guild)
            return Step(Id,0) ? EResult::Changed : EResult::None;
        int32 Direction=0;
        if (Key==EKeys::Left) Direction=-1;
        else if (Key==EKeys::Right || (bConfirm && (bToggle || IsChoice(Id)))) Direction=1;
        if (!Direction || (bRepeat && (bToggle || IsChoice(Id)))) return EResult::None;
        return Step(Id,Direction) ? EResult::Changed : EResult::None;
    }

    EResult FPanel::Point(FVector2D P,bool bClick,const ShadyportSettings::FValues& Prefs,FStep Step,FSlide Slide)
    {
        const auto Follow=[&]
        {
            return Slide(DragRow,FMath::Clamp(float(P.X-GeneralLeft-SliderLeft)/SliderWidth,0.f,1.f)) ? EResult::Slid : EResult::None;
        };
        if (DragRow!=INDEX_NONE)
        {
            if (!bClick) return Follow();
            Release();
        }
        const auto Hit=[&](float X,float Y,float W,float H)
        {
            return P.X>=X && P.X<X+W && P.Y>=Y && P.Y<Y+H;
        };
        if (Keys.bConfirm || bResetPrompt)
        {
            const auto Modal=ShadyportTide::Centered(1280,720);
            if (bClick && Modal.Button(false).Contains(P)) return Input(EKeys::Escape,false,Prefs,Step);
            if (bClick && Modal.Button(true).Contains(P)) return Input(EKeys::Enter,false,Prefs,Step);
            return EResult::None;
        }
        if (Keys.bCapture) return EResult::None;
        if (bClick)
        {
            if (Groups(Page).Num()>1)
                for (int32 I=0;I<Groups(Page).Num();++I)
                    if (Hit(GeneralLeft+GroupWidth*I,174,GroupWidth-8,40))
                    {
                        VideoGroup=I;
                        LastVideoGroup=VideoGroup;
                        ClearInfo();
                        Row=0;
                        return EResult::Moved;
                    }
            if (Hit(BackLeft,BackTop,BackWidth,BackHeight)) return EResult::Back;
            for (int32 I=0;I<int32(EPage::Count);++I)
                if (Hit(TabLeft(EPage(I)),TabTop,TabWidth,TabHeight))
                {
                    Select(EPage(I));
                    return EResult::Moved;
                }
        }
        if (OnCrosshair()) return Result(Crosshair.Point(P,bClick,Context==EContext::Match));
        if (OnKeys())
        {
            if (bClick && Hit(535,35,210,48))
            {
                Scroll=Scroll==MaxScroll ? 0 : MaxScroll;
                Keys.Row=Scroll ? 30 : 0;
                Keys.bAlt=false;
                return EResult::Moved;
            }
            for (int32 I=0;I<ShadyportKeys::Count+KeyExtras;++I)
            {
                const bool Extra=I>=ShadyportKeys::Count;
                const float X=Extra ? (I==ShadyportKeys::Count ? 80.f : 652.f) : KeyLeft(I);
                const int32 Visible=Extra ? 0 : KeyLine(I)-Scroll;
                if (Visible<0 || Visible>=16 || !Hit(X,Extra ? ExtraTop : KeyTop+Visible*KeyStep,KeyWidth,Extra ? ExtraHeight : KeyHeight)) continue;
                const bool Alt=!Extra && P.X>=ChipLeft(X,true);
                if (!Extra && (P.X>=ChipLeft(X,Alt)+ChipWidth)) return EResult::None;
                const bool Changed=Keys.Row!=I || Keys.bAlt!=Alt;
                Keys.Row=I;
                Keys.bAlt=Alt;
                if (!bClick) return Changed ? EResult::Moved : EResult::None;
                if (!Extra && P.X>=ChipLeft(X,Alt)+ChipWidth-23 && ShadyportKeys::Get(Keys.Action(),Alt).IsValid())
                    return Input(EKeys::Delete,false,Prefs,Step);
                return Input(EKeys::Enter,false,Prefs,Step);
            }
            return EResult::None;
        }
        InfoHover=INDEX_NONE;
        int32 Index=INDEX_NONE;
        for (int32 I=0;I<Count();++I)
            if (Hit(GeneralLeft,Count()>5 ? GeneralTop+I*40.f : GeneralRowTop(I,Count()),GeneralWidth,Count()>5 ? 38.f : GeneralRowHeight(Count()))) Index=I;
        if (Context==EContext::Match && Hit(80,ExitTop,360,ExitHeight)) Index=Count();
        if (Index==INDEX_NONE)
        {
            if (bClick) InfoPin=INDEX_NONE;
            return EResult::None;
        }
        const bool Changed=Row!=Index;
        Row=Index;
        if (Row<Count())
        {
            const int32 Id=Current(*this).Rows[Row];
            if (Id>=0 && Id<SettingCount && InfoText(General[Id]))
            {
                const FInfoBox B=InfoRect(Row,Count(),General[Id]);
                if (Hit(B.X-4.f,B.Y-4.f,B.Size+8.f,B.Size+8.f))
                {
                    InfoHover=Row;
                    if (bClick)
                    {
                        InfoPin=InfoPin==Row ? INDEX_NONE : Row;
                        return EResult::Moved;
                    }
                    return Changed ? EResult::Moved : EResult::None;
                }
            }
        }
        if (!bClick) return Changed ? EResult::Moved : EResult::None;
        InfoPin=INDEX_NONE;
        if (ExitSelected()) return EResult::ExitToMenu;
        const int32 Id=Current(*this).Rows[Row];
        if (IsChoice(Id))
        {
            const int32 Count=ShadyportSettings::ShoulderModeCount;
            constexpr float ChoiceStep=150.f,ChoiceWidth=144.f;
            const float X=P.X-GeneralLeft-StepperLeft;
            if (X<0) return EResult::Moved;
            const int32 Choice=FMath::FloorToInt(X/ChoiceStep);
            if (Choice>=Count || X-Choice*ChoiceStep>=ChoiceWidth) return EResult::Moved;
            const int32 Direction=Choice-Chosen(Prefs);
            return Direction && Step(Id,Direction) ? EResult::Changed : EResult::Moved;
        }
        if (IsToggle(Id)) return Step(Id,1) ? EResult::Changed : EResult::None;
        if (IsSlider(Id))
        {
            const float Along=P.X-GeneralLeft-SliderLeft;
            if (Along<-SliderGrip || Along>SliderWidth+SliderGrip) return EResult::Moved;
            DragRow=Id;
            return Follow();
        }
        if (P.X<GeneralLeft+StepperLeft-10.f) return EResult::Moved;
        return Step(Id,P.X<GeneralLeft+StepperCentre ? -1 : 1) ? EResult::Changed : EResult::None;
    }

    void Sound(const UObject* Owner,const FPanel& Panel,EResult Result)
    {
        using ShadyportSfx::EMenu;
        static EPage Page=EPage::Count;
        static uint8 Group=0;
        const bool bTab=Page!=EPage::Count && (Page!=Panel.Page || Group!=Panel.VideoGroup);
        Page=Panel.Page;
        Group=Panel.VideoGroup;
        if (Result==EResult::None) return;
        const int32 Id=!Panel.OnKeys() && !Panel.OnCrosshair() && Panel.Row<Panel.Count() ? Current(Panel).Rows[Panel.Row] : INDEX_NONE;
        ShadyportSfx::Menu(Owner,bTab ? EMenu::Tab : Result==EResult::Moved ? EMenu::Move :
            Result==EResult::Slid || IsSlider(Id) ? EMenu::Value : EMenu::Latch);
    }

    namespace
    {
        // Samples beside the Nametags and Guild emblem rows: the dot, the stamped tag and the emblem at 16, 24 and 32 px.
        int32 PaintNametags(bool bEmblem,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer,float S,FVector2f Origin)
        {
            using namespace ShadyportGuildEmblem;
            const auto& Own=ShadyportNametags::Prefs();
            const FLinearColor White=FLinearColor::White,Fog=FLinearColor::FromSRGBColor(FColor(168,189,208));
            const FLinearColor Ink=FLinearColor::FromSRGBColor(FColor(6,13,24)),Dark=FLinearColor::FromSRGBColor(FColor(12,23,38)).CopyWithNewOpacity(.92f);
            const auto Geo=[&](float X,float Y,float W,float H)
            {
                return G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(S,Origin+FVector2f(X,Y)*S));
            };
            const auto Round=[&](float X,float Y,float W,float H,float Radius,FLinearColor Fill,FLinearColor Outline=FLinearColor::Transparent,float Border=0.f)
            {
                const FSlateRoundedBoxBrush Brush(FLinearColor::White,Radius,Outline,Border);
                FSlateDrawElement::MakeBox(Out,++Layer,Geo(X,Y,W,H),&Brush,ESlateDrawEffect::None,Fill);
            };
            const auto Text=[&](float X,float Y,float Size,const FString& Source,FLinearColor Tint,const FName Typeface=FName("Bold"),float Align=0.f)
            {
                const FString Label=ShadyportText::Show(Source);
                const auto Face=ShadyportType::Face(Typeface);
                const auto Font=ShadyportType::Font(Face,Size);
                if (Align>0.f) X-=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Label,Font).X*Align;
                Y-=ShadyportType::Lift(Face,Size);
                FSlateDrawElement::MakeText(Out,++Layer,Geo(X,Y,680,165),Label,Font,ESlateDrawEffect::None,Tint);
                return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Label,Font).X;
            };
            const auto Lines=[&](TArray<FVector2f> Points,FLinearColor Tint,float Width)
            {
                FSlateDrawElement::MakeLines(Out,++Layer,Geo(0,0,1280,720),MoveTemp(Points),ESlateDrawEffect::None,Tint,true,Width);
            };
            const auto Emblem=[&](const FDesign& D,float CX,float CY,float Size,FLinearColor Line,FLinearColor Accent)
            {
                Layer=ShadyportGuildEmblem::Paint(Out,Layer,G,S,Origin,D,CX,CY,Size,Line,Accent);
            };
            const float PX=640,PY=330;
            if (bEmblem)
            {
                Round(PX-96,PY-96,192,192,12,Dark,FLinearColor::White.CopyWithNewOpacity(.12f),1.f);
                if (!Own.bGuild) { Text(PX,PY-8,14,TEXT("No guild"),Fog,FName("Bold"),.5f); return Layer; }
                Emblem(Own.Guild,PX,PY,150,White,AccentColor(Own.Guild.Color));
                const float Sizes[]={16,24,32};
                for (int32 I=0;I<3;++I)
                {
                    const float CX=PX-64+I*64;
                    Emblem(Own.Guild,CX,PY+136,Sizes[I],White,AccentColor(Own.Guild.Color));
                    Text(CX,PY+160,10,FString::Printf(TEXT("%d px"),int32(Sizes[I])),Fog,FName("Bold"),.5f);
                }
                Text(PX,PY+186,11,TEXT("Enter on Guild pastes a CLA1 code."),Fog,FName("Regular"),.5f);
                return Layer;
            }
            const bool bShapes=Own.Vision!=ShadyportNametags::Normal;
            for (int32 I=0;I<2;++I)
            {
                const bool bFriend=I==0;
                const FLinearColor C(bFriend ? Own.Friend : Own.Enemy);
                const float Y=PY-40+I*110;
                Round(PX-170,Y-40,340,92,10,Dark,FLinearColor::White.CopyWithNewOpacity(.12f),1.f);
                // The dot, as the player sees it without aim.
                const float DX=PX-130,DY=Y+6;
                if (bShapes && !bFriend)
                    for (int32 Row=0;Row<12;++Row)
                    {
                        const float T=Row/11.f,Half=11*(1-T);
                        Lines({FVector2f(DX-Half,DY-8+T*16),FVector2f(DX+Half,DY-8+T*16)},C,1.6f*S);
                    }
                else
                {
                    Round(DX-12,DY-12,24,24,12,Ink.CopyWithNewOpacity(.67f));
                    Round(DX-9,DY-9,18,18,9,C);
                    if (bShapes) Round(DX-4,DY-4,8,8,4,Ink);
                }
                // The stamp under the crosshair.
                float X=PX-92;
                if (Own.bGuild)
                {
                    Emblem(Own.Guild,X+14,DY,28,C,C);
                    X+=36;
                    X+=Text(X,DY-9,15,Own.Guild.Tag,C)+8;
                }
                if (Own.bNames) Text(X,DY-13,22,bFriend ? TEXT("FRIEND") : TEXT("ENEMY"),C,FName("Black"));
                else Text(X,DY-9,13,TEXT("Name hidden"),Fog);
            }
            Text(PX,PY+186,11,TEXT("Colour vision also turns the enemy dot into a triangle."),Fog,FName("Regular"),.5f);
            return Layer;
        }
    }

    int32 Paint(const FView& View,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer)
    {
        const FPanel& Panel=View.Panel;
        const auto& Prefs=View.Prefs;
        const FVector2f ViewSize(G.GetLocalSize());
        const float S=FMath::Max(.01f,FMath::Min(ViewSize.X/1280.f,ViewSize.Y/720.f));
        const FVector2f Origin=(ViewSize-FVector2f(1280,720)*S)*.5f;
        const auto Color=[](uint8 R,uint8 Green,uint8 B,float Alpha=1.f)
        {
            FLinearColor Value=FLinearColor::FromSRGBColor(FColor(R,Green,B));
            Value.A=Alpha;
            return Value;
        };
        // Approved Sal & Cobalto palette (main menu).
        const auto Cobalt=Color(12,23,38);
        const auto Gold=ShadyportDrumMenu::Gold;
        const auto Alert=Color(255,107,61);
        const auto Lime=Color(184,242,90);
        const auto White=Color(255,255,255);
        const auto Fog=Color(168,189,208);
        const auto Dark=Color(12,23,38,.92f);
        const auto Line=Color(255,255,255,.12f);

        const auto Geo=[&](float X,float Y,float W,float H)
        {
            return G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(S,Origin+FVector2f(X,Y)*S));
        };
        const auto Round=[&](float X,float Y,float W,float H,float Radius,FLinearColor Fill,FLinearColor Outline=FLinearColor::Transparent,float Border=0.f)
        {
            const FSlateRoundedBoxBrush Brush(FLinearColor::White,Radius,Outline,Border);
            FSlateDrawElement::MakeBox(Out,++Layer,Geo(X,Y,W,H),&Brush,ESlateDrawEffect::None,Fill);
        };
        const auto Text=[&](float X,float Y,float Size,const FString& Source,FLinearColor Tint,const FName Typeface=FName("Regular"),float Align=0.f)
        {
            const FString Label=ShadyportText::Show(Source);
            if (Tint.A<=.005f) return;
            const auto Face=ShadyportType::Face(Typeface);
            const auto Font=ShadyportType::Font(Face,Size);
            if (Align>0.f) X-=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Label,Font).X*Align;
            Y-=ShadyportType::Lift(Face,Size);
            FSlateDrawElement::MakeText(Out,++Layer,Geo(X,Y,680,165),Label,Font,ESlateDrawEffect::None,Tint);
        };

        if (View.bVeil)
        {
            // Over the live match: the same left readability gradient as the menu, on a cobalt veil.
            const auto Whole=G.ToPaintGeometry(ViewSize,FSlateLayoutTransform());
            FSlateDrawElement::MakeBox(Out,++Layer,Whole,FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Color(6,13,24,.62f));
            FSlateDrawElement::MakeGradient(Out,++Layer,Whole,{
                {FVector2f::ZeroVector,Color(8,17,30,.86f)},
                {FVector2f(Origin.X+420*S,0),Color(10,20,34,.56f)},
                {FVector2f(Origin.X+820*S,0),Color(10,20,34,.22f)},
                {FVector2f(ViewSize.X,0),Color(10,20,34,.30f)}
            },Orient_Vertical);
        }

        const float X=GeneralLeft;
        const bool bMatch=Panel.Context==EContext::Match;
        const FName Bold("Bold");
        const auto PageArea=G.ToPaintGeometry(ViewSize,FSlateLayoutTransform());
        FSlateDrawElement::MakeGradient(Out,++Layer,PageArea,{
            {FVector2f::ZeroVector,Color(8,17,30,.46f)},
            {FVector2f(ViewSize.X*.54f,0),Color(8,17,30,.65f)},
            {FVector2f(ViewSize.X,0),Color(8,17,30,.83f)}
        },Orient_Vertical);
        // The cylinder turns one chamber for each section and its round slides to the chosen tab.
        static ShadyportDrumMenu::FClock Clock;
        static ShadyportDrumMenu::FSpring Spin,Tab,Mark;
        static float Entered=0;
        const ShadyportDrumMenu::FPen Pen(G,Out,Layer,S,nullptr);
        const float Dt=Clock.Tick(),TabGoal=TabLeft(Panel.Page),SpinGoal=-int32(Panel.Page)*ShadyportDrumMenu::Notch;
        if (Clock.bFresh)
        {
            Entered=0;
            Tab.Set(TabGoal-70);
            Spin.Set(SpinGoal+2.4f);
        }
        Entered+=Dt;
        Tab.To(TabGoal,Dt,620,36);
        Spin.To(SpinGoal,Dt,330,21);
        Pen.Heading(TEXT("SETTINGS"),Spin.X,ShadyportDrumMenu::Smooth(Entered,0,.16f));
        Text(BackLeft-156,48,12,View.Status,Fog,Bold);
        const auto BackTint=Panel.Keys.bCapture ? Fog.CopyWithNewOpacity(.45f) : Gold;
        Pen.Chevron(BackLeft+18,BackTop+28,-1,BackTint);
        Text(BackLeft+37,BackTop+15,15,TEXT("BACK"),Panel.Keys.bCapture ? BackTint : White,Bold);
        Round(X,TabTop+TabHeight,GeneralWidth,1,0,Line);
        Pen.Round(Tab.X-6,TabTop+2,TabWidth-6,TabHeight-8);
        for (int32 I=0;I<int32(EPage::Count);++I)
        {
            const float L=TabLeft(EPage(I));
            const bool Active=Panel.Page==EPage(I);
            const bool Under=FMath::Abs(Tab.X-L)<TabWidth*.5f;
            Text(L+14,TabTop+8,17,ShadyportType::Upper(ShadyportText::Show(Sections[I].Name)),Active && Under ? Cobalt : White,Bold);
        }
        if (Panel.OnCrosshair()) Layer=ShadyportCrosshairPage::Paint(Panel.Crosshair,bMatch,G,Out,Layer);
        else if (!Panel.OnKeys())
        {
            const auto& Section=Current(Panel);
            if (Groups(Panel.Page).Num()>1)
            {
                for (int32 I=0;I<Groups(Panel.Page).Num();++I)
                {
                    const float Left=X+GroupWidth*I;
                    const bool Active=Panel.VideoGroup==I;
                    Round(Left,174,GroupWidth-8,40,4,Active ? FLinearColor(Gold.R,Gold.G,Gold.B,.14f) : Dark,Active ? Gold : Line,Active ? 1.5f : 1.f);
                    Text(Left+16,182,15,GroupName(Panel.Page,I),Active ? Gold : White,Bold);
                }
                Text(X+906,185,12,TEXT("PgUp / PgDn"),Fog,Bold);
            }
            for (int32 Index=0;Index<Panel.Count();++Index)
            {
                const int32 Row=Section.Rows[Index];
                const bool Compact=Panel.Count()>5;
                const float Top=Compact ? GeneralTop+Index*40.f : GeneralRowTop(Index,Panel.Count()),Y=Top+(Compact ? -2.f : Panel.Count()>4 ? 13.f : Panel.Count()>3 ? 18.f : 26.f);
                const bool Focus=Panel.Row==Index;
                const float Height=Compact ? 38.f : GeneralRowHeight(Panel.Count());
                Round(X,Top+Height-1,GeneralWidth,1,0,Line);
                if (Focus)
                {
                    Pen.Shade(X,Top,GeneralWidth,Height-1,Gold.CopyWithNewOpacity(.2f),Gold.CopyWithNewOpacity(.02f),true);
                    Round(X,Top,4,Height-1,0,Gold);
                }
                const auto Ink=Focus ? Gold : White;
                const EShadyportSetting Setting=General[Row];
                Text(X+28,Compact ? Top+7 : Y+6,Compact ? 15 : 17,ShadyportSettings::FValues::Label(Setting),Ink,FName("Bold"));
                if (InfoText(Setting))
                {
                    const FInfoBox B=InfoRect(Index,Panel.Count(),Setting);
                    const bool bActive=InfoHover==Index || InfoPin==Index;
                    Round(B.X,B.Y,B.Size,B.Size,B.Size*.5f,bActive ? Gold.CopyWithNewOpacity(.22f) : Color(255,255,255,.06f),
                        bActive ? Gold : Fog.CopyWithNewOpacity(.55f),bActive ? 1.5f : 1.f);
                    Text(B.X+B.Size*.5f,B.Y+(Compact ? 1.5f : 2.f),Compact ? 10.f : 11.f,TEXT("i"),bActive ? Gold : Fog,Bold,.5f);
                }
                if (Setting==EShadyportSetting::Shoulder)
                {
                    constexpr const TCHAR* Choices[]={TEXT("Right"),TEXT("Left")};
                    static_assert(UE_ARRAY_COUNT(Choices)==ShadyportSettings::ShoulderModeCount);
                    constexpr int32 ChoiceCount=UE_ARRAY_COUNT(Choices);
                    constexpr float ChoiceStep=150.f,ChoiceWidth=144.f;
                    for (int32 Choice=0;Choice<ChoiceCount;++Choice)
                    {
                        const float Left=X+StepperLeft+Choice*ChoiceStep;
                        const bool Selected=Choice==Chosen(Prefs);
                        Round(Left,Y+6,ChoiceWidth,30,4,Selected ? Gold :
                            FLinearColor::Transparent,Gold,1.f);
                        Text(Left+ChoiceWidth*.5f,Y+11,13,Choices[Choice],Selected ? Cobalt : Ink,FName("Bold"),.5f);
                    }
                    continue;
                }
                if (IsToggle(Row))
                {
                    const bool On=Setting==EShadyportSetting::AimBehavior ? Prefs.bAimToggle : Prefs.Enabled(Setting);
                    Text(X+StepperLeft+46,Y+8,15,Prefs.Text(Setting),On ? White : Fog,Bold);
                    const float CX=X+StepperRight-36;
                    // Safety catch: the round slides in when it is on.
                    Round(CX-32,Y+5,64,32,16,On ? Gold.CopyWithNewOpacity(.28f) : Color(6,13,24,.8f),On ? Gold : Fog.CopyWithNewOpacity(.5f),1.5f);
                    if (On) Pen.Brass({CX+16,Y+21},13);
                    else Round(CX-27,Y+10,22,22,11,ShadyportDrumMenu::Steel,Fog,1.5f);
                    continue;
                }
                if (IsSlider(Row))
                {
                    const float Fraction=Prefs.Fraction(Setting),Middle=Y+21,Left=X+SliderLeft;
                    const float Knob=Panel.DragRow==Row ? 22.f : 18.f;
                    Round(Left,Middle-3,SliderWidth,6,3,Color(255,255,255,.2f));
                    if (Fraction>0.f) Round(Left,Middle-3,FMath::Max(6.f,SliderWidth*Fraction),6,3,Gold);
                    const float Grip=Knob*.5f+(Focus ? 4.f : 2.f);
                    Round(Left+SliderWidth*Fraction-Grip,Middle-Grip,Grip*2,Grip*2,Grip,Cobalt);
                    Pen.Brass({Left+SliderWidth*Fraction,Middle},Grip-2);
                    Text(X+SliderValue,Y+11,14,Prefs.Text(Setting),White,Bold);
                    continue;
                }
                const auto Stepper=[&](float Left,const TCHAR* Sign,bool bLimit)
                {
                    const auto Tint=bLimit ? Ink.CopyWithNewOpacity(.3f) : Ink;
                    Text(X+Left+11,Y+2,22,Sign,Tint,FName("Bold"));
                };
                if (Setting==EShadyportSetting::FriendColor || Setting==EShadyportSetting::EnemyColor)
                    Round(X+StepperCentre-92,Y+9,24,24,12,ShadyportNametags::Swatch(Setting),Fog,1.f);
                const FString Value=Prefs.Text(Setting);
                Stepper(StepperLeft-10,TEXT("‹"),Prefs.AtLimit(Setting,-1));
                Text(X+StepperCentre,Y+11,14,Value,White,FName("Bold"),.5f);
                Stepper(StepperRight-StepperButton+6,TEXT("›"),Prefs.AtLimit(Setting,1));
            }
            if (Panel.Page==EPage::General && Panel.VideoGroup>0) Layer=PaintNametags(Panel.VideoGroup==2,G,Out,Layer,S,Origin);
            if (bMatch)
            {
                const bool Focus=Panel.ExitSelected();
                Round(X,ExitTop,360,ExitHeight,6,Focus ? Alert : Dark,Alert,1);
                Text(X+20,ExitTop+10,14,TEXT("Quit to menu"),Focus ? Cobalt : Alert,Bold);
                Text(X+200,ExitTop+12,11,TEXT("The game keeps running"),Focus ? Cobalt : Fog);
            }
            const int32 ActiveInfo=InfoPin!=INDEX_NONE ? InfoPin : InfoHover;
            if (ActiveInfo>=0 && ActiveInfo<Panel.Count())
            {
                const int32 InfoId=Section.Rows[ActiveInfo];
                const EShadyportSetting InfoSetting=InfoId>=0 && InfoId<SettingCount ? General[InfoId] : EShadyportSetting::Count;
                if (const TCHAR* Raw=InfoSetting<EShadyportSetting::Count ? InfoText(InfoSetting) : nullptr)
                {
                    const FString Body=ShadyportText::Show(Raw);
                    const auto BodyFace=ShadyportType::Face(FName("Regular"));
                    const auto BodyFont=ShadyportType::Font(BodyFace,12.f);
                    constexpr float BoxW=432.f,PadX=18.f,LineStep=18.f;
                    const TArray<FString> Lines=WrapLines(Body,BodyFont,BoxW-PadX*2.f);
                    const float BoxH=14.f+24.f+Lines.Num()*LineStep+12.f;
                    const FInfoBox B=InfoRect(ActiveInfo,Panel.Count(),InfoSetting);
                    const float BoxX=FMath::Clamp(B.X-16.f,GeneralLeft,GeneralLeft+GeneralWidth-BoxW);
                    float BoxY=B.Y+B.Size+8.f;
                    if (BoxY+BoxH>656.f) BoxY=B.Y-BoxH-8.f;
                    Round(BoxX+3.f,BoxY+4.f,BoxW,BoxH,6.f,Color(3,8,16,.65f));
                    Round(BoxX,BoxY,BoxW,BoxH,6.f,Color(10,20,34,.97f),Gold,1.5f);
                    Round(BoxX,BoxY+6.f,3.f,BoxH-12.f,1.5f,Gold);
                    Text(BoxX+PadX,BoxY+11.f,13.f,ShadyportSettings::FValues::Label(InfoSetting),Gold,Bold);
                    const float Lift=ShadyportType::Lift(BodyFace,12.f);
                    for (int32 L=0;L<Lines.Num();++L)
                        FSlateDrawElement::MakeText(Out,++Layer,Geo(BoxX+PadX,BoxY+36.f+L*LineStep-Lift,BoxW-PadX*2.f,24.f),
                            Lines[L],BodyFont,ESlateDrawEffect::None,Color(230,238,246));
                }
            }
        }
        else
        {
            const auto& Keys=Panel.Keys;
            Text(550,49,12,Panel.Scroll==MaxScroll ? TEXT("Back to top ↑") : TEXT("Hotbar and tuning ↓"),Gold,Bold);
            for (int32 Column=0;Column<2;++Column)
            {
                const float L=Column ? 652.f : 80.f;
                const auto Header=[&](float Y,const FString& Title)
                {
                    Round(L,Y,KeyWidth,25,0,Color(16,36,56));
                    Text(L+8,Y+5,10,Title,Fog,Bold);
                    Text(ChipLeft(L,false)+34,Y+5,10,TEXT("PRIMARY"),Fog,Bold);
                    Text(ChipLeft(L,true)+26,Y+5,10,TEXT("SECONDARY"),Fog,Bold);
                };
                Header(172,Panel.Scroll==MaxScroll ? (Column ? TEXT("TUNING AND PRACTICE") : TEXT("HOTBAR AND CIPHER")) : (Column ? TEXT("BAG, CAR AND MATCH") : TEXT("ON FOOT AND WEAPONS")));
                if (Panel.Scroll>0 && Panel.Scroll<MaxScroll) Header(KeyTop+(16-Panel.Scroll)*KeyStep,Column ? TEXT("TUNING AND PRACTICE") : TEXT("HOTBAR AND CIPHER"));
            }
            for (int32 Index=0;Index<ShadyportKeys::Count;++Index)
            {
                const int32 Visible=KeyLine(Index)-Panel.Scroll;
                if (Visible<0 || Visible>=16) continue;
                const auto Action=EShadyportAction(Index);
                const float L=KeyLeft(Index),Y=KeyTop+Visible*KeyStep;
                const bool Focus=Keys.Row==Index;
                if (Focus)
                {
                    Round(L,Y,KeyWidth,KeyHeight,0,Gold.CopyWithNewOpacity(.1f));
                    Round(L,Y,3,KeyHeight,0,Gold);
                }
                Round(L,Y+KeyHeight+1,KeyWidth,1,0,Line);
                Text(L+8,Y+4,11,ShadyportKeys::Label(Action),Focus ? Gold : White,Bold);
                for (int32 Slot=0;Slot<2;++Slot)
                {
                    const bool Alt=Slot!=0;
                    const bool Active=Focus && Alt==Keys.bAlt;
                    const bool Capture=Active && Keys.bCapture && !Keys.bConfirm;
                    const float Left=ChipLeft(L,Alt);
                    const FKey Key=ShadyportKeys::Get(Action,Alt);
                    const bool Filled=Key.IsValid();
                    const bool Remove=Filled && !Capture;
                    const bool Changed=Alt ? Filled : Key!=ShadyportKeys::Default(Action);
                    FString Name=Capture ? FString(TEXT("Press…")) : Filled ? ShadyportKeys::Name(Action,Alt) : FString(TEXT("+"));
                    if (!Capture && Filled && Action==EShadyportAction::FastMove && !Key.IsMouseButton() && Key!=EKeys::MouseScrollUp && Key!=EKeys::MouseScrollDown)
                        Name+=TEXT(" + click");
                    const float Size=FMath::Min(11.f,145.f/FMath::Max(1,ShadyportText::Show(Name).Len()));
                    const float Mid=Left+(ChipWidth-(Remove ? 23.f : 0.f))*.5f;
                    Round(Left,Y,ChipWidth,KeyHeight,4,Capture ? Lime : Active ? Gold : Dark,Line,1);
                    Text(Mid,Y+5,Size,Name,Active ? Cobalt : !Filled ? Fog : Changed ? Lime : White,Bold,.5f);
                    if (Remove)
                    {
                        Round(Left+ChipWidth-23,Y,1,KeyHeight,0,Line);
                        Text(Left+ChipWidth-17,Y+2,12,TEXT("×"),Active ? Cobalt : Fog,Bold);
                    }
                }
            }
            const bool bDefault=ShadyportKeys::IsDefault();
            const FString Extras[KeyExtras]={
                bDefault ? TEXT("Default keys") : TEXT("Restore defaults"),
                bMatch ? TEXT("Back to match") : TEXT("Back to menu")};
            for (int32 Slot=0;Slot<KeyExtras;++Slot)
            {
                const float L=ExtraLeft(Slot);
                const bool Focus=Keys.Row==ShadyportKeys::Count+Slot;
                Round(L,ExtraTop,ExtraWidth,ExtraHeight,0,Focus ? Gold : Dark,Slot==0 && !bDefault && !Focus ? Lime : Line,1.f);
                Text(L+20,ExtraTop+9,13,Extras[Slot],Focus ? Cobalt : Slot==0 && !bDefault ? Lime : White,FName("Bold"));
            }
            const FString Notice=!Keys.Notice.IsEmpty() ? Keys.Notice :
                FString(TEXT("The second binding is optional. To quick move, use Ctrl + left click or bind the wheel."));
            Text(X,635,11,Keys.bConfirm ? FString() : Notice,Keys.bWarning ? Alert : Keys.bCapture ? Lime : Fog,
                FName("Regular"));
        }
        {
            using ShadyportDrumMenu::FHint;
            constexpr FHint Pages[]={{TEXT("Tab"),TEXT("Switch section")},{TEXT("↑ ↓"),TEXT("Select")},{TEXT("← →"),TEXT("Adjust")},
                {TEXT("Enter"),TEXT("Change")},{TEXT("I"),TEXT("Info")},{TEXT("Esc"),TEXT("Back")}};
            constexpr FHint Editing[]={{TEXT("Enter"),TEXT("Edit")},{TEXT("Delete"),TEXT("Remove")},{TEXT("Backspace"),TEXT("Reset")},
                {TEXT("Wheel"),TEXT("Scroll")},{TEXT("Esc"),TEXT("Back")}};
            constexpr FHint Waiting[]={{TEXT("Esc"),TEXT("Cancel")}};
            if (Panel.Keys.bCapture) Text(X+120,670,12,TEXT("Press the new key"),Lime,Bold);
            Pen.Hints(X,680,Panel.Keys.bCapture ? TConstArrayView<FHint>(Waiting) : Panel.OnKeys() ? TConstArrayView<FHint>(Editing) : TConstArrayView<FHint>(Pages));
        }
        static ShadyportTide::FEntrance Entrance;
        const float Entry=Entrance.Update(Panel.bResetPrompt ? 2 : Panel.Keys.bConfirm ? 1 : 0);
        if (Panel.Keys.bConfirm || Panel.bResetPrompt)
        {
            auto Modal=ShadyportTide::Centered(1280,720);
            Modal.Entry=Entry;
            const auto Box=[&](float X,float Y,float W,float H,FLinearColor Tint,float Radius)
            {
                Pen.Box(X,Y,W,H,Tint,Radius);
            };
            const auto Write=[&](float X,float Y,float Size,const FString& Label,FLinearColor Tint,bool bTitle)
            {
                const FString Caption=ShadyportText::Show(Label).ToUpper();
                if (bTitle) Pen.Title(X,Y,Size,Caption,Tint,820,true,true);
                else Pen.Label(X,Y,Size,Caption,Tint,76,true,true);
            };
            FSlateDrawElement::MakeBox(Out,++Layer,G.ToPaintGeometry(),FCoreStyle::Get().GetBrush("WhiteBrush"),
                ESlateDrawEffect::None,ShadyportTide::Dim);
            ShadyportTide::Heading(Modal,Panel.bResetPrompt ? FString(TEXT("Reset all keys and remove the secondary bindings?")) : Panel.Keys.Notice,
                FString(),Panel.bResetPrompt,Box,Write);
            ShadyportTide::Action(Modal,Panel.bResetPrompt ? TEXT("Enter   Reset") : TEXT("Enter   Confirm"),true,false,Box,Write);
            ShadyportTide::Action(Modal,TEXT("Esc   Cancel"),false,false,Box,Write);
        }
        return Layer;
    }
}
