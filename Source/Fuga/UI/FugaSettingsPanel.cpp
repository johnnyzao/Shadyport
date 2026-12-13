#include "FugaSettingsPanel.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace FugaSettingsPanel
{
    namespace
    {
        constexpr float PerspectiveChoiceStep=52.f;
        constexpr float PerspectiveChoiceWidth=48.f;
        bool IsPerspective(int32 Row)
        {
            return Row>=0 && Row<SettingCount && General[Row]==EFugaSetting::Perspective;
        }
    }

    bool IsToggle(int32 Row)
    {
        if (Row<0 || Row>=SettingCount) return false;
        const EFugaSetting Setting=General[Row];
        return Setting==EFugaSetting::Motion || Setting==EFugaSetting::Confirmation || Setting==EFugaSetting::AimBehavior;
    }

    void FPanel::Open(EContext InContext)
    {
        Context=InContext;
        bKeyPane=false;
        Row=0;
        Keys.Open();
    }

    EResult FPanel::Input(const FKey& Key,bool bRepeat,const FugaSettings::FValues& Prefs,FStep Step)
    {
        if (Keys.bCapture)
        {
            if (bRepeat) return EResult::None;
            const bool bCancel=Key==EKeys::Escape;
            Keys.Capture(Key);
            return bCancel || Keys.bWarning ? EResult::Moved : EResult::Changed;
        }
        const bool bArrow=Key==EKeys::Up || Key==EKeys::Down || Key==EKeys::Left || Key==EKeys::Right;
        if (bRepeat && !bArrow) return EResult::None;
        const bool bConfirm=Key==EKeys::Enter || Key==EKeys::SpaceBar;
        if (Key==EKeys::Escape) return EResult::Back;
        if (Key==EKeys::Tab)
        {
            bKeyPane=!bKeyPane;
            return EResult::Moved;
        }
        if (bKeyPane)
        {
            // Leaving the first key column (or the reset button) returns to the general preferences.
            if (Key==EKeys::Left && (Keys.Row<FugaKeys::SecondGroup || Keys.Row==FugaKeys::Count))
            {
                bKeyPane=false;
                return EResult::Moved;
            }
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
            Row=(Row+LeftCount()+(Key==EKeys::Down ? 1 : -1))%LeftCount();
            return EResult::Moved;
        }
        if (Row>=GeneralCount)
        {
            if (bConfirm) return EResult::ExitToMenu;
            if (Key==EKeys::Right) { bKeyPane=true; return EResult::Moved; }
            return EResult::None;
        }
        const bool bToggle=IsToggle(Row);
        int32 Direction=0;
        if (Key==EKeys::Left) Direction=-1;
        else if (Key==EKeys::Right)
        {
            // Right from a toggle, or from a value at its maximum, opens the key list.
            if (!bToggle && (Row==PingRow || !Prefs.AtLimit(General[Row],1))) Direction=1;
            else
            {
                bKeyPane=true;
                return EResult::Moved;
            }
        }
        else if (bConfirm && (bToggle || Row==PingRow || IsPerspective(Row))) Direction=1;
        if (!Direction || (bRepeat && (bToggle || Row==PingRow || IsPerspective(Row)))) return EResult::None;
        return Step(Row,Direction) ? EResult::Changed : EResult::None;
    }

    EResult FPanel::Point(FVector2D P,bool bClick,const FugaSettings::FValues& Prefs,FStep Step)
    {
        if (Keys.bCapture) return EResult::None;
        int32 LeftHit=INDEX_NONE,KeyHit=INDEX_NONE;
        bool bInPanel=false;
        if (P.X>=GeneralLeft && P.X<GeneralLeft+GeneralWidth)
        {
            for (int32 Index=0;Index<GeneralCount;++Index)
                if (P.Y>=GeneralRowTop(Index) && P.Y<GeneralRowTop(Index)+GeneralHeight) LeftHit=Index;
            if (Context==EContext::Match && P.Y>=ExitTop && P.Y<ExitTop+ExitHeight) LeftHit=GeneralCount;
        }
        if (LeftHit==INDEX_NONE && P.X>=PanelLeft && P.X<PanelLeft+PanelWidth && P.Y>=PanelTop && P.Y<PanelTop+PanelHeight)
        {
            bInPanel=true;
            if (P.Y>=ExtraTop && P.Y<ExtraTop+ExtraHeight)
            {
                for (int32 Slot=0;Slot<KeyExtras;++Slot)
                {
                    const float Left=KeyLeft(Slot ? FugaKeys::SecondGroup : 0);
                    if (P.X>=Left && P.X<Left+KeyWidth) KeyHit=FugaKeys::Count+Slot;
                }
            }
            else
                for (int32 Index=0;Index<FugaKeys::Count;++Index)
                {
                    const float Left=KeyLeft(Index),Top=KeyRowTop(Index);
                    if (P.X>=Left && P.X<Left+KeyWidth && P.Y>=Top && P.Y<Top+KeyHeight) KeyHit=Index;
                }
        }
        if (LeftHit==INDEX_NONE && !bInPanel) return EResult::None;
        bool bChanged;
        if (LeftHit!=INDEX_NONE)
        {
            bChanged=bKeyPane || Row!=LeftHit;
            bKeyPane=false;
            Row=LeftHit;
        }
        else
        {
            bChanged=!bKeyPane || (KeyHit!=INDEX_NONE && Keys.Row!=KeyHit);
            bKeyPane=true;
            if (KeyHit!=INDEX_NONE) Keys.Row=KeyHit;
        }
        if (!bClick) return bChanged && (LeftHit!=INDEX_NONE || KeyHit!=INDEX_NONE) ? EResult::Moved : EResult::None;
        if (bKeyPane) return KeyHit==INDEX_NONE ? EResult::Moved : Input(EKeys::Enter,false,Prefs,Step);
        if (Row>=GeneralCount) return EResult::ExitToMenu;
        if (IsPerspective(Row))
        {
            const float X=P.X-GeneralLeft-StepperLeft;
            if (X<0) return EResult::Moved;
            const int32 Choice=FMath::FloorToInt(X/PerspectiveChoiceStep);
            if (Choice>=FugaSettings::PerspectiveModeCount ||
                X-Choice*PerspectiveChoiceStep>=PerspectiveChoiceWidth) return EResult::Moved;
            const int32 Direction=Choice-int32(Prefs.PerspectiveMode);
            return Direction && Step(Row,Direction) ? EResult::Changed : EResult::Moved;
        }
        if (IsToggle(Row)) return Step(Row,1) ? EResult::Changed : EResult::None;
        if (P.X<GeneralLeft+StepperLeft-10.f) return EResult::Moved;
        return Step(Row,P.X<GeneralLeft+StepperCentre ? -1 : 1) ? EResult::Changed : EResult::None;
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
        Round(X,75,31,3,0,Cyan);
        Text(X+44,65,11,bMatch ? TEXT("BAÍA DA MARÉ     /     DEFINIÇÕES") : TEXT("FUGA     /     DEFINIÇÕES"),Fog,FName("Bold"));
        Text(X-3,92,42,TEXT("Definições"),White,FName("Black"));
        if (!View.Status.IsEmpty()) Text(PanelLeft+PanelWidth-14.f*View.Status.Len()*.62f,40,14,View.Status,Cyan,FName("Bold"));
        Text(X,172,13,TEXT("JOGO"),Panel.bKeyPane ? Fog : Cyan,FName("Bold"));

        for (int32 Row=0;Row<GeneralCount;++Row)
        {
            const float Y=GeneralRowTop(Row);
            const bool Focus=!Panel.bKeyPane && Panel.Row==Row;
            Round(X,Y,GeneralWidth,GeneralHeight,6,Focus ? Cyan : Dark,Line,1.f);
            const auto Ink=Focus ? Cobalt : White;
            const bool bPing=Row==PingRow;
            const EFugaSetting Setting=bPing ? EFugaSetting::Count : General[Row];
            Text(X+20,Y+10,14,bPing ? TEXT("Botão de ping") : FugaSettings::FValues::Label(Setting),Ink,FName("Bold"));
            if (Setting==EFugaSetting::Perspective)
            {
                constexpr const TCHAR* Choices[]={TEXT("Auto"),TEXT("1.ª"),TEXT("3.ª")};
                static_assert(UE_ARRAY_COUNT(Choices)==FugaSettings::PerspectiveModeCount);
                for (int32 Choice=0;Choice<FugaSettings::PerspectiveModeCount;++Choice)
                {
                    const float Left=X+StepperLeft+Choice*PerspectiveChoiceStep;
                    const bool Selected=Choice==int32(Prefs.PerspectiveMode);
                    Round(Left,Y+6,PerspectiveChoiceWidth,30,4,Selected ? (Focus ? Cobalt : Cyan) :
                        FLinearColor::Transparent,Focus ? Cobalt : Cyan,1.f);
                    Text(Left+12,Y+11,13,Choices[Choice],Selected ? (Focus ? White : Cobalt) : Ink,FName("Bold"));
                }
                continue;
            }
            if (Setting==EFugaSetting::AimBehavior)
            {
                Text(X+StepperLeft+14,Y+11,13,Prefs.Text(Setting),Focus ? Cobalt : Cyan,FName("Bold"));
                continue;
            }
            if (IsToggle(Row))
            {
                const bool On=Prefs.Enabled(Setting);
                Text(X+StepperLeft+14,Y+11,13,Prefs.Text(Setting),Focus ? Cobalt : On ? Lime : Fog,FName("Bold"));
                const float CX=X+StepperRight-18,CY=Y+GeneralHeight*.5f;
                Round(CX-7,CY-7,14,14,7,On ? (Focus ? Cobalt : Lime) : FLinearColor::Transparent,Focus ? Cobalt : On ? Lime : Fog,1.5f);
                continue;
            }
            const auto Stepper=[&](float Left,const TCHAR* Sign,bool bLimit)
            {
                const auto Tint=bLimit ? Ink.CopyWithNewOpacity(.3f) : Ink;
                Round(X+Left,Y+6,StepperButton,30,4,FLinearColor::Transparent,Tint,1.f);
                Text(X+Left+13,Y+7,16,Sign,Tint,FName("Bold"));
            };
            const FString Value=bPing ? View.PingName : Prefs.Text(Setting);
            Stepper(StepperLeft-10,bPing ? TEXT("‹") : TEXT("−"),!bPing && Prefs.AtLimit(Setting,-1));
            Text(X+StepperCentre-(bPing ? 3.4f : 4.f)*Value.Len()-2,Y+11,bPing ? 12 : 14,Value,Focus ? Cobalt : Cyan,FName("Bold"));
            Stepper(StepperRight-StepperButton+6,bPing ? TEXT("›") : TEXT("+"),!bPing && Prefs.AtLimit(Setting,1));
        }
        if (bMatch)
        {
            const bool Focus=Panel.ExitSelected();
            Round(X,ExitTop,GeneralWidth,ExitHeight,6,Focus ? Alert : Dark,Focus ? Alert : Alert.CopyWithNewOpacity(.55f),1.f);
            Text(X+20,ExitTop+10,14,TEXT("Sair para o menu"),Focus ? Cobalt : Alert,FName("Bold"));
            Text(X+GeneralWidth-150,ExitTop+12,11,TEXT("O jogo continua"),Focus ? Cobalt : Fog);
        }
        else
        {
            Text(X,ExitTop+2,12,TEXT("As alterações ficam gravadas neste PC e valem para a"),Fog);
            Text(X,ExitTop+22,12,TEXT("Baía, a Doca 07, a Doca 09 e a pista de testes."),Fog);
        }

        Round(PanelLeft,PanelTop,PanelWidth,PanelHeight,12,Dark,Panel.bKeyPane ? Color(74,216,232,.55f) : Color(74,216,232,.22f),1.f);
        Text(PanelLeft+24,PanelTop+12,12,TEXT("TECLAS    /    ENTER OU CLIQUE PARA MUDAR"),Panel.bKeyPane ? Cyan : Fog,FName("Bold"));
        Text(KeyLeft(0)+10,KeyTop-19,10,TEXT("A PÉ E ARMAS"),Fog,FName("Bold"));
        Text(KeyLeft(FugaKeys::SecondGroup)+10,KeyTop-19,10,TEXT("MALA, CARRO E PARTIDA"),Fog,FName("Bold"));
        const auto& Keys=Panel.Keys;
        for (int32 Index=0;Index<FugaKeys::Count;++Index)
        {
            const auto Action=EFugaAction(Index);
            const float KL=KeyLeft(Index),KT=KeyRowTop(Index);
            const bool Focus=Panel.bKeyPane && Keys.Row==Index;
            const bool Capturing=Focus && Keys.bCapture;
            if (Focus) Round(KL,KT,KeyWidth,KeyHeight,4,Capturing ? (Keys.bWarning ? Alert : Lime) : Cyan);
            const auto Ink=Focus ? Cobalt : White;
            Text(KL+10,KT+5,11,FugaKeys::Label(Action),Ink.CopyWithNewOpacity(Focus ? 1.f : .86f),FName("Bold"));
            const bool Changed=FugaKeys::Get(Action)!=FugaKeys::Default(Action);
            const FString Name=Capturing ? FString(TEXT("Prime…")) : FugaKeys::Name(Action);
            const float ChipW=96.f,ChipX=KL+KeyWidth-ChipW-4;
            Round(ChipX,KT+3,ChipW,KeyHeight-6,4,Focus ? Color(12,23,38,.18f) : Color(255,255,255,.05f),
                Focus ? Cobalt : Changed ? Lime : Color(255,255,255,.22f),1.f);
            Text(ChipX+ChipW*.5f-3.6f*FMath::Min(Name.Len(),12),KT+5,11,Name,Focus ? Cobalt : Changed ? Lime : White,FName("Bold"));
        }
        const float FixedTop=KeyRowTop(FugaKeys::Count-1)+KeyStep+12;
        const float FixedLeft=KeyLeft(FugaKeys::SecondGroup)+10;
        Text(FixedLeft,FixedTop,10,TEXT("ATALHOS FIXOS"),Fog,FName("Bold"));
        Text(FixedLeft,FixedTop+18,10,TEXT("Esc  Menu      M  Mapa      Tab  Perfis"),Fog);
        Text(FixedLeft,FixedTop+34,10,TEXT("Y  Ping      1–5  Hotbar na Baía"),Fog);
        Text(FixedLeft,FixedTop+50,10,TEXT("F1–F4  Definições rápidas      C  Denunciar"),Fog);
        const bool bDefault=FugaKeys::IsDefault();
        const FString Extras[KeyExtras]={
            bDefault ? TEXT("Teclas predefinidas") : TEXT("Repor predefinições"),
            bMatch ? TEXT("Voltar à partida") : TEXT("Voltar ao menu")};
        for (int32 Slot=0;Slot<KeyExtras;++Slot)
        {
            const float L=KeyLeft(Slot ? FugaKeys::SecondGroup : 0);
            const bool Focus=Panel.bKeyPane && Keys.Row==FugaKeys::Count+Slot;
            Round(L,ExtraTop,KeyWidth,ExtraHeight,6,Focus ? Cyan : Dark,Slot==0 && !bDefault && !Focus ? Lime : Line,1.f);
            Text(L+20,ExtraTop+9,13,Extras[Slot],Focus ? Cobalt : Slot==0 && !bDefault ? Lime : White,FName("Bold"));
        }
        const FString Notice=!Keys.Notice.IsEmpty() ? Keys.Notice :
            FString(TEXT("Uma tecla já usada troca com a ação que a tinha. Backspace repõe a linha."));
        Text(PanelLeft+24,PanelTop+PanelHeight-30,11,Notice,Keys.bWarning ? Alert : Keys.bCapture ? Lime : Fog,
            Keys.bCapture || Keys.bWarning ? FName("Bold") : FName("Regular"));
        Text(X,666.f,10,Keys.bCapture ? FString(TEXT("PRIME A NOVA TECLA      ESC  CANCELAR")) :
            FString::Printf(TEXT("↑ ↓ ← →  NAVEGAR      ENTER  MUDAR      TAB  JOGO / TECLAS      BACKSPACE  REPOR      ESC  %s"),
                bMatch ? TEXT("VOLTAR À PARTIDA") : TEXT("VOLTAR")),
            Fog.CopyWithNewOpacity(.78f),FName("Bold"));
        return Layer;
    }
}
