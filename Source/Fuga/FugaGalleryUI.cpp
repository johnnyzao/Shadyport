#include "FugaGallery.h"
#include "FugaPeople.h"
#include "FugaTrade.h"
#include "FugaBruma.h"
#include "FugaMenu.h"
#include "FugaRange.h"
#include "FugaRangeUI.h"
#include "FugaKitUI.h"
#include "FugaEstaleiro.h"
#include "FugaTrack.h"
#include "FugaCar.h"
#include "FugaLook.h"
#include "FugaPlayTime.h"
#include "FugaSfx.h"
#include "FugaWardrobe.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "HAL/FileManager.h"
#include "Layout/Clipping.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"

namespace GalleryUI
{
    constexpr int32 PageSize=10;
    int32 First(int32 Row,int32 Count) { return FMath::Clamp(Row-PageSize/2,0,FMath::Max(0,Count-PageSize)); }
    float Scale(const FGeometry& G)
    {
        const auto Size=G.GetLocalSize();
        return FMath::Max(.01f,float(FMath::Min(Size.X/1280.,Size.Y/720.)));
    }
    int32 Hit(const FGeometry& G,const FPointerEvent& E,EGalleryView View)
    {
        const float S=Scale(G);
        const FVector2D Pos=(G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/S+FVector2D(640,360);
        if (View==EGalleryView::Menu) return FugaMenu::Hit(Pos);
        if (View==EGalleryView::Index && Pos.X>=104 && Pos.X<1176 && Pos.Y>=164 && Pos.Y<604)
            return int32((Pos.Y-164)/44);
        return INDEX_NONE;
    }
    FString Short(const FString& S,int32 N) { return S.Len()>N ? S.Left(N-1)+TEXT("…") : S; }

    enum class ETrackPause { Resume, Reset, Sound, Motion, Menu };
    struct FTrackPauseButton
    {
        ETrackPause Action;
        float Y,Height;
        const TCHAR* Label;
    };
    constexpr FTrackPauseButton TrackPauseButtons[]={
        {ETrackPause::Resume,242,52,TEXT("Continuar")},
        {ETrackPause::Reset,303,52,TEXT("Repor os dois GT")},
        {ETrackPause::Sound,371,39,TEXT("Som")},
        {ETrackPause::Motion,419,39,TEXT("Movimento reduzido")},
        {ETrackPause::Menu,477,45,TEXT("Menu inicial")}
    };
    constexpr float TrackPauseX=442,TrackPauseWidth=396;
}

TSharedRef<SWidget> UFugaGalleryUI::RebuildWidget() { return SNew(SBox); }

int32 UFugaGalleryUI::PaintMenu(const AFugaGallery& Player,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer) const
{
    const FVector2f ViewSize(G.GetLocalSize());
    const float S=GalleryUI::Scale(G);
    const FVector2f Origin=(ViewSize-FVector2f(1280,720)*S)*.5f;
    const auto Color=[](uint8 R,uint8 Green,uint8 B,float Alpha=1.f)
    {
        FLinearColor Value=FLinearColor::FromSRGBColor(FColor(R,Green,B));
        Value.A=Alpha;
        return Value;
    };
    const auto Petrol=Color(22,51,66);
    const auto Geo=[&](float X,float Y,float W,float H)
    {
        return G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(S,Origin+FVector2f(X,Y)*S));
    };
    const auto Round=[&](float X,float Y,float W,float H,float Radius,FLinearColor Fill,FLinearColor Outline=FLinearColor::Transparent,float Border=0.f)
    {
        const FSlateRoundedBoxBrush Brush(FLinearColor::White,Radius,Outline,Border);
        FSlateDrawElement::MakeBox(Out,++Layer,Geo(X,Y,W,H),&Brush,ESlateDrawEffect::None,Fill);
    };
    const auto Text=[&](float X,float Y,float Size,const TCHAR* Label,FLinearColor Tint,const FName Typeface=FName("Regular"))
    {
        const auto Font=FCoreStyle::GetDefaultFontStyle(Typeface,Size);
        FSlateDrawElement::MakeText(Out,++Layer,Geo(X,Y,620,165),FString(Label),Font,ESlateDrawEffect::None,Tint);
    };
    const auto Stroke=[&](float X,float Y,TArray<FVector2f> Points,FLinearColor Tint,float Width=2.f)
    {
        FSlateDrawElement::MakeLines(Out,++Layer,Geo(X,Y,24,24),MoveTemp(Points),ESlateDrawEffect::None,Tint,true,Width);
    };

    // The camera is in the actual pavilion with the original Maré GT.
    Out.PushClip(FSlateClippingZone(G));
    const auto WholeView=G.ToPaintGeometry(ViewSize,FSlateLayoutTransform());
    FSlateDrawElement::MakeGradient(Out,++Layer,WholeView,{
        {FVector2f::ZeroVector,Color(10,16,19,.99f)},
        {FVector2f(Origin.X+321*S,0),Color(10,16,19,.94f)},
        {FVector2f(Origin.X+716*S,0),Color(10,16,19,.24f)},
        {FVector2f(ViewSize.X,0),Color(10,16,19,.01f)}
    },Orient_Vertical);
    FSlateDrawElement::MakeGradient(Out,++Layer,WholeView,{
        {FVector2f::ZeroVector,Color(5,12,16,0)},
        {FVector2f(0,ViewSize.Y*.73f),Color(5,12,16,0)},
        {FVector2f(0,ViewSize.Y),Color(5,12,16,.91f)}
    },Orient_Horizontal);
    const auto Accent=Color(243,182,72);
    const auto White=Color(244,242,231);
    const auto Pale=Color(178,194,197);
    const float X=FugaMenu::Left;
    Round(X,75,31,3,0,Accent);
    Text(X+44,65,11,TEXT("BAÍA DA MARÉ     /     PORTUGAL"),Pale,FName("Bold"));
    if (Player.bBase)
    {
        const auto Dark=Color(13,31,40,.94f);
        const auto Mint=Color(125,222,193);
        Text(X-3,92,42,TEXT("A minha base"),White,FName("Black"));
        Text(X,172,13,TEXT("ESCOLHE UM PERFIL"),Pale,FName("Bold"));
        const TCHAR* Descriptions[]={
            TEXT("Assalta lojas ou o banco e vende no ferry."),
            TEXT("Responde às denúncias e detém suspeitos."),
            TEXT("Entrega encomendas e denuncia assaltos.")
        };
        for (int32 I=0;I<3;++I)
        {
            const float Y=205+I*79;
            const bool Focus=Player.BaseRow==I,Chosen=Player.BaseProfile==I;
            Round(X,Y,474,71,9,Focus ? Accent : Dark,Chosen ? Mint : Dark,Chosen ? 2 : 0);
            Text(X+20,Y+8,17,FugaCity::Name(I),Focus ? Petrol : White,FName("Bold"));
            Text(X+20,Y+39,12,Descriptions[I],Focus ? Petrol : Pale);
            if (Chosen) Text(X+375,Y+11,10,TEXT("ATIVO"),Focus ? Petrol : Mint,FName("Bold"));
        }
        const TCHAR* Actions[]={TEXT("Jogar a solo"),*Player.Address,TEXT("Entrar no servidor"),TEXT("Voltar")};
        for (int32 I=0;I<4;++I)
        {
            const float Y=453+I*48;
            const bool Focus=Player.BaseRow==3+I;
            Round(X,Y,474,42,6,Focus ? Accent : Dark);
            if (I==1) Text(X+20,Y+12,11,TEXT("IP E PORTA"),Focus ? Petrol : Pale,FName("Bold"));
            Text(X+(I==1 ? 142 : 20),Y+8,15,Actions[I],Focus ? Petrol : White,FName("Bold"));
        }
        Round(810,80,394,270,16,Dark);
        Text(838,103,12,TEXT("COFRE    /    NESTE PC"),Mint,FName("Bold"));
        Text(836,133,32,*FString::Printf(TEXT("%d créditos"),Player.Home.Credits),White,FName("Black"));
        Round(838,201,338,1,0,Color(106,132,142));
        const int32 Counts[]={Player.Home.Hauls,Player.Home.Arrests,Player.Home.Deliveries};
        const TCHAR* Titles[]={TEXT("Malas extraídas"),TEXT("Detenções"),TEXT("Entregas")};
        for (int32 I=0;I<3;++I)
        {
            Text(838,220+I*36,13,Titles[I],Pale);
            Text(1108,220+I*36,14,*FString::FromInt(Counts[I]),White,FName("Bold"));
        }
        if (const auto* PlayTime=Player.GetGameInstance()->GetSubsystem<UFugaPlayTime>())
        {
            Text(838,324,13,TEXT("Tempo de jogo"),Pale);
            Text(1036,324,14,*PlayTime->DisplayTotal(),White,FName("Bold"));
        }
        Round(810,366,394,80,12,Dark,Mint,1);
        Text(838,380,16,TEXT("SIMULAÇÃO    /    DOCA 09"),Mint,FName("Bold"));
        Text(838,414,12,TEXT("Carros e personagens em ação"),White);
        Round(810,462,394,146,12,Dark);
        Text(838,478,12,TEXT("CASA DA MARÉ    /    POENTE"),Mint,FName("Bold"));
        Text(838,507,18,*FString::Printf(TEXT("%s   ·   %d/%d espaços"),FugaTrade::ItemName(Player.Home.Pack),
            Player.Home.Used(),Player.Home.Capacity()),White,FName("Bold"));
        Text(838,542,13,Player.Home.Vest ? FugaTrade::ItemName(Player.Home.Vest) : TEXT("Sem colete"),Pale);
        Text(838,573,12,TEXT("A loja fica em frente à garagem de Poente."),White);
        Text(X,664,12,Player.Status.IsEmpty() ? TEXT("O cofre fica contigo quando mudas de servidor.") : *Player.Status,White);
        Out.PopClip();
        return Layer;
    }
    Text(X-7,86,87,TEXT("FUGA"),White,FName("Black"));
    Text(X,226,13,TEXT("B A Í A    D A    M A R É"),Accent,FName("Bold"));
    for (int32 I=0;I<FugaMenu::Count;++I)
    {
        const auto& Row=FugaMenu::Rows[I];
        const bool Active=I==Player.MenuRow;
        const float Shift=Active && !Player.bReduced ? 2+2*FMath::Sin(Player.MenuTime*3.f) : 0;
        if (Active)
        {
            Round(X,Row.Y,Row.Width,Row.Height,2,Accent);
            const float Top=Row.Y+Row.Height*.5f-12;
            Stroke(X+Row.Width-42+Shift,Top,{{1,12},{19,12},{12,5}},Petrol,2.4f);
            Stroke(X+Row.Width-42+Shift,Top,{{19,12},{12,19}},Petrol,2.4f);
        }
        else Round(X,Row.Y+Row.Height-1,Row.Width,1,0,Color(217,222,210,.16f));
        Text(X+16,Row.Y+9,I==FugaMenu::Quit?13:16,Row.Label,Active?Petrol:White,FName("Bold"));
        if (Row.Description) Text(X+17,Row.Y+37,11,Row.Description,Active?Petrol:Pale);
    }
    Round(X,646,1128,1,0,Color(208,220,221,.36f));
    Text(X,662,11,TEXT("FUGA    /    01"),Pale,FName("Bold"));
    Text(970,661,11,TEXT("MARÉ GT      /      BAÍA"),White,FName("Bold"));
    Round(1189,666,12,12,1,Color(57,199,164));
    Out.PopClip();
    return Layer;

}

int32 UFugaGalleryUI::NativePaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Cull,
    FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool Enabled) const
{
    using namespace GalleryUI;
    const auto* P=GetOwningPlayer<AFugaGallery>();
    if (!P) return Layer;
    if (P->bFitting) return PaintWardrobe(*P,G,Out,Layer);
    if (P->View==EGalleryView::Menu) return PaintMenu(*P,G,Out,Layer);
    const float S=Scale(G);
    const FVector2D Origin=G.GetLocalSize()*.5-FVector2D(640,360)*S;
    const FLinearColor Ink(.008f,.019f,.032f,.95f), White(.93f,.95f,.93f), Mint(.08f,.98f,.71f), Dim(.52f,.67f,.73f), Gold(1,.57f,.13f);
    const auto Rect=[&](float X,float Y,float W,float H,FLinearColor Color,const FSlateBrush* Brush=nullptr)
    {
        auto Geo=G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(S,FVector2f(Origin)+FVector2f(X,Y)*S));
        FSlateDrawElement::MakeBox(Out,++Layer,Geo,Brush ? Brush : FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Color);
    };
    const auto Text=[&](float X,float Y,int32 Size,const FString& Label,FLinearColor Color,bool Bold=false)
    {
        const auto Font=FCoreStyle::GetDefaultFontStyle(Bold ? "Bold" : "Regular",Size);
        auto Geo=G.ToPaintGeometry(FVector2f(1280,80),FSlateLayoutTransform(S,FVector2f(Origin)+FVector2f(X,Y)*S));
        FSlateDrawElement::MakeText(Out,++Layer,Geo,Label,Font,ESlateDrawEffect::None,Color);
    };
    const auto Comfort=[&](){
        Text(990,34,12,P->bReduced ? TEXT("F1    Movimento reduzido") : TEXT("F1    Reduzir movimento"),P->bReduced ? Gold : Dim,true);
    };
    const auto Extent=Origin/S;
    if (P->View==EGalleryView::Track && P->Track)
    {
        const auto& T=*P->Track;
        Rect(32,26,252,69,Ink);
        Rect(32,26,4,69,Mint);
        Text(50,35,10,TEXT("DOCA 08     /     MARÉ GT"),Mint,true);
        Text(50,54,16,T.Lane==8 ? TEXT("Condução livre") : T.Names[T.Lane],White,true);
        const FLinearColor Coral(1.f,.32f,.11f);
        const auto CarName=[](const AFugaCar& GT){ return GT.bEast ? TEXT("GT laranja") : TEXT("GT verde"); };
        const auto Condition=[&](const AFugaCar* GT,float Y)
        {
            if (!GT) return;
            const bool Driven=T.Car.Get()==GT;
            const auto Shade=GT->bEast ? Coral : Mint;
            const TCHAR* State=GT->bBurnt ? TEXT("Destruído") : !GT->Running() ? TEXT("Imobilizado") :
                GT->Integrity<=45 ? TEXT("Avariado") : TEXT("Operacional");
            Rect(32,Y,252,64,Ink);
            Rect(48,Y+14,8,8,Shade);
            Text(65,Y+6,12,CarName(*GT),White,true);
            Text(218,Y+6,12,FString::Printf(TEXT("%d%%"),GT->Integrity),Shade,true);
            Text(48,Y+27,10,State,Dim);
            if (Driven) Text(196,Y+27,10,TEXT("Ao volante"),White);
            Rect(48,Y+49,218,4,Dim*.25f);
            if (GT->Integrity) Rect(48,Y+49,218*GT->Integrity*.01f,4,Shade);
        };
        const auto* GT=T.Car.Get();
        const auto* Other=T.Partner.Get();
        const bool OrangeDriven=GT && GT->bEast;
        const auto* Green=OrangeDriven ? Other : GT;
        const auto* Orange=OrangeDriven ? GT : Other;
        Condition(Green,104);
        Condition(Orange,176);
        const auto Body=[&](const AFugaCar* Vehicle,float Y)
        {
            if (!Vehicle || (!Vehicle->Crumple && !Vehicle->SideFolds)) return;
            const auto Shade=Vehicle->bEast ? Coral : Mint;
            const auto DamageColor=[&](int32 Damage){ return Damage>60 ? Coral : Damage ? Gold : Dim; };
            const auto Bar=[&](float X,float Top,float Width,int32 Damage)
            {
                Rect(X,Top,Width,3,Dim*.24f);
                if (Damage) Rect(X,Top,Width*FMath::Clamp(Damage*.01f,0.f,1.f),3,DamageColor(Damage));
            };
            Rect(958,Y,290,142,Ink);
            Rect(958,Y,3,142,Shade);
            Text(974,Y+8,11,FString::Printf(TEXT("Chapa · %s"),CarName(*Vehicle)),White,true);
            for (int32 Zone=0;Zone<2;++Zone)
            {
                const int32 Damage=(Vehicle->Crumple>>(8*Zone))&255u;
                const float X=974+Zone*132;
                Text(X,Y+30,10,Zone==0 ? TEXT("Capô") : TEXT("Traseira"),Dim);
                Text(X+79,Y+30,10,FString::Printf(TEXT("%d%%"),Damage),DamageColor(Damage),true);
                Bar(X,Y+48,115,Damage);
            }
            const TCHAR* Sections[]={TEXT("Trás"),TEXT("Centro"),TEXT("Frente")};
            for (int32 Zone=0;Zone<3;++Zone)
            {
                const float X=1052+Zone*60;
                Text(X,Y+59,9,Sections[Zone],Dim,true);
                for (int32 Side=0;Side<2;++Side)
                {
                    const int32 Damage=(Vehicle->SideFolds>>(8*(Side*3+Zone)))&255u;
                    const float Top=Y+77+Side*27;
                    Text(X,Top,10,FString::Printf(TEXT("%d%%"),Damage),DamageColor(Damage),true);
                    Bar(X,Top+16,46,Damage);
                }
            }
            Text(974,Y+77,10,TEXT("Esquerda"),Dim);
            Text(974,Y+104,10,TEXT("Direita"),Dim);
        };
        Body(Green,26);
        Body(Orange,Green && (Green->Crumple || Green->SideFolds) ? 177 : 26);
        if (T.Lane==7)
        {
            Rect(32,529,284,58,Ink);
            Text(48,534,13,FString::Printf(TEXT("Impactos simulados    %d"),T.Pulses),White,true);
            Text(48,558,11,TEXT("Dano localizado"),Dim);
        }
        Rect(32,599,230,92,Ink);
        Text(48,607,33,FString::Printf(TEXT("%03d"),FMath::RoundToInt(T.Velocity)),White,true);
        Text(145,633,12,TEXT("km/h"),Dim,true);
        Rect(49,669,196,5,Dim*.25f);
        Rect(49,669,FMath::Clamp(T.Velocity/106.2f,0.f,1.f)*196,5,Mint);
        const bool Contact=T.Lane==2 || T.Lane>=5 || T.Hits>0;
        Rect(927,592,321,99,Ink);
        if (T.Lane==7)
        {
            Text(946,603,10,TEXT("RESISTÊNCIA DO GT"),Dim,true);
            const bool Burnt=GT && GT->bBurnt;
            const bool Stopped=GT && !GT->Running();
            Text(946,623,16,FString::Printf(TEXT("%d%%    %s"),GT ? int32(GT->Integrity) : 0,
                Burnt ? TEXT("Destruído") : Stopped ? TEXT("Imobilizado") : TEXT("Operacional")),
                Burnt ? Coral : Stopped ? Gold : Mint,true);
            Text(946,659,11,Stopped && !Burnt ? TEXT("Motor parado    /    Ainda sem ignição") :
                TEXT("O motor para aos 20%"),White);
        }
        else if (Contact)
        {
            Text(946,603,10,T.LastPair ? TEXT("ÚLTIMO EMBATE ENTRE GT") : TEXT("ÚLTIMO EMBATE"),Dim,true);
            Text(946,623,16,T.Hits ? FString::Printf(TEXT("%.1f km/h"),T.Impact) : FString(TEXT("Sem contacto")),Mint,true);
            Text(946,659,11,FString::Printf(TEXT("Colisões registadas   %d"),T.Hits),White);
        }
        else
        {
            Text(946,603,10,T.Air?TEXT("NO AR"):TEXT("ÚLTIMO SALTO"),T.Air?Gold:Dim,true);
            Text(946,623,16,FString::Printf(TEXT("%.1f m    /    %.2f s"),T.Metres,T.AirTime),Mint,true);
            Text(946,659,11,FString::Printf(TEXT("Impacto  %.0f km/h      Desvio máx.  %.0f°"),T.Impact,T.SlipPeak),White);
        }
        if (T.Inspect)
        {
            Rect(459,647,362,44,Ink);
            Text(478,657,12,TEXT("Inspeção da chapa · roda a vista com o rato"),White,true);
        }
        if (T.Muted) Text(48,255,10,TEXT("SOM DESLIGADO"),Gold,true);
        if (T.Paused)
        {
            Rect(-Extent.X,-Extent.Y,1280+Extent.X*2,720+Extent.Y*2,FLinearColor(.004f,.009f,.018f,.76f));
            Rect(408,140,464,414,Ink);
            Rect(408,140,4,414,Mint);
            Text(442,167,11,TEXT("FUGA    /    DOCA 08"),Mint,true);
            Text(441,188,23,TEXT("Pista em pausa"),White,true);
            for (const auto& Button:TrackPauseButtons)
            {
                const bool Primary=Button.Action==ETrackPause::Resume;
                const bool Hover=HoverPos.X>=TrackPauseX && HoverPos.X<TrackPauseX+TrackPauseWidth &&
                    HoverPos.Y>=Button.Y && HoverPos.Y<Button.Y+Button.Height;
                Rect(TrackPauseX,Button.Y,TrackPauseWidth,Button.Height,Primary ? (Hover ? Mint : Gold) :
                    FLinearColor(.037f,.057f,.079f)*(Hover ? 1.65f : 1.f));
                const float TextY=Button.Y+(Button.Height-22)*.5f;
                Text(458,TextY,13,Button.Label,Primary ? Ink : White,true);
                if (Button.Action==ETrackPause::Sound)
                    Text(754,TextY,11,T.Muted ? TEXT("Desligado") : TEXT("Ligado"),T.Muted ? Gold : Mint,true);
                else if (Button.Action==ETrackPause::Motion)
                    Text(754,TextY,11,P->bReduced ? TEXT("Ligado") : TEXT("Desligado"),P->bReduced ? Gold : Dim,true);
            }
        }
        return Layer;
    }
    if (P->View==EGalleryView::Range && P->Range)
    {
        const auto& R=*P->Range;
        const FugaBruma::FPaper Paper(G,Out,Layer,S,nullptr);
        if (R.EditingKit)
        {
            Rect(-Extent.X,-Extent.Y,1280+Extent.X*2,720+Extent.Y*2,FugaBruma::RGB(0x04101A,.60f));
            FugaKitUI::Draw(Paper,R,HoverPos);
            return Layer;
        }
        if (!R.Paused) FugaRangeUI::Readout(Paper,R,*P);
        const bool Facet=R.Facet.Showing();
        Estaleiro::Lens(R.Index,R.Aim,[&](float A,float B,float C,float D,float W,FLinearColor Color){
            TArray<FVector2f> Points={{640+A,360+B},{640+C,360+D}};
            FSlateDrawElement::MakeLines(Out,++Layer,G.ToPaintGeometry(FVector2f(1280,720),FSlateLayoutTransform(S,FVector2f(Origin))),
                MoveTemp(Points),ESlateDrawEffect::None,Color,true,W);
        });
        const bool Mark=R.Zones && R.Flash>0 && R.LastZone && !Facet;
        const auto CursorColor=R.Flash>0 ? (Mark && R.LastZone==2 ? Mint : Gold) : White;
        if (Mark && !R.Paused)
        {
            const float Life=R.Flash/.19f;
            const float Inner=P->bReduced ? 11.f : 9.f+10.f*(1.f-Life);
            const float Outer=Inner+(R.LastZone==1 ? 11.f : 7.f);
            const auto Shade=CursorColor.CopyWithNewOpacity(FMath::Min(1.f,Life*2.7f));
            for (float SX:{-1.f,1.f}) for (float SY:{-1.f,1.f})
            {
                const FVector2f A(640+SX*Inner,360+SY*Inner), B(640+SX*Outer,360+SY*Outer);
                Paper.Line({A,B},Ink.CopyWithNewOpacity(.65f*Life),5.f);
                Paper.Line({A,B},Shade,2.7f);
            }
            if (R.LastZone==1)
            {
                const float Top=360-Outer-9;
                Paper.Line({{631,Top},{635,Top+4},{640,Top-2},{645,Top+4},{649,Top}},Shade,2.3f);
            }
        }
        const float Gap=(R.Flash>0?9.f:5.f)+(P->bReduced?0.f:R.Pulse*27.f*R.KickScale);
        Rect(638,358,4,4,Ink);
        Rect(639,359,2,2,CursorColor);
        if (!Facet) for(float Side:{-1.f,1.f})
        {
            Rect(639,359+Side*(Gap+3)-3,2,7,CursorColor);
            Rect(639+Side*(Gap+3)-3,359,7,2,CursorColor);
        }
        if (R.Paused)
        {
            Rect(-Extent.X,-Extent.Y,1280+Extent.X*2,720+Extent.Y*2,FLinearColor(.004f,.009f,.018f,.76f));
            Rect(220,84,840,552,Ink);
            Text(260,114,11,TEXT("FUGA    /    DOCA 07"),Gold,true);
            Text(258,145,27,TEXT("Campo de treino"),White,true);
            FugaRangeUI::Catalogue(Paper,R,HoverPos);
            Text(775,213,11,TEXT("CONTROLOS"),Dim,true);
            Text(775,238,12,TEXT("WASD    Deslocar   /   Shift    Correr"),White);
            Text(775,264,12,Facet ? TEXT("Rato    Ataque rápido / forte") : TEXT("Botões do rato    Disparar / Mira"),White);
            Text(775,290,12,TEXT("1–7    Armas   /   8, 9, 0    Facas"),White);
            Text(775,316,12,FString::Printf(TEXT("%s   /   F4    Visão %.0f°"),Facet ? TEXT("F    Inspecionar") : TEXT("R    Recarga   /   N    Manequim"),R.BaseFov),White);
            Text(775,342,12,TEXT("H    Ocultar nomes   /   B    Silêncio"),White);
            Rect(260,489,232,40,FLinearColor(.05f,.08f,.1f));
            Text(276,499,12,R.Moving?TEXT("M    Usar alvos fixos"):TEXT("M    Usar alvos móveis"),Gold,true);
            Rect(501,489,233,40,FLinearColor(.05f,.08f,.1f));
            Text(517,499,12,TEXT("Reiniciar série"),White,true);
            if (Facet)
            {
                Text(775,381,11,TEXT("FACETAS    /    COLEÇÃO"),Dim,true);
                Text(775,405,12,TEXT("Roda    Alternar entre facas"),White);
                Text(775,429,12,TEXT("Testa os painéis laterais."),Mint);
                Text(775,453,12,TEXT("Os contactos não pontuam."),Mint);
            }
            else
            {
                Text(775,371,11,R.Blind ? TEXT("COMPARAÇÃO DE SOM") : TEXT("LAMBDA    /    MISTURAS"),Dim,true);
                Text(775,392,12,TEXT("V    Som Lambda   /   F8    Estudos A e B"),White);
                Text(775,413,12,TEXT("F9    Ambiente   /   F10    Perspetiva"),White);
                Text(775,434,12,R.Muted ? TEXT("Som desligado") : P->RangeStudyLabel(),Mint,true);
                Text(775,455,11,TEXT("F7    Demonstração   /   L    Som"),Mint,true);
                const TCHAR* Cases[]={TEXT("Cheio"),TEXT("Parcial"),TEXT("Vazio"),TEXT("Sem reserva")};
                Rect(760,482,260,40,FLinearColor(.05f,.08f,.1f));
                Text(775,492,11,FString::Printf(TEXT("F6    Cenário   /   %s"),Cases[R.Fixture]),Mint,true);
            }
            Rect(260,543,232,54,Gold);
            Text(280,558,13,TEXT("CONTINUAR   /   ESC"),Ink,true);
            Text(518,558,14,TEXT("MENU INICIAL"),White,true);
            Text(773,558,11,P->bReduced?TEXT("Movimento reduzido"):TEXT("Reduzir movimento"),Mint,true);
        }
        return Layer;
    }
    if (P->View==EGalleryView::Hall)
    {
        Rect(22,18,1236,56,Ink);
        Text(42,34,13,TEXT("MOSTRUÁRIO"),Mint,true);
        Text(210,34,12,TEXT("0  Geral      1  Armas      2  Carros      3  Personagens      4  Objetos      5  Cenário"),White,true);
        Comfort();
        Rect(635,359,10,2,White);
        Rect(639,355,2,10,White);
        if (P->Items.IsValidIndex(P->Pin))
        {
            Rect(22,82,540,40,Ink);
            Text(42,91,12,TEXT("FIXO    ")+Short(P->Items[P->Pin].Title(),25)+TEXT("     Backspace  Limpar"),Gold,true);
        }
        Rect(22,606,1236,94,Ink);
        if (P->Items.IsValidIndex(P->Focus))
        {
            Text(42,618,17,Short(P->Items[P->Focus].Title(),37),Mint,true);
            Text(620,620,13,P->Pin==INDEX_NONE ? TEXT("E   Inspecionar      C   Fixar para comparar") :
                P->Pin==P->Focus ? TEXT("E   Inspecionar      C   Libertar") : TEXT("E   Inspecionar      C   Comparar"),White,true);
        }
        else Text(42,618,16,TEXT("Aponta para um modelo para o selecionar"),Mint,true);
        Text(42,662,12,TEXT("WASD   Circular       Rato   Olhar       Espaço / Ctrl   Altura       Shift   Acelerar       TAB   Catálogo técnico       ESC   Menu"),Dim,true);
    }
    else if (P->View==EGalleryView::Index)
    {
        const FugaBruma::FPaper B(G,Out,Layer,S,P->ClothingArt);
        using namespace FugaBruma;
        B.Box(-Extent.X,-Extent.Y,1280+2*Extent.X,720+2*Extent.Y,RGB(0x07121A,.51f));
        B.Shade(0,-Extent.Y,129,720+2*Extent.Y,RGB(0x081421,.10f),RGB(0x081421,.88f),true);
        B.Box(129,-Extent.Y,1022,720+2*Extent.Y,RGB(0x081421,.88f));
        B.Shade(1151,-Extent.Y,129,720+2*Extent.Y,RGB(0x081421,.88f),RGB(0x081421,.10f),true);
        B.Box(104,42,30,3,FugaBruma::Gold);
        B.Label(147,42,31,TEXT("Inventário"),Ivory);
        B.Box(627,21,181,43,RGB(0xFFDB83,In(HoverPos,627,21,181,43)?.27f:.13f),8);
        B.Label(717,43,16,TEXT("F2    Vestuário"),FugaBruma::Gold,167,true);
        B.Label(854,43,15,FString::Printf(TEXT("%d de %d peças"),P->Results.Num(),P->Items.Num()),Fog);
        B.Label(1113,43,16,TEXT("Pavilhão"),FugaBruma::Gold,100,true);
        B.Chevron(1170,43,1,FugaBruma::Gold);
        static const TCHAR* Tabs[]={TEXT("Tudo"),TEXT("Armas"),TEXT("Carros"),TEXT("Personagens"),TEXT("Objetos"),TEXT("Cenário"),TEXT("Recursos")};
        for(int32 I=0;I<7;++I)
        {
            const float X=104+153*I;
            const bool On=P->FilterGroup==I;
            B.Box(X,110,148,On?3:1,On?FugaBruma::Gold:RGB(0xDFEEFD,.18f));
            B.Label(X+74,89,17,Tabs[I],On || In(HoverPos,X,73,150,39)?FugaBruma::Gold:Ivory,140,true);
        }
        B.Box(104,120,1072,38,RGB(0xF5FAFF,.09f),7);
        B.Label(123,139,16,P->Query.IsEmpty()?TEXT("Escreve para pesquisar por nome, categoria ou pasta"):P->Query+TEXT("|"),P->Query.IsEmpty()?Fog:Ivory,958);
        if (!P->Query.IsEmpty()) B.Label(1139,139,22,TEXT("×"),Ivory);
        const int32 Start=First(P->Row,P->Results.Num());
        if (!P->Results.Num()) B.Label(123,221,19,TEXT("Sem resultados nesta categoria."),Ivory);
        for (int32 I=0;I<PageSize && P->Results.IsValidIndex(Start+I);++I)
        {
            const auto& T=P->Items[P->Results[Start+I]];
            const float Y=164+44*I;
            const bool On=Start+I==P->Row,Over=In(HoverPos,104,Y,1072,42);
            if (On || Over) B.Box(104,Y,1072,42,On?RGB(0xFFDB83,.15f):RGB(0xFFFDF8,.07f),7);
            if (On) B.Box(104,Y+8,3,26,FugaBruma::Gold,2);
            B.Label(123,Y+21,14,FString::Printf(TEXT("%03d"),Start+I+1),On?FugaBruma::Gold:Fog);
            B.Label(185,Y+21,18,T.Name,On?FugaBruma::Gold:Ivory,445);
            B.Label(653,Y+21,15,T.Variant,Fog,228);
            const bool Person=FugaPeople::Supports(T.Name);
            B.Label(933,Y+21,14,Person?TEXT("Personalizar"):T.Group?TEXT("Modelo 3D"):T.Kind==EExhibit::Info?TEXT("Ficha"):TEXT("Recurso"),Person?FugaBruma::Gold:Fog,146);
            if (On || Over) B.Chevron(1149,Y+21,1,FugaBruma::Gold);
            else B.Box(123,Y+42,1034,1,RGB(0xEEF4FF,.09f));
        }
        B.Label(640,625,15,TEXT("Setas para navegar     /     Enter para abrir     /     Esc para voltar"),Fog,790,true);
        B.Label(104,672,16,TEXT("Página anterior"),FugaBruma::Gold);
        B.Label(1029,672,16,TEXT("Página seguinte"),FugaBruma::Gold);
    }
    else
    {
        const auto& T=P->Items[P->Selected];
        if (!P->bCompare && FugaPeople::Supports(T.Name))
        {
            const FugaBruma::FPaper B(G,Out,Layer,S,P->ClothingArt);
            using namespace FugaBruma;
            B.Shade(-Extent.X,-Extent.Y,1280+Extent.X*2,185+Extent.Y,RGB(0x06121B,.78f),RGB(0x06121B,0));
            B.Shade(-Extent.X,508,1280+Extent.X*2,212+Extent.Y,RGB(0x06121B,0),RGB(0x06121B,.94f));
            B.Box(44,40,26,3,FugaBruma::Gold);
            B.Label(81,41,13,TEXT("B A Í A     /     P R O V A D O R"),Ivory,245,false,true);
            B.Label(44,87,36,T.Name,Ivory,290,false,true);
            B.Label(44,126,17,T.Place,Fog,485,false,true);
            if (!P->Status.IsEmpty() && !P->Status.Contains(TEXT("_"))) B.Label(44,600,18,P->Status,FugaBruma::Gold,420,false,true);
            B.Label(44,655,18,TEXT("V    Personalizar"),FugaBruma::Gold,235,false,true);
            B.Label(270,655,16,TEXT("Espaço    Animar      /      PgUp e PgDn    Mudar modelo      /      Rato    Rodar e ampliar"),Ivory,744,false,true);
            B.Label(1093,655,16,TEXT("Esc    Voltar"),Ivory,130,false,true);
            return Layer;
        }
        Rect(22,18,1236,90,Ink);
        if (P->bCompare)
        {
            Text(44,30,17,Short(P->Items[P->Pin].Title(),28),White,true);
            Text(44,68,12,P->Items[P->Pin].Place,Dim);
            Text(550,30,17,Short(T.Title(),28),Mint,true);
            Text(550,68,12,T.Place,Dim);
            Text(990,68,12,TEXT("ESCALA   1 : 1"),Mint,true);
        }
        else
        {
            Text(44,28,18,Short(T.Title(),54),White,true);
            Text(44,69,12,(T.Group ? FString() : T.Variant+TEXT("    /    "))+Short(T.Place,76),Mint);
        }
        Comfort();
        if (P->Image)
        {
            FSlateBrush Texture;
            Texture.SetResourceObject(P->Image);
            const float Aspect=float(P->Image->GetSizeX())/FMath::Max(1,P->Image->GetSizeY());
            const float H=FMath::Min(438.f,850.f/Aspect);
            Rect(640-H*Aspect*.5,354-H*.5,H*Aspect,H,FLinearColor::White,&Texture);
        }
        FString Hint;
        if (T.Kind==EExhibit::Person || T.Kind==EExhibit::Clip) Hint=TEXT("Espaço   Animação");
        if (T.Kind==EExhibit::Car) Hint=TEXT("Espaço   Bagageira");
        if (T.Kind==EExhibit::Plate) Hint=TEXT("Espaço   Placa");
        if (!T.Audio.IsEmpty() || T.Kind==EExhibit::Sound) Hint+=TEXT("      S   Som / parar");
        if (T.Kind==EExhibit::Prop || T.Kind==EExhibit::Plate || T.Kind==EExhibit::Effect) Hint+=TEXT("      F   Efeito");
        if (T.Group) Hint+=P->bCompare || P->Pin==P->Selected ? TEXT("      C   Libertar") : P->Pin==INDEX_NONE ? TEXT("      C   Fixar") : TEXT("      C   Comparar");
        if (!P->bCompare && T.Group==1) Hint+=TEXT("      T   Campo de treino");
        if (P->Customizable()) Hint+=TEXT("      V   Personalizar");
        if (T.Group && !P->bFitting) Hint+=TEXT("      PgUp / PgDn   Mudar modelo");
        Rect(22,606,1236,94,Ink);
        Text(44,620,13,Hint,Mint,true);
        Text(44,662,12,P->Display.IsEmpty() ? TEXT("ESC   Voltar") : TEXT("Rato / ← →   Rodar       Roda   Zoom       R   Repor       ESC   Voltar"),White,true);
        if (!P->Status.IsEmpty() || (IsValid(P->Sound) && P->Sound->IsPlaying()))
        {
            Rect(P->bFitting?420:22,551,435,46,Ink);
            Text(P->bFitting?442:44,563,13,P->Status.IsEmpty() ? TEXT("A reproduzir som") : Short(P->Status,40),Gold,true);
        }
    }
    return Layer;
}

FReply UFugaGalleryUI::NativeOnKeyChar(const FGeometry&,const FCharacterEvent& E)
{
    auto* P=GetOwningPlayer<AFugaGallery>();
    if (P && P->bBase && P->BaseRow==4)
    {
        const TCHAR C=E.GetCharacter();
        if (P->Address.Len()<21 && (FChar::IsDigit(C) || C=='.' || C==':')) P->Address.AppendChar(C);
        return FReply::Handled();
    }
    if (P && P->View==EGalleryView::Index && E.GetCharacter()>=32 && P->Query.Len()<56)
    {
        P->Query.AppendChar(E.GetCharacter());
        P->Filter();
    }
    return FReply::Handled();
}

FReply UFugaGalleryUI::NativeOnPreviewKeyDown(const FGeometry&,const FKeyEvent& E)
{
    auto* P=GetOwningPlayer<AFugaGallery>();
    if (!P || !P->bShowMouseCursor) return FReply::Unhandled();
    if ((P->View!=EGalleryView::Range && P->View!=EGalleryView::Track) || !E.IsRepeat()) P->Action(E.GetKey());
    return FReply::Handled();
}

FReply UFugaGalleryUI::NativeOnMouseMove(const FGeometry& G,const FPointerEvent& E)
{
    auto* P=GetOwningPlayer<AFugaGallery>();
    HoverPos=(G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/GalleryUI::Scale(G)+FVector2D(640,360);
    if (P && P->bFitting && bSpinning && E.IsMouseButtonDown(EKeys::LeftMouseButton))
    {
        P->Yaw+=E.GetCursorDelta().X*.34;
        P->Pitch=FMath::Clamp(P->Pitch+E.GetCursorDelta().Y*.14,P->bFaceMode?-14.:1.,76.);
    }
    else if (P && !P->bBase && P->View==EGalleryView::Menu)
    {
        const int32 I=GalleryUI::Hit(G,E,P->View);
        if (I>=0 && I!=P->MenuRow)
        {
            P->MenuRow=I;
            FugaSfx::MenuCue(P,false);
        }
    }
    return FReply::Handled();
}

FReply UFugaGalleryUI::NativeOnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
    auto* P=GetOwningPlayer<AFugaGallery>();
    if (!P || E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
    const FVector2D V=(G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/GalleryUI::Scale(G)+FVector2D(640,360);
    if(P->View==EGalleryView::Track && P->Track && P->Track->Paused)
    {
        using namespace GalleryUI;
        if (V.X>=TrackPauseX && V.X<TrackPauseX+TrackPauseWidth)
        {
            for (const auto& Button:TrackPauseButtons)
            {
                if (V.Y<Button.Y || V.Y>=Button.Y+Button.Height) continue;
                switch (Button.Action)
                {
                case ETrackPause::Resume: P->TrackAction(EKeys::Escape); break;
                case ETrackPause::Reset:
                    P->Track->Reset(8);
                    P->TrackAction(EKeys::Escape);
                    break;
                case ETrackPause::Sound: P->TrackAction(EKeys::M); break;
                case ETrackPause::Motion: P->TrackAction(EKeys::F1); break;
                case ETrackPause::Menu: P->TrackAction(EKeys::BackSpace); break;
                }
                break;
            }
        }
        return FReply::Handled();
    }
    if(P->View==EGalleryView::Range && P->Range && P->Range->Paused)
    {
        auto& R=*P->Range;
        if (R.EditingKit)
        {
            const int32 Choice=FugaKitUI::Hit(V);
            if (Choice!=INDEX_NONE)
            {
                R.KitRow=Choice/4;
                R.KitColumn=Choice%4;
                P->Action(EKeys::Enter);
            }
            else if (FugaBruma::In(V,146,585,288,44)) P->Action(EKeys::BackSpace);
            else if (FugaBruma::In(V,858,585,268,44)) P->Action(EKeys::Escape);
            return FReply::Handled();
        }
        if (!R.Facet.Showing() && FugaBruma::In(V,501,442,233,36))
        {
            P->Action(EKeys::K);
            return FReply::Handled();
        }
        const int32 Hit=FugaRangeUI::Hit(V,R.Models.Num()+R.FacetItems.Num());
        if (Hit!=INDEX_NONE) P->RangeChoice(Hit);
        else if (FugaBruma::In(V,260,442,474,36)) P->Action(R.Facet.Showing() ? EKeys::Q : EKeys::J);
        else if(V.Y>=489 && V.Y<529 && V.X>=260 && V.X<734)
        {
            if(V.X<492) P->Action(EKeys::M);
            else if(V.X>=501) P->RangeReset();
        }
        else if(V.X>=760 && V.X<1020 && V.Y>=482 && V.Y<522) P->Action(EKeys::F6);
        else if(V.Y>=543 && V.Y<597 && V.X>=260 && V.X<1020)
        {
            if(V.X<492) P->Action(EKeys::Escape);
            else if(V.X>=501 && V.X<734) P->Action(EKeys::BackSpace);
            else if(V.X>=760) P->Action(EKeys::F1);
        }
        return FReply::Handled();
    }
    if (P->bBase)
    {
        if (V.X>=810 && V.X<1204 && V.Y>=366 && V.Y<446)
        {
            P->bBase=false;
            P->MenuRow=FugaMenu::Simulation;
            P->Action(EKeys::Enter);
            return FReply::Handled();
        }
        if (V.X>=FugaMenu::Left && V.X<FugaMenu::Left+474)
        {
            for (int32 Row=0;Row<7;++Row)
            {
                const float Top=Row<3 ? 205+79*Row : 453+48*(Row-3);
                if (V.Y<Top || V.Y>=Top+(Row<3 ? 71 : 42)) continue;
                P->BaseRow=Row;
                if (Row!=4) P->Action(EKeys::Enter);
                break;
            }
        }
        return FReply::Handled();
    }
    if (P->bFitting)
    {
        bSpinning=!WardrobeClick(*P,V);
        return FReply::Handled();
    }
    if (P->View==EGalleryView::Index && V.X>=104 && V.X<1175)
    {
        if(FugaBruma::In(V,627,21,181,43)){P->Action(EKeys::F2);return FReply::Handled();}
        if(V.Y>=73 && V.Y<112) {P->FilterGroup=int32((V.X-104)/153); P->Filter();return FReply::Handled();}
        if(V.Y>=120 && V.Y<158 && V.X>1100){P->Query.Reset();P->Filter();return FReply::Handled();}
        if(V.X>=1060 && V.Y>=20 && V.Y<68){P->Action(EKeys::Escape);return FReply::Handled();}
        if(V.Y>=650 && V.Y<695 && (V.X<300 || V.X>=995))
        {P->Action(V.X<300 ? EKeys::PageUp : EKeys::PageDown);return FReply::Handled();}
    }
    const int32 I=GalleryUI::Hit(G,E,P->View);
    if (I<0) return FReply::Handled();
    if (P->View==EGalleryView::Menu) P->MenuRow=I;
    else
    {
        const int32 R=GalleryUI::First(P->Row,P->Results.Num())+I;
        if (!P->Results.IsValidIndex(R)) return FReply::Handled();
        P->Row=R;
    }
    P->Action(EKeys::Enter);
    return FReply::Handled();
}

FReply UFugaGalleryUI::NativeOnMouseWheel(const FGeometry&,const FPointerEvent& E)
{
    if (auto* P=GetOwningPlayer<AFugaGallery>()) P->Action(E.GetWheelDelta()>0 ? EKeys::MouseScrollUp : EKeys::MouseScrollDown);
    return FReply::Handled();
}
