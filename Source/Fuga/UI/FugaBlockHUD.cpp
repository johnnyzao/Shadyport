#include "FugaBlock.h"
#include "FugaKeys.h"
#include "FugaHUDViews.h"
#include "FugaChart.h"
#include "FugaCaldeira.h"
#include "FugaCity.h"
#include "FugaGame.h"
#include "FugaHUDClay.h"
#include "FugaCar.h"
#include "FugaConnection.h"
#include "Engine/World.h"

void FFugaBlock::Draw(const FugaHUDCanvas::FClay& B,const AFugaPlayerController& PC,const AFugaCharacter& P,
                      const AFugaGameState& GS,float W,float H) const
{
    using namespace FugaHUDCanvas;
    const auto* PS=P.GetPlayerState<AFugaPlayerState>();
    if (!PS) return;
    const uint8 Job=PS->Profile;
    const float Mid=W*.5f;
    const double Now=P.GetWorld()->GetTimeSeconds();
    const auto Light=Paint(0xFFFDF8),Gold=Paint(0xFFDB83),Red=Paint(0xFF8065),Black=Paint(0x101C29,.90f);
    const auto Label=[&](FString Text,float X,float Y,float Size,FLinearColor Color,float Limit,bool Centre=false)
    {
        B.Label(Text,X+1.2f,Y+1.4f,Size,Black,Limit,Centre);
        B.Label(Text,X,Y,Size,Color,Limit,Centre);
    };
    const auto Tint=[](int32 Profile){return Profile==FugaCity::Civil ? Mint : Profile==FugaCity::Thief ? Yellow : Blue;};
    if (Shop.bLab)
    {
        const FBruma UI{{{B.HUD,B.Canvas,B.Scale},nullptr,B.BrumaAtlas}};
        UI.Panel(24,22,321,65,Paint(0x0C1726,.88f),8);
        UI.Say(TEXT("PÁTIO DA FOZ     /     ADMIN"),40,41,14,Paint(0x4AD8E8));
        UI.Say(FugaKeys::Name(EFugaAction::YardCars)+TEXT(" Carros   ")+FugaKeys::Name(EFugaAction::YardShop)+TEXT(" Loja   ")+FugaKeys::Name(EFugaAction::Trial3)+TEXT(" Bots   ")+FugaKeys::Name(EFugaAction::Flight)+TEXT(" Voo"),40,68,15,Paper,289);
        if (Shop.Available(P) && (Shop.Near(P) || Shop.AtCars(P)))
            Label(FugaKeys::Name(EFugaAction::Use)+(Shop.AtCars(P) ? TEXT("   Comprar carro") : TEXT("   Comprar equipamento")),Mid,H*.5f+80,20,Light,420,true);
        if (Now<NoticeUntil || Now<PC.MessageUntil)
            Label(Now<PC.MessageUntil ? PC.CityMessage : Bulletin,Mid,H-190,20,Light,520,true);
        if (PC.IsInputKeyDown(FugaKeys::Get(EFugaAction::Scores)) || PC.MapOpen())
        {
            UI.Panel(Mid-326,H*.5f-217,652,434,Paint(0x0C1726,.98f),12);
            UI.Say(TEXT("PÁTIO DA FOZ     /     CIRCUITO"),Mid-290,H*.5f-184,19,Paper);
            const FFugaChart Chart(B.Canvas.SizeX,B.Canvas.SizeY,true,false,true);
            const auto Mark=[&](double X,double Y,const TCHAR* Caption)
            {
                const auto Pt=Chart.Project(Origin+FVector(X,Y,0));
                UI.Say(Caption,Pt.X,Pt.Y,15,Paper,135,1);
            };
            UI.Frame(Mid-255,H*.5f-154,510,308,Paint(0x4AD8E8),3);
            Mark(-5000,0,TEXT("LOJAS")); Mark(3000,-3500,TEXT("RAMPAS"));
            Mark(5200,5000,TEXT("IMPACTO")); Mark(9560,-1800,*(FugaKeys::Name(EFugaAction::Trial3)+TEXT("  ALVOS"))); Mark(-7000,4000,TEXT("SLALOM"));
            for (const auto& Agent:Agents) if (Agent.Pawn.IsValid())
            {
                const auto Pt=Chart.Project(Agent.Pawn->GetActorLocation());
                UI.Shape(Pt.X,Pt.Y,4,false,Agent.Pawn->Out() ? Muted : Mint);
            }
            for (const auto& Car:Shop.Fleet) if (Car.IsValid())
            {
                auto Pt=Chart.Project(Car->GetActorLocation());
                UI.Shape(Pt.X,Pt.Y,5,false,Gold);
            }
            auto Here=Chart.Project(P.GetActorLocation());
            B.Icon(Pointer,Here.X,Here.Y,24,90+PC.GetControlRotation().Yaw);
            UI.Say(FugaKeys::Name(EFugaAction::Trial1)+TEXT("   Reiniciar      ")+FugaKeys::Name(EFugaAction::Trial2)+TEXT("   Limpar carros      ")+FugaKeys::Name(EFugaAction::Leave)+TEXT("   Menu"),Mid,H*.5f+185,17,Haze,600,1);
        }
        return;
    }
    if (PC.IsInputKeyDown(FugaKeys::Get(EFugaAction::Scores)) || PC.MapOpen())
    {
        FBruma{B}.Veil(Mid,H*.5f-238,476,1070);
        const float L=Mid-436,T=H*.5f-210;

        B.Label(TEXT("ZONA DE TESTES    /    ADMIN"),L+31,T+35,20,Light,460);
        B.Label(bPaused ? TEXT("Atividade suspensa") : TEXT("Atividade em curso"),L+627,T+35,17,Gold,212);
        const FFugaChart Chart(B.Canvas.SizeX,B.Canvas.SizeY,true);
        const auto Point=[&](FVector At){ return Chart.Project(At); };
        B.Panel(L+46,T+64,516,318,Slate,5);
        B.Panel(L+110,T+112,388,220,Ink,5);
        B.Label(TEXT("CIRCUITO"),L+268,T+75,14,Gold,100);
        B.Label(TEXT("ALVOS"),L+260,T+133,14,Gold,90);
        B.Label(TEXT("SLALOM"),L+408,T+182,14,Mint,90);
        B.Label(TEXT("TREINO"),L+150,T+182,14,Mint,90);
        B.Label(TEXT("DOCA 09"),L+269,T+342,14,Gold,94);
        B.Label(FugaKeys::Name(EFugaAction::Flight)+TEXT("  Voo    ")+FugaKeys::Name(EFugaAction::Trial1)+TEXT("  Reiniciar    ")+FugaKeys::Name(EFugaAction::Trial2)+TEXT("  Perfil"),L+53,T+386,14,Light,490);
        const auto Store=Point(Origin+FFugaBlockShop::Counter);
        B.Shape(Store.X,Store.Y,6,false,Sea);
        B.Label(TEXT("LOJA"),Store.X-18,Store.Y+10,13,Light,55);
        for (auto Spot : {Card,Vault,Dispatch,Depot})
        {
            const auto XY=Point(Spot);
            B.Shape(XY.X,XY.Y,5,true,Gold);
        }
        const auto Dock=Point(Ferry);
        if (!B.BrumaIcon(EBrumaIcon::Ferry,Dock.X,Dock.Y,22,true)) B.Shape(Dock.X,Dock.Y,5,true,Gold);
        for (auto Car : Cars)
            if (Car.IsValid())
            {
                const auto XY=Point(Car->GetActorLocation());
                if (!B.BrumaIcon(EBrumaIcon::Car,XY.X,XY.Y,24,true)) B.Icon(Motor,XY.X,XY.Y,30);
            }
        for (auto& Agent : Agents)
            if (auto* Bot=Agent.Pawn.Get(); Bot && Caldeira::CanSee(P,Bot->GetActorLocation()))
            {
                const auto XY=Point(Bot->GetActorLocation());
                const auto* Profile=Bot->GetPlayerState<AFugaPlayerState>();
                if (Profile) B.Shape(XY.X,XY.Y,6,false,Bot->Out() ? Red : Tint(Profile->Profile));
            }
        const auto Here=Point(P.GetActorLocation());
        B.Icon(Pointer,Here.X,Here.Y,24,90+PC.GetControlRotation().Yaw);
        for (const auto& M : FugaPings::Active(P))
        {
            const auto XY=Point(M.Point);
            if (XY.X<L+46 || XY.X>L+562 || XY.Y<T+64 || XY.Y>T+382) continue;
            B.Shape(XY.X,XY.Y,9,false,Black);
            B.Shape(XY.X,XY.Y,6,false,Sea);
        }
        const int32 Counts[]={Crashes,Falls,Reports,Arrests,Deliveries,Hauls};
        const TCHAR* Captions[]={TEXT("Colisões do par"),TEXT("Quedas"),TEXT("Denúncias"),TEXT("Detenções"),TEXT("Entregas"),TEXT("Extrações")};
        for (int32 I=0;I<6;++I)
        {
            float Y=T+98+I*45;
            B.Label(Captions[I],L+603,Y,18,Light,188);
            B.Label(FString::FromInt(Counts[I]),L+806,Y,21,Gold,40,true);
        }
        B.Label(TEXT("O treino não altera o cofre."),L+603,T+369,15,Muted,240);
        return;
    }


    FVector Goal=Card;
    FString Objective;
    EBrumaIcon GoalIcon=EBrumaIcon::None;
    if (Job==FugaCity::Police)
    {
        const bool Alert=PC.ReportUntil>GS.GetServerWorldTimeSeconds();
        Goal=Alert ? PC.Report : Vault;
        Objective=Alert ? TEXT("Investiga a denúncia") : TEXT("Patrulha o banco");
    }
    else if (Job==FugaCity::Civil)
    {
        Goal=PC.bParcel ? Depot : Dispatch;
        Objective=PC.bParcel ? TEXT("Entrega no cais") : TEXT("Recolhe a encomenda");
    }
    else if (P.HasCase() || (P.Ride && GS.Cargo==P.Ride))
    {
        Goal=Ferry;
        GoalIcon=EBrumaIcon::Ferry;
        Objective=P.Ride ? TEXT("Retira a mala") : TEXT("Entra no ferry");
    }
    else if (!GS.bLocked)
    {
        Goal=GS.Bag;
        GoalIcon=EBrumaIcon::Luggage;
        Objective=TEXT("Recupera a mala");
    }
    else if (PC.bCard)
    {
        Goal=Vault;
        Objective=!GS.bSealBroken ? TEXT("Destrói o lacre") : PC.Cipher ? TEXT("Decifra o cofre") : TEXT("Liga o descodificador");
    }
    else Objective=TEXT("Recolhe o cartão");
    const auto Delta=Goal-P.GetActorLocation();
    const FBruma Overlay{{{B.HUD,B.Canvas,FMath::Min(B.Canvas.SizeX/1600.f,B.Canvas.SizeY/900.f)},nullptr,B.BrumaAtlas}};
    const FObjective Target{Goal,FString(FugaCity::Name(Job)).ToUpper(),Objective,
        Goal==Ferry || Goal==Depot ? TEXT("Cais") : TEXT("Banco"),GoalIcon};
    DrawBruma(Overlay,nullptr,P,PC,GS,Target);
    if (Shop.Available(P))
    {
        const bool Close=Shop.Near(P);
        FVector2D At;
        if (Close)
        {
            B.Panel(Mid-134,H*.5f+63,268,42,Black,6);
            Label(FugaKeys::Name(EFugaAction::Use)+TEXT("    Loja de treino"),Mid,H*.5f+84,19,Gold,244,true);
        }
        else if (Shop.Slots.IsEmpty() && PC.ProjectWorldLocationToScreen(Origin+FFugaBlockShop::Counter+FVector(0,0,295),At))
        {
            At/=B.Scale;
            if (At.X>90 && At.X<W-90 && At.Y>112 && At.Y<H-110)
            {
                B.Panel(At.X-82,At.Y-16,164,32,Black,5);
                Label(TEXT("Loja de treino"),At.X,At.Y,16,Gold,150,true);
            }
        }
    }
    FVector2D Screen;
    for (const auto& Agent : Agents)
    {
        auto* Bot=Agent.Pawn.Get();
        if (!Bot || Bot->Out() || FVector::Dist2D(P.GetActorLocation(),Bot->GetActorLocation())>2050 ||
            !P.GetController() || !P.GetController()->LineOfSightTo(Bot,P.GetPawnViewLocation()) ||
            !Caldeira::CanSee(P,Bot->GetActorLocation())) continue;
        const auto* Other=Bot->GetPlayerState<AFugaPlayerState>();
        if (!Other || !PC.ProjectWorldLocationToScreen(Bot->GetActorLocation()+FVector(0,0,126),Screen)) continue;
        Screen/=B.Scale;
        if (Screen.Y<108 || Screen.Y>H-115) continue;
        Label(Other->bWanted ? TEXT("Procurado") : FugaCity::Name(Other->Profile),Screen.X,Screen.Y,15,
            Other->bWanted ? Red : Tint(Other->Profile),102,true);
    }
    if (PC.Cipher && GS.bLocked && PC.bCard && Delta.Size()<=FugaCity::Reach)
    {
        B.Panel(Mid-185,H*.5f+86,370,81,Black,10);
        B.Label(TEXT("Da direita para a esquerda"),Mid,H*.5f+109,16,Light,333,true);
        const TCHAR* Digits[]={TEXT(""),TEXT("ESQ"),TEXT("CIMA"),TEXT("DIR")};
        for (int32 I=0;I<3;++I)
            B.Label(Digits[PC.Cipher/(I==0 ? 1 : I==1 ? 10 : 100)%10],Mid+95-I*95,H*.5f+144,21,
                PC.Decoded>I ? Mint : Gold,84,true);
    }
    if (P.HasCase() && GS.HoldStart>=0)
        B.Bar(Mid-110,H-166,220,4,float(GS.Elapsed()-GS.HoldStart)/FugaRules::Round::Hold,Gold);
    if (Now<PC.MessageUntil || Now<NoticeUntil)
        Label(Now<PC.MessageUntil ? PC.CityMessage : Bulletin,Mid,H-137,18,Light,490,true);
}
