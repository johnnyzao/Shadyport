#include "ShadyportAlpha.h"
#include "ShadyportMaps.h"
#include "ShadyportSpeaker.h"
#include "ShadyportHUDViews.h"
#include "ShadyportVoiceComponent.h"
#include "ShadyportDownRules.h"
#include "ShadyportDrumCanvas.h"
#include "ShadyportText.h"
#include "ShadyportVideo.h"
#include "ShadyportSlotArt.h"
#include "ShadyportAmmoCard.h"
#include "ShadyportAccessories.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "ShadyportBlock.h"
#include "ShadyportCar.h"
#include "ShadyportSeats.h"
#include "ShadyportFieldInventoryUI.h"
#include "ShadyportKeys.h"
#include "ShadyportConnection.h"
#include "ShadyportShipyard.h"
#include "ShadyportCaldera.h"
#include "ShadyportPings.h"
#include "ShadyportTradeRules.h"

FShadyportAmmoCard FShadyportAmmoCard::For(const AShadyportCharacter& Player,int32 Design)
{
    if (Design<0 || Design>=Shipyard::Count) return {};
    const bool Compact=Shipyard::IsPistol(Design);
    const int32 Limit=ShadyportFps::Magazine(Design);
    FShadyportAmmoCard Card{FMath::Min(Compact ? Player.SpareCharge : Player.Charge,Limit),Limit};
    if (Design==Player.DesignIndex() && Player.ReloadUntil>0)
    {
        const double Left=Player.ReloadUntil-Player.Clock();
        if (Left>0) Card.Reload=FMath::Clamp(1.f-float(Left/ShadyportFps::ReloadSeconds(Design)),0.f,1.f);
    }
    if (const auto* PC=Cast<AShadyportPlayerController>(Player.GetController()); PC && PC->FieldReady())
        Card.Reserve=PC->FieldReserve(Design);
    return Card;
}

void FShadyportAmmoCard::Draw(const ShadyportHUDCanvas::FClay& Board,const FString& Name,float X,float Bottom,
    float Width,bool Active,float Scale) const
{
    using namespace ShadyportHUDCanvas;
    const FHaze B{Board};
    const bool Wide=Width>=94*Scale;
    const float Right=X+Width-(Wide ? 6 : 4)*Scale;
    const float Mid=Bottom-12*Scale;
    if (Wide) B.Say(Name,X+6*Scale,Mid,12*Scale,Active ? Sand : Paper,Width-62*Scale);
    B.Say(FString::FromInt(Loaded),Right-25*Scale,Mid,17*Scale,Low() ? Alarm : Paper,22*Scale,2);
    B.Say(FString::Printf(TEXT("/%d"),Behind()),Right,Mid+Scale,12*Scale,Haze,24*Scale,2);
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
        void CompassRose(const FHaze& B,float X,float Angle)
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
            FDrum{B}.Fan({{X-8,29},{X+8,29},{X,43}},Paint(0xFFD24A),Paint(0xF2A60C));
        }

        void PlateCapsules(const FHaze& B,const AShadyportCharacter& P,const AShadyportGameState& GS,
            const AShadyportPlayerController& PC,float X,float Y,float Width,bool Compact=false)
        {
            auto& View=P.LocalPlateDisplay;
            const double Now=GS.GetServerWorldTimeSeconds();
            const bool Local=PC.GetPawn()==&P;
            View.Update(P.PlateVest,P.Armor,Now);
            const int Slots=ShadyportRules::VestPlates(P.PlateVest);
            if (!Slots || P.Out()) return;
            const float Gap=Compact ? (Local ? 7.f : 5.f) : 4.f, Height=Compact ? 4.f : 7.f;
            const float Segment=(Width-Gap*(Slots-1))/Slots;
            const float Age=FMath::Clamp(float((Now-View.Broken)/ShadyportRules::FractureSeconds),0.f,1.f);
            for (int I=0;I<Slots;++I)
            {
                const float Left=X+I*(Segment+Gap);
                const float Fill=Segment*ShadyportRules::PlateFill(View.Visible,I,Slots);
                const float Trail=Segment*ShadyportRules::PlateFill(View.Trail,I,Slots);
                if (Compact) B.Panel(Left-1.5f,Y-1.5f,Segment+3,Height+3,Paint(0x081324,.8f),4);
                B.Panel(Left,Y,Segment,Height,Paint(0x0c2032),3.5f);
                if (Trail>Fill)
                {
                    B.Panel(Left,Y,Trail,Height,Paint(0xff3547),3.5f);
                    // Keep the fissures inside the lost portion, including on partial hits.
                    const float Span=Trail-Fill-8;
                    if (Span>4)
                    {
                        const int Cracks=FMath::Clamp(FMath::CeilToInt(Span/13),1,8);
                        for (int J=0;J<Cracks;++J)
                        {
                            const float At=Left+Fill+4+Span*(J+.35f+.24f*Age)/Cracks;
                            const float D=(J%2 ? -1.f : 1.f)*FMath::Min(2.f,Span*.2f);
                            B.Line(At,Y+.6f,At-D,Y+Height*.5f,Night,1.3f);
                            B.Line(At-D,Y+Height*.5f,At+D,Y+Height-.6f,Night,1.3f);
                            B.Line(At+.9f,Y+1,At-D+.9f,Y+Height*.5f,Paint(0xffd0ac,1-Age),.9f);
                            B.Box(At+D*Age,Y+1+Age*(J%2 ? Height-3 : -1),1.6f,1.4f,Paper.CopyWithNewOpacity(1-Age));
                        }
                    }
                }
                B.Panel(Left,Y,Fill,Height,Compact ? Paint(0x83f3ff) : Shield,3.5f);
                if (!Compact && Fill>4) B.Panel(Left+2,Y+2,Fill-4,3,Paint(0xf1ffff),1.5f);
            }
        }

        // A separate trail per visible slot. Never carry damage across a roster change.
        struct FHealthTrail
        {
            TWeakObjectPtr<const AShadyportCharacter> Who;
            ShadyportDrumMenu::FClock Clock;
            float Trail=0,Hold=0,Last=0;

            float Update(const AShadyportCharacter& P,float HP)
            {
                const float Dt=Clock.Tick();
                if (Who!=&P || Clock.bFresh || HP>Last)
                {
                    Who=&P;
                    Trail=HP;
                    Hold=0;
                }
                else if (HP<Last) Hold=.45f;
                Last=HP;
                Hold-=Dt;
                if (Hold<=0) Trail=FMath::Max(HP,Trail-90*Dt);
                return Trail;
            }
        };

        void DrawSpeaker(const FHaze& B,const FString& Name,float Left,float Y,float Limit,float Size,FLinearColor Ice)
        {
            if (!B.Canvas.Canvas) return;
            const float DPI=B.Canvas.Canvas->GetDPIScale();
            constexpr auto Face=ShadyportType::EFace::Label;
            auto Font=ShadyportType::Font(Face,1.f);
            Font.Size=FMath::Max(10,FMath::RoundToInt(Size*B.Scale*ShadyportType::Fit(Face)))*.75f/DPI;
            const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
            const float X=Left+10+FMath::Min(Limit,float(Measure->Measure(ShadyportText::Show(Name),Font,DPI).X/B.Scale));
#if !UE_BUILD_SHIPPING
            if (FScreenshotRequest::IsScreenshotRequested() && FParse::Param(FCommandLine::Get(),TEXT("VoiceTest")))
                UE_LOG(LogTemp,Display,TEXT("VOICE_HUD %s x=%.1f y=%.1f"),*Name,X,Y);
#endif
            SpeakerIcon(B,X,Y,Ice);
        }

        void OrbitArc(const FHaze& B,float X,float Y,float Share,FLinearColor Color,float Stroke=4)
        {
            constexpr int Sides=48;
            float U=X,V=Y-22;
            for (int I=0;I<Sides && I<Share*Sides;++I)
            {
                const float Angle=2*UE_PI*FMath::Min(Share,(I+1.f)/Sides);
                const float A=X+22*FMath::Sin(Angle), D=Y-22*FMath::Cos(Angle);
                B.Line(U,V,A,D,Color,Stroke);
                U=A; V=D;
            }
        }

        void SquadOrbit(const FHaze& B,const AShadyportCharacter& R,const AShadyportGameState& GS,
            const AShadyportPlayerController& PC,float Y,FLinearColor Tint,FHealthTrail& Damage)
        {
            constexpr float X=56, Left=93, Width=171;
            const auto* Mate=R.GetPlayerState<AShadyportPlayerState>();
            const FString Tag=Mate && !Mate->GuildTag.IsEmpty() ? FString::Printf(TEXT("[%s] "),*Mate->GuildTag) : FString();
            const FString Name=R.IsBot() && !R.SquadId() ? FString::Printf(TEXT("Bot %02d"),R.BotNumber) :
                Mate ? Tag+Mate->GetPlayerName() : TEXT("Teammate");
            const bool Out=R.Out(), Down=R.Downed(), Standing=!Down && !Out;
            const double Now=GS.GetServerWorldTimeSeconds();
            const bool Injecting=R.Consuming==ShadyportTrade::Syringe;
            const double Start=Injecting ? R.ConsumeStart : R.RescueStart, End=Injecting ? R.ConsumeEnd : R.RescueEnd;
            const bool Reviving=Down && End>Start && (Injecting || R.Rescuer);
            const int HP=Standing ? FMath::Clamp(R.HP,0,100) : 0;
            const float Trail=Damage.Update(R,HP)*.01f;
            const float Share=Reviving ? float(FMath::Clamp((Now-Start)/(End-Start),0.,1.)) :
                Down ? FMath::Clamp(float(R.DownHP)/ShadyportDown::Health,0.f,1.f) : HP*.01f;
            const bool Critical=Standing && HP<35;
            const auto Color=Reviving ? Paint(0x77ffd3) : Down || Critical ? Alarm : Out ? Haze : Paper;
            const FString Status=Out ? TEXT("Respawning") : Reviving ? TEXT("Reviving") : Down ? TEXT("Knocked") : TEXT("");
            const auto* Voice=PC.FindComponentByClass<UShadyportVoiceComponent>();
            const bool Speaking=Mate && Voice && Voice->Speaking(Mate);
            const float Limit=Width-(Standing ? 0.f : 74.f)-(Speaking ? 34.f : 0.f);
            B.Say(Name,Left,Y-10,19,Tint,Limit);
            if (Speaking) DrawSpeaker(B,Name,Left,Y-10,Limit,19,Tint);
            if (!Standing) B.Say(Status,Left+Width,Y-10,15,Color,70,2);
            if (Standing) PlateCapsules(B,R,GS,PC,Left,Y+6,Width,true);
            if (Critical)
            {
                const auto Glow=Alarm.CopyWithNewOpacity(.22f+.18f*FMath::Sin(float(FMath::Fmod(Now,2.3))*2*UE_PI/2.3f));
                B.Ring(X,Y,22,Glow,9,48);
                B.Panel(Left-3,Y+11,Width+6,12,Glow,6);
            }
            B.Ring(X,Y,22,Paint(0x081727,.76f),5,48);
            B.Panel(Left-1.5f,Y+12.5f,Width+3,9,Paint(0x081324,.85f),5);
            if (Standing && Trail>Share)
            {
                OrbitArc(B,X,Y,Trail,Alarm);
                B.Panel(Left,Y+14,Width*Trail,6,Alarm,3);
            }
            OrbitArc(B,X,Y,Share,Standing ? Tint : Color);
            B.Panel(Left,Y+14,Width*Share,6,Color,3);
            if (Down)
            {
                const double Seconds=Reviving ? FMath::Max(0.,End-Now) : R.DownHP/ShadyportDown::BleedRate;
                B.Say(FString::Printf(TEXT("%ds"),FMath::CeilToInt32(Seconds)),X,Y,17,Color,37,1);
            }
            else B.SayTitle(FString::FromInt(HP+R.TemporaryHP),X,Y,15,Color,36,1);
        }

        void VitalSigns(const FHaze& B,const AShadyportCharacter& P,const AShadyportGameState& GS,const AShadyportPlayerController& PC,float Bottom,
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
            static TArray<FHealthTrail> Trails;
            Trails.SetNum(1+Team.Num());
            for (int I=0;I<Team.Num();++I)
            {
                const float Y=Bottom-76-62*(Team.Num()-1-I);
                SquadOrbit(B,*Team[I],GS,PC,Y,I%2 ? Paint(0xf4b6db) : Sea,Trails[I+1]);
            }
            // Haze 02: fixed baseline, including when no vest is equipped.
            constexpr float Meter=32.f, Width=244.f;
            // The admin mark follows the name and still clears the health number.
            const bool bAdmin=PC.AdminMode();
            const float NameLimit=bAdmin ? 130.f : 166.f;
            const float Top=Bottom-46, Row=Bottom-22, Life=Bottom+8;
            const auto* PS=P.GetPlayerState<AShadyportPlayerState>();
            const FString Name=PS ? PS->GetPlayerName() : FString();
            B.Say(Name,Meter,Row,21,Paper,NameLimit);
            const FString Mark=TEXT("Admin");
            const float MarkLeft=Meter+(Name.IsEmpty() ? 0.f : FMath::Min(NameLimit,FDrum{B}.Wide(Name,21))+8);
            if (bAdmin) B.Say(Mark,MarkLeft,Row,16,Sand,44);
            B.SayTitle(FString::FromInt(HP+P.TemporaryHP),Meter+Width,Row,18,C,40,2);
            if (const auto* Voice=PC.FindComponentByClass<UShadyportVoiceComponent>(); Voice && Voice->Speaking(PS))
            {
                if (bAdmin) DrawSpeaker(B,Mark,MarkLeft,Row,44,16,Paint(0x83f3ff));
                else DrawSpeaker(B,Name,Meter,Row,NameLimit,21,Paint(0x83f3ff));
            }
            PlateCapsules(B,P,GS,PC,Meter,Life-10,Width,true);
            B.Panel(Meter-1.5f,Life-1.5f,Width+3,11,Paint(0x081324,.8f),6);
            B.Panel(Meter,Life,Width,8,Paint(0x102031),4);
            if (const float Lost=Trails[0].Update(P,HP); Lost>HP)
                B.Panel(Meter,Life,Width*Lost*.01f,8,Alarm,4);
            B.Panel(Meter,Life,Width*HP*.01f,8,C,4);

            constexpr float X=Meter+Width+18;
            if (GS.bCity && !GS.Block)
            {
                B.Panel(X,Top,104,72,Night.CopyWithNewOpacity(.55f),5);
                B.Ring(X+52,Top+22,12,Sea,2);
                B.Say(ShadyportKeys::Name(EShadyportAction::Report),X+52,Top+22,17,Sea,20,1);
                B.Say(FString::Printf(TEXT("%d cr"),PC.Wallet.Credits),X+52,Top+51,18,Paper,92,1);
            }
        }

        // Timed effects (approved hotbar study, effects 04 · Caixas), where the cylinder was: square boxes like the
        // hotbar slots, right-aligned above it. A box darkens from the top as its time runs out, with the seconds in
        // the corner and the effect's colour along the bottom. The rounds already show in the hotbar slot.
        void Effects(const FHaze& B,const AShadyportCharacter& P,const AShadyportPlayerController& PC,
            const AShadyportGameState& GS,float W,float H)
        {
            if (P.Out()) return;
            const auto* PS=P.GetPlayerState<AShadyportPlayerState>();
            const double Boost=PC.CocaineUntil-GS.GetServerWorldTimeSeconds();
            const double Guard=P.ShieldUntil-P.Clock();
            // The bar's top edge (1600x900 reference: 22 margin, 18 key, 6 gap, 52 slot) on this canvas.
            const float Hud=ShadyportVideo::HudScale();
            // In a car the minimal driving row sits above the bar, so the effects move above it.
            const float Bottom=H-98.f/Hud-18-(P.Ride ? 56 : 0),Size=44;
            float Right=W-32.f/Hud;
            const auto Cell=[&](FLinearColor Color,double Left,double Span,TFunctionRef<void(float,float)> Icon)
            {
                const float X=Right-Size,Y=Bottom-Size;
                B.Panel(X,Y,Size,Size,Paint(0x3a3438,.65f),3);
                Icon(X+Size*.5f,Y+Size*.5f);
                if (Span>0)
                {
                    const float Share=FMath::Clamp(float(Left/Span),0.f,1.f);
                    if (Share<1) B.Panel(X,Y,Size,Size*(1-Share),Paint(0x0c1726,.70f),3);
                    B.Say(Left<10 ? FString::Printf(TEXT("%.1f s"),Left) : FString::Printf(TEXT("%.0f s"),FMath::CeilToDouble(Left)),
                        X+Size-4,Y+Size-12,12,Paper,Size-6,2);
                }
                B.Box(X,Y+Size-2,Size,2,Color);
                Right-=Size+6;
            };
            if (Boost>0)
                Cell(Sea,Boost,ShadyportTrade::CocaineBoost,[&](float X,float Y)
                {
                    static TWeakObjectPtr<UTexture2D> Bag;
                    if (!Bag.IsValid())
                    {
                        const FString Asset=FString::Printf(TEXT("T_Field_%d"),int32(ShadyportTrade::Cocaine));
                        Bag=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Art/Clay/HUD/Inventory/%s.%s"),*Asset,*Asset),
                            nullptr,LOAD_NoWarn|LOAD_Quiet);
                    }
                    if (UTexture2D* T=Bag.Get())
                        B.HUD.DrawTexture(T,(X-15)*B.Scale,(Y-15)*B.Scale,30*B.Scale,30*B.Scale,0,0,1,1,FLinearColor::White,BLEND_Translucent);
                    else
                    {
                        B.Panel(X-7,Y-9,14,18,Paper,3);
                        B.Line(X-7,Y-4,X+7,Y-4,Sea,2);
                    }
                });
            if (Guard>0)
                Cell(Shield,Guard,ShadyportAlpha::Active(P.GetWorld()) ? ShadyportAlpha::EntryProtection : 2.5,[&](float X,float Y)
                {
                    TArray<FVector2D> Edge{{X-10,Y-9},{X,Y-12},{X+10,Y-9},{X+10,Y-1},{X+6,Y+7},{X,Y+12},{X-6,Y+7},{X-10,Y-1}};
                    for (int32 I=0;I<Edge.Num();++I) B.Line(Edge[I].X,Edge[I].Y,Edge[(I+1)%Edge.Num()].X,Edge[(I+1)%Edge.Num()].Y,Shield,2.4f);
                    B.Panel(X-6,Y-7,12,12,Shield,4);
                });
            if (PS && PS->bWanted)
                Cell(Alarm,0,0,[&](float X,float Y){ B.SayTitle(TEXT("!"),X,Y,26,Alarm,0,1); });
        }

        void SeatPicker(const FHaze& B,const AShadyportCharacter& P,float X,float Y)
        {
            static const TCHAR* const Places[]={TEXT("Driver"),TEXT("Passenger"),TEXT("Rear seat")};
            TArray<ShadyportFieldInventoryUI::FSeat> Seats;
            for (int32 N=0;N<P.Ride->SeatCount();++N)
            {
                const auto* Rider=P.Ride->Occupant(N);
                const auto* Identity=Rider ? Rider->GetPlayerState<AShadyportPlayerState>() : nullptr;
                auto& Seat=Seats.AddDefaulted_GetRef();
                Seat.Key=ShadyportKeys::Name(ShadyportKeys::Slot(N));
                Seat.Place=Places[N];
                Seat.bMine=Rider==&P;
                Seat.bFree=!Rider;
                Seat.Rider=Seat.bMine ? FString(TEXT("You")) : Seat.bFree ? FString(TEXT("Free")) : Identity ? Identity->GetPlayerName() : FString(TEXT("Bot"));
            }
            ShadyportFieldInventoryUI::DrawSeats(B,Seats,X,Y);
        }

        void Equipment(const FHaze& B,const AShadyportCharacter& P,const AShadyportPlayerController& PC,
            const AShadyportGameState& GS,float W,float H)
        {
            const auto* PS=P.GetPlayerState<AShadyportPlayerState>();
            const bool Civil=GS.bCity && PS && PS->Profile==ShadyportCity::Civil;
            const bool Busy=P.HasCase();
            const bool Tool=!P.Ride && Caldera::IsActive(P.Utility-1);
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
                    const int Id=I==0 ? P.PrimaryDesign : I==1 ? P.SidearmDesign : -1;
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
                        FShadyportAmmoCard::For(P,Id).Draw(B,Shipyard::Designs[Id].Name,L,Top+76,Width,Active,1.3f);
                    else
                        B.Say(Caldera::Label(P.Utility-1),
                            U,Top+60,16,Color,Width-12,1);
                }
            }
            if (P.Ride)
            {
                // Approved Driving HUD (01 · Arco Fino, 26 December 2026):
                // minimalist 270-degree speed arc with centered speed and km/h on the right, and the vehicle label
                // over the rounded integrity bar to its left, right-aligned with the hotbar and no dark band.
                const float Hud=ShadyportVideo::HudScale();
                const float RawSpeed=FMath::Abs(P.Ride->DriverSpeed());
                const float Kmh=RawSpeed*.036f;
                const float TopSpeed=FMath::Max(1.f,P.Ride->DriveTune().ForwardSpeed);
                const float SpeedShare=FMath::Clamp(RawSpeed/TopSpeed,0.f,1.f);
                const float Right=W-32.f/Hud, Base=H-98.f/Hud-14.f;
                constexpr float DialR=39.f;
                const float DialX=Right-DialR-2.f, DialY=Base-DialR+8.f;
                auto DrawArc=[&](float Share,FLinearColor Color,float Stroke)
                {
                    if (Share<=0.f) return;
                    constexpr int Sides=42;
                    constexpr float Start=-0.75f*UE_PI, Sweep=1.5f*UE_PI;
                    float U=DialX+DialR*FMath::Sin(Start), V=DialY-DialR*FMath::Cos(Start);
                    for (int I=0;I<Sides && I<Share*Sides;++I)
                    {
                        const float Angle=Start+Sweep*FMath::Min(Share,(I+1.f)/Sides);
                        const float A=DialX+DialR*FMath::Sin(Angle), D=DialY-DialR*FMath::Cos(Angle);
                        B.Line(U,V,A,D,Color,Stroke);
                        U=A; V=D;
                    }
                };
                DrawArc(1.f,Paint(0x081324,.78f),7.5f);
                DrawArc(1.f,Paint(0x102031,.92f),4.5f);
                if (SpeedShare>0.f) DrawArc(SpeedShare,SpeedShare>.85f ? Sand : Paper,4.5f);
                B.SayTitle(FString::Printf(TEXT("%.0f"),Kmh),DialX,DialY-4.f,29,Paper,0,1);
                B.Say(TEXT("km/h"),DialX,DialY+18.f,13,Haze,0,1);
                const float InfoRight=DialX-DialR-16.f;
                const float BarW=156.f, BarX=InfoRight-BarW, BarY=Base-12.f;
                const bool bBag=GS.Cargo==P.Ride;
                const FString Label=bBag ? TEXT("Bag on board") : P.Ride->bOpen ? TEXT("Trunk open") :
                    P.Ride->Driver!=&P ? TEXT("Passenger") : P.Ride->FleetName();
                B.Say(Label,InfoRight,BarY-16.f,18,bBag ? Sand : Paper,BarW+36.f,2);
                const float Share=FMath::Clamp(P.Ride->Integrity*.01f,0.f,1.f);
                const FLinearColor BarColor=P.Ride->Integrity<=40 ? Alarm : Paper;
                B.Panel(BarX-1.5f,BarY-1.5f,BarW+3,11,Paint(0x081324,.8f),6);
                B.Panel(BarX,BarY,BarW,8,Paint(0x102031),4);
                if (Share>0.f) B.Panel(BarX,BarY,BarW*Share,8,BarColor,4);
                // Leaves the row of effect icons free.
                const float Top=DialY-DialR-10.f;
                if (ShadyportSeats::IsOpen(P))
                    SeatPicker(B,P,Right-ShadyportSeats::Width,Top-62-ShadyportSeats::Height(P.Ride->SeatCount()));
            }
            else if (P.HasCase() || PC.bParcel || PC.bCard)
            {
                const float LabelY=Y-50;
                if (P.HasCase()) B.HazeIcon(EHazeIcon::Luggage,W-51,LabelY,22);
                B.Say(P.HasCase() ? TEXT("Bag   ·   Deck  2 s") : PC.bParcel ? TEXT("Package") : TEXT("Keycard"),
                    W-72,LabelY,22,Sand,300,2);
            }
        }
    }

    static void DrawWorldPings(const FHaze& B,const AShadyportCharacter& Player,const APlayerController& PC,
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

    void DrawHaze(const FHaze& BaseHUD,UTexture2D* Map,const AShadyportCharacter& P,
        const AShadyportPlayerController& PC,const AShadyportGameState& GS,const FObjective& Target)
    {
        FHaze B=BaseHUD;
        B.Scale*=ShadyportVideo::HudScale();
        const float W=B.Canvas.SizeX/B.Scale,H=B.Canvas.SizeY/B.Scale;
        if (PC.FieldOpen())
        {
            CompassRose(B,W*.5f,FRotator::NormalizeAxis(PC.GetControlRotation().Yaw));
            const bool HasDistrictIcon=B.HazeIcon(EHazeIcon::Lighthouse,46,47,20);
            B.Say(GS.Block && GS.Block->Shop.bLab ? FString(TEXT("TESTZONE")) : ShadyportType::Upper(FString(District(P.GetWorld(),P.GetActorLocation()))),HasDistrictIcon ? 63 : 46,47,19,Paper,310,0,120);
            if (P.Ride)
            {
                B.HazeIcon(EHazeIcon::Car,W-27,47,20);
                B.Say(FString::Printf(TEXT("%.0f km/h"),FMath::Abs(P.Ride->DriverSpeed())*.036),W-46,47,25,Sand,210,2);
            }
            PlateCapsules(B,P,GS,PC,45,H-94,142);
            B.Say(FString::Printf(TEXT("+ %d"),P.HP+P.TemporaryHP),45,H-62,32,Paper,142);
            return;
        }
        const float FadeHeight=H*.27f;
        B.Fade(0,0,W,FadeHeight,.66f,0); B.Fade(0,H-FadeHeight,W,FadeHeight,0,.66f);
        const auto* PS=P.GetPlayerState<AShadyportPlayerState>();
        const bool ShowGuide=P.bShowGuide || GS.bCity;
        FTeamOverlay Overlay(P,GS,ShowGuide);
        if (GS.bCity && !PC.Trading() && !(GS.Block && GS.Block->Shop.Open()))
            if (auto* Local=Cast<AShadyportPlayerController>(P.GetController()); Local==&PC)
                Local->LayoutChat(B.Scale,Overlay.Allies.Num());
        if (GS.Block && GS.Block->Shop.bLab)
        {
            CompassRose(B,W*.5f,FRotator::NormalizeAxis(PC.GetControlRotation().Yaw));
            VitalSigns(B,P,GS,PC,H-50,Overlay);
        }
        else if (ShowGuide)
        {
            DrawChart(B,Map,P,PC,GS,Target,Overlay,true);
            CompassRose(B,W*.5f,FRotator::NormalizeAxis(PC.GetControlRotation().Yaw));
            // Longer objectives run past the column and still clear the compass.
            constexpr float Left=MiniColumn::L,Long=400;
            B.Say(ShadyportType::Upper(ShadyportText::Show(Target.Mode)),Left,MiniColumn::Mode,18,Sand,170);
            B.Say(FString::Printf(TEXT("%.0f m"),FVector::Dist(P.GetActorLocation(),Target.Point)/100),
                Left+MiniColumn::W,MiniColumn::Mode,19,Paper,74,2);
            B.SayTitle(ShadyportType::Upper(ShadyportText::Show(Target.Task)),Left,MiniColumn::Task,22.5f,Paper,Long);
            B.Say(Target.Detail,Left,MiniColumn::Detail,19,Paper,Long);
            // The place sits under the objective and leaves the top right corner to the kill feed.
            const FString Place=ShadyportText::Show(GS.Block ? FString(TEXT("DOCK 09")) :
                ShadyportType::Upper(FString(District(P.GetWorld(),P.GetActorLocation()))));
            const bool bPlaceIcon=B.HazeIcon(EHazeIcon::Lighthouse,Left+10,MiniColumn::Place,20);
            B.Say(Place,Left+(bPlaceIcon ? 27 : 0),MiniColumn::Place,18,Paper,214,0,160);
            if (GS.Block)
                B.Say(GS.Block->bPaused ? TEXT("Paused") : TEXT("Simulation"),Left,MiniColumn::City,18,Haze,240);
            else if (GS.bCity)
                B.Say(PS && PS->bWanted ? TEXT("Wanted") : ShadyportMaps::Name(P.GetWorld()),Left,MiniColumn::City,18,PS && PS->bWanted ? Alarm : Haze,240);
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
                if (B.HazeIcon(Target.Icon,X,Y,27,true)) B.Ring(X,Y,20,Sand,2);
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
        Effects(B,P,PC,GS,W,H);
        DrawWorldPings(B,P,PC,Overlay);
    }
}
