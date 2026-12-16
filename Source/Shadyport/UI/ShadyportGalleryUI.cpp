#include "ShadyportGallery.h"
#include "ShadyportText.h"
#include "ShadyportKeys.h"
#include "ShadyportPeople.h"
#include "ShadyportTrade.h"
#include "ShadyportBruma.h"
#include "ShadyportMenu.h"
#include "ShadyportSettingsPanel.h"
#include "ShadyportCar.h"
#include "ShadyportLook.h"
#include "ShadyportPlayTime.h"
#include "ShadyportSfx.h"
#include "ShadyportWardrobe.h"
#include "ShadyportWorldMap.h"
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
    float Scale(const FGeometry& G)
    {
        const auto Size=G.GetLocalSize();
        return FMath::Max(.01f,float(FMath::Min(Size.X/1280.,Size.Y/720.)));
    }
    int32 Hit(const FGeometry& G,const FPointerEvent& E,EGalleryView View)
    {
        const float S=Scale(G);
        const FVector2D Pos=(G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/S+FVector2D(640,360);
        if (View==EGalleryView::Menu) return ShadyportMenu::Hit(Pos);
        return INDEX_NONE;
    }
}

TSharedRef<SWidget> UShadyportGalleryUI::RebuildWidget() { return SNew(SBox); }

int32 UShadyportGalleryUI::PaintMenu(const AShadyportGallery& Player,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer) const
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
        const FString Shown=ShadyportText::Show(Label);
        const FSlateFontInfo Font(Bricolage,Size);
        if (bShadow)
        {
            FLinearColor Sh=CobaltDeep; Sh.A=Tint.A*.68f;
            FSlateDrawElement::MakeText(Out,++Layer,Geo(X+1.f,Y+2.f,680,120),Shown,Font,ESlateDrawEffect::None,Sh);
        }
        FSlateDrawElement::MakeText(Out,++Layer,Geo(X,Y,680,120),Shown,Font,ESlateDrawEffect::None,Tint);
    };
    const auto Text=[&](float X,float Y,float Size,const TCHAR* Label,FLinearColor Tint,const FName Typeface=FName("Regular"))
    {
        if (Tint.A<=.005f) return;
        const auto Font=FCoreStyle::GetDefaultFontStyle(Typeface,Size);
        FSlateDrawElement::MakeText(Out,++Layer,Geo(X,Y,680,165),ShadyportText::Show(Label),Font,ESlateDrawEffect::None,Tint);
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

    const float T=Player.MenuTime;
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
        const float Zoom=1.035f+0.008f*FMath::Sin(T*.24f);
        const float DrawW=ImgW*Cover*Zoom, DrawH=ImgH*Cover*Zoom;
        const float SwayX=NormX*12.f*S+FMath::Sin(T*.32f)*6.f*S;
        const float SwayY=NormY*7.f*S+FMath::Cos(T*.23f)*3.5f*S;
        const FVector2f Pos((ViewSize.X-DrawW)*.5f+SwayX,(ViewSize.Y-DrawH)*.5f+SwayY);
        FSlateDrawElement::MakeBox(Out,++Layer,G.ToPaintGeometry(FVector2f(DrawW,DrawH),FSlateLayoutTransform(Pos)),
            &BgBrush,ESlateDrawEffect::None,FLinearColor::White);
    }
    else
    {
        FSlateDrawElement::MakeBox(Out,++Layer,WholeView,FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,CobaltDeep);
    }

    // Subtle Sol da Foz coastal mist & sunlit dust motes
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

    // Boot timeline: 0.0..3.2s = Lacre + Water Bubble + slow backdrop fade-in; 3.2..3.92s = wipe + staggered menu fade-in
    const bool bShowBoot=Player.IsMenuLoading();
    const float BootT=bShowBoot ? Player.MenuBootTime : 10.f;
    const float BootP=FMath::Clamp(BootT/3.2f,0.f,1.f);
    const float RevealT=FMath::Max(0.f,BootT-3.2f);
    const float MenuMaster=bShowBoot ? EaseOut(.15f,1.05f,RevealT) : 1.f;

    // Farol left architectural readability gradient (fades in with the menu UI)
    if (MenuMaster>.005f || Player.bBase || Player.bSettings)
    {
        const float GA=Player.bBase || Player.bSettings ? 1.f : MenuMaster;
        FSlateDrawElement::MakeGradient(Out,++Layer,WholeView,{
            {FVector2f::ZeroVector,Color(8,17,30,.86f*GA)},
            {FVector2f(Origin.X+420*S,0),Color(10,20,34,.56f*GA)},
            {FVector2f(Origin.X+820*S,0),Color(10,20,34,.10f*GA)},
            {FVector2f(ViewSize.X,0),Color(10,20,34,.22f*GA)}
        },Orient_Vertical);
    }

    const float X=ShadyportMenu::Left;
    if (Player.bSettings)
    {
        Layer=ShadyportSettingsPanel::Paint({Player.SettingsPanel,Player.Prefs},G,Out,Layer);
        Out.PopClip();
        return Layer;
    }
    if (Player.bBase)
    {
        const auto Dark=Color(12,23,38,.92f);
        Round(X,75,31,3,0,Cyan);
        Text(X+44,65,11,TEXT("THE BAY     /     PORTUGAL"),Fog,FName("Bold"));
        if (Player.bGarageMenu)
        {
            Text(X-3,92,42,TEXT("Garage"),White,FName("Black"));
            Text(X,161,13,TEXT("CHANGE CAR"),Lime,FName("Bold"));
            for (int32 Variant=AShadyportCar::FirstGarageCar;Variant<=AShadyportCar::LastGarageCar;++Variant)
            {
                const float Y=192+(Variant-AShadyportCar::FirstGarageCar)*58;
                const bool Focus=Player.GarageFocus==Variant,Active=Player.GarageCarIndex==Variant;
                Round(X,Y,378,54,8,Focus ? Cyan : Dark,Active ? Lime : Dark,Active ? 2 : 0);
                Text(X+20,Y+12,17,AShadyportCar::FleetName(Variant),Focus ? Cobalt : White,FName("Bold"));
                if (Active) Text(X+302,Y+17,10,TEXT("ACTIVE"),Focus ? Cobalt : Lime,FName("Bold"));
            }
            Round(X,483,146,40,6,Dark);
            Text(X+18,491,14,TEXT("Back"),White,FName("Bold"));
            Text(X,552,12,TEXT("Your selection comes with you to the Bay."),Fog);
            if (!Player.Status.IsEmpty()) Text(X,582,12,*Player.Status,White);
            Out.PopClip();
            return Layer;
        }
        Text(X-3,92,42,TEXT("My Base"),White,FName("Black"));
        Text(X,172,13,TEXT("CHOOSE A ROLE"),Fog,FName("Bold"));
        const TCHAR* Descriptions[]={
            TEXT("Search the Bay for crates and sell at the dock."),
            TEXT("Respond to reports and arrest suspects."),
            TEXT("Deliver packages and report robberies.")
        };
        for (int32 I=0;I<3;++I)
        {
            const float Y=205+I*79;
            const bool Focus=Player.BaseRow==I,Chosen=Player.BaseProfile==I;
            Round(X,Y,474,71,8,Focus ? Cyan : Dark,Chosen ? Lime : Color(255,255,255,.14f),Chosen ? 2.f : 1.f);
            Text(X+20,Y+8,17,ShadyportCity::Name(I),Focus ? Cobalt : White,FName("Bold"));
            Text(X+20,Y+39,12,Descriptions[I],Focus ? Cobalt : Fog);
            if (Chosen) Text(X+375,Y+11,10,TEXT("ACTIVE"),Focus ? Cobalt : Lime,FName("Bold"));
        }
        const TCHAR* Actions[]={TEXT("Play solo"),*Player.Address,TEXT("Join server"),TEXT("Join as Admin (K)"),TEXT("Back")};
        for (int32 I=0;I<5;++I)
        {
            const float Y=447+I*43;
            const bool Focus=Player.BaseRow==3+I;
            Round(X,Y,474,38,6,Focus ? Cyan : Dark,I==3 && !Focus ? Lime : Color(255,255,255,.12f),1.f);
            if (I==1) Text(X+20,Y+10,11,TEXT("IP AND PORT"),Focus ? Cobalt : Fog,FName("Bold"));
            Text(X+(I==1 ? 142 : 20),Y+7,14,Actions[I],Focus ? Cobalt : I==3 ? Lime : White,FName("Bold"));
        }
        Round(810,80,394,270,12,Dark,Color(74,216,232,.35f),1.f);
        Text(838,103,12,TEXT("VAULT    /    ON THIS PC"),Cyan,FName("Bold"));
        Text(836,133,32,*FString::Printf(TEXT("%d credits"),Player.Home.Credits),White,FName("Black"));
        Round(838,201,338,1,0,Color(168,189,208,.28f));
        const int32 Counts[]={Player.Home.Hauls,Player.Home.Arrests,Player.Home.Deliveries};
        const TCHAR* Titles[]={TEXT("Bags extracted"),TEXT("Arrests"),TEXT("Deliveries")};
        for (int32 I=0;I<3;++I)
        {
            Text(838,220+I*36,13,Titles[I],Fog);
            Text(1108,220+I*36,14,*FString::FromInt(Counts[I]),White,FName("Bold"));
        }
        if (const auto* PlayTime=Player.GetGameInstance()->GetSubsystem<UShadyportPlayTime>())
        {
            Text(838,324,13,TEXT("Play time"),Fog);
            Text(1036,324,14,*PlayTime->DisplayTotal(),White,FName("Bold"));
        }
        Round(810,366,394,80,10,Dark,Lime,1.f);
        Text(838,380,16,TEXT("TEST ZONE    /    ADMIN"),Lime,FName("Bold"));
        Text(838,414,12,TEXT("Rivermouth Yard · Free practice"),White);
        const bool GarageFocus=Player.BaseRow==8;
        Round(810,462,394,65,12,GarageFocus ? Cyan : Dark,Lime,1);
        Text(838,470,11,TEXT("GARAGE"),GarageFocus ? Cobalt : Lime,FName("Bold"));
        Text(838,490,18,AShadyportCar::FleetName(Player.GarageCarIndex),GarageFocus ? Cobalt : White,FName("Bold"));
        Text(1054,495,12,TEXT("Change car"),GarageFocus ? Cobalt : Fog);
        Round(810,541,394,107,12,Dark);
        Text(838,550,12,TEXT("TIDE HOUSE    /    WEST"),Lime,FName("Bold"));
        Text(838,573,18,*FString::Printf(TEXT("%s   ·   %d/%d slots"),ShadyportTrade::ItemName(Player.Home.Pack),
            Player.Home.Used(),Player.Home.Capacity()),White,FName("Bold"));
        Text(838,606,13,Player.Home.Vest ? ShadyportTrade::ItemName(Player.Home.Vest) : TEXT("No vest"),Fog);

        Text(X,664,12,Player.Status.IsEmpty() ? TEXT("Your vault stays with you when you change servers.") : *Player.Status,White);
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
            Text(CX-88.f+ShiftX*.4f,CY+22.f,9,ShadyportText::Portuguese() ? TEXT("NO") : TEXT("NW"),Fog.CopyWithNewOpacity(.8f*CompA),FName("Bold"));
            Text(CX-4.f+ShiftX*.4f,CY+22.f,9,TEXT("N"),Cyan.CopyWithNewOpacity(CompA),FName("Bold"));
            Text(CX+72.f+ShiftX*.4f,CY+22.f,9,TEXT("NE"),Fog.CopyWithNewOpacity(.8f*CompA),FName("Bold"));
        }

        Text(X,94.f+BrandY,58,TEXT("Shadyport"),White.CopyWithNewOpacity(BrandA),FName("Black"));

        // Left vertical rail line + sliding Ciano Sinal active indicator
        const float RailA=bShowBoot ? EaseOut(.40f,1.48f,RevealT) : 1.f;
        const float RailTop=ShadyportMenu::Rows[0].Y+4.f;
        const float RailBot=ShadyportMenu::Rows[ShadyportMenu::Count-1].Y+ShadyportMenu::Rows[ShadyportMenu::Count-1].Height-4.f;
        Round(X,RailTop,1.2f,RailBot-RailTop,0,White.CopyWithNewOpacity(.22f*RailA));

        const auto& ActiveRow=ShadyportMenu::Rows[FMath::Clamp(Player.MenuRow,0,ShadyportMenu::Count-1)];
        Round(X-1.f,ActiveRow.Y+8.f,3.f,FMath::Max(22.f,ActiveRow.Height-16.f),1.5f,Cyan.CopyWithNewOpacity(RailA));

        for (int32 I=0;I<ShadyportMenu::Count;++I)
        {
            const auto& Row=ShadyportMenu::Rows[I];
            const bool Active=I==Player.MenuRow;
            const float ItemA=bShowBoot ? EaseOut(.40f+I*.07f,1.45f+I*.07f,RevealT) : 1.f;
            if (ItemA<=.005f) continue;
            const float ItemY=Row.Y+(1.f-ItemA)*10.f;
            const float ShiftX=Active ? 12.f : 0.f;
            const float TextX=X+20.f+ShiftX;
            if (Active) Diamond(TextX-10.f,ItemY+Row.Height*.48f,4.5f,Cyan.CopyWithNewOpacity(ItemA));
            const float FontPx=(I==ShadyportMenu::Map) ? 23.f : (I==ShadyportMenu::Quit ? 15.f : 18.f);
            const FLinearColor LabelTint=Active ? (I==ShadyportMenu::Map ? Cyan : White) : White.CopyWithNewOpacity(.70f);
            BrumaText(TextX,ItemY+(I==ShadyportMenu::Map ? 12.f : 7.f),FontPx,Row.Label,LabelTint.CopyWithNewOpacity(LabelTint.A*ItemA));
        }

        // Bottom subtle key hints
        const float HintA=bShowBoot ? EaseOut(.78f,1.72f,RevealT) : 1.f;
        Text(X,666.f,10,TEXT("↑ ↓  NAVIGATE      ENTER  CONFIRM"),Fog.CopyWithNewOpacity(.78f*HintA),FName("Bold"));
    }

    // 3. Approved 1-to-1 Pre-loader: Slow radial backdrop fade-in + Hexagonal Lacre (FU|GA) + Pixel-Accurate Glass Water Bubble + Lacre Curtain Wipe
    if (bShowBoot && BootT<3.95f)
    {
        const float WipeP=Smooth(3.20f,3.92f,BootT);
        const float ClipRight=ViewSize.X*(1.f-WipeP);
        if (ClipRight>2.f)
        {
            Out.PushClip(FSlateClippingZone(FSlateRect(0.f,0.f,ClipRight,ViewSize.Y)));

            // Slow filmic radial Cobalto Noite fade-in of the live Farol backdrop from 0% -> 100%
            const float VeilAlpha=FMath::Lerp(1.f,.16f,FMath::Pow(BootP,1.18f));
            if (Player.BootVignetteTex)
            {
                FSlateBrush VigBrush;
                VigBrush.SetResourceObject(Player.BootVignetteTex);
                FSlateDrawElement::MakeBox(Out,++Layer,WholeView,&VigBrush,ESlateDrawEffect::None,White.CopyWithNewOpacity(VeilAlpha));
            }
            else
            {
                FSlateDrawElement::MakeBox(Out,++Layer,WholeView,FCoreStyle::Get().GetBrush("WhiteBrush"),
                    ESlateDrawEffect::None,CobaltDeep.CopyWithNewOpacity(VeilAlpha));
            }

            const float CX=640.f, CY=340.f;

            // Center fracture line glow when the Lacre cracks (0.03 -> 0.22)
            if (BootP>.03f && BootP<.22f)
            {
                const float F=1.f-FMath::Abs((BootP-.11f)/.09f);
                Round(CX-44.f,CY-78.f,88.f,156.f,44.f,Cyan.CopyWithNewOpacity(F*.16f));
                Round(CX-1.5f,CY-68.f,3.f,136.f,1.5f,Cyan.CopyWithNewOpacity(F*.88f));
            }

            // Phase A: Pointed Hexagonal FU | GA Lacre halves (1:1 SVG geometry baked into BootSealLeftTex / BootSealRightTex)
            const float Crack=Smooth(.04f,.26f,BootP);
            const float SealA=1.f-Smooth(.16f,.30f,BootP);
            if (SealA>.01f && Player.BootSealLeftTex && Player.BootSealRightTex)
            {
                const float Split=Crack*272.f;
                const float SW=136.f, SH=136.f;
                FSlateBrush SealLBrush, SealRBrush;
                SealLBrush.SetResourceObject(Player.BootSealLeftTex);
                SealRBrush.SetResourceObject(Player.BootSealRightTex);
                FSlateDrawElement::MakeBox(Out,++Layer,Geo(CX-SW-Split,CY-SH*.5f,SW,SH),&SealLBrush,ESlateDrawEffect::None,White.CopyWithNewOpacity(SealA));
                FSlateDrawElement::MakeBox(Out,++Layer,Geo(CX+Split,CY-SH*.5f,SW,SH),&SealRBrush,ESlateDrawEffect::None,White.CopyWithNewOpacity(SealA));
                Text(CX-SW+66.f-Split,CY-21.f,24,TEXT("FU"),White.CopyWithNewOpacity(SealA),FName("Black"));
                Text(CX+24.f+Split,CY-21.f,24,TEXT("GA"),White.CopyWithNewOpacity(SealA),FName("Black"));
            }

            // Phase B: Pixel-accurate 1-to-1 Glass Water Bubble (waves, meniscus, caustics, micro-bubbles, glass reflection, Ciano Sinal ring)
            const float Appear=Smooth(.10f,.28f,BootP);
            const float WaterP=Smooth(.16f,.98f,BootP);
            if (Appear>.01f)
            {
                const float Spring=Appear<1.f ? Appear+FMath::Sin(Appear*UE_PI)*.04f : 1.f;
                const float BA=FMath::Min(1.f,Appear*1.2f);

                if (Player.BootBubbleTex)
                {
                    constexpr float DrawSide=320.f; // Maps 114px internal radius cleanly to ~101px on 1280x720
                    FSlateBrush BubBrush;
                    BubBrush.SetResourceObject(Player.BootBubbleTex);
                    FSlateDrawElement::MakeBox(Out,++Layer,Geo(CX-DrawSide*.5f,CY-DrawSide*.5f,DrawSide,DrawSide),
                        &BubBrush,ESlateDrawEffect::None,White);
                }

                // Centered circular Lookout orb filling the entire white-rimmed medallion flush (zero inner gap)
                const float MedR=38.f*Spring;
                const float IconR=37.5f*Spring;
                if (Player.LookoutArt)
                {
                    FSlateBrush IconBrush;
                    IconBrush.SetResourceObject(Player.LookoutArt);
                    FSlateDrawElement::MakeBox(Out,++Layer,Geo(CX-IconR,CY-IconR,IconR*2.f,IconR*2.f),
                        &IconBrush,ESlateDrawEffect::None,White.CopyWithNewOpacity(BA));
                }
                Round(CX-MedR,CY-MedR,MedR*2.f,MedR*2.f,MedR,
                    FLinearColor::Transparent,White.CopyWithNewOpacity(.34f*BA),1.5f);

                // Minimal clean percentage below bubble
                const FString PctStr=FString::Printf(TEXT("%02d%%"),FMath::RoundToInt(WaterP*100.f));
                Text(CX-17.f,CY+124.f,12,*PctStr,White.CopyWithNewOpacity(.88f*BA),FName("Bold"));
            }

            // Leading Ciano Sinal edge on the sweeping Lacre curtain wipe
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

int32 UShadyportGalleryUI::NativePaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Cull,
    FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool Enabled) const
{
    using namespace GalleryUI;
    const auto* P=GetOwningPlayer<AShadyportGallery>();
    if (!P) return Layer;
    if (P->bFitting) return PaintWardrobe(*P,G,Out,Layer);
    if (P->View==EGalleryView::Menu && P->bMap && !P->bBase && !P->bSettings)
        return ShadyportWorldMap::Paint(P->WorldMap,P->MapTerrain,P->MapFog,G,Out,Layer);
    if (P->View==EGalleryView::Menu) return PaintMenu(*P,G,Out,Layer);
    if (!P->Items.IsValidIndex(P->Selected)) return Layer;
    const auto& T=P->Items[P->Selected];
    const FVector2D Extent=(G.GetLocalSize()*.5)/Scale(G)-FVector2D(640,360);
    const ShadyportBruma::FPaper B(G,Out,Layer,Scale(G),P->ClothingArt);
    using namespace ShadyportBruma;
    B.Shade(-Extent.X,-Extent.Y,1280+Extent.X*2,185+Extent.Y,RGB(0x06121B,.78f),RGB(0x06121B,0));
    B.Shade(-Extent.X,508,1280+Extent.X*2,212+Extent.Y,RGB(0x06121B,0),RGB(0x06121B,.94f));
    B.Box(44,40,26,3,ShadyportBruma::Gold);
    B.Label(81,41,13,TEXT("T H E   B A Y     /     F I T T I N G   R O O M"),Ivory,245,false,true);
    B.Label(44,87,36,T.Name,Ivory,290,false,true);
    B.Label(44,126,17,T.Place,Fog,485,false,true);
    if (!P->Status.IsEmpty() && !P->Status.Contains(TEXT("_"))) B.Label(44,600,18,P->Status,ShadyportBruma::Gold,420,false,true);
    if (P->Customizable()) B.Label(44,655,18,TEXT("V    Customize"),ShadyportBruma::Gold,235,false,true);
    B.Label(270,655,16,TEXT("Space    Animate      /      Mouse    Rotate and zoom"),Ivory,744,false,true);
    B.Label(1093,655,16,TEXT("Esc    Back"),Ivory,130,false,true);
    return Layer;
}

FReply UShadyportGalleryUI::NativeOnKeyChar(const FGeometry&,const FCharacterEvent& E)
{
    auto* P=GetOwningPlayer<AShadyportGallery>();
    if (P && P->bBase && !P->bGarageMenu && P->BaseRow==4)
    {
        const TCHAR C=E.GetCharacter();
        if (P->Address.Len()<21 && (FChar::IsDigit(C) || C=='.' || C==':')) P->Address.AppendChar(C);
        return FReply::Handled();
    }
    return FReply::Handled();
}

FReply UShadyportGalleryUI::NativeOnPreviewKeyDown(const FGeometry&,const FKeyEvent& E)
{
    auto* P=GetOwningPlayer<AShadyportGallery>();
    if (!P || !P->bShowMouseCursor) return FReply::Unhandled();
    if (P->bSettings && E.IsRepeat() && (P->SettingsPanel.Keys.bCapture ||
        (E.GetKey()!=EKeys::Up && E.GetKey()!=EKeys::Down && E.GetKey()!=EKeys::Left && E.GetKey()!=EKeys::Right)))
        return FReply::Handled();
    if (!E.IsRepeat()) P->Action(E.GetKey());
    return FReply::Handled();
}

FReply UShadyportGalleryUI::NativeOnMouseMove(const FGeometry& G,const FPointerEvent& E)
{
    auto* P=GetOwningPlayer<AShadyportGallery>();
    HoverPos=(G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/GalleryUI::Scale(G)+FVector2D(640,360);
    if (P && P->IsMenuLoading()) return FReply::Handled();
    if (P && P->bFitting && bSpinning && E.IsMouseButtonDown(EKeys::LeftMouseButton))
    {
        P->Yaw+=E.GetCursorDelta().X*.34;
        P->Pitch=FMath::Clamp(P->Pitch+E.GetCursorDelta().Y*.14,P->bFaceMode?-14.:1.,76.);
    }
    else if (P && P->bSettings && P->View==EGalleryView::Menu)
    {
        if (!E.IsMouseButtonDown(EKeys::LeftMouseButton)) P->SettingsRelease();
        P->SettingsPoint(HoverPos,false);
    }
    else if (P && P->bMap && !P->bBase && P->View==EGalleryView::Menu)
        ShadyportWorldMap::MouseMove(P->WorldMap,G.AbsoluteToLocal(E.GetScreenSpacePosition()));
    else if (P && !P->bBase && P->View==EGalleryView::Menu)
    {
        const int32 I=GalleryUI::Hit(G,E,P->View);
        if (I>=0 && I!=P->MenuRow)
        {
            P->MenuRow=I;
            ShadyportSfx::MenuCue(P,false);
        }
    }
    return FReply::Handled();
}

FReply UShadyportGalleryUI::NativeOnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
    auto* P=GetOwningPlayer<AShadyportGallery>();
    if (P && P->IsMenuLoading()) return FReply::Handled();
    if (P && P->bSettings && P->View==EGalleryView::Menu)
    {
        // While a key is being captured any mouse button becomes the new key.
        if (P->SettingsPanel.Keys.bCapture && !P->SettingsPanel.Keys.bConfirm) P->SettingsAction(E.GetEffectingButton());
        else if (E.GetEffectingButton()==EKeys::LeftMouseButton)
            P->SettingsPoint((G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/GalleryUI::Scale(G)+FVector2D(640,360),true);
        // The drag continues outside the bar and the window.
        return P->SettingsPanel.Dragging() ? FReply::Handled().CaptureMouse(TakeWidget()) : FReply::Handled();
    }
    if (!P || E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
    const FVector2D V=(G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/GalleryUI::Scale(G)+FVector2D(640,360);
    if (P->bBase)
    {
        if (P->bGarageMenu)
        {
            for (int32 Variant=AShadyportCar::FirstGarageCar;Variant<=AShadyportCar::LastGarageCar;++Variant)
            {
                const float Top=192+(Variant-AShadyportCar::FirstGarageCar)*58;
                if (!ShadyportBruma::In(V,ShadyportMenu::Left,Top,378,54)) continue;
                P->GarageFocus=Variant;
                P->BaseAction(EKeys::Enter);
                return FReply::Handled();
            }
            if (ShadyportBruma::In(V,ShadyportMenu::Left,483,146,40)) P->BaseAction(EKeys::Escape);
            return FReply::Handled();
        }
        if (ShadyportBruma::In(V,810,462,394,65))
        {
            P->BaseRow=8;
            P->BaseAction(EKeys::Enter);
            return FReply::Handled();
        }
        if (V.X>=810 && V.X<1204 && V.Y>=366 && V.Y<446)
        {
            P->LeaveGarage();
            P->bMap=false;
            P->MenuRow=ShadyportMenu::Lab;
            P->Action(EKeys::Enter);
            return FReply::Handled();
        }
        if (V.X>=ShadyportMenu::Left && V.X<ShadyportMenu::Left+474)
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
    if (P->bMap && P->View==EGalleryView::Menu)
    {
        P->MapResult(ShadyportWorldMap::MouseDown(P->WorldMap,G.AbsoluteToLocal(E.GetScreenSpacePosition())));
        return FReply::Handled().CaptureMouse(TakeWidget());
    }
    if (P->bFitting)
    {
        bSpinning=!WardrobeClick(*P,V);
        return FReply::Handled();
    }
    const int32 I=GalleryUI::Hit(G,E,P->View);
    if (I<0 || P->View!=EGalleryView::Menu) return FReply::Handled();
    P->MenuRow=I;
    P->Action(EKeys::Enter);
    return FReply::Handled();
}

FReply UShadyportGalleryUI::NativeOnMouseButtonUp(const FGeometry& G,const FPointerEvent& E)
{
    auto* P=GetOwningPlayer<AShadyportGallery>();
    if (P && E.GetEffectingButton()==EKeys::LeftMouseButton) P->SettingsRelease();
    if (P && P->bMap && !P->bBase && P->View==EGalleryView::Menu && E.GetEffectingButton()==EKeys::LeftMouseButton)
        P->MapResult(ShadyportWorldMap::MouseUp(P->WorldMap,G.AbsoluteToLocal(E.GetScreenSpacePosition())));
    return FReply::Handled().ReleaseMouseCapture();
}

FReply UShadyportGalleryUI::NativeOnMouseWheel(const FGeometry&,const FPointerEvent& E)
{
    if (auto* P=GetOwningPlayer<AShadyportGallery>(); P && (!(P->bSettings && P->View==EGalleryView::Menu) || P->SettingsPanel.OnKeys()))
        P->Action(E.GetWheelDelta()>0 ? EKeys::MouseScrollUp : EKeys::MouseScrollDown);
    return FReply::Handled();
}
