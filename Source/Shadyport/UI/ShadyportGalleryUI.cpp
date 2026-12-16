#include "ShadyportGallery.h"
#include "ShadyportKeys.h"
#include "ShadyportPeople.h"
#include "ShadyportTrade.h"
#include "ShadyportBruma.h"
#include "ShadyportMenu.h"
#include "ShadyportTambor.h"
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
#include "Fonts/FontMeasure.h"
#include "Misc/NetworkVersion.h"
#include "ShadyportText.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/FileManager.h"
#include "ShadyportIntro.h"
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
    const auto Gold=ShadyportTambor::Gold;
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
    const auto Text=[&](float X,float Y,float Size,const TCHAR* Label,FLinearColor Tint,const FName Typeface=FName("Regular"))
    {
        if (Tint.A<=.005f) return;
        const auto Face=ShadyportType::Face(Typeface);
        const auto Font=ShadyportType::Font(Face,Size);
        Y-=ShadyportType::Lift(Face,Size);
        FSlateDrawElement::MakeText(Out,++Layer,Geo(X,Y,680,165),ShadyportText::Show(Label),Font,ESlateDrawEffect::None,Tint);
    };
    const ShadyportTambor::FPen Pen(G,Out,Layer,S,nullptr);

    const float T=Player.MenuTime;
    const float NormX=HoverPos.X>=0.f ? FMath::Clamp((float(HoverPos.X)-640.f)/640.f,-1.f,1.f) : 0.f;
    const float NormY=HoverPos.Y>=0.f ? FMath::Clamp((float(HoverPos.Y)-360.f)/360.f,-1.f,1.f) : 0.f;

    Out.PushClip(FSlateClippingZone(G));
    const auto WholeView=G.ToPaintGeometry(ViewSize,FSlateLayoutTransform());

    // The opening plays in the 3D scene behind this panel until its name is complete.
    const bool bShowBoot=Player.Intro && Player.IsMenuLoading();
    const float RevealT=bShowBoot ? FMath::Max(0.f,Player.Intro->Reveal()) : 10.f;
    if (RevealT<=0.f)
    {
        // Covers the first frames, before the camera reaches the stage.
        const float Veil=1.f-Smooth(.06f,.26f,Player.Intro->Elapsed());
        if (Veil>.005f) FSlateDrawElement::MakeBox(Out,++Layer,WholeView,FCoreStyle::Get().GetBrush("WhiteBrush"),
            ESlateDrawEffect::None,CobaltDeep.CopyWithNewOpacity(Veil));
        Out.PopClip();
        return Layer;
    }
    const float SceneA=bShowBoot ? Smooth(.02f,.62f,RevealT) : 1.f;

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
            &BgBrush,ESlateDrawEffect::None,White.CopyWithNewOpacity(SceneA));
    }
    else
    {
        FSlateDrawElement::MakeBox(Out,++Layer,WholeView,FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,CobaltDeep.CopyWithNewOpacity(SceneA));
    }

    // Subtle Sol da Foz coastal mist & sunlit dust motes
    for (int32 M=0;M<4;++M)
    {
        const float MX=FMath::Fmod(T*(14.f+M*5.f)+M*390.f,1680.f)-200.f;
        const float MY=360.f+(M%2)*115.f+FMath::Sin(T*.4f+M)*14.f;
        Round(MX,MY,420.f,92.f,46.f,Color(224,242,250,.045f*SceneA));
    }
    for (int32 P=0;P<18;++P)
    {
        const float Seed=float(P)*1.73f;
        const float PX=FMath::Fmod(T*(9.f+(P%4)*4.f)+P*79.f,1320.f)-20.f;
        const float PY=FMath::Fmod(740.f-T*(3.f+(P%3)*2.f)+P*47.f+FMath::Sin(T+Seed)*12.f,740.f);
        const float Twinkle=.22f+.28f*FMath::Sin(T*1.6f+Seed);
        const float Rad=1.4f+(P%3)*.8f;
        Round(PX,PY,Rad*2.f,Rad*2.f,Rad,Color(255,252,240,Twinkle*SceneA));
    }

    const float MenuMaster=bShowBoot ? EaseOut(.15f,1.05f,RevealT) : 1.f;

    // Farol left architectural readability gradient (fades in with the menu UI)
    const bool bPage=Player.bBase || Player.bAlphaPage || Player.bSettings;
    if (MenuMaster>.005f || bPage)
    {
        const float GA=bPage ? 1.f : MenuMaster;
        FSlateDrawElement::MakeGradient(Out,++Layer,WholeView,{
            {FVector2f::ZeroVector,Color(8,17,30,.86f*GA)},
            {FVector2f(Origin.X+420*S,0),Color(10,20,34,.68f*GA)},
            {FVector2f(Origin.X+820*S,0),Color(10,20,34,.12f*GA)},
            {FVector2f(ViewSize.X,0),Color(10,20,34,.22f*GA)}
        },Orient_Vertical);
    }

    const float X=ShadyportMenu::Left;
    if (bPage) Player.Stage.Page=1;
    if (Player.bSettings)
    {
        Layer=ShadyportSettingsPanel::Paint({Player.SettingsPanel,Player.Prefs},G,Out,Layer);
        Out.PopClip();
        return Layer;
    }
    if (Player.bAlphaPage)
    {
        using namespace ShadyportMenu;
        const auto Dark=Color(12,23,38,.92f);
        Pen.Heading(TEXT("Alpha-Tester"),T*.12f,1,108);
        Text(X,172,13,TEXT("DUEL IN RIVERMOUTH YARD"),Fog,FName("Bold"));
        const TCHAR* Labels[AlphaCount]={TEXT("Create room"),*Player.Address,TEXT("Join room"),TEXT("Back")};
        for (int32 I=0;I<AlphaCount;++I)
        {
            const float Y=AlphaTop[I],Middle=Y+AlphaHeight[I]*.5f;
            const bool Focus=Player.AlphaRow==I;
            if (Focus) Pen.Round(X,Y,AlphaWidth+AlphaHeight[I]*.6f,AlphaHeight[I]);
            else Round(X,Y,AlphaWidth,AlphaHeight[I],4,Dark,Color(255,255,255,.14f),1.f);
            if (I==Endpoint) Text(X+26,Middle-9,11,TEXT("IP AND PORT"),Focus ? Cobalt : Fog,FName("Bold"));
            Text(X+(I==Endpoint ? 142 : 26),Middle-(I==Create || I==Join ? 13 : 11),I==Create || I==Join ? 17 : 14,Labels[I],Focus ? Cobalt : White,FName("Bold"));
            if (I==Endpoint && Focus && FMath::Fmod(Player.MenuTime,1.f)<.55f)
            {
                const float Caret=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()
                    ->Measure(Player.Address,ShadyportType::Font(ShadyportType::Face(FName("Bold")),14)).X;
                Round(X+145+Caret,Middle-9,2,18,0,Cobalt);
            }
        }
        Text(X,452,12,TEXT("The room closes when its creator leaves. Both players need the same version of the game."),Fog);
        if (!Player.Status.IsEmpty()) Text(X,480,13,*Player.Status,White);
        // The same number that the engine compares when someone joins.
        Text(X,512,12,TEXT("Version"),Fog,FName("Bold"));
        Text(X+58,512,12,*FNetworkVersion::GetProjectVersion(),White,FName("Bold"));
        Out.PopClip();
        return Layer;
    }
    if (Player.bBase)
    {
        const auto Dark=Color(12,23,38,.92f);
        if (Player.bGarageMenu)
        {
            Pen.Heading(TEXT("Garage"),T*.12f,1,108);
            Text(X,161,13,TEXT("CHANGE CAR"),Lime,FName("Bold"));
            for (int32 Variant=AShadyportCar::FirstGarageCar;Variant<=AShadyportCar::LastGarageCar;++Variant)
            {
                const float Y=192+(Variant-AShadyportCar::FirstGarageCar)*58;
                const bool Focus=Player.GarageFocus==Variant,Active=Player.GarageCarIndex==Variant;
                Round(X,Y,378,54,8,Focus ? Gold : Dark,Active ? Lime : Dark,Active ? 2 : 0);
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
        Pen.Heading(TEXT("My Base"),T*.12f,1,108);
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
            Round(X,Y,474,71,8,Focus ? Gold : Dark,Chosen ? Lime : Color(255,255,255,.14f),Chosen ? 2.f : 1.f);
            Text(X+20,Y+8,17,ShadyportCity::Name(I),Focus ? Cobalt : White,FName("Bold"));
            Text(X+20,Y+39,12,Descriptions[I],Focus ? Cobalt : Fog);
            if (Chosen) Text(X+375,Y+11,10,TEXT("ACTIVE"),Focus ? Cobalt : Lime,FName("Bold"));
        }
        const TCHAR* Actions[]={TEXT("Play solo"),*Player.Address,TEXT("Join server"),TEXT("Join as Admin (K)"),TEXT("Back")};
        for (int32 I=0;I<5;++I)
        {
            const float Y=447+I*43;
            const bool Focus=Player.BaseRow==3+I;
            Round(X,Y,474,38,6,Focus ? Gold : Dark,I==3 && !Focus ? Lime : Color(255,255,255,.12f),1.f);
            if (I==1) Text(X+20,Y+10,11,TEXT("IP AND PORT"),Focus ? Cobalt : Fog,FName("Bold"));
            Text(X+(I==1 ? 142 : 20),Y+7,14,Actions[I],Focus ? Cobalt : I==3 ? Lime : White,FName("Bold"));
        }
        Round(810,80,394,270,12,Dark,Gold.CopyWithNewOpacity(.35f),1.f);
        Text(838,103,12,TEXT("VAULT    /    ON THIS PC"),Gold,FName("Bold"));
        Text(836,133,32,*FString::Printf(TEXT("%d credits"),Player.Home.Credits),White,FName("Bold"));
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
        Round(810,462,394,65,12,GarageFocus ? Gold : Dark,Lime,1);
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

    // 2. The cylinder holds one round for each row. The chosen round sits in front of its chamber.
    auto& Stage=Player.Stage;
    {
        using namespace ShadyportTambor;
        const float Dt=Stage.Clock.Tick();
        if (Stage.Page!=0) { Stage.Page=0; Stage.Entered=0; Stage.Row=INDEX_NONE; }
        Stage.Entered=bShowBoot ? RevealT : FMath::Max(Stage.Entered+Dt,0.f);
        // The first entry follows the name. Coming back from a page is quicker.
        const float Enter=bShowBoot ? FMath::Max(0.f,(RevealT-.35f)*.62f) : Stage.Entered;
        const int32 Row=FMath::Clamp(Player.MenuRow,0,ShadyportMenu::Count-1);
        const float Mid=ShadyportMenu::RowMiddle(Row);
        const float PlateGoal=42+FPen::Width(ShadyportMenu::Names[Row],34)+62;
        if (Stage.Row==INDEX_NONE)
        {
            Stage.Spin.Set(RowSpin(Row,Mid));
            Stage.PlateY.Set(Mid);
            Stage.PlateW.Set(0);
            Stage.Moved=10;
            Stage.Row=Row;
        }
        if (Stage.Row!=Row)
        {
            Stage.Row=Row;
            Stage.Moved=0;
            Stage.PlateW.X=FMath::Min(Stage.PlateW.X,PlateGoal)*.5f;
        }
        Stage.Moved+=Dt;
        // Shortest way around to the chamber of the row.
        const float Goal=RowSpin(Row,Mid);
        Stage.Spin.To(Stage.Spin.X+FMath::FindDeltaAngleRadians(Stage.Spin.X,Goal),Dt,430,23);
        Stage.PlateY.To(Mid,Dt,900,44);
        if (Enter>.22f) Stage.PlateW.To(PlateGoal,Dt,620,32);

        const float Roll=ShadyportTambor::Out(Enter,0,.62f),Kick=Stage.Shot.T<.4f ? FMath::Exp(-Stage.Shot.T*13)*13 : 0.f;
        const FVector2f Hub(HubX-(1-Roll)*430-Kick+NormX*5,HubY+NormY*3);
        const float Idle=.012f*FMath::Sin(T*.7f);
        const bool bGone=Stage.Shot.T<1.f && Stage.Fired==Row;
        Pen.Wheel(Hub,HubR,Stage.Spin.X-(1-Roll)*3.4f+Idle,255&~(Enter>.22f ? 1u<<Row : 0u),ShadyportTambor::Smooth(Enter,0,.2f));

        // The chosen row, then the others on top of the photo.
        const float PlateA=bGone ? 0.f : ShadyportTambor::Smooth(Enter,.2f,.3f);
        const float PlateX=RowLeft(Stage.PlateY.X)-14-Kick+NormX*5;
        if (PlateA>0)
        {
            Pen.Box(PlateX+6,Stage.PlateY.X-18,FMath::Max(0.f,Stage.PlateW.X-30),48,Deep.CopyWithNewOpacity(.35f*PlateA),10);
            Pen.Round(PlateX,Stage.PlateY.X-24,Stage.PlateW.X,48,PlateA);
        }
        for (int32 I=0;I<ShadyportMenu::Count;++I)
        {
            const float A=ShadyportTambor::Out(Enter,.16f+I*.05f,.48f+I*.05f);
            if (A<=.005f) continue;
            const float Middle=ShadyportMenu::RowMiddle(I),Start=ShadyportMenu::RowLeft(I)+(1-A)*-46+NormX*5;
            // The lettering turns dark where the round covers it.
            const float Pop=bGone ? 0.f : 1-ShadyportTambor::Smooth(FMath::Abs(Stage.PlateY.X-Middle),4,22);
            if (I==Row && bGone) continue;
            Pen.Label(Start+12*Pop,Middle,30+4*Pop,ShadyportMenu::Names[I],
                FMath::Lerp(White,Ink,Pop*PlateA).CopyWithNewOpacity(FMath::Lerp(.88f,1.f,Pop)*A),0,false,Pop<.2f);
        }
        constexpr FHint Keys[]={{TEXT("↑ ↓"),TEXT("Navigate")},{TEXT("Enter"),TEXT("Confirm")}};
        Pen.Hints(1204,676,Keys,true,ShadyportTambor::Out(Enter,.5f,.9f));
    }

    // 3. The finished name lands from the opening and stays as the menu title
    if (Player.NameArt)
    {
        const float Glide=bShowBoot ? Smooth(.18f,1.02f,RevealT) : 1.f;
        const float W=FMath::Lerp(AShadyportIntro::NameWidth,430.f,Glide), H=W*AShadyportIntro::NameHeight/AShadyportIntro::NameWidth;
        const float NameX=FMath::Lerp(640.f-AShadyportIntro::NameWidth*.5f,X,Glide);
        const float NameY=FMath::Lerp(360.f,134.f,Glide)-H*.5f;
        const float NameA=bShowBoot ? Smooth(0.f,.14f,RevealT) : 1.f;
        FSlateBrush NameBrush;
        NameBrush.SetResourceObject(Player.NameArt);
        if (NameA>.005f)
            FSlateDrawElement::MakeBox(Out,++Layer,Geo(NameX,NameY,W,H),&NameBrush,ESlateDrawEffect::None,White.CopyWithNewOpacity(NameA));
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
    if (P->View==EGalleryView::Menu)
    {
        auto& Shot=P->Stage.Shot;
        Shot.T+=ShotClock.Tick();
        const bool bMap=P->bMap && !P->bBase && !P->bSettings;
        if (bMap)
        {
            P->Stage.Page=2;
            Layer=ShadyportWorldMap::Paint(P->WorldMap,P->MapTerrain,P->MapFog,G,Out,Layer);
        }
        else Layer=PaintMenu(*P,G,Out,Layer);
        const ShadyportTambor::FPen Pen(G,Out,Layer,Scale(G),nullptr);
        // The map opens through the barrel of the shot.
        if (bMap && Shot.T<.75f)
            Pen.Barrel({FMath::Lerp(Shot.X+90,640.f,ShadyportTambor::Smooth(Shot.T,0,.4f)),FMath::Lerp(Shot.Y+24,360.f,ShadyportTambor::Smooth(Shot.T,0,.4f))},
                30+3300*FMath::Pow(Shot.T/.75f,2.6f));
        Shot.Paint(Pen);
        return Layer;
    }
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
    if (P && P->bAlphaPage && P->AlphaRow==ShadyportMenu::Endpoint)
    {
        P->TypeAddress(FString::Chr(E.GetCharacter()));
        return FReply::Handled();
    }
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
    if (P->bAlphaPage && P->AlphaRow==ShadyportMenu::Endpoint)
    {
        // Addresses usually arrive by chat, so the field accepts a paste and a held Backspace.
        if (E.IsControlDown() && E.GetKey()==EKeys::V && !E.IsRepeat())
        {
            FString Pasted;
            FPlatformApplicationMisc::ClipboardPaste(Pasted);
            P->Address.Reset();
            P->TypeAddress(Pasted);
            return FReply::Handled();
        }
        if (E.GetKey()==EKeys::BackSpace) { P->Action(E.GetKey()); return FReply::Handled(); }
    }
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
    else if (P && !P->bBase && !P->bAlphaPage && P->View==EGalleryView::Menu)
    {
        const int32 I=GalleryUI::Hit(G,E,P->View);
        if (I>=0 && I!=P->MenuRow)
        {
            P->MenuRow=I;
            ShadyportSfx::Menu(P,ShadyportSfx::EMenu::Move);
        }
    }
    return FReply::Handled();
}

FReply UShadyportGalleryUI::NativeOnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
    auto* P=GetOwningPlayer<AShadyportGallery>();
    if (P && P->IsMenuLoading()) { P->Action(E.GetEffectingButton()); return FReply::Handled(); }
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
    if (P->bAlphaPage && P->View==EGalleryView::Menu)
    {
        for (int32 Row=0;Row<ShadyportMenu::AlphaCount;++Row)
        {
            if (!ShadyportBruma::In(V,ShadyportMenu::Left,ShadyportMenu::AlphaTop[Row],ShadyportMenu::AlphaWidth,ShadyportMenu::AlphaHeight[Row])) continue;
            P->AlphaRow=Row;
            if (Row!=ShadyportMenu::Endpoint) P->Action(EKeys::Enter);
            break;
        }
        return FReply::Handled();
    }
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
