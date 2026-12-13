#include "FugaHUDViews.h"
#include "FugaSlotArt.h"
#include "FugaGame.h"
#include "FugaBlock.h"
#include "FugaCar.h"
#include "FugaConnection.h"
#include "FugaEstaleiro.h"
#include "FugaCaldeira.h"
#include "FugaPings.h"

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

        void VitalSigns(const FBruma& B,const AFugaCharacter& P,const AFugaGameState& GS,float Bottom,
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
            for (int I=0;I<Team.Num();++I)
            {
                const auto* R=Team[I];
                const auto* Other=R->GetPlayerState();
                const float Y=Bottom-84-50*(Team.Num()-1-I);
                const auto Color=I%2 ? Paint(0xf4b6db) : Sea;
                const float Frac=R->Out() ? 0.f : FMath::Clamp(R->HP*.01f,0.f,1.f);
                B.Shape(71,Y-1,4,false,Color);
                B.Say(R->IsBot() ? FString::Printf(TEXT("Simulado %02d"),R->BotNumber) :
                    Other ? Other->GetPlayerName() : TEXT("Colega"),86,Y,18,Paper,186);
                B.Say(R->Out() ? TEXT("Regresso") : FString::FromInt(R->HP),353,Y,17,Haze,74,2);
                B.Box(67,Y+16,286,3,Paper.CopyWithNewOpacity(.28f));
                B.Box(67,Y+16,286*Frac,3,Frac<.35f ? Alarm : Color);
            }
            B.Box(67,Bottom-3,24,7,C); B.Box(75.5f,Bottom-11,7,23,C);
            B.Say(FString::FromInt(HP),108,Bottom-2,55,C,108,0,-18);
            const auto* PS=P.GetPlayerState<AFugaPlayerState>();
            const FString Title=GS.bCity && PS ? FString(FugaCity::Name(PS->Profile)).ToUpper() :
                P.East() ? TEXT("NASCENTE") : TEXT("POENTE");
            B.Say(Title,226,Bottom-24,15,Paper,148,0,160);
            const int Dots=GS.bCity ? Team.Num()+1 : 3;
            for (int I=0;I<Dots;++I)
            {
                const bool On=I==0 || (Team.IsValidIndex(I-1) && !Team[I-1]->Out());
                B.Shape(438-14*I,Bottom-24,3.8f,false,C.CopyWithNewOpacity(On ? 1.f : .32f));
            }
            B.Box(226,Bottom-2,216,5,Paper.CopyWithNewOpacity(.30f));
            B.Box(226,Bottom-2,216*HP*.01f,5,C);
        }

        void Equipment(const FBruma& B,const AFugaCharacter& P,const AFugaPlayerController& PC,
            const AFugaGameState& GS,float W,float H)
        {
            const auto* PS=P.GetPlayerState<AFugaPlayerState>();
            const bool Civil=GS.bCity && PS && PS->Profile==FugaCity::Civil;
            const double Now=P.Clock();
            const bool Busy=P.Ride || P.HasCase();
            const bool Tool=P.Utility>0 && P.Utility<=Caldeira::Count;
            const bool Special=P.Facet>0 && P.Facet<=Facetas::Count;
            const bool Reload=P.ReloadUntil>Now;
            const float X=W-298,Y=H-78;
            if (!Civil && !Busy && !Tool && !Special && P.Aim<.65f && !FFugaBlockShop::EmptyHands(P))
            {
                const auto C=P.Ammo()<=3 ? Alarm : Paper;
                FVector2D Anchor;
                const bool Projected=PC.ProjectWorldLocationToScreen(P.EquipmentAnchor(),Anchor,true);
                Anchor/=B.Scale;
                const bool InFrame=Projected && Anchor.X>0 && Anchor.X<W && Anchor.Y>0 && Anchor.Y<H;
                const float Ax=InFrame ? FMath::Clamp(float(Anchor.X)+57,W*.5f+64,W-200) : W-224;
                const float Ay=InFrame ? FMath::Clamp(float(Anchor.Y)-80,160.f,H-200) : H-210;
                const float Fraction=Reload ? 1-float(P.ReloadUntil-Now)/float(FugaFps::MatchSlot(P.bCompact).ReloadSeconds) :
                    float(P.Ammo())/FMath::Max(1,P.Capacity());
                if (InFrame)
                {
                    B.Line(Anchor.X,Anchor.Y,Ax,Ay,Night.CopyWithNewOpacity(.67f),3);
                    B.Line(Anchor.X,Anchor.Y,Ax,Ay,Paper.CopyWithNewOpacity(.86f),1.6f);
                    B.Shape(Anchor.X,Anchor.Y,4,false,Sand);
                }
                B.Say(FString::Printf(TEXT("%02d"),P.Ammo()),Ax+5,Ay-41,58,C,77,0,-22);
                B.Say(FString::Printf(TEXT("/ %d"),P.Capacity()),Ax+84,Ay-33,24,Haze);
                B.Box(Ax,Ay,168,2,Paper.CopyWithNewOpacity(.77f));
                B.Box(Ax,Ay-1,168*FMath::Clamp(Fraction,0.f,1.f),4,Sand);
                B.Say(Reload ? TEXT("RECARGA") : P.EquipUntil>Now ? TEXT("TROCA") :
                    FString(Estaleiro::Designs[P.DesignIndex()].Name).ToUpper(),Ax+6,Ay+23,16,Paper,162,0,160);
            }
            if (!Civil && GS.Block) GS.Block->Shop.DrawGear(B,P);
            else if (!Civil && !PC.FieldReady())
            {
                const int N=Special || Tool ? 3 : 2;
                for (int I=0;I<N;++I)
                {
                    const bool Active=!Busy && (Tool || Special ? I==2 : I==int(P.bCompact));
                    const float L=X+116*(I+2-N);
                    const int Id=I==0 ? P.PrimaryDesign : I==1 ? 1 : Tool ? -1 : -2;
                    const auto Color=Active ? Sand : Paper.CopyWithNewOpacity(Busy ? .48f : .85f);
                    B.Box(L,Y-54,110,76,Night.CopyWithNewOpacity(Active ? .62f : .43f));
                    if (Active)
                    {
                        B.Frame(L,Y-54,110,76,Sand,1.6f);
                        B.Box(L,Y-54,110,3,Sand);
                    }
                    const float U=L+54,V=Y-28;
                    FugaSlotArt::ItemGlyph(Id,
                        [&](float A,float D,float E,float F){B.Box(U+A,V+D,E,F,Color);},
                        [&](float A,float D,float E,float F,float Size){B.Line(U+A,V+D,U+E,V+F,Color,Size);},
                        [&](float A,float D,float R){B.Shape(U+A,V+D,R,false,Color);});
                    const FString Name=I<2 ? FString::Printf(TEXT("%s  ·  %d"),Estaleiro::Designs[Id].Name,I==0 ? P.Charge : P.SpareCharge) :
                        Tool ? FString(Caldeira::Label(P.Utility-1)) : FString(Facetas::Designs[P.Facet-1].Name);
                    B.Say(Name,L+55,Y+4,16,Color,98,1);
                }
            }
            if (P.Ride)
            {
                B.BrumaIcon(EBrumaIcon::Car,W-51,Y-129,22);
                B.Say(FString::Printf(TEXT("%.0f km/h"),FMath::Abs(P.Ride->Speed)*.036),W-72,Y-129,35,Paper,230,2);
                B.Say(GS.Cargo==P.Ride ? TEXT("Mala a bordo") : P.Ride->bOpen ? TEXT("Tampa aberta") :
                    P.Ride->Driver!=&P ? TEXT("Passageiro") : TEXT("Maré GT"),W-72,Y-97,19,Sand,268,2);
                B.Box(W-250,Y-78,178,4,Paper.CopyWithNewOpacity(.3f));
                B.Box(W-250,Y-78,178*P.Ride->Integrity*.01f,4,P.Ride->Integrity<=40 ? Alarm : Mint);
            }
            else if (P.HasCase() || PC.bParcel || PC.bCard)
            {
                const float LabelY=Y-(Civil ? 4 : 81);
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
            B.Say(FString(District(P.GetActorLocation())).ToUpper(),HasDistrictIcon ? 63 : 46,47,19,Paper,310,0,120);
            if (P.Ride)
            {
                B.BrumaIcon(EBrumaIcon::Car,W-27,47,20);
                B.Say(FString::Printf(TEXT("%.0f km/h"),FMath::Abs(P.Ride->Speed)*.036),W-46,47,25,Sand,210,2);
            }
            B.Say(FString::Printf(TEXT("+ %d"),P.HP),45,H-62,32,Paper,142);
            return;
        }
        B.Fade(0,0,W,215,.59f,0); B.Fade(0,H-250,W,250,0,.68f);
        const auto* PS=P.GetPlayerState<AFugaPlayerState>();
        const bool ShowGuide=P.bShowGuide || GS.bCity;
        FTeamOverlay Overlay(P,GS,ShowGuide);
        if (ShowGuide)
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
                B.Say(PS && PS->bWanted ? TEXT("Procurado") : TEXT("Baía da Maré"),W-73,111,26,PS && PS->bWanted ? Alarm : Haze,305,2);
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
            VitalSigns(B,P,GS,H-87,Overlay);
        }
        Equipment(B,P,PC,GS,W,H);
        DrawWorldPings(B,P,PC,Overlay);
    }
}
