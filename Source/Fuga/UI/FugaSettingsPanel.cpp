#include "FugaSettingsPanel.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

namespace FugaSettingsPanel
{
    namespace
    {
        constexpr float PerspectiveChoiceStep=100,PerspectiveChoiceWidth=94;
        struct FSection
        {
            const TCHAR* Name;
            const TCHAR* Description;
            int32 Rows[8]={-1,-1,-1,-1,-1,-1,-1,-1};
        };
        constexpr FSection Sections[]={
            {TEXT("Geral"),TEXT("Acesso rápido às funcionalidades de jogo"),{3,4,6,-1,-1,-1,-1,-1}},
            {TEXT("Gráficos"),TEXT("Câmara e conforto visual"),{2,5,3,-1,-1,-1,-1,-1}},
            {TEXT("Controlos"),TEXT("Rato e pontaria"),{1,6,PingRow,-1,-1,-1,-1,-1}},
            {TEXT("Áudio"),TEXT("Volume e avisos sonoros"),{0,7,8,9,10,11,12,4}},
            {TEXT("Teclas"),TEXT(""),{-1,-1,-1,-1,-1,-1,-1,-1}}
        };
        static_assert(UE_ARRAY_COUNT(Sections)==int32(EPage::Count));
        constexpr const TCHAR* Help[]={
            TEXT("Ajusta o volume de todos os sons do jogo."),
            TEXT("Aumenta o valor para virar a câmara com menos movimento do rato."),
            TEXT("Um ângulo maior mostra mais do cenário à tua volta."),
            TEXT("Suaviza o movimento da câmara durante a deslocação."),
            TEXT("Ouve um sinal sonoro ao confirmar ações."),
            TEXT("Em automático, a câmara passa para a primeira pessoa ao apontar."),
            TEXT("Alternar mantém a mira ativa até voltares a premir o botão."),
            TEXT("Água, ondas e ambiente do porto."),
            TEXT("Disparos, recargas e manuseamento."),
            TEXT("Acertos em personagens e superfícies."),
            TEXT("Voz dos anúncios de eliminação."),
            TEXT("Movimento, veículos e outros efeitos."),
            TEXT("Navegação e avisos dos menus."),
            TEXT("Escolhe o botão do rato que marca um ponto para a equipa.")
        };
        static_assert(UE_ARRAY_COUNT(Help)==GeneralCount);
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

    void FPanel::Select(EPage InPage)
    {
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
            Select(EPage((int32(Page)+1)%int32(EPage::Count)));
            return EResult::Moved;
        }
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
        else if (Key==EKeys::Right || (bConfirm && (bToggle || Id==PingRow || IsPerspective(Id)))) Direction=1;
        if (!Direction || (bRepeat && (bToggle || Id==PingRow || IsPerspective(Id)))) return EResult::None;
        return Step(Id,Direction) ? EResult::Changed : EResult::None;
    }

    EResult FPanel::Point(FVector2D P,bool bClick,const FugaSettings::FValues& Prefs,FStep Step)
    {
        if (Keys.bCapture) return EResult::None;
        const auto Hit=[&](float X,float Y,float W,float H)
        {
            return P.X>=X && P.X<X+W && P.Y>=Y && P.Y<Y+H;
        };
        if (bClick)
        {
            if (Hit(80,30,128,56)) return EResult::Back;
            for (int32 I=0;I<int32(EPage::Count);++I)
                if (Hit(TabLeft(EPage(I)),TabTop,TabWidth,TabHeight))
                {
                    Select(EPage(I));
                    return EResult::Moved;
                }
        }
        if (OnKeys())
        {
            for (int32 I=0;I<FugaKeys::Count+KeyExtras;++I)
            {
                const bool Extra=I>=FugaKeys::Count;
                const float X=KeyLeft(Extra && I==FugaKeys::Count ? 0 : I);
                if (!Hit(X,Extra ? ExtraTop : KeyRowTop(I),KeyWidth,Extra ? ExtraHeight : KeyHeight)) continue;
                const bool Changed=Keys.Row!=I;
                Keys.Row=I;
                return bClick ? Input(EKeys::Enter,false,Prefs,Step) : Changed ? EResult::Moved : EResult::None;
            }
            return EResult::None;
        }
        int32 Index=INDEX_NONE;
        for (int32 I=0;I<Count();++I)
            if (Hit(GeneralLeft,Page==EPage::Audio ? GeneralTop+I*40.f : GeneralRowTop(I),GeneralWidth,Page==EPage::Audio ? 38.f : GeneralHeight)) Index=I;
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
            const int32 Direction=Choice-int32(Prefs.PerspectiveMode);
            return Direction && Step(Id,Direction) ? EResult::Changed : EResult::Moved;
        }
        if (IsToggle(Id)) return Step(Id,1) ? EResult::Changed : EResult::None;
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
        Round(54,16,1172,688,16,Color(8,17,30,.94f));
        Round(80,30,128,56,7,Dark,Line,1);
        Text(96,47,13,TEXT("‹   Voltar"),White,Bold);
        Text(234,30,32,TEXT("Definições"),White,FName("Black"));
        Text(935,48,12,View.Status.IsEmpty() ? FString(TEXT("FUGA    /    PREFERÊNCIAS")) : View.Status,Cyan,Bold);
        for (int32 I=0;I<int32(EPage::Count);++I)
        {
            const float L=TabLeft(EPage(I));
            const bool Active=Panel.Page==EPage(I);
            Round(L,TabTop,TabWidth-4,TabHeight,5,Active ? Cyan : Color(27,43,61));
            Text(L+18,TabTop+13,11,FString::Printf(TEXT("0%d"),I+1),Active ? Cobalt : Fog);
            Text(L+53,TabTop+10,16,Sections[I].Name,Active ? Cobalt : White,Bold);
        }
        if (!Panel.OnKeys())
        {
            const auto& Section=Sections[int32(Panel.Page)];
            Text(X,181,14,Section.Description,Fog,Bold);
            for (int32 Index=0;Index<Panel.Count();++Index)
            {
                const int32 Row=Section.Rows[Index];
                const bool Audio=Panel.Page==EPage::Audio;
                const float Top=Audio ? GeneralTop+Index*40.f : GeneralRowTop(Index),Y=Top+(Audio ? -2.f : 26.f);
                const bool Focus=Panel.Row==Index;
                Round(X,Top,GeneralWidth,Audio ? 38.f : GeneralHeight,8,Focus ? Color(23,54,71) : Dark,Focus ? Cyan : Line,1.f);
                if (Focus) Round(X,Top+(Audio ? 6 : 19),4,Audio ? 26 : 56,2,Cyan);
                const auto Ink=White;
                Text(X+(Audio ? 310 : 28),Top+(Audio ? 10 : 51),13,Help[Row],Fog);
                const bool bPing=Row==PingRow;
                const EFugaSetting Setting=bPing ? EFugaSetting::Count : General[Row];
                Text(X+28,Audio ? Top+7 : Y-10,Audio ? 15 : 17,bPing ? TEXT("Botão de ping") : FugaSettings::FValues::Label(Setting),Ink,FName("Bold"));
                if (Setting==EFugaSetting::Perspective)
                {
                    constexpr const TCHAR* Choices[]={TEXT("Auto"),TEXT("1.ª"),TEXT("3.ª")};
                    static_assert(UE_ARRAY_COUNT(Choices)==FugaSettings::PerspectiveModeCount);
                    for (int32 Choice=0;Choice<FugaSettings::PerspectiveModeCount;++Choice)
                    {
                        const float Left=X+StepperLeft+Choice*PerspectiveChoiceStep;
                        const bool Selected=Choice==int32(Prefs.PerspectiveMode);
                        Round(Left,Y+6,PerspectiveChoiceWidth,30,4,Selected ? Cyan :
                            FLinearColor::Transparent,Cyan,1.f);
                        Text(Left+27,Y+11,13,Choices[Choice],Selected ? Cobalt : Ink,FName("Bold"));
                    }
                    continue;
                }
                if (IsToggle(Row))
                {
                    const bool On=Setting==EFugaSetting::AimBehavior ? Prefs.bAimToggle : Prefs.Enabled(Setting);
                    Text(X+StepperLeft+46,Y+8,15,Prefs.Text(Setting),On ? Lime : Fog,Bold);
                    const float CX=X+StepperRight-36;
                    Round(CX-32,Y+5,64,32,16,On ? Lime : Fog);
                    Round(CX+(On ? 4 : -28),Y+9,24,24,12,Cobalt);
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
                Text(X+StepperCentre-(bPing ? 3.4f : 4.f)*Value.Len()-2,Y+11,bPing ? 12 : 14,Value,Cyan,FName("Bold"));
                Stepper(StepperRight-StepperButton+6,bPing ? TEXT("›") : TEXT("+"),!bPing && Prefs.AtLimit(Setting,1));
            }
            Text(X,555,12,TEXT("As alterações são guardadas automaticamente neste PC."),Fog);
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
            Text(KeyLeft(0)+10,KeyTop-19,10,TEXT("A PÉ E ARMAS"),Fog,FName("Bold"));
            Text(KeyLeft(FugaKeys::SecondGroup)+10,KeyTop-19,10,TEXT("MALA, CARRO E PARTIDA"),Fog,FName("Bold"));
            const auto& Keys=Panel.Keys;
            for (int32 Index=0;Index<FugaKeys::Count;++Index)
            {
                const auto Action=EFugaAction(Index);
                const float KL=KeyLeft(Index),KT=KeyRowTop(Index);
                const bool Focus=Keys.Row==Index;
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
            const float FixedTop=KeyRowTop(FugaKeys::Count-1)+KeyStep+1;
            const float FixedLeft=KeyLeft(FugaKeys::SecondGroup)+10;
            Text(FixedLeft,FixedTop,10,TEXT("ATALHOS FIXOS"),Fog,FName("Bold"));
            Text(FixedLeft,FixedTop+15,10,TEXT("Esc  Menu      M  Mapa      Tab  Perfis"),Fog);
            Text(FixedLeft,FixedTop+30,10,TEXT("Y  Ping      1–5  Hotbar na Baía"),Fog);
            Text(FixedLeft,FixedTop+45,10,TEXT("F1–F4  Definições rápidas      C  Denunciar"),Fog);
            const bool bDefault=FugaKeys::IsDefault();
            const FString Extras[KeyExtras]={
                bDefault ? TEXT("Teclas predefinidas") : TEXT("Repor predefinições"),
                bMatch ? TEXT("Voltar à partida") : TEXT("Voltar ao menu")};
            for (int32 Slot=0;Slot<KeyExtras;++Slot)
            {
                const float L=KeyLeft(Slot ? FugaKeys::SecondGroup : 0);
                const bool Focus=Keys.Row==FugaKeys::Count+Slot;
                Round(L,ExtraTop,KeyWidth,ExtraHeight,6,Focus ? Cyan : Dark,Slot==0 && !bDefault && !Focus ? Lime : Line,1.f);
                Text(L+20,ExtraTop+9,13,Extras[Slot],Focus ? Cobalt : Slot==0 && !bDefault ? Lime : White,FName("Bold"));
            }
            const FString Notice=!Keys.Notice.IsEmpty() ? Keys.Notice :
                FString(TEXT("Uma tecla já usada troca com a ação que a tinha. Backspace repõe a linha."));
            Text(X,635,11,Notice,Keys.bWarning ? Alert : Keys.bCapture ? Lime : Fog,
                Keys.bCapture || Keys.bWarning ? FName("Bold") : FName("Regular"));
        }
        Text(X,670,11,Panel.Keys.bCapture ? TEXT("Prime a nova tecla       ESC   Cancelar") :
            TEXT("TAB   Mudar de secção          ↑ ↓   Selecionar          ← →   Ajustar          ENTER   Alterar          ESC   Voltar"),Fog,Bold);
        return Layer;
    }
}
