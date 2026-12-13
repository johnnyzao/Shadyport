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
    const auto Smooth=[](float A,float B,float X)
    {
        const float T=FMath::Clamp((X-A)/FMath::Max(.0001f,B-A),0.f,1.f);
        return T*T*(3.f-2.f*T);
    };
    const auto EaseOut=[](float A,float B,float X)
    {
        const float T=FMath::Clamp((X-A)/FMath::Max(.0001f,B-A),0.f,1.f);
        return 1.f-FMath::Pow(1.f-T,3.f);
    };

    // Approved Sal & Cobalto palette
    const auto Cobalt=Color(12,23,38);
    const auto CobaltDeep=Color(6,13,24);
    const auto Cyan=Color(74,216,232);
    const auto Alert=Color(255,107,61);
    const auto Lime=Color(184,242,90);
    const auto White=Color(255,255,255);
    const auto Fog=Color(168,189,208);

    const auto Geo=[&](float X,float Y,float W,float H)
    {
        return G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(S,Origin+FVector2f(X,Y)*S));
    };
    const auto Round=[&](float X,float Y,float W,float H,float Radius,FLinearColor Fill,FLinearColor Outline=FLinearColor::Transparent,float Border=0.f)
    {
        const FSlateRoundedBoxBrush Brush(FLinearColor::White,Radius,Outline,Border);
        FSlateDrawElement::MakeBox(Out,++Layer,Geo(X,Y,W,H),&Brush,ESlateDrawEffect::None,Fill);
    };
    static const auto Bricolage=MakeShared<FCompositeFont>(NAME_None,
        FPaths::ProjectContentDir()/TEXT("Slate/Fonts/Bricolage-SemiBold.ttf"),EFontHinting::Auto,EFontLoadingPolicy::LazyLoad);
    const auto BrumaText=[&](float X,float Y,float Size,const TCHAR* Label,FLinearColor Tint,bool bShadow=true)
    {
        if (Tint.A<=.005f) return;
        const FSlateFontInfo Font(Bricolage,Size);
        if (bShadow)
        {
            FLinearColor Sh=CobaltDeep; Sh.A=Tint.A*.68f;
            FSlateDrawElement::MakeText(Out,++Layer,Geo(X+1.f,Y+2.f,680,120),FString(Label),Font,ESlateDrawEffect::None,Sh);
        }
        FSlateDrawElement::MakeText(Out,++Layer,Geo(X,Y,680,120),FString(Label),Font,ESlateDrawEffect::None,Tint);
    };
    const auto Text=[&](float X,float Y,float Size,const TCHAR* Label,FLinearColor Tint,const FName Typeface=FName("Regular"))
    {
        if (Tint.A<=.005f) return;
        const auto Font=FCoreStyle::GetDefaultFontStyle(Typeface,Size);
        FSlateDrawElement::MakeText(Out,++Layer,Geo(X,Y,680,165),FString(Label),Font,ESlateDrawEffect::None,Tint);
    };
    const auto Stroke=[&](float X,float Y,TArray<FVector2f> Points,FLinearColor Tint,float Width=2.f)
    {
        if (Tint.A<=.005f) return;
        FSlateDrawElement::MakeLines(Out,++Layer,Geo(X,Y,24,24),MoveTemp(Points),ESlateDrawEffect::None,Tint,true,Width);
    };
    const auto Diamond=[&](float CX,float CY,float R,FLinearColor Tint)
    {
        if (Tint.A<=.005f) return;
        Stroke(0,0,{{CX,CY-R},{CX+R,CY},{CX,CY+R},{CX-R,CY},{CX,CY-R}},Tint,1.6f);
        Round(CX-1.8f,CY-1.8f,3.6f,3.6f,0,Tint);
    };

    const float T=Player.bReduced ? 0.f : Player.MenuTime;
    const float NormX=HoverPos.X>=0.f ? FMath::Clamp((float(HoverPos.X)-640.f)/640.f,-1.f,1.f) : 0.f;
    const float NormY=HoverPos.Y>=0.f ? FMath::Clamp((float(HoverPos.Y)-360.f)/360.f,-1.f,1.f) : 0.f;

    Out.PushClip(FSlateClippingZone(G));
    const auto WholeView=G.ToPaintGeometry(ViewSize,FSlateLayoutTransform());

    // 1. Live Farol · Sol da Foz full-bleed backdrop with breathing & cursor parallax
    if (Player.MenuArt)
    {
        FSlateBrush BgBrush;
        BgBrush.SetResourceObject(Player.MenuArt);
        const float ImgW=FMath::Max(1.f,float(Player.MenuArt->GetSizeX()));
        const float ImgH=FMath::Max(1.f,float(Player.MenuArt->GetSizeY()));
        const float Cover=FMath::Max(ViewSize.X/ImgW,ViewSize.Y/ImgH);
        const float Zoom=Player.bReduced ? 1.02f : 1.035f+0.008f*FMath::Sin(T*.24f);
        const float DrawW=ImgW*Cover*Zoom, DrawH=ImgH*Cover*Zoom;
        const float SwayX=Player.bReduced ? 0.f : NormX*12.f*S+FMath::Sin(T*.32f)*6.f*S;
        const float SwayY=Player.bReduced ? 0.f : NormY*7.f*S+FMath::Cos(T*.23f)*3.5f*S;
        const FVector2f Pos((ViewSize.X-DrawW)*.5f+SwayX,(ViewSize.Y-DrawH)*.5f+SwayY);
        FSlateDrawElement::MakeBox(Out,++Layer,G.ToPaintGeometry(FVector2f(DrawW,DrawH),FSlateLayoutTransform(Pos)),
            &BgBrush,ESlateDrawEffect::None,FLinearColor::White);
    }
    else
    {
        FSlateDrawElement::MakeBox(Out,++Layer,WholeView,FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,CobaltDeep);
    }

    // Subtle Sol da Foz coastal mist & sunlit dust motes
    if (!Player.bReduced)
    {
        for (int32 M=0;M<4;++M)
        {
            const float MX=FMath::Fmod(T*(14.f+M*5.f)+M*390.f,1680.f)-200.f;
            const float MY=360.f+(M%2)*115.f+FMath::Sin(T*.4f+M)*14.f;
            Round(MX,MY,420.f,92.f,46.f,Color(224,242,250,.045f));
        }
        for (int32 P=0;P<18;++P)
        {
            const float Seed=float(P)*1.73f;
            const float PX=FMath::Fmod(T*(9.f+(P%4)*4.f)+P*79.f,1320.f)-20.f;
            const float PY=FMath::Fmod(740.f-T*(3.f+(P%3)*2.f)+P*47.f+FMath::Sin(T+Seed)*12.f,740.f);
            const float Twinkle=.22f+.28f*FMath::Sin(T*1.6f+Seed);
            const float Rad=1.4f+(P%3)*.8f;
            Round(PX,PY,Rad*2.f,Rad*2.f,Rad,Color(255,252,240,Twinkle));
        }
    }

    // Boot timeline: 0.0..3.2s = Lacre + Water Bubble + slow backdrop fade-in; 3.2..3.92s = wipe + staggered menu fade-in
    const bool bShowBoot=!Player.bBase && !Player.bMenuBootDone && !Player.bReduced;
    const float BootT=bShowBoot ? Player.MenuBootTime : 10.f;
    const float BootP=FMath::Clamp(BootT/3.2f,0.f,1.f);
    const float RevealT=FMath::Max(0.f,BootT-3.2f);
    const float MenuMaster=bShowBoot ? EaseOut(.15f,1.05f,RevealT) : 1.f;

    // Farol left architectural readability gradient (fades in with the menu UI)
    if (MenuMaster>.005f || Player.bBase)
    {
        const float GA=Player.bBase ? 1.f : MenuMaster;
        FSlateDrawElement::MakeGradient(Out,++Layer,WholeView,{
            {FVector2f::ZeroVector,Color(8,17,30,.86f*GA)},
            {FVector2f(Origin.X+420*S,0),Color(10,20,34,.56f*GA)},
            {FVector2f(Origin.X+820*S,0),Color(10,20,34,.10f*GA)},
            {FVector2f(ViewSize.X,0),Color(10,20,34,.22f*GA)}
        },Orient_Vertical);
    }

    const float X=FugaMenu::Left;
    if (Player.bBase)
    {
        const auto Dark=Color(12,23,38,.92f);
        Round(X,75,31,3,0,Cyan);
        Text(X+44,65,11,TEXT("BAÍA DA MARÉ     /     PORTUGAL"),Fog,FName("Bold"));
        if (Player.bGarageMenu)
        {
            Text(X-3,92,42,TEXT("Garagem"),White,FName("Black"));
            Text(X,161,13,TEXT("TROCAR DE CARRO"),Lime,FName("Bold"));
            for (int32 Variant=AFugaCar::FirstGarageCar;Variant<=AFugaCar::LastGarageCar;++Variant)
            {
                const float Y=205+(Variant-AFugaCar::FirstGarageCar)*64;
                const bool Focus=Player.GarageFocus==Variant,Active=Player.GarageCarIndex==Variant;
                Round(X,Y,378,54,8,Focus ? Cyan : Dark,Active ? Lime : Dark,Active ? 2 : 0);
                Text(X+20,Y+12,17,AFugaCar::FleetName(Variant),Focus ? Cobalt : White,FName("Bold"));
                if (Active) Text(X+302,Y+17,10,TEXT("ATIVO"),Focus ? Cobalt : Lime,FName("Bold"));
            }
            Round(X,483,146,40,6,Dark);
            Text(X+18,491,14,TEXT("Voltar"),White,FName("Bold"));
            Text(X,552,12,TEXT("A seleção segue contigo para a Baía."),Fog);
            if (!Player.Status.IsEmpty()) Text(X,582,12,*Player.Status,White);
            Out.PopClip();
            return Layer;
        }
        Text(X-3,92,42,TEXT("A minha base"),White,FName("Black"));
        Text(X,172,13,TEXT("ESCOLHE UM PERFIL"),Fog,FName("Bold"));
        const TCHAR* Descriptions[]={
            TEXT("Assalta lojas ou o banco e vende no ferry."),
            TEXT("Responde às denúncias e detém suspeitos."),
            TEXT("Entrega encomendas e denuncia assaltos.")
        };
        for (int32 I=0;I<3;++I)
        {
            const float Y=205+I*79;
            const bool Focus=Player.BaseRow==I,Chosen=Player.BaseProfile==I;
            Round(X,Y,474,71,8,Focus ? Cyan : Dark,Chosen ? Lime : Color(255,255,255,.14f),Chosen ? 2.f : 1.f);
            Text(X+20,Y+8,17,FugaCity::Name(I),Focus ? Cobalt : White,FName("Bold"));
            Text(X+20,Y+39,12,Descriptions[I],Focus ? Cobalt : Fog);
            if (Chosen) Text(X+375,Y+11,10,TEXT("ATIVO"),Focus ? Cobalt : Lime,FName("Bold"));
        }
        const TCHAR* Actions[]={TEXT("Jogar a solo"),*Player.Address,TEXT("Entrar no servidor"),TEXT("Entrar como Admin (K)"),TEXT("Voltar")};
        for (int32 I=0;I<5;++I)
        {
            const float Y=447+I*43;
            const bool Focus=Player.BaseRow==3+I;
            Round(X,Y,474,38,6,Focus ? Cyan : Dark,I==3 && !Focus ? Lime : Color(255,255,255,.12f),1.f);
            if (I==1) Text(X+20,Y+10,11,TEXT("IP E PORTA"),Focus ? Cobalt : Fog,FName("Bold"));
            Text(X+(I==1 ? 142 : 20),Y+7,14,Actions[I],Focus ? Cobalt : I==3 ? Lime : White,FName("Bold"));
        }
        Round(810,80,394,270,12,Dark,Color(74,216,232,.35f),1.f);
        Text(838,103,12,TEXT("COFRE    /    NESTE PC"),Cyan,FName("Bold"));
        Text(836,133,32,*FString::Printf(TEXT("%d créditos"),Player.Home.Credits),White,FName("Black"));
        Round(838,201,338,1,0,Color(168,189,208,.28f));
        const int32 Counts[]={Player.Home.Hauls,Player.Home.Arrests,Player.Home.Deliveries};
        const TCHAR* Titles[]={TEXT("Malas extraídas"),TEXT("Detenções"),TEXT("Entregas")};
        for (int32 I=0;I<3;++I)
        {
            Text(838,220+I*36,13,Titles[I],Fog);
            Text(1108,220+I*36,14,*FString::FromInt(Counts[I]),White,FName("Bold"));
        }
        if (const auto* PlayTime=Player.GetGameInstance()->GetSubsystem<UFugaPlayTime>())
        {
            Text(838,324,13,TEXT("Tempo de jogo"),Fog);
            Text(1036,324,14,*PlayTime->DisplayTotal(),White,FName("Bold"));
        }
        Round(810,366,394,80,10,Dark,Lime,1.f);
        Text(838,380,16,TEXT("SIMULAÇÃO    /    DOCA 09"),Lime,FName("Bold"));
        Text(838,414,12,TEXT("Carros e personagens em ação"),White);
        const bool GarageFocus=Player.BaseRow==8;
        Round(810,462,394,65,12,GarageFocus ? Cyan : Dark,Lime,1);
        Text(838,470,11,TEXT("GARAGEM"),GarageFocus ? Cobalt : Lime,FName("Bold"));
        Text(838,490,18,AFugaCar::FleetName(Player.GarageCarIndex),GarageFocus ? Cobalt : White,FName("Bold"));
        Text(1054,495,12,TEXT("Trocar de carro"),GarageFocus ? Cobalt : Fog);
        Round(810,541,394,107,12,Dark);
        Text(838,550,12,TEXT("CASA DA MARÉ    /    POENTE"),Lime,FName("Bold"));
        Text(838,573,18,*FString::Printf(TEXT("%s   ·   %d/%d espaços"),FugaTrade::ItemName(Player.Home.Pack),
            Player.Home.Used(),Player.Home.Capacity()),White,FName("Bold"));
        Text(838,606,13,Player.Home.Vest ? FugaTrade::ItemName(Player.Home.Vest) : TEXT("Sem colete"),Fog);

        Text(X,664,12,Player.Status.IsEmpty() ? TEXT("O cofre fica contigo quando mudas de servidor.") : *Player.Status,White);
        Out.PopClip();
        return Layer;
    }

    // 2. Approved Farol · Sal & Cobalto Menu UI (slow staggered fade-in after 100%)
    if (BootT>=3.2f || !bShowBoot)
    {
        const float BrandA=bShowBoot ? EaseOut(.25f,1.35f,RevealT) : 1.f;
        const float BrandY=(1.f-BrandA)*10.f;

        // Top-center live Bruma compass tracking cursor X
        const float CompA=bShowBoot ? EaseOut(.34f,1.42f,RevealT) : 1.f;
        if (CompA>.01f)
        {
            const float CX=640.f, CY=24.f+(1.f-CompA)*8.f;
            const float ShiftX=NormX*34.f;
            // Cyan center triangle
            Stroke(0,0,{{CX-5,CY},{CX+5,CY},{CX,CY+6},{CX-5,CY}},Cyan.CopyWithNewOpacity(CompA),2.f);
            for (int32 K=-12;K<=12;++K)
            {
                const float TX=CX+K*13.f+ShiftX;
                const float Fade=FMath::Clamp(1.f-FMath::Abs(TX-CX)/165.f,0.f,1.f);
                const float TH=(K%6==0) ? 9.f : 5.f;
                Round(TX,CY+10.f,1.2f,TH,0,White.CopyWithNewOpacity(Fade*.62f*CompA));
            }
            Text(CX-88.f+ShiftX*.4f,CY+22.f,9,TEXT("NO"),Fog.CopyWithNewOpacity(.8f*CompA),FName("Bold"));
            Text(CX-4.f+ShiftX*.4f,CY+22.f,9,TEXT("N"),Cyan.CopyWithNewOpacity(CompA),FName("Bold"));
            Text(CX+72.f+ShiftX*.4f,CY+22.f,9,TEXT("NE"),Fog.CopyWithNewOpacity(.8f*CompA),FName("Bold"));
        }

        // Brand block: kicker + dual Sal & Cobalto bars + FUGA wordmark + tagline
        Round(X,68.f+BrandY,22.f,2.f,0,Cyan.CopyWithNewOpacity(BrandA));
        Text(X+32.f,61.f+BrandY,10,TEXT("ÚLTIMO FERRY   ·   BAÍA DA MARÉ"),White.CopyWithNewOpacity(.92f*BrandA),FName("Bold"));
        Round(X,96.f+BrandY,7.f,44.f,1.f,Cyan.CopyWithNewOpacity(BrandA));
        Round(X+11.f,96.f+BrandY,7.f,44.f,1.f,Alert.CopyWithNewOpacity(BrandA));
        Text(X+28.f,80.f+BrandY,58,TEXT("FUGA"),White.CopyWithNewOpacity(BrandA),FName("Black"));
        BrumaText(X,160.f+BrandY,13,TEXT("Foz aberta. Três perfis. Uma mala antes da partida do cais."),
            Fog.CopyWithNewOpacity(.86f*BrandA));

        // Left vertical rail line + sliding Ciano Sinal active indicator
        const float RailA=bShowBoot ? EaseOut(.40f,1.48f,RevealT) : 1.f;
        const float RailTop=FugaMenu::Rows[0].Y+4.f;
        const float RailBot=FugaMenu::Rows[FugaMenu::Count-1].Y+FugaMenu::Rows[FugaMenu::Count-1].Height-4.f;
        Round(X,RailTop,1.2f,RailBot-RailTop,0,White.CopyWithNewOpacity(.22f*RailA));

        const auto& ActiveRow=FugaMenu::Rows[FMath::Clamp(Player.MenuRow,0,FugaMenu::Count-1)];
        Round(X-1.f,ActiveRow.Y+8.f,3.f,FMath::Max(22.f,ActiveRow.Height-16.f),1.5f,Cyan.CopyWithNewOpacity(RailA));

        const auto RowTag=[](int32 RowId)->const TCHAR*
        {
            switch (RowId)
            {
                case FugaMenu::Play: return TEXT("PRINCIPAL");
                case FugaMenu::Outfit: return TEXT("PROVADOR");
                case FugaMenu::Range: return TEXT("DOCA 07");
                case FugaMenu::Track: return TEXT("CIRCUITO");
                case FugaMenu::Simulation: return TEXT("DOCA 09");
                case FugaMenu::Quit: return TEXT("ENCERRAR");
                default: return TEXT("FUGA");
            }
        };
        const auto RowSub=[](int32 RowId)->const TCHAR*
        {
            switch (RowId)
            {
                case FugaMenu::Play: return TEXT("Perfis, cofre e servidores da Baía aberta");
                case FugaMenu::Outfit: return TEXT("Provador Bruma · Duarte, Leonor, vestuário e luvas");
                case FugaMenu::Range: return TEXT("Doca 07 · As sete armas do Estaleiro e três facas");
                case FugaMenu::Track: return TEXT("Condução arcade, derrapagem e saída em movimento");
                case FugaMenu::Simulation: return TEXT("Doca 09 · Bots, loja de treino e ensaio completo");
                case FugaMenu::Quit: return TEXT("Encerrar sessão do FUGA");
                default: return TEXT("Baía da Maré · Foz");
            }
        };

        for (int32 I=0;I<FugaMenu::Count;++I)
        {
            const auto& Row=FugaMenu::Rows[I];
            const bool Active=I==Player.MenuRow;
            const float ItemA=bShowBoot ? EaseOut(.40f+I*.07f,1.45f+I*.07f,RevealT) : 1.f;
            if (ItemA<=.005f) continue;
            const float ItemY=Row.Y+(1.f-ItemA)*10.f;
            const float ShiftX=Active ? 12.f : 0.f;
            const float TextX=X+20.f+ShiftX;
            if (Active) Diamond(TextX-10.f,ItemY+Row.Height*.48f,4.5f,Cyan.CopyWithNewOpacity(ItemA));
            const float FontPx=(I==FugaMenu::Play) ? 23.f : (I==FugaMenu::Quit ? 15.f : 18.f);
            const FLinearColor LabelTint=Active ? (I==FugaMenu::Play ? Cyan : White) : White.CopyWithNewOpacity(.70f);
            BrumaText(TextX,ItemY+(I==FugaMenu::Play ? 12.f : 7.f),FontPx,Row.Label,LabelTint.CopyWithNewOpacity(LabelTint.A*ItemA));
            if (Active)
            {
                Text(X+Row.Width-86.f,ItemY+(I==FugaMenu::Play ? 22.f : 13.f),9,RowTag(I),Cyan.CopyWithNewOpacity(.92f*ItemA),FName("Bold"));
            }
        }

        // Right-side Foz status & contextual detail card
        const float RightA=bShowBoot ? EaseOut(.58f,1.62f,RevealT) : 1.f;
        if (RightA>.005f)
        {
            const float RY=(1.f-RightA)*10.f;
            Text(1048.f,62.f+RY,10,TEXT("FOZ   ·   MARÉ ALTA"),White.CopyWithNewOpacity(.90f*RightA),FName("Bold"));
            BrumaText(1126.f,82.f+RY,21,TEXT("18 ms"),Cyan.CopyWithNewOpacity(RightA));
            Round(1018.f,118.f+RY,7.f,7.f,3.5f,Lime.CopyWithNewOpacity(RightA));
            Text(1033.f,114.f+RY,9,TEXT("BAÍA ABERTA  ·  SOL DA FOZ"),Fog.CopyWithNewOpacity(.9f*RightA),FName("Bold"));

            const int32 SafeRow=FMath::Clamp(Player.MenuRow,0,FugaMenu::Count-1);
            const float CardX=872.f, CardY=542.f+RY, CardW=332.f, CardH=96.f;
            Round(CardX,CardY,CardW,CardH,6.f,Cobalt.CopyWithNewOpacity(.76f*RightA),Color(255,255,255,.12f*RightA),1.f);
            Round(CardX+CardW-3.f,CardY,3.f,CardH,0,Cyan.CopyWithNewOpacity(RightA));
            Text(CardX+18.f,CardY+14.f,9,RowTag(SafeRow),Cyan.CopyWithNewOpacity(RightA),FName("Bold"));
            BrumaText(CardX+18.f,CardY+30.f,17,FugaMenu::Rows[SafeRow].Label,White.CopyWithNewOpacity(RightA));
            BrumaText(CardX+18.f,CardY+57.f,11,RowSub(SafeRow),Fog.CopyWithNewOpacity(.9f*RightA),false);
        }

        // Bottom subtle key hints
        const float HintA=bShowBoot ? EaseOut(.78f,1.72f,RevealT) : 1.f;
        Text(X,666.f,10,TEXT("↑ ↓  NAVEGAR      ENTER  CONFIRMAR      F1  REDUZIDO"),Fog.CopyWithNewOpacity(.78f*HintA),FName("Bold"));
    }

    // 3. Approved Pre-loader: Slow backdrop fade-in + Lacre (FU|GA) + Realistic Glass Water Bubble + Lacre Curtain Wipe
    if (bShowBoot && BootT<3.95f)
    {
        // Curtain wipe from right to left over 3.20s -> 3.92s
        const float WipeP=Smooth(3.20f,3.92f,BootT);
        const float ClipRight=ViewSize.X*(1.f-WipeP);
        if (ClipRight>2.f)
        {
            Out.PushClip(FSlateClippingZone(FSlateRect(0.f,0.f,ClipRight,ViewSize.Y)));

            // Slow filmic fade-in of the live Farol backdrop from 0% -> 100%
            const float VeilAlpha=FMath::Lerp(1.f,.16f,FMath::Pow(BootP,1.18f));
            FSlateDrawElement::MakeBox(Out,++Layer,WholeView,FCoreStyle::Get().GetBrush("WhiteBrush"),
                ESlateDrawEffect::None,CobaltDeep.CopyWithNewOpacity(VeilAlpha));

            const float CX=640.f, CY=340.f;

            // Phase A: Split FU | GA Lacre (0.04 -> 0.28)
            const float Crack=Smooth(.04f,.26f,BootP);
            const float SealA=1.f-Smooth(.16f,.30f,BootP);
            if (SealA>.01f)
            {
                const float Split=Crack*240.f;
                // Left half FU
                Round(CX-114.f-Split,CY-54.f,110.f,108.f,6.f,Cobalt.CopyWithNewOpacity(SealA),Cyan.CopyWithNewOpacity(SealA),2.f);
                Round(CX-6.f-Split,CY-54.f,2.5f,108.f,0,Alert.CopyWithNewOpacity(SealA));
                Text(CX-88.f-Split,CY-22.f,26,TEXT("FU"),White.CopyWithNewOpacity(SealA),FName("Black"));
                // Right half GA
                Round(CX+4.f+Split,CY-54.f,110.f,108.f,6.f,Cobalt.CopyWithNewOpacity(SealA),Cyan.CopyWithNewOpacity(SealA),2.f);
                Round(CX+4.f+Split,CY-54.f,2.5f,108.f,0,Alert.CopyWithNewOpacity(SealA));
                Text(CX+26.f+Split,CY-22.f,26,TEXT("GA"),White.CopyWithNewOpacity(SealA),FName("Black"));
            }

            // Center fracture line glow
            if (BootP>.03f && BootP<.22f)
            {
                const float F=1.f-FMath::Abs((BootP-.11f)/.09f);
                Round(CX-1.5f,CY-68.f,3.f,136.f,1.5f,Cyan.CopyWithNewOpacity(F*.88f));
            }

            // Phase B: Circular Glass Water Bubble with Realistic Rising Atlantic Water + Lookout Icon
            const float Appear=Smooth(.10f,.28f,BootP);
            const float WaterP=Smooth(.16f,.98f,BootP);
            if (Appear>.01f)
            {
                const float Spring=Appear<1.f ? Appear+FMath::Sin(Appear*UE_PI)*.04f : 1.f;
                const float R=98.f*Spring;
                const float BA=FMath::Min(1.f,Appear*1.2f);

                // Dark translucent glass cavity
                Round(CX-R,CY-R,R*2.f,R*2.f,R,Color(10,24,38,.90f*BA),White.CopyWithNewOpacity(.22f*BA),1.5f);

                // Layered realistic rising water slices clipped to circle geometry
                if (WaterP>.002f && R>12.f)
                {
                    const float BaseY=FMath::Lerp(R+4.f,-R-4.f,WaterP);
                    const float EdgeDamp=FMath::Sin(WaterP*UE_PI);
                    const float Amp=2.5f+EdgeDamp*5.f;
                    const float WT=BootT;

                    // Draw smooth horizontal chord strips inside the circle for realistic gradient water + wave crest
                    const int32 Steps=36;
                    TArray<FVector2f> CrestPts;
                    CrestPts.Reserve(Steps+1);
                    for (int32 K=0;K<=Steps;++K)
                    {
                        const float U=float(K)/float(Steps)*2.f-1.f;
                        const float LX=U*(R-2.f);
                        const float MaxY=FMath::Sqrt(FMath::Max(0.f,(R-2.f)*(R-2.f)-LX*LX));
                        const float Meniscus=-FMath::Pow(FMath::Abs(U),4.f)*4.5f;
                        const float Wave=BaseY+Meniscus+
                            FMath::Sin(LX*.034f+WT*2.4f)*Amp+
                            FMath::Sin(LX*.062f-WT*3.2f)*(Amp*.4f);
                        const float TopY=FMath::Clamp(Wave,-MaxY,MaxY);
                        if (TopY<MaxY-1.f)
                        {
                            const float StripW=(R*2.f)/float(Steps)+1.2f;
                            const float ColH=MaxY-TopY;
                            // Upper teal body + deeper navy base
                            Round(CX+LX-StripW*.5f,CY+TopY,StripW,ColH,0,Color(30,118,144,.84f*BA));
                            if (ColH>18.f) Round(CX+LX-StripW*.5f,CY+TopY+ColH*.45f,StripW,ColH*.55f,0,Color(10,44,68,.62f*BA));
                        }
                        if (Wave>-MaxY+2.f && Wave<MaxY-2.f) CrestPts.Add(FVector2f(CX+LX,CY+Wave));
                    }
                    // Rising micro-bubbles inside submerged water
                    for (int32 B=0;B<12;++B)
                    {
                        const float Phase=float(B)*1.91f;
                        const float Frac=FMath::Frac(float(B)*.17f-WT*(.16f+(B%3)*.07f)+10.f);
                        const float BY=FMath::Lerp(BaseY+8.f,R-6.f,Frac);
                        const float BX=FMath::Sin(Phase+WT*1.8f)*(R*.55f);
                        if (BY>BaseY+6.f && (BX*BX+BY*BY)<(R-8.f)*(R-8.f))
                        {
                            const float BR=1.6f+(B%3)*.6f;
                            Round(CX+BX-BR,CY+BY-BR,BR*2.f,BR*2.f,BR,Color(220,248,255,.45f*BA));
                        }
                    }
                    // Crisp Branco Sal / Ciano Sinal sunlit meniscus crest
                    if (CrestPts.Num()>=2) Stroke(0,0,MoveTemp(CrestPts),Cyan.CopyWithNewOpacity(.92f*BA),2.2f);
                }

                // Centered Lookout emblem inside the bubble
                const float IconR=34.f*Spring;
                Round(CX-IconR-5.f,CY-IconR-5.f,(IconR+5.f)*2.f,(IconR+5.f)*2.f,IconR+5.f,
                    CobaltDeep.CopyWithNewOpacity(.84f*BA),White.CopyWithNewOpacity(.28f*BA),1.4f);
                if (Player.LookoutArt)
                {
                    FSlateBrush IconBrush;
                    IconBrush.SetResourceObject(Player.LookoutArt);
                    FSlateDrawElement::MakeBox(Out,++Layer,Geo(CX-IconR,CY-IconR,IconR*2.f,IconR*2.f),
                        &IconBrush,ESlateDrawEffect::None,White.CopyWithNewOpacity(BA));
                }

                // Specular glass highlight arc (upper-left)
                if (R>22.f)
                {
                    TArray<FVector2f> Glint;
                    for (int32 K=0;K<=10;++K)
                    {
                        const float Ang=FMath::Lerp(-UE_PI*.80f,-UE_PI*.44f,float(K)/10.f);
                        Glint.Add(FVector2f(CX+FMath::Cos(Ang)*(R-9.f),CY+FMath::Sin(Ang)*(R-9.f)));
                    }
                    Stroke(0,0,MoveTemp(Glint),White.CopyWithNewOpacity(.34f*BA),3.5f);
                }

                // Thin Ciano Sinal progress ring around the bubble perimeter
                if (WaterP>.005f)
                {
                    const int32 ArcSegs=FMath::Max(2,FMath::RoundToInt(48.f*WaterP));
                    TArray<FVector2f> RingPts;
                    RingPts.Reserve(ArcSegs+1);
                    for (int32 K=0;K<=ArcSegs;++K)
                    {
                        const float Ang=-UE_PI*.5f+(float(K)/48.f)*UE_PI*2.f;
                        RingPts.Add(FVector2f(CX+FMath::Cos(Ang)*(R+5.f),CY+FMath::Sin(Ang)*(R+5.f)));
                    }
                    Stroke(0,0,MoveTemp(RingPts),Cyan.CopyWithNewOpacity(BA),2.4f);
                }

                // Minimal clean percentage below bubble
                const FString PctStr=FString::Printf(TEXT("%02d%%"),FMath::RoundToInt(WaterP*100.f));
                Text(CX-18.f,CY+R+22.f,12,*PctStr,White.CopyWithNewOpacity(.88f*BA),FName("Bold"));
            }

            // Leading golden/cyan edge on the sweeping Lacre curtain wipe
            if (WipeP>.01f && WipeP<.99f)
            {
                FSlateDrawElement::MakeBox(Out,++Layer,
                    G.ToPaintGeometry(FVector2f(2.5f,ViewSize.Y),FSlateLayoutTransform(FVector2f(ClipRight-2.5f,0.f))),
                    FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Cyan);
            }
            Out.PopClip();
        }
    }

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
        if (GT)
        {
            Rect(408,20,464,67,Ink);
            Text(424,24,16,GT->FleetName(),White,true);
            Text(424,52,10,TEXT("0 Maré · 1 Bica · 2 Cais · 3 Trovão · 4 Vértice"),Dim);
        }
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
    if (P && P->bBase && !P->bGarageMenu && P->BaseRow==4)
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
        if (P->bGarageMenu)
        {
            for (int32 Variant=AFugaCar::FirstGarageCar;Variant<=AFugaCar::LastGarageCar;++Variant)
            {
                const float Top=205+(Variant-AFugaCar::FirstGarageCar)*64;
                if (!FugaBruma::In(V,FugaMenu::Left,Top,378,54)) continue;
                P->GarageFocus=Variant;
                P->BaseAction(EKeys::Enter);
                return FReply::Handled();
            }
            if (FugaBruma::In(V,FugaMenu::Left,483,146,40)) P->BaseAction(EKeys::Escape);
            return FReply::Handled();
        }
        if (FugaBruma::In(V,810,462,394,65))
        {
            P->BaseRow=8;
            P->BaseAction(EKeys::Enter);
            return FReply::Handled();
        }
        if (V.X>=810 && V.X<1204 && V.Y>=366 && V.Y<446)
        {
            P->LeaveGarage();
            P->MenuRow=FugaMenu::Simulation;
            P->Action(EKeys::Enter);
            return FReply::Handled();
        }
        if (V.X>=FugaMenu::Left && V.X<FugaMenu::Left+474)
        {
            for (int32 Row=0;Row<8;++Row)
            {
                const float Top=Row<3 ? 205+79*Row : 447+43*(Row-3);
                if (V.Y<Top || V.Y>=Top+(Row<3 ? 71 : 38)) continue;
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
