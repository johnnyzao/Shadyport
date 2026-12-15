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
            {TEXT("Geral"),{3,5,-1,-1,-1,-1,-1,-1}},
            {TEXT("Gráficos"),{13,14,2,4,12,-1,-1,-1}},
            {TEXT("Controlos"),{1,5,-1,-1,-1,-1,-1,-1}},
            {TEXT("Áudio"),{0,6,7,8,9,10,11,3}},
            {TEXT("Teclas"),{-1,-1,-1,-1,-1,-1,-1,-1}},
            {TEXT("Mira"),{-1,-1,-1,-1,-1,-1,-1,-1}}
        };
        static_assert(UE_ARRAY_COUNT(Sections)==int32(EPage::Count));
        static_assert(General[12]==EFugaSetting::Shoulder && General[13]==EFugaSetting::Resolution && General[14]==EFugaSetting::Borderless);
        // Rows drawn as three choice buttons: Perspetiva and Ombro.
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
            Setting==EFugaSetting::Borderless;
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
        Row=0;
    }

    int32 FPanel::Count() const
    {
        int32 N=0;
        for (int32 Id : Sections[int32(Page)].Rows) if (Id>=0) ++N;
        return N;
    }

    void FPanel::Open(EContext InContext)
    {
        Context=InContext;
        Select(EPage::General);
        Keys.Open();
        Crosshair.Open();
    }

    EResult FPanel::Input(const FKey& Key,bool bRepeat,const FugaSettings::FValues& Prefs,FStep Step)
    {
        Release();
        if (Keys.bCapture)
        {
            if (bRepeat) return EResult::None;
            const bool bCancel=Key==EKeys::Escape && Keys.Action()!=EFugaAction::Menu;
            Keys.Capture(Key);
            return bCancel || Keys.bWarning ? EResult::Moved : EResult::Changed;
        }
        const bool bArrow=Key==EKeys::Up || Key==EKeys::Down || Key==EKeys::Left || Key==EKeys::Right;
        if (bRepeat && !bArrow) return EResult::None;
        const bool bConfirm=Key==EKeys::Enter || Key==EKeys::SpaceBar;
        if (Key==EKeys::Escape) return OnCrosshair() && Crosshair.Dismiss() ? EResult::Moved : EResult::Back;
        if (Key==EKeys::Tab)
        {
            Select(EPage((int32(Page)+1)%int32(EPage::Count)));
            return EResult::Moved;
        }
        if (OnCrosshair()) return Result(Crosshair.Input(Key,bRepeat,Context==EContext::Match));
        if (OnKeys())
        {
            if (bArrow)
            {
                Keys.Move(Key,KeyExtras);
                return EResult::Moved;
            }
            if (bConfirm)
            {
                if (Keys.IsAction()) { Keys.Begin(); return EResult::Moved; }
                if (Keys.Row==FugaKeys::Count) { Keys.ResetAll(); return EResult::Changed; }
                return EResult::Back;
            }
            if ((Key==EKeys::BackSpace || Key==EKeys::Delete) && Keys.IsAction())
            {
                Keys.ResetRow();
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
        const int32 Id=Sections[int32(Page)].Rows[Row];
        const bool bToggle=IsToggle(Id);
        int32 Direction=0;
        if (Key==EKeys::Left) Direction=-1;
        else if (Key==EKeys::Right || (bConfirm && (bToggle || IsPerspective(Id)))) Direction=1;
        if (!Direction || (bRepeat && (bToggle || IsPerspective(Id)))) return EResult::None;
        return Step(Id,Direction) ? EResult::Changed : EResult::None;
    }

    EResult FPanel::Point(FVector2D P,bool bClick,const FugaSettings::FValues& Prefs,FStep Step,FSlide Slide)
    {
        if (Keys.bCapture) return EResult::None;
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
        if (bClick)
        {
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
            for (int32 I=0;I<FugaKeys::Count+KeyExtras;++I)
            {
                const bool Extra=I>=FugaKeys::Count;
                const float X=Extra ? ExtraLeft(I-FugaKeys::Count) : KeyLeft(I);
                if (!Hit(X,Extra ? ExtraTop : KeyRowTop(I),Extra ? ExtraWidth : KeyWidth,Extra ? ExtraHeight : KeyHeight)) continue;
                const bool Changed=Keys.Row!=I;
                Keys.Row=I;
                return bClick ? Input(EKeys::Enter,false,Prefs,Step) : Changed ? EResult::Moved : EResult::None;
            }
            return EResult::None;
        }
        int32 Index=INDEX_NONE;
        for (int32 I=0;I<Count();++I)
            if (Hit(GeneralLeft,Page==EPage::Audio ? GeneralTop+I*40.f : GeneralRowTop(I,Count()),GeneralWidth,Page==EPage::Audio ? 38.f : GeneralRowHeight(Count()))) Index=I;
        if (Context==EContext::Match && Hit(80,ExitTop,360,ExitHeight)) Index=Count();
        if (Index==INDEX_NONE) return EResult::None;
        const bool Changed=Row!=Index;
        Row=Index;
        if (!bClick) return Changed ? EResult::Moved : EResult::None;
        if (ExitSelected()) return EResult::ExitToMenu;
        const int32 Id=Sections[int32(Page)].Rows[Row];
        if (IsPerspective(Id))
        {
            const float X=P.X-GeneralLeft-StepperLeft;
            if (X<0) return EResult::Moved;
            const int32 Choice=FMath::FloorToInt(X/PerspectiveChoiceStep);
            if (Choice>=FugaSettings::PerspectiveModeCount ||
                X-Choice*PerspectiveChoiceStep>=PerspectiveChoiceWidth) return EResult::Moved;
            const int32 Direction=Choice-Chosen(General[Id],Prefs);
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
            const auto& Section=Sections[int32(Panel.Page)];
            for (int32 Index=0;Index<Panel.Count();++Index)
            {
                const int32 Row=Section.Rows[Index];
                const bool Audio=Panel.Page==EPage::Audio;
                const float Top=Audio ? GeneralTop+Index*40.f : GeneralRowTop(Index,Panel.Count()),Y=Top+(Audio ? -2.f : Panel.Count()>4 ? 13.f : Panel.Count()>3 ? 18.f : 26.f);
                const bool Focus=Panel.Row==Index;
                const float Height=Audio ? 38.f : GeneralRowHeight(Panel.Count());
                Round(X,Top+Height-1,GeneralWidth,1,0,Line);
                if (Focus)
                {
                    Round(X,Top,GeneralWidth,Height,0,Color(74,216,232,.09f));
                    Round(X,Top+6,3,Height-12,0,Cyan);
                }
                const auto Ink=Focus ? Cyan : White;
                const EFugaSetting Setting=General[Row];
                Text(X+28,Audio ? Top+7 : Y+6,Audio ? 15 : 17,FugaSettings::FValues::Label(Setting),Ink,FName("Bold"));
                if (Setting==EFugaSetting::Perspective || Setting==EFugaSetting::Shoulder)
                {
                    constexpr const TCHAR* Views[]={TEXT("Auto"),TEXT("1.ª"),TEXT("3.ª")};
                    constexpr const TCHAR* Sides[]={TEXT("Auto"),TEXT("Dir."),TEXT("Esq.")};
                    static_assert(UE_ARRAY_COUNT(Views)==FugaSettings::PerspectiveModeCount);
                    static_assert(UE_ARRAY_COUNT(Sides)==FugaSettings::ShoulderModeCount);
                    const auto& Choices=Setting==EFugaSetting::Shoulder ? Sides : Views;
                    for (int32 Choice=0;Choice<UE_ARRAY_COUNT(Choices);++Choice)
                    {
                        const float Left=X+StepperLeft+Choice*PerspectiveChoiceStep;
                        const bool Selected=Choice==Chosen(Setting,Prefs);
                        Round(Left,Y+6,PerspectiveChoiceWidth,30,4,Selected ? Cyan :
                            FLinearColor::Transparent,Cyan,1.f);
                        Text(Left+27,Y+11,13,Choices[Choice],Selected ? Cobalt : Ink,FName("Bold"));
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
            constexpr const TCHAR* Groups[]={TEXT("A PÉ E ARMAS"),TEXT("MALA, CARRO E PARTIDA"),TEXT("HOTBAR E CIFRA"),TEXT("AJUSTES E TREINO")};
            static_assert(UE_ARRAY_COUNT(Groups)==FugaKeys::Columns);
            for (int32 Column=0;Column<FugaKeys::Columns;++Column)
                Text(KeyLeft(Column*FugaKeys::Rows)+10,KeyTop-19,10,Groups[Column],Fog,FName("Bold"));
            const auto& Keys=Panel.Keys;
            for (int32 Index=0;Index<FugaKeys::Count;++Index)
            {
                const auto Action=EFugaAction(Index);
                const float KL=KeyLeft(Index),KT=KeyRowTop(Index);
                const bool Focus=Keys.Row==Index;
                const bool Capturing=Focus && Keys.bCapture;
                if (Focus) Round(KL,KT,KeyWidth,KeyHeight,0,Capturing ? (Keys.bWarning ? Alert : Lime) : Cyan);
                const auto Ink=Focus ? Cobalt : White;
                Text(KL+10,KT+5,11,FugaKeys::Label(Action),Ink.CopyWithNewOpacity(Focus ? 1.f : .86f),FName("Bold"));
                const bool Changed=FugaKeys::Get(Action)!=FugaKeys::Default(Action);
                const FString Name=Capturing ? FString(TEXT("Prime…")) : FugaKeys::Name(Action);
                const float ChipW=82.f,ChipX=KL+KeyWidth-ChipW-4;
                Text(ChipX+ChipW*.5f-3.6f*FMath::Min(Name.Len(),12),KT+5,11,Name,Focus ? Cobalt : Changed ? Lime : White,FName("Bold"));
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
                FString(TEXT("Uma tecla já usada troca com a ação que a tinha. Agachar e Deslizar podem partilhar a mesma. Backspace repõe a linha."));
            Text(X,635,11,Notice,Keys.bWarning ? Alert : Keys.bCapture ? Lime : Fog,
                Keys.bCapture || Keys.bWarning ? FName("Bold") : FName("Regular"));
        }
        Text(X,670,11,Panel.Keys.bCapture ? TEXT("Prime a nova tecla       ESC   Cancelar") :
            TEXT("TAB   Mudar de secção          ↑ ↓   Selecionar          ← →   Ajustar          ENTER   Alterar          ESC   Voltar"),Fog,Bold);
        return Layer;
    }
}
