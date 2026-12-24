#include "ShadyportGallery.h"
#include "ShadyportWardrobeSet.h"
#include "ShadyportGuildEmblem.h"
#include "ShadyportNametags.h"
#include "ShadyportKeys.h"
#include "ShadyportTrade.h"
#include "ShadyportHaze.h"
#include "ShadyportMenu.h"
#include "ShadyportMenuScene.h"
#include "ShadyportProfile.h"
#include "ShadyportPremiumStore.h"
#include "../Commerce/ShadyportLocalCommerce.h"
#include "ShadyportDrumMenu.h"
#include "ShadyportSettingsPanel.h"
#include "ShadyportCar.h"
#include "ShadyportConnection.h"
#include "ShadyportPlayTime.h"
#include "ShadyportSfx.h"
#include "ShadyportWorldMap.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "ShadyportText.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformApplicationMisc.h"
#include "HAL/PlatformTime.h"
#include "HAL/FileManager.h"
#include "ShadyportIntro.h"
#include "ShadyportBooking.h"
#include "Layout/Clipping.h"
#include "Misc/Paths.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Layout/SBox.h"

namespace GalleryUI
{
    // Nine rows fit above the Back button. Longer garages use two columns.
    FBox2f GarageTile(int32 Row)
    {
        constexpr int32 Rows=9;
        const bool Pair=AShadyportCar::GarageCount>Rows;
        const FVector2f At(ShadyportMenu::Left+(Row/Rows)*192,192+(Row%Rows)*32);
        return FBox2f(At,At+FVector2f(Pair ? 186 : 378,29));
    }
    // The colours stand beside the Back button.
    FBox2f CoatTile(int32 Index)
    {
        const FVector2f At(ShadyportMenu::Left+168+Index*43,486);
        return FBox2f(At,At+FVector2f(34,34));
    }
    float Scale(const FGeometry& G)
    {
        const auto Size=G.GetLocalSize();
        return FMath::Max(.01f,float(FMath::Min(Size.X/1280.,Size.Y/720.)));
    }
    // Where each word of the bar starts and how wide it is. The widths change with the language.
    struct FBar
    {
        float X[ShadyportMenu::Count],W[ShadyportMenu::Count];
        FBar()
        {
            using namespace ShadyportMenu;
            float All=BarGap*(Count-1);
            for (int32 I=0;I<Count;++I) All+=W[I]=ShadyportDrumMenu::FPen::Width(Names[I],I==0 ? FirstPx : RowPx,
                I==0 ? ShadyportType::EFace::Title : ShadyportType::EFace::Label);
            float At=640-All*.5f;
            for (int32 I=0;I<Count;++I) { X[I]=At; At+=W[I]+BarGap; }
        }
    };
    int32 Hit(const FGeometry& G,const FPointerEvent& E,EGalleryView View)
    {
        const float S=Scale(G);
        const FVector2D Pos=(G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/S+FVector2D(640,360);
        if (View!=EGalleryView::Menu || FMath::Abs(Pos.Y-ShadyportMenu::BarMiddle)>ShadyportMenu::BarReach) return INDEX_NONE;
        const FBar Bar;
        for (int32 I=0;I<ShadyportMenu::Count;++I)
            if (Pos.X>=Bar.X[I]-ShadyportMenu::BarGap*.5f && Pos.X<Bar.X[I]+Bar.W[I]+ShadyportMenu::BarGap*.5f) return I;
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
    const auto Gold=ShadyportDrumMenu::Gold;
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
    const ShadyportDrumMenu::FPen Pen(G,Out,Layer,S,nullptr);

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
        const float Veil=1.f-Smooth(.04f,.12f,Player.Intro->Elapsed());
        if (Veil>.005f) FSlateDrawElement::MakeBox(Out,++Layer,WholeView,FCoreStyle::Get().GetBrush("WhiteBrush"),
            ESlateDrawEffect::None,FLinearColor(0,0,0,Veil));
        Out.PopClip();
        return Layer;
    }
    const float SceneA=bShowBoot ? Smooth(.02f,.62f,RevealT) : 1.f;

    // 1. The basement is rendered behind this panel. Until it is ready the picture stays black.
    const bool bScene=!Player.bBase;
    if (bScene)
    {
        const bool bReady=Player.Basement && Player.Basement->Shown();
        // On its way to the corner the name brings its own black sheet. After a skip the picture cuts through black here.
        const bool bCut=bShowBoot && Player.Intro->Cut();
        const float Black=bReady ? (bCut ? 1.f-Smooth(.14f,.42f,RevealT) : 0.f) :
            !bShowBoot || RevealT>=Player.Intro->SceneAt() ? 1.f : bCut ? Smooth(0.f,.14f,RevealT) : 0.f;
        if (Black>.005f) FSlateDrawElement::MakeBox(Out,++Layer,WholeView,FCoreStyle::Get().GetBrush("WhiteBrush"),
            ESlateDrawEffect::None,FLinearColor(0,0,0,Black));
    }
    // The bay stays behind My Base.
    else if (Player.MenuArt)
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

    if (const UShadyportGuild* GuildAlert=Player.GetGameInstance()->GetSubsystem<UShadyportGuild>();
        GuildAlert && !Player.GuildPage.bOpen && !GuildAlert->Notice.IsEmpty() && GuildAlert->AlertUntil>FPlatformTime::Seconds())
    {
        const auto AlertFill=Color(12,23,38,.96f);
        const float W=ShadyportDrumMenu::FPen::Width(GuildAlert->Notice,13/.75f)+44;
        Round(ShadyportMenu::Right-W,162,W,44,8,AlertFill,Gold.CopyWithNewOpacity(.55f),1.f);
        Text(ShadyportMenu::Right-W+22,172,13,*GuildAlert->Notice,White,FName("Bold"));
    }

    // The bar and the title come last, when the name has reached its corner.
    const float BarAt=bShowBoot && Player.Intro->Cut() ? .18f : .6f;
    const float MenuMaster=bShowBoot ? EaseOut(BarAt,BarAt+.3f,RevealT) : 1.f;

    // The menu only darkens the strip under its bar: nothing covers the room.
    const bool bPage=Player.bBase;
    if (const float Bar=MenuMaster*Player.BarRows();!bPage && Bar>.005f)
        FSlateDrawElement::MakeGradient(Out,++Layer,WholeView,{
            {FVector2f::ZeroVector,Color(4,7,13,.85f*Bar)},
            {FVector2f(0,Origin.Y+65*S),Color(4,7,13,0)},
            {FVector2f(0,ViewSize.Y),Color(4,7,13,0)}
        },Orient_Horizontal);
    if (bPage)
    {
        const auto Shade=[&](float Alpha) { return Color(6,10,18,Alpha); };
        if (bScene) FSlateDrawElement::MakeBox(Out,++Layer,WholeView,FCoreStyle::Get().GetBrush("WhiteBrush"),
            ESlateDrawEffect::None,Shade(.5f));
        FSlateDrawElement::MakeGradient(Out,++Layer,WholeView,{
            {FVector2f::ZeroVector,Shade(.88f)},
            {FVector2f(Origin.X+307*S,0),Shade(.6f)},
            {FVector2f(Origin.X+900*S,0),Shade(0)},
            {FVector2f(ViewSize.X,0),Shade(0)}
        },Orient_Vertical);
        FSlateDrawElement::MakeGradient(Out,++Layer,WholeView,{
            {FVector2f::ZeroVector,Shade(0)},
            {FVector2f(0,ViewSize.Y*.74f),Shade(0)},
            {FVector2f(0,ViewSize.Y),Shade(.7f)}
        },Orient_Horizontal);
    }

    const float X=ShadyportMenu::Left;
    if (bPage) Player.Stage.Page=1;
    if (Player.bBase)
    {
        const auto Dark=Color(12,23,38,.92f);
        if (Player.bGarageMenu)
        {
            Pen.Heading(TEXT("Garage"),T*.12f,1,108);
            Text(X,161,13,TEXT("CHANGE VEHICLE"),Lime,FName("Bold"));
            for (int32 GarageRow=0;GarageRow<AShadyportCar::GarageCount;++GarageRow)
            {
                const int32 Variant=AShadyportCar::GarageCars[GarageRow];
                const FBox2f Tile=GalleryUI::GarageTile(GarageRow);
                const float Left=Tile.Min.X,Y=Tile.Min.Y,Wide=Tile.Max.X-Left;
                const bool Focus=Player.GarageFocus==Variant,Active=Player.GarageCarIndex==Variant;
                Round(Left,Y,Wide,29,8,Focus ? Gold : Dark,Active ? Lime : Dark,Active ? 2 : 0);
                Text(Left+20,Y+1,16,AShadyportCar::FleetName(Variant),Focus ? Cobalt : White,FName("Bold"));
                // A dot fits beside the longest name, the word does not.
                if (Active) Round(Left+Wide-15,Y+11.5f,6,6,3,Focus ? Cobalt : Lime);
            }
            Round(X,483,146,40,6,Dark);
            Text(X+18,491,14,TEXT("Back"),White,FName("Bold"));
            const int32 Coat=Player.GetGameInstance()->GetSubsystem<UShadyportConnection>()->LastGarageCoat;
            for (int32 I=0;I<AShadyportCar::Coats().Num();++I)
            {
                const auto At=GalleryUI::CoatTile(I).Min;
                const FColor Swatch=AShadyportCar::Coats()[I].Swatch;
                Round(At.X,At.Y,34,34,17,Color(Swatch.R,Swatch.G,Swatch.B),I==Coat ? Lime : Color(255,255,255,.3f),I==Coat ? 3.f : 1.f);
            }
            Text(X,530,12,AShadyportCar::Coats()[Coat].Name,White,FName("Bold"));
            Text(X,552,12,TEXT("Your selection comes with you to the city."),Fog);
            if (!Player.Status.IsEmpty()) Text(X,582,12,*Player.Status,White);
            Out.PopClip();
            return Layer;
        }
        Pen.Heading(TEXT("My Base"),T*.12f,1,108);
        Text(X,172,13,TEXT("CHOOSE A ROLE"),Fog,FName("Bold"));
        const TCHAR* Descriptions[]={
            TEXT("Search the city for crates and sell at the dock."),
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
        Text(838,380,16,TEXT("TESTZONE"),Lime,FName("Bold"));
        Text(838,414,12,TEXT("TestZone · Free practice"),White);
        const bool GarageFocus=Player.BaseRow==8;
        Round(810,462,394,65,12,GarageFocus ? Gold : Dark,Lime,1);
        Text(838,470,11,TEXT("GARAGE"),GarageFocus ? Cobalt : Lime,FName("Bold"));
        Text(838,490,18,AShadyportCar::FleetName(Player.GarageCarIndex),GarageFocus ? Cobalt : White,FName("Bold"));
        Text(1054,495,12,TEXT("Change vehicle"),GarageFocus ? Cobalt : Fog);
        Round(810,541,394,107,12,Dark);
        Text(838,550,12,TEXT("TIDE HOUSE    /    WEST"),Lime,FName("Bold"));
        Text(838,573,18,*FString::Printf(TEXT("%s   ·   %d/%d slots"),ShadyportTrade::ItemName(Player.Home.Pack),
            Player.Home.Used(),Player.Home.Capacity()),White,FName("Bold"));
        Text(838,606,13,Player.Home.Vest ? ShadyportTrade::ItemName(Player.Home.Vest) : TEXT("No vest"),Fog);

        Text(X,664,12,Player.Status.IsEmpty() ? TEXT("Your vault stays with you when you change servers.") : *Player.Status,White);
        Out.PopClip();
        return Layer;
    }

    // 2. The bar. Balances only show inside the Store.
    auto& Stage=Player.Stage;
    const float Dt=Stage.Clock.Tick();
    if (Stage.Page!=0) { Stage.Page=0; Stage.Entered=0; }
    // The first entry follows the name.
    Stage.Entered=bShowBoot ? FMath::Max(0.f,RevealT-BarAt) : Stage.Entered+Dt;
    // PLAY: the bar leaves by the top while the camera goes to the map.
    const float Stay=1.f-ShadyportDrumMenu::Part((1.f-Player.BarRows())*.31f,0,.2f);
    if (const float A=ShadyportDrumMenu::Out(Stage.Entered,0,.35f)*Stay;A>.005f)
    {
        const int32 Row=FMath::Clamp(Player.MenuRow,0,ShadyportMenu::Count-1);
        const float Middle=ShadyportMenu::BarMiddle-42.f*FMath::Square(1.f-A);
        const GalleryUI::FBar Bar;
        for (int32 I=0;I<ShadyportMenu::Count;++I)
        {
            const auto Ink=(I==Row ? Gold : I==0 ? White : Color(201,204,209)).CopyWithNewOpacity(A);
            if (I==0) Pen.Title(Bar.X[I],Middle,ShadyportMenu::FirstPx,ShadyportMenu::Names[I],Ink,0,false,true);
            else Pen.Label(Bar.X[I],Middle,ShadyportMenu::RowPx,ShadyportMenu::Names[I],Ink,0,false,true);
            // Somebody is calling: the lamp of the phone, beside its word.
            if (I==ShadyportMenu::Phone && Player.Phone.View.Glow>.005f)
                Pen.Box(Bar.X[I]+Bar.W[I]+5,Middle-9,6,6,Gold.CopyWithNewOpacity(A*Player.Phone.View.Glow),3);
        }
    }

    // 3. The name with the coin as its O. The one of the opening arrives at this same place and size, and this takes over.
    if (Player.NameArt)
    {
        const float W=ShadyportMenu::NameWide, H=W*AShadyportIntro::ArtHeight/AShadyportIntro::ArtWidth;
        const float NameX=ShadyportMenu::NameLeft, NameY=ShadyportMenu::NameMiddle-H*.5f, NameAt=Player.Intro && Player.Intro->Cut() ? .18f : .70f;
        const float NameA=bShowBoot ? Smooth(NameAt,NameAt+.16f,RevealT) : Stay;
        FSlateBrush NameBrush;
        NameBrush.SetResourceObject(Player.NameArt);
        if (NameA>.005f)
            FSlateDrawElement::MakeBox(Out,++Layer,Geo(NameX,NameY,W,H),&NameBrush,ESlateDrawEffect::None,White.CopyWithNewOpacity(NameA));
    }

    // Leaving for another level: the picture goes dark while the choice is heard.
    if (const float Gone=Player.GetWorldTimerManager().GetTimerElapsed(Player.Leaving);Gone>0.f)
        FSlateDrawElement::MakeBox(Out,++Layer,WholeView,FCoreStyle::Get().GetBrush("WhiteBrush"),
            ESlateDrawEffect::None,FLinearColor(0,0,0,Smooth(0.f,.28f,Gone)));

    Out.PopClip();
    return Layer;
}

int32 UShadyportGalleryUI::NativePaint(const FPaintArgs& Args,const FGeometry& G,const FSlateRect& Cull,
    FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool Enabled) const
{
    using namespace GalleryUI;
    const auto* P=GetOwningPlayer<AShadyportGallery>();
    if (!P) return Layer;
    if (P->bFitting) return PaintStreet(*P,G,Out,Layer);
    if (P->Booking) return P->Booking->Paint(G,Out,Layer);
    if (P->View==EGalleryView::Menu)
    {
        Layer=PaintMenu(*P,G,Out,Layer);
        if (!P->bBase && P->WorldMap.Fly>0)
        {
            const auto& Map=P->WorldMap;
            Map.bSpots=P->Basement!=nullptr;
            for (int32 I=0;I<ShadyportWorldMap::PlaceCount && Map.bSpots;++I) Map.bSpots=P->Basement->Where(I,Map.Spot[I]);
            Layer=ShadyportWorldMap::Paint(Map,G,Out,Layer);
        }
        if (const auto& Phone=P->Phone;Phone.View.Fly>0 && !P->bBase)
        {
            Phone.bSpots=P->Basement!=nullptr;
            for (int32 I=0;I<ShadyportPhone::PointCount && Phone.bSpots;++I) Phone.bSpots=P->Basement->Where(ShadyportPhone::EPoint(I),Phone.Spot[I]);
            Layer=ShadyportPhone::Paint(Phone,G,Out,Layer);
        }
        if (const auto& Dossier=P->Dossier;Dossier.View.Fly>0 && !P->bBase)
        {
            Dossier.bSpot=P->Basement && P->Basement->FileEdge(Dossier.Spot);
            Layer=ShadyportPoliceFile::Paint(Dossier,G,Out,Layer);
        }
        if (P->Shelf.View.Fly>0 && !P->bBase) Layer=ShadyportShelf::Paint(P->Shelf,G,Out,Layer);
        if (const auto& Cabinet=P->Cabinet;Cabinet.View.Fly>0 && !P->bBase)
        {
            using namespace ShadyportGuildCabinet;
            Cabinet.bBoxes=P->Basement!=nullptr;
            for (int32 I=0;I<SpotCount && Cabinet.bBoxes;++I) Cabinet.bBoxes=P->Basement->Where(ESpot(I),Cabinet.Box[I]);
            Layer=ShadyportGuildCabinet::Draw(Cabinet,*P->GetGameInstance()->GetSubsystem<UShadyportGuild>(),P->GuildPage,G,Out,Layer);
        }
        if (const auto& Store=P->Store;Store.View.Fly>0 && !P->bBase)
        {
            Store.bSeen=P->Basement && P->Basement->See(Store.Seen);
            Layer=ShadyportStoreCase::Draw(Store,G,Out,Layer);
        }
        if (P->FlatSettings()) Layer=ShadyportSettingsWall::Draw(P->Flat,P->SettingsPanel,P->Prefs,FString(),TEXT("Back"),G,Out,Layer);
        else Layer=ShadyportSettingsWall::Draw(P->SettingsWall,G,Out,Layer);
        return Layer;
    }
    return Layer;
}

FReply UShadyportGalleryUI::NativeOnKeyChar(const FGeometry&,const FCharacterEvent& E)
{
    auto* P=GetOwningPlayer<AShadyportGallery>();
    if (P && P->Booking)
    {
        P->Booking->Type(E.GetCharacter());
        return FReply::Handled();
    }
    if (P && P->GuildPage.bOpen)
    {
        P->GuildType(FString::Chr(E.GetCharacter()));
        return FReply::Handled();
    }
    if (P && P->Store.bOpen)
    {
        ShadyportStoreCase::Type(P->Store,E.GetCharacter());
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
    if (P && P->Booking)
    {
        if (!E.IsRepeat() || E.GetKey()==EKeys::BackSpace) P->Booking->Key(E.GetKey());
        return FReply::Handled();
    }
    if (!P || !P->bShowMouseCursor) return FReply::Unhandled();
    if (P->bSettings && E.IsRepeat() && (P->SettingsPanel.Keys.bCapture ||
        (E.GetKey()!=EKeys::Up && E.GetKey()!=EKeys::Down && E.GetKey()!=EKeys::Left && E.GetKey()!=EKeys::Right)))
        return FReply::Handled();
    // The case also answers to a key that stays down.
    if (P->Store.bOpen && P->View==EGalleryView::Menu && !P->IsMenuLoading())
    {
        ShadyportStoreCase::Key(P->Store,E.GetKey(),E.IsRepeat());
        return FReply::Handled();
    }
    if (P->GuildPage.bOpen)
    {
        if (E.IsControlDown() && E.GetKey()==EKeys::V && !E.IsRepeat())
        {
            FString Pasted;
            FPlatformApplicationMisc::ClipboardPaste(Pasted);
            P->GuildType(Pasted.TrimStartAndEnd());
            return FReply::Handled();
        }
        if (E.GetKey()==EKeys::BackSpace) { P->Action(E.GetKey()); return FReply::Handled(); }
    }
    if (!E.IsRepeat()) P->Action(E.GetKey());
    return FReply::Handled();
}

FReply UShadyportGalleryUI::NativeOnKeyUp(const FGeometry&,const FKeyEvent& E)
{
    auto* P=GetOwningPlayer<AShadyportGallery>();
    if (P && P->Shelf.bOpen) { ShadyportShelf::KeyUp(P->Shelf,E.GetKey()); return FReply::Handled(); }
    if (!P || !P->Store.bOpen) return FReply::Unhandled();
    ShadyportStoreCase::KeyUp(P->Store,E.GetKey());
    return FReply::Handled();
}

void UShadyportGalleryUI::NativeOnFocusLost(const FFocusEvent& E)
{
    Super::NativeOnFocusLost(E);
    if (auto* P=GetOwningPlayer<AShadyportGallery>()) { ShadyportStoreCase::Release(P->Store); ShadyportShelf::Release(P->Shelf); }
}

FReply UShadyportGalleryUI::NativeOnMouseMove(const FGeometry& G,const FPointerEvent& E)
{
    auto* P=GetOwningPlayer<AShadyportGallery>();
    HoverPos=(G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/GalleryUI::Scale(G)+FVector2D(640,360);
    if (P && P->IsMenuLoading()) return FReply::Handled();
    if (P && P->bFitting && bSpinning && E.IsMouseButtonDown(EKeys::LeftMouseButton))
    {
        P->Yaw+=E.GetCursorDelta().X*.34;
    }
    else if (P && P->bFitting) P->StreetHover=P->WardrobeSet ? P->WardrobeSet->PhotoAt(HoverPos) : INDEX_NONE;
    else if (P && P->bSettings && P->View==EGalleryView::Menu)
    {
        if (!E.IsMouseButtonDown(EKeys::LeftMouseButton)) P->SettingsRelease();
        P->SettingsPoint(HoverPos,false);
    }
    else if (P && P->bMap && !P->bBase && P->View==EGalleryView::Menu)
        ShadyportWorldMap::MouseMove(P->WorldMap,HoverPos);
    else if (P && P->Phone.bOpen) ShadyportPhone::MouseMove(P->Phone,HoverPos);
    else if (P && P->Shelf.bOpen)
    {
        if (!E.IsMouseButtonDown(EKeys::LeftMouseButton) && P->Shelf.Drag>=0) ShadyportShelf::MouseUp(P->Shelf);
        ShadyportShelf::MouseMove(P->Shelf,HoverPos);
    }
    else if (P && P->GuildPage.bOpen) P->GuildPoint(HoverPos,FKey());
    else if (P && P->Store.bOpen)
    {
        if (!E.IsMouseButtonDown(EKeys::LeftMouseButton) && P->Store.Down.X>=0) ShadyportStoreCase::MouseUp(P->Store);
        ShadyportStoreCase::MouseMove(P->Store,HoverPos);
    }
    else if (P && !P->bBase && !P->GuildPage.bOpen && P->View==EGalleryView::Menu && !P->Away())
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
    // Reveal the menu without consuming the click that selected a control.
    if (P && E.GetEffectingButton()==EKeys::LeftMouseButton)
        if (auto Banner=P->GetGameInstance()->GetSubsystem<UShadyportConnection>()->HostNotice.Pin())
            Banner->SetVisibility(EVisibility::Collapsed);
    if (P && P->Booking)
    {
        if (E.GetEffectingButton()==EKeys::LeftMouseButton)
            P->Booking->Click((G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/GalleryUI::Scale(G)+FVector2D(640,360));
        return FReply::Handled();
    }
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
    if (P && P->GuildPage.bOpen && P->View==EGalleryView::Menu)
    {
        P->GuildPoint((G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/GalleryUI::Scale(G)+FVector2D(640,360),E.GetEffectingButton());
        return FReply::Handled();
    }
    if (!P || E.GetEffectingButton()!=EKeys::LeftMouseButton) return FReply::Unhandled();
    const FVector2D V=(G.AbsoluteToLocal(E.GetScreenSpacePosition())-G.GetLocalSize()*.5)/GalleryUI::Scale(G)+FVector2D(640,360);
    if (P->bBase)
    {
        if (P->bGarageMenu)
        {
            for (int32 GarageRow=0;GarageRow<AShadyportCar::GarageCount;++GarageRow)
            {
                const int32 Variant=AShadyportCar::GarageCars[GarageRow];
                const FBox2f Tile=GalleryUI::GarageTile(GarageRow);
                if (!ShadyportHaze::In(V,Tile.Min.X,Tile.Min.Y,Tile.Max.X-Tile.Min.X,29)) continue;
                P->GarageFocus=Variant;
                P->BaseAction(EKeys::Enter);
                return FReply::Handled();
            }
            const int32 Coat=P->GetGameInstance()->GetSubsystem<UShadyportConnection>()->LastGarageCoat,Coats=AShadyportCar::Coats().Num();
            for (int32 I=0;I<Coats;++I)
            {
                const FBox2f Tile=GalleryUI::CoatTile(I);
                if (!ShadyportHaze::In(V,Tile.Min.X,Tile.Min.Y,34,34)) continue;
                for (int32 Step=(I-Coat+Coats)%Coats;Step>0;--Step) P->BaseAction(EKeys::Right);
                return FReply::Handled();
            }
            if (ShadyportHaze::In(V,ShadyportMenu::Left,483,146,40)) P->BaseAction(EKeys::Escape);
            return FReply::Handled();
        }
        if (ShadyportHaze::In(V,810,462,394,65))
        {
            P->BaseRow=8;
            P->BaseAction(EKeys::Enter);
            return FReply::Handled();
        }
        if (V.X>=810 && V.X<1204 && V.Y>=366 && V.Y<446)
        {
            P->LeaveGarage();
            P->bMap=false;
            P->MapResult(ShadyportWorldMap::EResult::EnterTestZone);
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
        P->MapResult(ShadyportWorldMap::MouseDown(P->WorldMap,V));
        return FReply::Handled();
    }
    if (P->bFitting)
    {
        bSpinning=!StreetClick(*P,V);
        return FReply::Handled();
    }
    if (P->Phone.bOpen && P->View==EGalleryView::Menu)
    {
        ShadyportPhone::MouseDown(P->Phone,V);
        return FReply::Handled();
    }
    if (P->Dossier.bOpen && P->View==EGalleryView::Menu)
    {
        ShadyportPoliceFile::MouseDown(P->Dossier,V);
        return FReply::Handled();
    }
    if (P->Shelf.bOpen && P->View==EGalleryView::Menu)
    {
        ShadyportShelf::MouseDown(P->Shelf,V);
        // Turning the object continues outside the window.
        return FReply::Handled().CaptureMouse(TakeWidget());
    }
    if (P->Store.bOpen && P->View==EGalleryView::Menu)
    {
        ShadyportStoreCase::MouseDown(P->Store,V);
        // Turning the weapon continues outside the window.
        return FReply::Handled().CaptureMouse(TakeWidget());
    }
    if (P->View==EGalleryView::Menu && P->Away()) return FReply::Handled();
    const int32 I=GalleryUI::Hit(G,E,P->View);
    if (I<0 || P->View!=EGalleryView::Menu) return FReply::Handled();
    P->MenuRow=I;
    P->Action(EKeys::Enter);
    return FReply::Handled();
}

FReply UShadyportGalleryUI::NativeOnMouseButtonUp(const FGeometry& G,const FPointerEvent& E)
{
    auto* P=GetOwningPlayer<AShadyportGallery>();
    if (P && E.GetEffectingButton()==EKeys::LeftMouseButton) { P->SettingsRelease(); ShadyportStoreCase::MouseUp(P->Store); ShadyportShelf::MouseUp(P->Shelf); }
    return FReply::Handled().ReleaseMouseCapture();
}

FReply UShadyportGalleryUI::NativeOnMouseWheel(const FGeometry&,const FPointerEvent& E)
{
    if (auto* P=GetOwningPlayer<AShadyportGallery>(); P && (!(P->bSettings && P->View==EGalleryView::Menu) || P->SettingsPanel.OnKeys()))
    {
        if (P->Store.bOpen && P->View==EGalleryView::Menu) ShadyportStoreCase::Wheel(P->Store,E.GetWheelDelta());
        else if (P->GuildPage.bOpen && P->View==EGalleryView::Menu) P->GuildAction(E.GetWheelDelta()>0 ? EKeys::MouseScrollUp : EKeys::MouseScrollDown);
        else P->Action(E.GetWheelDelta()>0 ? EKeys::MouseScrollUp : EKeys::MouseScrollDown);
    }
    return FReply::Handled();
}
