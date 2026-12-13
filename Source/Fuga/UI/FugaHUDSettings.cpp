#include "FugaGame.h"
#include "FugaConnection.h"
#include "FugaHUDViews.h"
#include "FugaSettings.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include <initializer_list>

void AFugaHUD::DrawSettings(const AFugaCharacter& Player,const AFugaPlayerController& PC)
{
    using namespace FugaHUDCanvas;
    using namespace FugaSettings;
    const FLayout Layout(Canvas->SizeX,Canvas->SizeY);
    const FBruma Board{{{*this,*Canvas,Layout.Scale},nullptr}};
    const float X=Layout.X,Y=Layout.Y;
    const int32 Selected=PC.SettingsSelection();
    float MouseX=0,MouseY=0;
    const bool bMouse=PC.GetMousePosition(MouseX,MouseY);
    MouseX=MouseX/Layout.Scale-X;
    MouseY=MouseY/Layout.Scale-Y;
    const int32 Hover=bMouse ? Layout.HitRow(MouseX,MouseY) : INDEX_NONE;

    const auto* State=GetWorld()->GetGameState<AFugaGameState>();
    Board.Veil(X+348,Y,550,800);
    Board.Ring(X+46,Y+63,12,Sand,2,8);
    Board.Ring(X+46,Y+63,4,Sand,2);
    for (int I=0;I<8;++I)
    {
        const float A=I*UE_PI*.25f;
        Board.Line(X+46+11*FMath::Cos(A),Y+63+11*FMath::Sin(A),X+46+16*FMath::Cos(A),Y+63+16*FMath::Sin(A),Sand,3);
    }
    Board.Say(PC.ControlsOpen() ? TEXT("Controlos") : TEXT("Definições"),X+78,Y+62,37,Paper,359,0,-18);
    Board.Say(State && !State->bCity ? RoundClock(*State) : FString(TEXT("Baía aberta")),X+667,Y+63,22,Sand,201,2);
    if (PC.ControlsOpen())
    {
        const auto List=[&](float Left,float Top,const TCHAR* Title,std::initializer_list<const TCHAR*> Lines)
        {
            Board.Text(Title,X+Left,Y+Top,Sand,1.08f,310);
            float LineY=Y+Top+24;
            for (const TCHAR* Line : Lines)
            {
                Board.Text(Line,X+Left,LineY,Ivory,.93f,310);
                LineY+=17.f;
            }
        };
        List(30,108,TEXT("A pé"),{
            TEXT("W A S D  ·  Andar"),TEXT("Rato  ·  Olhar"),TEXT("Esq.  ·  Disparar ou ataque rápido"),
            TEXT("Dir.  ·  Mirar ou ataque forte"),TEXT("Espaço  ·  Saltar"),TEXT("Shift  ·  Correr"),
            TEXT("Ctrl  ·  Agachar"),TEXT("Shift + Ctrl  ·  Deslizar"),TEXT("Q  ·  Alternar com Brasa"),TEXT("R  ·  Recarregar")
        });
        List(357,108,TEXT("Mala e carro"),{
            TEXT("E  ·  Interagir com o cofre ou a mala"),TEXT("G  ·  Largar a mala"),TEXT("V  ·  Lançar a mala"),
            TEXT("F  ·  Entrar ou sair em andamento"),TEXT("X  ·  Abrir ou fechar a bagageira"),
            TEXT("W S / A D  ·  Acelerar, recuar / virar"),TEXT("Espaço  ·  Derrapar / travar"),
            TEXT("Z · Caldeira   1–7 ou roda · Escolher"),
            TEXT("Esq. · Lançar     Dir. · Guardar")
        });
        const auto* GS=GetWorld()->GetGameState<AFugaGameState>();
        if (GS && GS->Block)
            List(30,313,TEXT("Simulação da Doca 09"),{
                TEXT("F5 · Repor tudo     F6 · Trocar perfil"),
                TEXT("F7 · Colisão     F8 · Queda de um bot"),
                TEXT("P · Parar ou retomar bots e trânsito"),
                TEXT("M / Tab · Painel   Y · Ping   Home · Menu")
            });
        else if (GS && GS->bCity)
            List(30,313,TEXT("Baía da Maré"),{
                TEXT("E · Comprar, assaltar, recolher, deter"),
                TEXT("Setas  ·  Cifra     C  ·  Denunciar"),
                TEXT("M  ·  Mapa     Tab  ·  Perfis    Y  ·  Ping"),
                PC.AdminMode() ? TEXT("K · Admin   Home · Sair sem saque") : TEXT("K · Carga    Home · Sair sem saque")
            });
        else List(30,313,TEXT("Partida"),{
            TEXT("M  ·  Mapa      Tab  ·  Classificações"),TEXT("H  ·  Guia       T  ·  Voltar à garagem"),TEXT("Y  ·  Ping      No mapa, clica para marcar")
        });
        List(357,296,TEXT("Atalhos de definições"),{
            TEXT("F1  ·  Movimento reduzido"),TEXT("F2 / F3  ·  Sensibilidade do rato"),
            TEXT("F4  ·  Campo de visão"),TEXT("B  ·  Som de confirmação"),
            TEXT("1–7  ·  Modelo     J  ·  Pendente"),
            TEXT("8, 9, 0  ·  Facas    F ou I  ·  Inspecionar")
        });
        const float Bottom=Y+FLayout::ActionsTop;
        Board.Frame(X+28,Bottom,312,51,Haze);
        Board.Say(TEXT("Voltar às definições"),X+184,Bottom+25,17,Paper,280,1);
        Board.Frame(X+356,Bottom,312,51,Sand);
        Board.Say(FString::Printf(TEXT("Ping   ·   %s"),PC.PingButtonName()),X+512,Bottom+25,18,Sand,281,1);
        Board.Say(TEXT("Para escolher o ping, usa as setas ou prime a roda ou um botão lateral."),X+28,Y+513,15,Haze,640);
        return;
    }

    const TCHAR* Labels[]={
        TEXT("Movimento reduzido"),TEXT("Campo de visão"),TEXT("Sensibilidade do rato"),
        TEXT("Som de confirmação"),TEXT("Volume geral")
    };
    const FString Values[]={
        Player.bComfort ? TEXT("Ativado") : TEXT("Desativado"),
        FString::Printf(TEXT("%.0f°"),Player.BaseFov),
        FString::Printf(TEXT("%.2f"),Player.Sensitivity).Replace(TEXT("."),TEXT(",")),
        Player.bConfirmSound ? TEXT("Ativado") : TEXT("Desativado"),
        FString::Printf(TEXT("%d%%"),Player.MasterVolume)
    };
    const bool Low[]={false,Player.BaseFov<=82.f,Player.Sensitivity<=.0301f,false,Player.MasterVolume<=0};
    const bool High[]={false,Player.BaseFov>=110.f,Player.Sensitivity>=.3199f,false,Player.MasterVolume>=100};
    for (int32 Row=0;Row<UE_ARRAY_COUNT(Labels);++Row)
    {
        const float Top=Y+FLayout::RowTop(Row);
        const bool Active=Row==Selected || Row==Hover;
        if (Active)
        {
            Board.Box(X+28,Top,640,53,Paper.CopyWithNewOpacity(.08f));
            Board.Box(X+28,Top+6,3,41,Sand);
        }
        Board.Box(X+28,Top+56,640,1,Paint(0x8195a8,.4f));
        Board.Say(Labels[Row],X+44,Top+26,18,Paper,370);
        if (FLayout::IsToggle(EFugaSetting(Row)))
        {
            const bool Enabled=Row==int32(EFugaSetting::Motion) ? Player.bComfort : Player.bConfirmSound;
            Board.Frame(X+459,Top+7,189,39,Active ? Sand : Haze,1);
            Board.Say(Values[Row],X+475,Top+26,16,Paper,126);
            if (Enabled) Board.Shape(X+625,Top+26,8,false,Sand);
            else Board.Ring(X+625,Top+26,8,Haze,1.5f);
        }
        else
        {
            const auto Adjustment=[&](float Left,const TCHAR* Caption,bool Limit)
            {
                const bool Over=Row==Hover && MouseX>=Left && MouseX<Left+FLayout::ButtonWidth;
                const auto Tint=Limit ? Muted.CopyWithNewOpacity(.45f) : Over ? Sand : Paper;
                Board.Frame(X+Left,Top+7,FLayout::ButtonWidth,39,Tint,1);
                Board.Say(Caption,X+Left+FLayout::ButtonWidth*.5f,Top+26,23,Tint,30,1);
            };
            Adjustment(FLayout::Minus,TEXT("−"),Low[Row]);
            Board.Say(Values[Row],X+553,Top+26,18,Sand,92,1);
            Adjustment(FLayout::Plus,TEXT("+"),High[Row]);
        }
    }
    const auto Action=[&](EFugaSetting Id,int32 Slot,const TCHAR* Title,bool Danger=false)
    {
        const float Left=FLayout::ActionLeft(Slot);
        const float Top=Y+FLayout::ActionsTop;
        const bool Active=Selected==int32(Id) || Hover==int32(Id);
        const auto Accent=Danger ? Coral : Sand;
        if (Active) Board.Box(X+Left,Top,FLayout::ActionWidth,FLayout::ActionHeight,Accent.CopyWithNewOpacity(.16f));
        Board.Frame(X+Left,Top,FLayout::ActionWidth,FLayout::ActionHeight,Active ? Accent : Danger ? Coral.CopyWithNewOpacity(.55f) : Haze,1);
        Board.Say(Title,X+Left+FLayout::ActionWidth*.5f,Top+25,16,Active ? Accent : Paper,FLayout::ActionWidth-18.f,1);
    };
    Action(EFugaSetting::Controls,0,TEXT("Controlos  ·  Ping"));
    Action(EFugaSetting::Return,1,TEXT("Voltar à partida"));
    Action(EFugaSetting::ExitMenu,2,TEXT("Sair para o menu"),true);
    Board.Say(TEXT("Alterações guardadas   ·   O jogo continua"),X+28,Y+515,15,Haze,423);
    Board.Say(FString::Printf(TEXT("Ping   ·   %s"),PC.PingButtonName()),X+666,Y+515,15,Sand,209,2);
}
