#include "FugaSettingsPanel.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace FugaSettingsPanel
{
    namespace
    {
        constexpr float BackWidth=128,BackHeight=56,BackTop=30;
        constexpr float BackLeft=GeneralLeft+GeneralWidth-BackWidth;
        constexpr float PerspectiveChoiceStep=100,PerspectiveChoiceWidth=94;
        struct FSection
        {
            const TCHAR* Name;
            int32 Rows[8]={-1,-1,-1,-1,-1,-1,-1,-1};
        };
        constexpr FSection Sections[]={
            {TEXT("Geral"),{3,5,35,-1,-1,-1,-1,-1}},
            {TEXT("VÍDEO"),{13,14,15,16,17,-1,-1,-1}},
            {TEXT("Controlos"),{1,5,35,-1,-1,-1,-1,-1}},
            {TEXT("Áudio"),{0,6,7,8,9,10,11,3}},
            {TEXT("Teclas"),{-1,-1,-1,-1,-1,-1,-1,-1}},
            {TEXT("Mira"),{-1,-1,-1,-1,-1,-1,-1,-1}}
        };
        constexpr FSection Video[]={
            Sections[int32(EPage::Graphics)],
            {TEXT("Qualidade"),{19,20,21,22,23,24,25,26}},
            {TEXT("Imagem"),{29,28,34,30,27,31,32,33}},
            {TEXT("HUD e câmara"),{18,2,4,12,-1,-1,-1,-1}}
        };
        constexpr float GroupWidth=220;
        const FSection& Current(const FPanel& Panel)
        {
            return Panel.Page==EPage::Graphics ? Video[Panel.VideoGroup] : Sections[int32(Panel.Page)];
        }
        static_assert(UE_ARRAY_COUNT(Sections)==int32(EPage::Count));
        static_assert(General[12]==EFugaSetting::Shoulder && General[13]==EFugaSetting::Resolution && General[14]==EFugaSetting::Borderless);
        static_assert(General[35]==EFugaSetting::AutoReload);
        // Rows drawn as choice buttons: Perspetiva (3) and Ombro (2).
        bool IsPerspective(int32 Row)
        {
            return Row>=0 && Row<SettingCount &&
                (General[Row]==EFugaSetting::Perspective || General[Row]==EFugaSetting::Shoulder);
        }
        int32 Chosen(EFugaSetting Setting,const FugaSettings::FValues& Prefs)
        {
            return Setting==EFugaSetting::Shoulder ? int32(Prefs.ShoulderMode) : int32(Prefs.PerspectiveMode);
        }
        EResult Result(FugaCrosshairPage::EAnswer Answer)
        {
            using FugaCrosshairPage::EAnswer;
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
        const EFugaSetting Setting=General[Row];
        return Setting==EFugaSetting::Confirmation || Setting==EFugaSetting::AimBehavior ||
            Setting==EFugaSetting::AutoReload || Setting==EFugaSetting::Borderless ||
            Setting==EFugaSetting::VSync || Setting==EFugaSetting::Bloom || Setting==EFugaSetting::Dof;
    }

    bool IsSlider(int32 Row)
    {
        return Row>=0 && Row<SettingCount && FugaSettings::FValues::IsRange(General[Row]);
    }

    EResult FPanel::Release()
    {
        if (Crosshair.Release()) return EResult::Changed;
        if (!Dragging()) return EResult::None;
        DragRow=INDEX_NONE;
        FugaSettings::Save();
        return EResult::Changed;
    }

    void FPanel::Select(EPage InPage)
    {
        Release();
        Crosshair.Dismiss();
        Page=InPage;
        VideoGroup=0;
        Row=0;
    }

    int32 FPanel::Count() const
    {
        int32 N=0;
        for (int32 Id : Current(*this).Rows) if (Id>=0) ++N;
        return N;
    }

    void FPanel::Open(EContext InContext)
    {
        Context=InContext;
        Select(EPage::General);
        Scroll=0;
        bResetPrompt=false;
        Keys.Open();
        Crosshair.Open();
    }

    EResult FPanel::Input(const FKey& Key,bool bRepeat,const FugaSettings::FValues& Prefs,FStep Step)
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
            const bool bCancel=Key==EKeys::Escape && Keys.Action()!=EFugaAction::Menu;
            Keys.Capture(Key);
            return bCancel || Keys.bCapture || Keys.bWarning ? EResult::Moved : EResult::Changed;
        }
        const bool bArrow=Key==EKeys::Up || Key==EKeys::Down || Key==EKeys::Left || Key==EKeys::Right;
        if (bRepeat && !bArrow) return EResult::None;
        const bool bConfirm=Key==EKeys::Enter || Key==EKeys::SpaceBar;
        if (Key==EKeys::Escape) return OnCrosshair() && Crosshair.Dismiss() ? EResult::Moved : EResult::Back;
        if (Page==EPage::Graphics && (Key==EKeys::PageUp || Key==EKeys::PageDown))
        {
            constexpr int32 N=UE_ARRAY_COUNT(Video);
            VideoGroup=(VideoGroup+N+(Key==EKeys::PageDown ? 1 : -1))%N;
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
                if (Keys.Row==FugaKeys::Count) { bResetPrompt=!FugaKeys::IsDefault(); return EResult::Moved; }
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
            return EResult::Moved;
        }
        if (ExitSelected()) return bConfirm ? EResult::ExitToMenu : EResult::None;
        const int32 Id=Current(*this).Rows[Row];
        const bool bToggle=IsToggle(Id);
        int32 Direction=0;
        if (Key==EKeys::Left) Direction=-1;
        else if (Key==EKeys::Right || (bConfirm && (bToggle || IsPerspective(Id)))) Direction=1;
        if (!Direction || (bRepeat && (bToggle || IsPerspective(Id)))) return EResult::None;
        return Step(Id,Direction) ? EResult::Changed : EResult::None;
    }

    EResult FPanel::Point(FVector2D P,bool bClick,const FugaSettings::FValues& Prefs,FStep Step,FSlide Slide)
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
            if (bClick && Hit(450,365,180,40)) return Input(EKeys::Escape,false,Prefs,Step);
            if (bClick && Hit(650,365,180,40)) return Input(EKeys::Enter,false,Prefs,Step);
            return EResult::None;
        }
        if (Keys.bCapture) return EResult::None;
        if (bClick)
        {
            if (Page==EPage::Graphics)
                for (int32 I=0;I<UE_ARRAY_COUNT(Video);++I)
                    if (Hit(GeneralLeft+GroupWidth*I,174,GroupWidth-8,40))
                    {
                        VideoGroup=I;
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
            for (int32 I=0;I<FugaKeys::Count+KeyExtras;++I)
            {
                const bool Extra=I>=FugaKeys::Count;
                const float X=Extra ? (I==FugaKeys::Count ? 80.f : 652.f) : KeyLeft(I);
                const int32 Visible=Extra ? 0 : KeyLine(I)-Scroll;
                if (Visible<0 || Visible>=16 || !Hit(X,Extra ? ExtraTop : KeyTop+Visible*KeyStep,KeyWidth,Extra ? ExtraHeight : KeyHeight)) continue;
                const bool Alt=!Extra && P.X>=ChipLeft(X,true);
                if (!Extra && (P.X>=ChipLeft(X,Alt)+ChipWidth)) return EResult::None;
                const bool Changed=Keys.Row!=I || Keys.bAlt!=Alt;
                Keys.Row=I;
                Keys.bAlt=Alt;
                if (!bClick) return Changed ? EResult::Moved : EResult::None;
                if (!Extra && P.X>=ChipLeft(X,Alt)+ChipWidth-23 && FugaKeys::Get(Keys.Action(),Alt).IsValid())
                    return Input(EKeys::Delete,false,Prefs,Step);
                return Input(EKeys::Enter,false,Prefs,Step);
            }
            return EResult::None;
        }
        int32 Index=INDEX_NONE;
        for (int32 I=0;I<Count();++I)
            if (Hit(GeneralLeft,Count()>5 ? GeneralTop+I*40.f : GeneralRowTop(I,Count()),GeneralWidth,Count()>5 ? 38.f : GeneralRowHeight(Count()))) Index=I;
        if (Context==EContext::Match && Hit(80,ExitTop,360,ExitHeight)) Index=Count();
        if (Index==INDEX_NONE) return EResult::None;
        const bool Changed=Row!=Index;
        Row=Index;
        if (!bClick) return Changed ? EResult::Moved : EResult::None;
        if (ExitSelected()) return EResult::ExitToMenu;
        const int32 Id=Current(*this).Rows[Row];
        if (IsPerspective(Id))
        {
            const EFugaSetting Setting=General[Id];
            const bool bShoulder=Setting==EFugaSetting::Shoulder;
            const int32 Count=bShoulder ? FugaSettings::ShoulderModeCount : FugaSettings::PerspectiveModeCount;
            const float ChoiceStep=bShoulder ? 150.f : PerspectiveChoiceStep;
            const float ChoiceWidth=bShoulder ? 144.f : PerspectiveChoiceWidth;
            const float X=P.X-GeneralLeft-StepperLeft;
            if (X<0) return EResult::Moved;
            const int32 Choice=FMath::FloorToInt(X/ChoiceStep);
            if (Choice>=Count || X-Choice*ChoiceStep>=ChoiceWidth) return EResult::Moved;
            const int32 Direction=Choice-Chosen(Setting,Prefs);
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
        const auto Cyan=Color(74,216,232);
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
        const auto Text=[&](float X,float Y,float Size,const FString& Label,FLinearColor Tint,const FName Typeface=FName("Regular"))
        {
            if (Tint.A<=.005f) return;
            const auto Font=FCoreStyle::GetDefaultFontStyle(Typeface,Size);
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
        Text(X,21,40,TEXT("DEFINIÇÕES"),White,FName("Black"));
        Text(BackLeft-156,48,12,View.Status,Fog,Bold);
        const auto BackTint=Panel.Keys.bCapture ? Fog.CopyWithNewOpacity(.45f) : Cyan;
        FSlateDrawElement::MakeLines(Out,++Layer,Geo(BackLeft,BackTop,BackWidth,BackHeight),
            {FVector2f(22,20),FVector2f(14,28),FVector2f(22,36)},ESlateDrawEffect::None,BackTint,true,2.5f);
        Text(BackLeft+37,BackTop+15,15,TEXT("VOLTAR"),Panel.Keys.bCapture ? BackTint : White,Bold);
        Round(X,TabTop+TabHeight,GeneralWidth,1,0,Line);
        for (int32 I=0;I<int32(EPage::Count);++I)
        {
            const float L=TabLeft(EPage(I));
            const bool Active=Panel.Page==EPage(I);
            if (Active) Round(L,TabTop+TabHeight-2,TabWidth-24,3,0,Cyan);
            Text(L,TabTop+7,17,FString(Sections[I].Name).ToUpper(),Active ? Cyan : White,Bold);
        }
        if (Panel.OnCrosshair()) Layer=FugaCrosshairPage::Paint(Panel.Crosshair,bMatch,G,Out,Layer);
        else if (!Panel.OnKeys())
        {
            const auto& Section=Current(Panel);
            if (Panel.Page==EPage::Graphics)
            {
                for (int32 I=0;I<UE_ARRAY_COUNT(Video);++I)
                {
                    const float Left=X+GroupWidth*I;
                    const bool Active=Panel.VideoGroup==I;
                    Round(Left,174,GroupWidth-8,40,5,Active ? Cyan : Dark);
                    Text(Left+16,182,15,I ? Video[I].Name : TEXT("Ecrã"),Active ? Cobalt : White,Bold);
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
                    Round(X,Top,GeneralWidth,Height,0,Color(74,216,232,.09f));
                    Round(X,Top+6,3,Height-12,0,Cyan);
                }
                const auto Ink=Focus ? Cyan : White;
                const EFugaSetting Setting=General[Row];
                Text(X+28,Compact ? Top+7 : Y+6,Compact ? 15 : 17,FugaSettings::FValues::Label(Setting),Ink,FName("Bold"));
                if (Setting==EFugaSetting::Perspective || Setting==EFugaSetting::Shoulder)
                {
                    constexpr const TCHAR* Views[]={TEXT("Auto"),TEXT("1.ª"),TEXT("3.ª")};
                    constexpr const TCHAR* Sides[]={TEXT("Direito"),TEXT("Esquerdo")};
                    static_assert(UE_ARRAY_COUNT(Views)==FugaSettings::PerspectiveModeCount);
                    static_assert(UE_ARRAY_COUNT(Sides)==FugaSettings::ShoulderModeCount);
                    const bool bShoulder=Setting==EFugaSetting::Shoulder;
                    const int32 ChoiceCount=bShoulder ? UE_ARRAY_COUNT(Sides) : UE_ARRAY_COUNT(Views);
                    const float ChoiceStep=bShoulder ? 150.f : PerspectiveChoiceStep;
                    const float ChoiceWidth=bShoulder ? 144.f : PerspectiveChoiceWidth;
                    const TCHAR* const* Choices=bShoulder ? Sides : Views;
                    for (int32 Choice=0;Choice<ChoiceCount;++Choice)
                    {
                        const float Left=X+StepperLeft+Choice*ChoiceStep;
                        const bool Selected=Choice==Chosen(Setting,Prefs);
                        Round(Left,Y+6,ChoiceWidth,30,4,Selected ? Cyan :
                            FLinearColor::Transparent,Cyan,1.f);
                        const float Pad=bShoulder ? (Choice==0 ? 44.f : 36.f) : 27.f;
                        Text(Left+Pad,Y+11,13,Choices[Choice],Selected ? Cobalt : Ink,FName("Bold"));
                    }
                    continue;
                }
                if (IsToggle(Row))
                {
                    const bool On=Setting==EFugaSetting::AimBehavior ? Prefs.bAimToggle : Prefs.Enabled(Setting);
                    Text(X+StepperLeft+46,Y+8,15,Prefs.Text(Setting),On ? Cyan : Fog,Bold);
                    const float CX=X+StepperRight-36;
                    Round(CX-32,Y+5,64,32,16,On ? Cyan : Fog);
                    Round(CX+(On ? 4 : -28),Y+9,24,24,12,Cobalt);
                    continue;
                }
                if (IsSlider(Row))
                {
                    const float Fraction=Prefs.Fraction(Setting),Middle=Y+21,Left=X+SliderLeft;
                    const float Knob=Panel.DragRow==Row ? 22.f : 18.f;
                    Round(Left,Middle-3,SliderWidth,6,3,Color(255,255,255,.2f));
                    if (Fraction>0.f) Round(Left,Middle-3,FMath::Max(6.f,SliderWidth*Fraction),6,3,Cyan);
                    Round(Left+SliderWidth*Fraction-Knob*.5f,Middle-Knob*.5f,Knob,Knob,Knob*.5f,White,Cyan,Focus ? 3.f : 0.f);
                    Text(X+SliderValue,Y+11,14,Prefs.Text(Setting),Cyan,Bold);
                    continue;
                }
                const auto Stepper=[&](float Left,const TCHAR* Sign,bool bLimit)
                {
                    const auto Tint=bLimit ? Ink.CopyWithNewOpacity(.3f) : Ink;
                    Text(X+Left+13,Y+7,16,Sign,Tint,FName("Bold"));
                };
                const FString Value=Prefs.Text(Setting);
                Stepper(StepperLeft-10,TEXT("‹"),Prefs.AtLimit(Setting,-1));
                Text(X+StepperCentre-4.f*Value.Len()-2,Y+11,14,Value,Cyan,FName("Bold"));
                Stepper(StepperRight-StepperButton+6,TEXT("›"),Prefs.AtLimit(Setting,1));
            }
            if (bMatch)
            {
                const bool Focus=Panel.ExitSelected();
                Round(X,ExitTop,360,ExitHeight,6,Focus ? Alert : Dark,Alert,1);
                Text(X+20,ExitTop+10,14,TEXT("Sair para o menu"),Focus ? Cobalt : Alert,Bold);
                Text(X+200,ExitTop+12,11,TEXT("O jogo continua"),Focus ? Cobalt : Fog);
            }
        }
        else
        {
            const auto& Keys=Panel.Keys;
            Text(550,49,12,Panel.Scroll==MaxScroll ? TEXT("Voltar ao início ↑") : TEXT("Hotbar e ajustes ↓"),Cyan,Bold);
            for (int32 Column=0;Column<2;++Column)
            {
                const float L=Column ? 652.f : 80.f;
                const auto Header=[&](float Y,const FString& Title)
                {
                    Round(L,Y,KeyWidth,25,0,Color(16,36,56));
                    Text(L+8,Y+5,10,Title,Fog,Bold);
                    Text(ChipLeft(L,false)+34,Y+5,10,TEXT("PRINCIPAL"),Fog,Bold);
                    Text(ChipLeft(L,true)+26,Y+5,10,TEXT("SECUNDÁRIO"),Fog,Bold);
                };
                Header(172,Panel.Scroll==MaxScroll ? (Column ? TEXT("AJUSTES E TREINO") : TEXT("HOTBAR E CIFRA")) : (Column ? TEXT("MALA, CARRO E PARTIDA") : TEXT("A PÉ E ARMAS")));
                if (Panel.Scroll>0 && Panel.Scroll<MaxScroll) Header(KeyTop+(16-Panel.Scroll)*KeyStep,Column ? TEXT("AJUSTES E TREINO") : TEXT("HOTBAR E CIFRA"));
            }
            for (int32 Index=0;Index<FugaKeys::Count;++Index)
            {
                const int32 Visible=KeyLine(Index)-Panel.Scroll;
                if (Visible<0 || Visible>=16) continue;
                const auto Action=EFugaAction(Index);
                const float L=KeyLeft(Index),Y=KeyTop+Visible*KeyStep;
                const bool Focus=Keys.Row==Index;
                if (Focus)
                {
                    Round(L,Y,KeyWidth,KeyHeight,0,Cyan.CopyWithNewOpacity(.1f));
                    Round(L,Y,3,KeyHeight,0,Cyan);
                }
                Round(L,Y+KeyHeight+1,KeyWidth,1,0,Line);
                Text(L+8,Y+4,11,FugaKeys::Label(Action),Focus ? Cyan : White,Bold);
                for (int32 Slot=0;Slot<2;++Slot)
                {
                    const bool Alt=Slot!=0;
                    const bool Active=Focus && Alt==Keys.bAlt;
                    const bool Capture=Active && Keys.bCapture && !Keys.bConfirm;
                    const float Left=ChipLeft(L,Alt);
                    const FKey Key=FugaKeys::Get(Action,Alt);
                    const bool Filled=Key.IsValid();
                    const bool Remove=Filled && !Capture;
                    const bool Changed=Alt ? Filled : Key!=FugaKeys::Default(Action);
                    FString Name=Capture ? FString(TEXT("Prima…")) : Filled ? FugaKeys::Name(Action,Alt) : FString(TEXT("+"));
                    if (!Capture && Filled && Action==EFugaAction::FastMove && !Key.IsMouseButton() && Key!=EKeys::MouseScrollUp && Key!=EKeys::MouseScrollDown)
                        Name+=TEXT(" + clique");
                    const float Size=FMath::Min(11.f,145.f/FMath::Max(1,Name.Len()));
                    const float Mid=Left+(ChipWidth-(Remove ? 23.f : 0.f))*.5f;
                    Round(Left,Y,ChipWidth,KeyHeight,4,Capture ? Lime : Active ? Cyan : Dark,Line,1);
                    Text(Mid-Name.Len()*Size*.34f,Y+5,Size,Name,Active ? Cobalt : !Filled ? Fog : Changed ? Lime : White,Bold);
                    if (Remove)
                    {
                        Round(Left+ChipWidth-23,Y,1,KeyHeight,0,Line);
                        Text(Left+ChipWidth-17,Y+2,12,TEXT("×"),Active ? Cobalt : Fog,Bold);
                    }
                }
            }
            const bool bDefault=FugaKeys::IsDefault();
            const FString Extras[KeyExtras]={
                bDefault ? TEXT("Teclas predefinidas") : TEXT("Repor predefinições"),
                bMatch ? TEXT("Voltar à partida") : TEXT("Voltar ao menu")};
            for (int32 Slot=0;Slot<KeyExtras;++Slot)
            {
                const float L=ExtraLeft(Slot);
                const bool Focus=Keys.Row==FugaKeys::Count+Slot;
                Round(L,ExtraTop,ExtraWidth,ExtraHeight,0,Focus ? Cyan : Dark,Slot==0 && !bDefault && !Focus ? Lime : Line,1.f);
                Text(L+20,ExtraTop+9,13,Extras[Slot],Focus ? Cobalt : Slot==0 && !bDefault ? Lime : White,FName("Bold"));
            }
            const FString Notice=!Keys.Notice.IsEmpty() ? Keys.Notice :
                FString(TEXT("O segundo atalho é opcional. Para mover rapidamente, usa Ctrl + clique esquerdo ou atribui a roda."));
            Text(X,635,11,Keys.bConfirm ? FString() : Notice,Keys.bWarning ? Alert : Keys.bCapture ? Lime : Fog,
                Keys.bCapture || Keys.bWarning ? FName("Bold") : FName("Regular"));
        }
        Text(X,670,11,Panel.OnKeys() && !Panel.Keys.bCapture ?
            TEXT("Clique ou Enter para editar     ·     Supr para remover     ·     Backspace para repor     ·     Roda para navegar     ·     Esc para voltar") :
            Panel.Keys.bCapture ? TEXT("Prime a nova tecla       ESC   Cancelar") :
            TEXT("TAB   Mudar de secção          ↑ ↓   Selecionar          ← →   Ajustar          ENTER   Alterar          ESC   Voltar"),Fog,Bold);
        if (Panel.Keys.bConfirm || Panel.bResetPrompt)
        {
            Round(0,0,1280,720,0,Color(4,13,27,.86f));
            Round(130,286,1020,150,5,Color(17,40,60),Cyan,1);
            Text(165,315,12,Panel.bResetPrompt ? FString(TEXT("Repor todas as teclas e remover os atalhos secundários?")) : Panel.Keys.Notice,White,Bold);
            Round(450,365,180,40,4,Dark,Fog,1);
            Round(650,365,180,40,4,Cyan);
            Text(474,376,12,TEXT("Esc   Cancelar"),White,Bold);
            Text(670,376,12,Panel.bResetPrompt ? TEXT("Enter   Repor") : TEXT("Enter   Confirmar"),Cobalt,Bold);
        }
        return Layer;
    }
}
