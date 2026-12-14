#include "FugaHUDViews.h"
#include "FugaSlotArt.h"
#include "FugaAmmoCard.h"
#include "FugaAccessories.h"
#include "FugaGame.h"
#include "FugaBlock.h"
#include "FugaCar.h"
#include "FugaConnection.h"
#include "FugaEstaleiro.h"
#include "FugaCaldeira.h"
#include "FugaPings.h"

FFugaAmmoCard FFugaAmmoCard::For(const AFugaCharacter& Player,int32 Design)
{
    if (Design<0 || Design>=Estaleiro::Count) return {};
    // Match play shares one primary pool. Selecting another design caps it to that kit.
    const bool Compact=Design==1;
    const auto& Slot=FugaFps::MatchSlot(Compact);
    const int32 Limit=FugaAccessories::Capacity(Slot.Capacity,FugaAccessories::Kit(Player.AccessorySet,Design));
    FFugaAmmoCard Card{FMath::Min(Compact ? Player.SpareCharge : Player.Charge,Limit),Limit};
    if (Design==Player.DesignIndex() && Player.ReloadUntil>0)
    {
        const double Left=Player.ReloadUntil-Player.Clock();
        if (Left>0) Card.Reload=FMath::Clamp(1.f-float(Left/Slot.ReloadSeconds),0.f,1.f);
    }
    return Card;
}

void FFugaAmmoCard::Draw(const FugaHUDCanvas::FClay& Board,const FString& Name,float X,float Bottom,
    float Width,bool Active,float Scale) const
{
    using namespace FugaHUDCanvas;
    const FBruma B{Board};
    const bool Wide=Width>=94*Scale;
    const float Right=X+Width-(Wide ? 6 : 4)*Scale;
    const float Mid=Bottom-12*Scale;
    if (Wide) B.Say(Name,X+6*Scale,Mid,12*Scale,Active ? Sand : Paper,Width-62*Scale);
    B.Say(FString::FromInt(Loaded),Right-25*Scale,Mid,17*Scale,Loaded<=3 ? Alarm : Paper,22*Scale,2);
    B.Say(FString::Printf(TEXT("/%d"),Capacity),Right,Mid+Scale,12*Scale,Haze,24*Scale,2);
    if (Active && Reload>=0)
    {
        B.Box(X+2,Bottom-4*Scale,Width-4,3*Scale,Night);
        B.Box(X+2,Bottom-4*Scale,(Width-4)*Reload,3*Scale,Sand);
    }
}

namespace FugaHUDCanvas
{
    namespace
    {
        void CompassRose(const FBruma& B,float X,float Angle)
        {
            constexpr float Unit=45.f/12;
            const int Origin=FMath::RoundToInt(Angle/Unit);
            const TCHAR* Points[]={TEXT("N"),TEXT("NE"),TEXT("E"),TEXT("SE"),TEXT("S"),TEXT("SO"),TEXT("O"),TEXT("NO")};
            for (int I=Origin-24;I<=Origin+24;++I)
            {
                const float Offset=(I-Angle/Unit)*13,Pos=X+Offset;
                const float Opacity=FMath::Clamp(1.f-FMath::Abs(Offset)/338.f,0.f,1.f);
                B.Box(Pos,48,I%6 ? 1 : 2,I%6 ? 6 : 14,Paper.CopyWithNewOpacity(Opacity));
                if (I%12==0 && Opacity>.2f) B.Say(Points[(I/12+8)%8],Pos,82,FMath::Abs(Offset)<39 ? 21 : 16,
                    Paper.CopyWithNewOpacity(FMath::Min(1.f,Opacity*1.6f)),0,1,55);
            }
            if (!B.BrumaIcon(EBrumaIcon::Compass,X,36,22,false,-45.f-Angle))
                for (int I=0;I<10;++I) B.Box(X-6+I*.6f,38+I,12-I*1.2f,1.3f,Sand);
        }

        void PlateCapsules(const FBruma& B,const AFugaCharacter& P,const AFugaGameState& GS,
            const AFugaPlayerController& PC,float X,float Y,float Width)
        {
            auto& View=P.LocalPlateDisplay;
            const double Now=GS.GetServerWorldTimeSeconds();
            View.Update(P.PlateVest,P.Armor,Now,PC.Applying==FugaTrade::Plate ? PC.ApplyEnd : 0.);
            const int Slots=FugaRules::VestPlates(P.PlateVest);
            if (!Slots || P.Out()) return;
            const float Segment=(Width-4.f*(Slots-1))/Slots;
            const float Age=FMath::Clamp(float((Now-View.Broken)/FugaRules::FractureSeconds),0.f,1.f);
            for (int I=0;I<Slots;++I)
            {
                const float Left=X+I*(Segment+4);
                const float Fill=Segment*FugaRules::PlateFill(View.Visible,I,Slots);
                const float Trail=Segment*FugaRules::PlateFill(View.Trail,I,Slots);
                B.Panel(Left,Y,Segment,7,Paint(0x0c2032),3.5f);
                if (Trail>Fill)
                {
                    B.Panel(Left,Y,Trail,7,Paint(0xff3547),3.5f);
                    // Keep the fissures inside the lost portion, including on partial hits.
                    const float Span=Trail-Fill-8;
                    if (Span>4)
                    {
                        const int Cracks=FMath::Clamp(FMath::CeilToInt(Span/13),1,8);
                        for (int J=0;J<Cracks;++J)
                        {
                            const float At=Left+Fill+4+Span*(J+.35f+.24f*Age)/Cracks;
                            const float D=(J%2 ? -1.f : 1.f)*FMath::Min(2.f,Span*.2f);
                            B.Line(At,Y+.6f,At-D,Y+3.4f,Night,1.3f);
                            B.Line(At-D,Y+3.4f,At+D,Y+6.4f,Night,1.3f);
                            B.Line(At+.9f,Y+1,At-D+.9f,Y+3.4f,Paint(0xffd0ac,1-Age),.9f);
                            B.Box(At+D*Age,Y+2+Age*(J%2 ? 2 : -1),1.6f,1.4f,Paper.CopyWithNewOpacity(1-Age));
                        }
                    }
                }
                B.Panel(Left,Y,Fill,7,Sand,3.5f);
                if (Fill>4) B.Panel(Left+2,Y+2,Fill-4,3,Paint(0xf1ffff),1.5f);
            }
        }

        void VitalSigns(const FBruma& B,const AFugaCharacter& P,const AFugaGameState& GS,const AFugaPlayerController& PC,float Bottom,
            FTeamOverlay& Overlay)
        {
            const int HP=FMath::Clamp(P.HP,0,100);
            const auto C=HP<35 ? Alarm : Paper;
            auto& Team=Overlay.Allies;
            Team.Sort([](const AFugaCharacter& A,const AFugaCharacter& D)
            {
                if (A.IsBot()!=D.IsBot()) return !A.IsBot();
                if (A.IsBot()) return A.BotNumber<D.BotNumber;
                const auto* PA=A.GetPlayerState(),*PD=D.GetPlayerState();
                return (PA ? PA->GetPlayerId() : -1)<(PD ? PD->GetPlayerId() : -1);
            });
            int Active=P.Out() ? 0 : 1;
            for (int I=0;I<Team.Num();++I)
            {
                const auto* R=Team[I];
                const auto* Other=R->GetPlayerState();
                const float Y=Bottom-56-38*(Team.Num()-1-I);
                const auto Color=I%2 ? Paint(0xf4b6db) : Sea;
                const float Frac=R->Out() ? 0.f : FMath::Clamp(R->HP*.01f,0.f,1.f);
                if (!R->Out()) ++Active;
                B.Fade(32,Y-15,356,33,.52f,.18f,true);
                B.Shape(44,Y-1,4,false,Color);
                B.Say(R->IsBot() ? FString::Printf(TEXT("Simulado %02d"),R->BotNumber) :
                    Other ? Other->GetPlayerName() : TEXT("Colega"),57,Y,18,Paper,234);
                B.Say(R->Out() ? TEXT("Regresso") : FString::FromInt(R->HP),380,Y,17,Paper,74,2);
                B.Box(32,Y+14,356,3,Paper.CopyWithNewOpacity(.28f));
                B.Box(32,Y+14,356*Frac,3,Frac<.35f ? Alarm : Color);
            }
            B.Shape(53,Bottom,21,false,Night.CopyWithNewOpacity(.72f));
            B.Box(42,Bottom-3,22,6,C); B.Box(50,Bottom-11,6,22,C);
            B.Say(FString::FromInt(HP),83,Bottom,44,C,84,0,-18);
            const auto* PS=P.GetPlayerState<AFugaPlayerState>();
            const FString Title=GS.bCity && PS ? FString(FugaCity::Name(PS->Profile)).ToUpper() :
                P.East() ? TEXT("NASCENTE") : TEXT("POENTE");
            const int Slots=FugaRules::VestPlates(P.PlateVest);
            B.Say(Title,178,Bottom-(Slots ? 16 : 11),16,Paper,185,0,120);
            constexpr float Width=210.f;
            PlateCapsules(B,P,GS,PC,178,Bottom-2,Width);
            B.Box(178,Bottom+9,Width,5,Paper.CopyWithNewOpacity(.30f));
            B.Box(178,Bottom+9,Width*HP*.01f,5,C);
            float X=425;
            if (!Team.IsEmpty())
            {
                B.Shape(X,Bottom,21,false,Night.CopyWithNewOpacity(.72f));
                for (float D : {-6.f,6.f})
                {
                    B.Shape(X+D,Bottom-5,4,false,Sand);
                    B.Panel(X+D-5,Bottom+1,10,7,Sand,3);
                }
                B.Say(FString::Printf(TEXT("%d/%d"),Active,Team.Num()+1),X+27,Bottom,18,Paper,54);
                X+=81;
            }
            if (GS.bCity && !GS.Block)
            {
                B.Shape(X,Bottom,21,false,Night.CopyWithNewOpacity(.72f));
                B.Ring(X,Bottom,12,Sea,2);
                B.Say(TEXT("C"),X,Bottom,17,Sea,0,1);
                B.Say(FString::Printf(TEXT("%d cr"),PC.Wallet.Credits),X+27,Bottom,18,Paper,85);
                X+=124;
                const double Coffee=PC.CoffeeUntil-GS.GetServerWorldTimeSeconds();
                if (Coffee>0)
                {
                    B.Shape(X,Bottom,21,false,Night.CopyWithNewOpacity(.72f));
                    B.Ring(X+8,Bottom,4,Paper,2,10);
                    B.Panel(X-9,Bottom-5,16,13,Paper,3);
                    B.Line(X-5,Bottom-8,X-4,Bottom-13,Sea,2);
                    B.Line(X,Bottom-8,X+1,Bottom-13,Sea,2);
                    B.Say(FString::Printf(TEXT("+8%% · %.0f s"),Coffee),X,Bottom-35,15,Sea,83,1);
                    X+=49;
                }
            }
            if (P.ShieldUntil>P.Clock())
            {
                B.Shape(X,Bottom,21,false,Night.CopyWithNewOpacity(.72f));
                B.Line(X-9,Bottom-9,X+9,Bottom-9,Sand,2);
                for (float D : {-9.f,9.f})
                {
                    B.Line(X+D,Bottom-9,X+D,Bottom+3,Sand,2);
                    B.Line(X+D,Bottom+3,X,Bottom+11,Sand,2);
                }
                X+=49;
            }
            if (PS && PS->bWanted)
            {
                B.Shape(X,Bottom,21,false,Night.CopyWithNewOpacity(.72f));
                B.Ring(X,Bottom,16,Alarm);
                B.Say(TEXT("!"),X,Bottom,24,Alarm,0,1);
            }
        }

        void Equipment(const FBruma& B,const AFugaCharacter& P,const AFugaPlayerController& PC,
            const AFugaGameState& GS,float W,float H)
        {
            const auto* PS=P.GetPlayerState<AFugaPlayerState>();
            const bool Civil=GS.bCity && PS && PS->Profile==FugaCity::Civil;
            const bool Busy=P.Ride || P.HasCase();
            const bool Tool=P.Utility>0 && P.Utility<=Caldeira::Count;
            const bool Special=P.Facet>0 && P.Facet<=Facetas::Count;
            const float Y=H-78;
            if (!Civil && GS.Block && !PC.FieldReady()) GS.Block->Shop.DrawGear(B,P);
            else if (!Civil && !PC.FieldReady())
            {
                const int N=Special || Tool ? 3 : 2;
                for (int I=0;I<N;++I)
                {
                    const bool Active=!Busy && (Tool || Special ? I==2 : I==int(P.bCompact));
                    const float L=W-(I==0 ? 326 : I==1 ? 176 : 408);
                    const float Width=I<2 ? 144.f : 76.f, Top=H-100;
                    const int Id=I==0 ? P.PrimaryDesign : I==1 ? 1 : Tool ? -1 : -2;
                    const auto Color=Active ? Sand : Paper.CopyWithNewOpacity(Busy ? .48f : .85f);
                    B.Panel(L,Top,Width,76,Night.CopyWithNewOpacity(Active ? .72f : .55f),5);
                    if (Active)
                    {
                        B.Frame(L,Top,Width,76,Sand,2);
                        B.Box(L,Top,32,4,Sand);
                    }
                    const float U=L+Width*.5f,V=Top+28;
                    FugaSlotArt::ItemGlyph(Id,
                        [&](float A,float D,float E,float F){B.Box(U+A,V+D,E,F,Color);},
                        [&](float A,float D,float E,float F,float Size){B.Line(U+A,V+D,U+E,V+F,Color,Size);},
                        [&](float A,float D,float R){B.Shape(U+A,V+D,R,false,Color);});
                    if (I<2)
                        FFugaAmmoCard::For(P,Id).Draw(B,Estaleiro::Designs[Id].Name,L,Top+76,Width,Active,1.3f);
                    else
                        B.Say(Tool ? Caldeira::Label(P.Utility-1) : Facetas::Designs[P.Facet-1].Name,
                            U,Top+60,16,Color,Width-12,1);
                }
            }
            if (P.Ride)
            {
                B.BrumaIcon(EBrumaIcon::Car,W-51,Y-129,22);
                B.Say(FString::Printf(TEXT("%.0f km/h"),FMath::Abs(P.Ride->Speed)*.036),W-72,Y-129,35,Paper,230,2);
                B.Say(GS.Cargo==P.Ride ? TEXT("Mala a bordo") : P.Ride->bOpen ? TEXT("Tampa aberta") :
                    P.Ride->Driver!=&P ? TEXT("Passageiro") : P.Ride->FleetName(),W-72,Y-97,19,Sand,268,2);
                B.Box(W-250,Y-78,178,4,Paper.CopyWithNewOpacity(.3f));
                B.Box(W-250,Y-78,178*P.Ride->Integrity*.01f,4,P.Ride->Integrity<=40 ? Alarm : Mint);
            }
            else if (P.HasCase() || PC.bParcel || PC.bCard)
            {
                const float LabelY=Y-50;
                if (P.HasCase()) B.BrumaIcon(EBrumaIcon::Luggage,W-51,LabelY,22);
                B.Say(P.HasCase() ? TEXT("Mala   ·   Convés  2 s") : PC.bParcel ? TEXT("Encomenda") : TEXT("Cartão"),
                    W-72,LabelY,22,Sand,300,2);
            }
        }
    }

    static void DrawWorldPings(const FBruma& B,const AFugaCharacter& Player,const APlayerController& PC,
        const FTeamOverlay& Overlay)
    {
        const float W=B.Canvas.SizeX/B.Scale,H=B.Canvas.SizeY/B.Scale;
        for (const auto& M : Overlay.Markers)
        {
            const auto C=M.bOwn ? Sea : Mint;
            const FVector Delta=M.Point-Player.GetActorLocation();
            FVector2D Q(0,0);
            const bool Front=PC.ProjectWorldLocationToScreen(M.Point,Q);
            Q/=B.Scale;
            const bool OnScreen=Front && Q.X>=0 && Q.X<=W && Q.Y>=0 && Q.Y<=H;
            FVector2D Direction(0,0);
            if (!OnScreen)
            {
                const FVector2D Centre(W*.5,H*.5);
                const FVector2D Limit(W*.5-84,H*.5-84);
                const float Bearing=FRotator::NormalizeAxis(Delta.Rotation().Yaw-PC.GetControlRotation().Yaw);
                const FVector2D Offset=Front ? Q-Centre : FVector2D(Bearing<0 ? -1 : 1,0);
                const double Ratio=FMath::Max(FMath::Abs(Offset.X)/Limit.X,FMath::Abs(Offset.Y)/Limit.Y);
                Q=Centre+Offset/Ratio;
                Direction=Offset.GetSafeNormal();
            }
            const float X=Q.X,Y=Q.Y;
            const float Age=float(FugaPings::Lifetime-(M.ExpiresAt-Player.Clock()));
            if (!Player.bComfort && Age>=0 && Age<.55f)
            {
                const float Wave=Age/.55f;
                B.Ring(X,Y,15+12*Wave,C.CopyWithNewOpacity(1-Wave),2);
            }
            B.Shape(X,Y,15,false,Night.CopyWithNewOpacity(.87f));
            B.Ring(X,Y,14,C,2.5f);
            B.Shape(X,Y,5,false,C);
            if (!OnScreen)
            {
                const FVector2D Wing(-Direction.Y,Direction.X);
                const FVector2D Base=Q+Direction*21,Tip=Q+Direction*28;
                for (const double Side : {-1.,1.})
                {
                    const FVector2D A=Base+Wing*(7*Side);
                    B.Line(A.X,A.Y,Tip.X,Tip.Y,C,2.5f);
                }
            }
            const float LabelX=FMath::Clamp(X,76.f,W-76);
            const float LabelSide=Y<78 ? 1.f : -1.f;
            B.Say(FString::Printf(TEXT("%.0f m"),Delta.Size()/100),LabelX,Y+LabelSide*33,20,Paper,128,1);
            if (!M.bOwn) B.Say(M.Author,LabelX,Y+LabelSide*57,16,C,144,1);
        }
    }

    void DrawBruma(const FBruma& B,UTexture2D* Map,const AFugaCharacter& P,
        const AFugaPlayerController& PC,const AFugaGameState& GS,const FObjective& Target)
    {
        const float W=B.Canvas.SizeX/B.Scale,H=B.Canvas.SizeY/B.Scale;
        if (PC.FieldOpen())
        {
            CompassRose(B,W*.5f,FRotator::NormalizeAxis(PC.GetControlRotation().Yaw));
            const bool HasDistrictIcon=B.BrumaIcon(EBrumaIcon::Lighthouse,46,47,20);
            B.Say(GS.Block && GS.Block->Shop.bLab ? FString(TEXT("PÁTIO DA FOZ")) : FString(District(P.GetActorLocation())).ToUpper(),HasDistrictIcon ? 63 : 46,47,19,Paper,310,0,120);
            if (P.Ride)
            {
                B.BrumaIcon(EBrumaIcon::Car,W-27,47,20);
                B.Say(FString::Printf(TEXT("%.0f km/h"),FMath::Abs(P.Ride->Speed)*.036),W-46,47,25,Sand,210,2);
            }
            PlateCapsules(B,P,GS,PC,45,H-94,142);
            B.Say(FString::Printf(TEXT("+ %d"),P.HP),45,H-62,32,Paper,142);
            return;
        }
        B.Fade(0,0,W,215,.59f,0); B.Fade(0,H-250,W,250,0,.68f);
        const auto* PS=P.GetPlayerState<AFugaPlayerState>();
        const bool ShowGuide=P.bShowGuide || GS.bCity;
        FTeamOverlay Overlay(P,GS,ShowGuide);
        if (GS.Block && GS.Block->Shop.bLab)
        {
            CompassRose(B,W*.5f,FRotator::NormalizeAxis(PC.GetControlRotation().Yaw));
            VitalSigns(B,P,GS,PC,H-50,Overlay);
        }
        else if (ShowGuide)
        {
            DrawChart(B,Map,P,PC,GS,Target,Overlay,true);
            CompassRose(B,W*.5f,FRotator::NormalizeAxis(PC.GetControlRotation().Yaw));
            if (!B.BrumaIcon(Target.Icon,283,60,24)) B.Box(267,57,32,4,Sand);
            B.Say(Target.Mode,311,60,16,Paper,235,0,160);
            B.Say(Target.Task,266,102,36,Paper,362,0,-18);
            B.Say(FString::Printf(TEXT("%s  ·  %.0f m"),*Target.Detail,FVector::Dist(P.GetActorLocation(),Target.Point)/100),
                267,142,21,Haze,347);
            B.Say(GS.Block ? FString(TEXT("DOCA 09")) : FString(District(P.GetActorLocation())).ToUpper(),W-73,66,22,Paper,369,2,160);
            B.BrumaIcon(EBrumaIcon::Lighthouse,W-50,66,23);
            if (GS.Block)
                B.Say(GS.Block->bPaused ? TEXT("Suspensa") : TEXT("Simulação"),W-73,111,26,Haze,305,2);
            else if (GS.bCity)
                B.Say(PS && PS->bWanted ? TEXT("Procurado") : TEXT("Bahia"),W-73,111,26,PS && PS->bWanted ? Alarm : Haze,305,2);
            else B.Say(RoundClock(GS),W-73,108,33,GS.Elapsed()>=FugaRules::Round::Limit-15000 ? Alarm : Paper,196,2);
            // The training simulation keeps the objective on the chart and reserves world markers for pings.
            if (!GS.Block)
            {
                const FVector Delta=Target.Point-P.GetActorLocation();
                FVector2D Q;
                const bool OnScreen=PC.ProjectWorldLocationToScreen(Target.Point,Q);
                if (OnScreen) Q/=B.Scale;
                else Q=FVector2D(FRotator::NormalizeAxis(Delta.Rotation().Yaw-PC.GetControlRotation().Yaw)<0 ? 54 : W-54,H*.5);
                const float X=FMath::Clamp(float(Q.X),54.f,W-54);
                float Y=FMath::Clamp(float(Q.Y)-42,225.f,H-276);
                if (FMath::Abs(X-W*.5f)<70 && FMath::Abs(Y-H*.5f)<108) Y=H*.5f-121;
                if (!B.BrumaIcon(Target.Icon,X,Y,27,true))
                {
                    B.Ring(X,Y,17,Night.CopyWithNewOpacity(.7f),4,4);
                    B.Ring(X,Y,17,Sand,2.4f,4);
                    B.Shape(X,Y,4,false,Sand);
                }
                B.Line(X,Y+23,X,Y+40,Sand,1.8f);
                B.Say(FString::Printf(TEXT("%.0f m"),Delta.Size()/100),X,Y+61,19,Paper,98,1);
            }
            VitalSigns(B,P,GS,PC,H-50,Overlay);
        }
        Equipment(B,P,PC,GS,W,H);
        DrawWorldPings(B,P,PC,Overlay);
    }
}
