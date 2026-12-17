#include "ShadyportHUDViews.h"
#include "ShadyportTamborCanvas.h"
#include "ShadyportText.h"
#include "ShadyportVideo.h"
#include "ShadyportSlotArt.h"
#include "ShadyportAmmoCard.h"
#include "ShadyportAccessories.h"
#include "ShadyportGame.h"
#include "ShadyportBlock.h"
#include "ShadyportCar.h"
#include "ShadyportConnection.h"
#include "ShadyportEstaleiro.h"
#include "ShadyportCaldeira.h"
#include "ShadyportPings.h"
#include "ShadyportTradeRules.h"

FShadyportAmmoCard FShadyportAmmoCard::For(const AShadyportCharacter& Player,int32 Design)
{
    if (Design<0 || Design>=Estaleiro::Count) return {};
    // Match play shares one primary pool. Selecting another design caps it to that kit.
    const bool Compact=Design==1;
    const auto& Slot=ShadyportFps::MatchSlot(Compact);
    const int32 Limit=ShadyportAccessories::Capacity(Slot.Capacity,ShadyportAccessories::Kit(Player.AccessorySet,Design));
    FShadyportAmmoCard Card{FMath::Min(Compact ? Player.SpareCharge : Player.Charge,Limit),Limit};
    if (Design==Player.DesignIndex() && Player.ReloadUntil>0)
    {
        const double Left=Player.ReloadUntil-Player.Clock();
        if (Left>0) Card.Reload=FMath::Clamp(1.f-float(Left/Slot.ReloadSeconds),0.f,1.f);
    }
    return Card;
}

void FShadyportAmmoCard::Draw(const ShadyportHUDCanvas::FClay& Board,const FString& Name,float X,float Bottom,
    float Width,bool Active,float Scale) const
{
    using namespace ShadyportHUDCanvas;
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

namespace ShadyportHUDCanvas
{
    namespace
    {
        void CompassRose(const FBruma& B,float X,float Angle)
        {
            constexpr float Unit=45.f/12;
            const int Origin=FMath::RoundToInt(Angle/Unit);
            // Short codes stay out of the table: "W" is also the name of a key.
            const bool bLocal=ShadyportText::Portuguese();
            const TCHAR* Points[]={TEXT("N"),TEXT("NE"),TEXT("E"),TEXT("SE"),TEXT("S"),bLocal ? TEXT("SO") : TEXT("SW"),
                bLocal ? TEXT("O") : TEXT("W"),bLocal ? TEXT("NO") : TEXT("NW")};
            for (int I=Origin-24;I<=Origin+24;++I)
            {
                const float Offset=(I-Angle/Unit)*13,Pos=X+Offset;
                const float Opacity=FMath::Clamp(1.f-FMath::Abs(Offset)/338.f,0.f,1.f);
                B.Box(Pos,48,I%6 ? 1 : 2,I%6 ? 6 : 14,Paper.CopyWithNewOpacity(Opacity));
                if (I%12==0 && Opacity>.2f) B.Say(Points[(I/12+8)%8],Pos,82,FMath::Abs(Offset)<39 ? 21 : 16,
                    (FMath::Abs(Offset)<39 ? Sand : Paper).CopyWithNewOpacity(FMath::Min(1.f,Opacity*1.6f)),0,1,55);
            }
            FTambor{B}.Fan({{X-8,29},{X+8,29},{X,43}},Paint(0xFFD24A),Paint(0xF2A60C));
        }

        void PlateCapsules(const FBruma& B,const AShadyportCharacter& P,const AShadyportGameState& GS,
            const AShadyportPlayerController& PC,float X,float Y,float Width)
        {
            auto& View=P.LocalPlateDisplay;
            const double Now=GS.GetServerWorldTimeSeconds();
            View.Update(P.PlateVest,P.Armor,Now,PC.Applying==ShadyportTrade::Plate ? PC.ApplyEnd : 0.);
            const int Slots=ShadyportRules::VestPlates(P.PlateVest);
            if (!Slots || P.Out()) return;
            const float Segment=(Width-4.f*(Slots-1))/Slots;
            const float Age=FMath::Clamp(float((Now-View.Broken)/ShadyportRules::FractureSeconds),0.f,1.f);
            for (int I=0;I<Slots;++I)
            {
                const float Left=X+I*(Segment+4);
                const float Fill=Segment*ShadyportRules::PlateFill(View.Visible,I,Slots);
                const float Trail=Segment*ShadyportRules::PlateFill(View.Trail,I,Slots);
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
                B.Panel(Left,Y,Fill,7,Shield,3.5f);
                if (Fill>4) B.Panel(Left+2,Y+2,Fill-4,3,Paint(0xf1ffff),1.5f);
            }
        }

        // Bruma Refinado: 0.46% of the 1600-unit design width.
        void StatusBar(const FBruma& B,float X,float Y,float Width,float Percent,FLinearColor Color)
        {
            constexpr float Height=9.f;
            const float Fill=Width*FMath::Clamp(Percent*.01f,0.f,1.f);
            B.Panel(X-1.5f,Y-1.5f,Width+3,Height+3,Night.CopyWithNewOpacity(.7f),3);
            B.Panel(X,Y,Width,Height,Paper.CopyWithNewOpacity(.24f),2);
            B.Panel(X,Y,Fill,Height,Color,2);
            // The brass end marks the level at a glance.
            if (Fill>6) B.Box(X+Fill-4,Y,4,Height,Sand);
        }

        // Health just lost stays lit for a moment.
        float LostHealth(const AShadyportCharacter& P,float HP)
        {
            static TWeakObjectPtr<const AShadyportCharacter> Who;
            static ShadyportTambor::FClock Clock;
            static float Trail=0,Hold=0,Last=0;
            const float Dt=Clock.Tick();
            if (Who!=&P || Clock.bFresh || HP>Trail) { Who=&P; Trail=HP; }
            if (HP<Last) Hold=.45f;
            Last=HP;
            Hold-=Dt;
            if (Hold<=0) Trail=FMath::Max(HP,Trail-90*Dt);
            return Trail;
        }

        void VitalSigns(const FBruma& B,const AShadyportCharacter& P,const AShadyportGameState& GS,const AShadyportPlayerController& PC,float Bottom,
            FTeamOverlay& Overlay)
        {
            const int HP=FMath::Clamp(P.HP,0,100);
            const auto C=HP<35 ? Alarm : Paper;
            auto& Team=Overlay.Allies;
            Team.Sort([](const AShadyportCharacter& A,const AShadyportCharacter& D)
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
                const float Frac=R->Out() ? 0.f : FMath::Clamp((R->Downed() ? R->DownHP : R->HP)*.01f,0.f,1.f);
                if (!R->Out()) ++Active;
                B.Fade(32,Y-15,356,33,.52f,.18f,true);
                B.Shape(44,Y-1,4,false,Color);
                // A squad bot from the admin menu carries a name and a guild like a player.
                const auto* Mate=R->GetPlayerState<AShadyportPlayerState>();
                const FString Tag=Mate && !Mate->GuildTag.IsEmpty() ? FString::Printf(TEXT("[%s] "),*Mate->GuildTag) : FString();
                B.Say(R->IsBot() && !R->SquadId() ? FString::Printf(TEXT("Bot %02d"),R->BotNumber) :
                    Other ? Tag+Other->GetPlayerName() : TEXT("Teammate"),57,Y,18,Paper,234);
                B.Say(R->Out() ? TEXT("Respawning") : R->Downed() ? TEXT("Knocked") : FString::FromInt(R->HP),380,Y,17,Paper,74,2);
                B.Box(32,Y+14,356,3,Paper.CopyWithNewOpacity(.28f));
                B.Box(32,Y+14,356*Frac,3,Frac<.35f || R->Downed() ? Alarm : Color);
            }
            B.Fade(0,Bottom-40,520,76,.72f,0,true);
            B.Shape(53,Bottom,24,false,Steel);
            B.Shape(53,Bottom,21,false,Night);
            B.Box(42,Bottom-3.5f,22,7,C); B.Box(49.5f,Bottom-11,7,22,C);
            B.SayTitle(FString::FromInt(HP),86,Bottom,42,C,98);
            const auto* PS=P.GetPlayerState<AShadyportPlayerState>();
            constexpr float Meter=200.f;
            const FString Title=PS ? ShadyportType::Upper(ShadyportCity::Name(PS->Profile)) : FString();
            const int Slots=ShadyportRules::VestPlates(P.PlateVest);
            B.Say(Title,Meter,Bottom-(Slots ? 17 : 12),17,Paper,185,0,120);
            constexpr float Width=210.f;
            PlateCapsules(B,P,GS,PC,Meter,Bottom-3,Width);
            StatusBar(B,Meter,Bottom+9,Width,HP,C);
            if (const float Lost=LostHealth(P,HP); Lost>HP)
                B.Box(Meter+Width*HP*.01f,Bottom+9,Width*(Lost-HP)*.01f,9,Alarm);

            float X=447;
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
                B.Say(ShadyportKeys::Name(EShadyportAction::Report),X,Bottom,17,Sea,20,1);
                B.Say(FString::Printf(TEXT("%d cr"),PC.Wallet.Credits),X+27,Bottom,18,Paper,85);
                X+=124;
            }
            // Cocaine: the bag with the seconds left of the sprint boost, in every mode.
            const double Boost=PC.CocaineUntil-GS.GetServerWorldTimeSeconds();
            if (Boost>0)
            {
                B.Shape(X,Bottom,21,false,Night.CopyWithNewOpacity(.72f));
                B.Panel(X-7,Bottom-9,14,18,Paper,3);
                B.Line(X-7,Bottom-4,X+7,Bottom-4,Sea,2);
                B.Panel(X-4,Bottom+2,8,4,Sea,2);
                // The arc empties clockwise as the boost runs out.
                const float Share=FMath::Clamp(float(Boost/ShadyportTrade::CocaineBoost),0.f,1.f);
                const int32 Steps=FMath::Max(1,FMath::CeilToInt32(24*Share));
                for (int32 I=0;I<Steps;++I)
                {
                    const float A0=-UE_HALF_PI+2*UE_PI*Share*I/Steps,A1=-UE_HALF_PI+2*UE_PI*Share*(I+1)/Steps;
                    B.Line(X+24*FMath::Cos(A0),Bottom+24*FMath::Sin(A0),X+24*FMath::Cos(A1),Bottom+24*FMath::Sin(A1),Sea,2);
                }
                B.Say(FString::Printf(TEXT("+15%% · %.0f s"),FMath::CeilToDouble(Boost)),X,Bottom-35,15,Sea,83,1);
                X+=49;
            }
            if (P.ShieldUntil>P.Clock())
            {
                B.Shape(X,Bottom,21,false,Night.CopyWithNewOpacity(.72f));
                B.Line(X-9,Bottom-9,X+9,Bottom-9,Shield,2);
                for (float D : {-9.f,9.f})
                {
                    B.Line(X+D,Bottom-9,X+D,Bottom+3,Shield,2);
                    B.Line(X+D,Bottom+3,X,Bottom+11,Shield,2);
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

        // The weapon in hand: a chamber turns with every shot and the cylinder fills while reloading.
        void Cylinder(const FBruma& B,const AShadyportCharacter& P,const AShadyportPlayerController& PC,float W,float H)
        {
            const auto Card=FShadyportAmmoCard::For(P,P.DesignIndex());
            if (P.Ride || P.HasCase() || P.Utility || P.Out() || !PC.FieldReady() || FShadyportBlockShop::EmptyHands(P) || Card.Capacity<=0) return;
            static ShadyportTambor::FClock Clock;
            static ShadyportTambor::FSpring Spin;
            static int32 Fired=0,Loaded=-1,Design=-1;
            const float Dt=Clock.Tick();
            if (Clock.bFresh || Design!=P.DesignIndex()) { Design=P.DesignIndex(); Loaded=Card.Loaded; }
            if (Card.Loaded<Loaded) Fired+=Loaded-Card.Loaded;
            Loaded=Card.Loaded;
            const bool bReload=Card.Reload>=0;
            if (bReload) { Spin.X-=Dt*7; Spin.V=0; Fired=FMath::RoundToInt(-Spin.X/ShadyportTambor::Notch); }
            else Spin.To(-Fired*ShadyportTambor::Notch,Dt,900,46);
            const float Level=bReload ? Card.Reload : float(Card.Loaded)/Card.Capacity;
            uint32 Mask=0;
            for (int32 I=0;I<FMath::CeilToInt(Level*ShadyportTambor::Chambers);++I) Mask|=1u<<((Fired%ShadyportTambor::Chambers+I)%ShadyportTambor::Chambers);

            constexpr float R=37;
            const float Y=H-100.f/ShadyportVideo::HudScale()-16-R,X=W-34-R;
            const FTambor T{B};
            B.Fade(W-330,Y-R-2,330,2*R+4,0,.74f,true);
            T.Wheel(X,Y,R,Spin.X,Mask);
            const FString Total=FString::Printf(TEXT("/%d"),Card.Capacity);
            const float Right=X-R-12,Small=T.Wide(Total,22);
            B.Say(Total,Right,Y+9,22,Haze,0,2);
            B.SayTitle(FString::FromInt(Card.Loaded),Right-Small-5,Y,50,bReload ? Haze : Card.Loaded<=3 ? Alarm : Paper,0,2);
        }

        void Equipment(const FBruma& B,const AShadyportCharacter& P,const AShadyportPlayerController& PC,
            const AShadyportGameState& GS,float W,float H)
        {
            const auto* PS=P.GetPlayerState<AShadyportPlayerState>();
            const bool Civil=GS.bCity && PS && PS->Profile==ShadyportCity::Civil;
            const bool Busy=P.Ride || P.HasCase();
            const bool Tool=P.Utility>0 && P.Utility<=Caldeira::Count;
            const float Y=H-78;
            if (!Civil && GS.Block && !PC.FieldReady()) GS.Block->Shop.DrawGear(B,P);
            else if (!Civil && !PC.FieldReady())
            {
                const int N=Tool ? 3 : 2;
                for (int I=0;I<N;++I)
                {
                    const bool Active=!Busy && (Tool ? I==2 : I==int(P.bCompact));
                    const float L=W-(I==0 ? 326 : I==1 ? 176 : 408);
                    const float Width=I<2 ? 144.f : 76.f, Top=H-100;
                    const int Id=I==0 ? P.PrimaryDesign : I==1 ? 1 : -1;
                    const auto Color=Active ? Sand : Paper.CopyWithNewOpacity(Busy ? .48f : .85f);
                    B.Panel(L,Top,Width,76,Night.CopyWithNewOpacity(Active ? .72f : .55f),5);
                    if (Active)
                    {
                        B.Frame(L,Top,Width,76,Sand,2);
                        B.Box(L,Top,32,4,Sand);
                    }
                    else B.Panel(L+2,Top+73,Width-4,2.5f,Paper.CopyWithNewOpacity(.27f),1.25f);
                    const float U=L+Width*.5f,V=Top+28;
                    ShadyportSlotArt::ItemGlyph(Id,
                        [&](float A,float D,float E,float F){B.Box(U+A,V+D,E,F,Color);},
                        [&](float A,float D,float E,float F,float Size){B.Line(U+A,V+D,U+E,V+F,Color,Size);},
                        [&](float A,float D,float R){B.Shape(U+A,V+D,R,false,Color);});
                    if (I<2)
                        FShadyportAmmoCard::For(P,Id).Draw(B,Estaleiro::Designs[Id].Name,L,Top+76,Width,Active,1.3f);
                    else
                        B.Say(Caldeira::Label(P.Utility-1),
                            U,Top+60,16,Color,Width-12,1);
                }
            }
            if (P.Ride)
            {
                // The cylinder is the gauge: a chamber lights up for every 25 km/h.
                const float Kmh=FMath::Abs(P.Ride->Speed)*.036f;
                const float Top=H-100.f/ShadyportVideo::HudScale()-16-118,R=48;
                const FTambor T{B};
                B.Fade(W-470,Top,470,118,0,.78f,true);
                uint32 Mask=0;
                for (int32 I=0;I<FMath::Clamp(FMath::CeilToInt((Kmh-2)/25),0,ShadyportTambor::Chambers);++I) Mask|=1u<<I;
                const float X=W-34-R;
                T.Wheel(X,Top+59,R,0,Mask);
                const float Right=X-R-14;
                B.Say(TEXT("km/h"),Right,Top+45,20,Haze,0,2);
                B.SayTitle(FString::Printf(TEXT("%.0f"),Kmh),Right-T.Wide(TEXT("km/h"),20)-7,Top+36,52,Paper,0,2);
                B.Say(GS.Cargo==P.Ride ? TEXT("Bag on board") : P.Ride->bOpen ? TEXT("Trunk open") :
                    P.Ride->Driver!=&P ? TEXT("Passenger") : P.Ride->FleetName(),Right,Top+76,20,Paper,212,2);
                StatusBar(B,Right-208,Top+96,208,P.Ride->Integrity,P.Ride->Integrity<=40 ? Alarm : Paper);
            }
            else if (P.HasCase() || PC.bParcel || PC.bCard)
            {
                const float LabelY=Y-50;
                if (P.HasCase()) B.BrumaIcon(EBrumaIcon::Luggage,W-51,LabelY,22);
                B.Say(P.HasCase() ? TEXT("Bag   ·   Deck  2 s") : PC.bParcel ? TEXT("Package") : TEXT("Keycard"),
                    W-72,LabelY,22,Sand,300,2);
            }
        }
    }

    static void DrawWorldPings(const FBruma& B,const AShadyportCharacter& Player,const APlayerController& PC,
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
            const float Age=float(ShadyportPings::Lifetime-(M.ExpiresAt-Player.Clock()));
            if (Age>=0 && Age<.55f)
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

    void DrawBruma(const FBruma& BaseHUD,UTexture2D* Map,const AShadyportCharacter& P,
        const AShadyportPlayerController& PC,const AShadyportGameState& GS,const FObjective& Target)
    {
        FBruma B=BaseHUD;
        B.Scale*=ShadyportVideo::HudScale();
        const float W=B.Canvas.SizeX/B.Scale,H=B.Canvas.SizeY/B.Scale;
        if (PC.FieldOpen())
        {
            CompassRose(B,W*.5f,FRotator::NormalizeAxis(PC.GetControlRotation().Yaw));
            const bool HasDistrictIcon=B.BrumaIcon(EBrumaIcon::Lighthouse,46,47,20);
            B.Say(GS.Block && GS.Block->Shop.bLab ? FString(TEXT("RIVERMOUTH YARD")) : ShadyportType::Upper(FString(District(P.GetActorLocation()))),HasDistrictIcon ? 63 : 46,47,19,Paper,310,0,120);
            if (P.Ride)
            {
                B.BrumaIcon(EBrumaIcon::Car,W-27,47,20);
                B.Say(FString::Printf(TEXT("%.0f km/h"),FMath::Abs(P.Ride->Speed)*.036),W-46,47,25,Sand,210,2);
            }
            PlateCapsules(B,P,GS,PC,45,H-94,142);
            B.Say(FString::Printf(TEXT("+ %d"),P.HP),45,H-62,32,Paper,142);
            return;
        }
        const float FadeHeight=H*.27f;
        B.Fade(0,0,W,FadeHeight,.66f,0); B.Fade(0,H-FadeHeight,W,FadeHeight,0,.66f);
        const auto* PS=P.GetPlayerState<AShadyportPlayerState>();
        const bool ShowGuide=P.bShowGuide || GS.bCity;
        FTeamOverlay Overlay(P,GS,ShowGuide);
        if (GS.Block && GS.Block->Shop.bLab)
        {
            CompassRose(B,W*.5f,FRotator::NormalizeAxis(PC.GetControlRotation().Yaw));
            VitalSigns(B,P,GS,PC,H-50,Overlay);
        }
        else if (ShowGuide)
        {
            // Extends the chart frame and clears before the compass.
            B.Fade(140,44,540,154,.92f,0,true);
            DrawChart(B,Map,P,PC,GS,Target,Overlay,true);
            CompassRose(B,W*.5f,FRotator::NormalizeAxis(PC.GetControlRotation().Yaw));
            if (!B.BrumaIcon(Target.Icon,283,73,24)) FTambor{B}.Round(266,66,34,14);
            B.Say(Target.Mode,311,73,18,Sand,235,0,160);
            B.SayTitle(ShadyportType::Upper(ShadyportText::Show(Target.Task)),266,119,31,Paper,372);
            B.Say(FString::Printf(TEXT("%s  ·  %.0f m"),*Target.Detail,FVector::Dist(P.GetActorLocation(),Target.Point)/100),
                267,165,22,Paper.CopyWithNewOpacity(.88f),347);
            B.Say(GS.Block ? FString(TEXT("DOCK 09")) : ShadyportType::Upper(FString(District(P.GetActorLocation()))),W-73,66,22,Paper,369,2,160);
            B.BrumaIcon(EBrumaIcon::Lighthouse,W-50,66,23);
            if (GS.Block)
                B.Say(GS.Block->bPaused ? TEXT("Paused") : TEXT("Simulation"),W-73,111,26,Haze,305,2);
            else if (GS.bCity)
                B.Say(PS && PS->bWanted ? TEXT("Wanted") : TEXT("The Bay"),W-73,111,26,PS && PS->bWanted ? Alarm : Haze,305,2);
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
                if (B.BrumaIcon(Target.Icon,X,Y,27,true)) B.Ring(X,Y,20,Sand,2);
                else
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
        if (!GS.bCity || !PS || PS->Profile!=ShadyportCity::Civil) Cylinder(B,P,PC,W,H);
        DrawWorldPings(B,P,PC,Overlay);
    }
}
