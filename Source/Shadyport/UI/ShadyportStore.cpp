#include "ShadyportStore.h"
#include "ShadyportStoreWidget.h"
#include "ShadyportAdminMenu.h"
#include "ShadyportBlock.h"
#include "ShadyportConnection.h"
#include "ShadyportGameState.h"
#include "ShadyportTrade.h"
#include "Engine/World.h"
#include "Engine/Texture.h"
#include "Widgets/Layout/SBox.h"

namespace ShadyportStore
{
    using namespace ShadyportDrumMenu;
    using ShadyportHaze::Ivory;
    using ShadyportHaze::Fog;
    using ShadyportHaze::RGB;
    using ShadyportHaze::In;

    namespace
    {
        constexpr float Left=78,GridW=776,Gap=10,Top=158,Deck=644,Foot=34;
        constexpr float CardW=(GridW-Gap*(Columns-1))/Columns,CardH=CardW/1.6f+Foot;
        constexpr float StepX=CardW+Gap,StepY=CardH+Gap;
        constexpr float PanelX=886,PanelW=316,PhotoH=PanelW/1.6f;
        constexpr float TabTop=104,TabH=38,ActionY=546,ActionH=50,SecondY=610,SecondH=32;

        float TabWidth(const FPage& Page) { return Page.bSearch ? 124.f : 150.f; }
        float SearchX(const FPage& Page) { return Left+TabWidth(Page)*Page.Tabs.Num()+14; }

        // The space strip takes the last band of the grid.
        float Floor(const FPage& Page) { return Page.Load.Cells ? 536.f : Deck; }

        float Reach(int32 Count,float Bottom)
        {
            const int32 Rows=(Count+Columns-1)/Columns;
            return FMath::Max(0.f,Rows*StepY-Gap-(Bottom-Top));
        }

        // Keeps the chosen row in view without moving the grid more than needed.
        float Wanted(int32 Row,int32 Count,float Now,float Bottom)
        {
            const float Y=(Row/Columns)*StepY,High=Bottom-Top;
            return FMath::Clamp(FMath::Clamp(Now,Y+CardH-High+6,Y-6),0.f,Reach(Count,Bottom));
        }

        void Picture(const FPen& Pen,UTexture* Image,float X,float Y,float W,float H,float Radius,float Alpha)
        {
            FSlateRoundedBoxBrush Brush(FLinearColor::White,FVector4(Radius,Radius,0,0));
            Brush.SetResourceObject(Image);
            Brush.SetImageSize(FVector2f(W,H));
            FSlateDrawElement::MakeBox(Pen.Out,++Pen.L,Pen.At(X,Y,W,H),&Brush,ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
        }

        void Photograph(const FPen& Pen,const FCard& Card,bool bLarge,float X,float Y,float W,float H,float Alpha)
        {
            Pen.Box(X,Y,W,H,RGB(0x142338,Alpha),FMath::Min(6.f,H*.1f));
            UTexture* Image=nullptr;
            const auto State=bLarge ? ShadyportStudio::Portrait(Card.Photo,Image) : ShadyportStudio::Photo(Card.Photo,Image);
            if (Image && (Card.Photo.Kind==ShadyportStudio::FSubject::Cash ||
                Card.Photo.Kind==ShadyportStudio::FSubject::Ammo || Card.Photo.Kind==ShadyportStudio::FSubject::Pouch ||
                Card.Photo.Kind==ShadyportStudio::FSubject::Card))
            {
                const float Ratio=Image->GetSurfaceWidth()/FMath::Max(1.f,float(Image->GetSurfaceHeight()));
                const float Width=FMath::Min(W,H*Ratio)*.92f;
                const float Height=Width/FMath::Max(.01f,Ratio);
                Picture(Pen,Image,X+(W-Width)*.5f,Y+(H-Height)*.5f,Width,Height,0,Alpha);
            }
            else if (Image) Picture(Pen,Image,X,Y,W,H,6,Alpha);
            else if (State==ShadyportStudio::EState::Waiting)
                Pen.Wheel({X+W*.5f,Y+H*.5f},bLarge ? 30 : 17,float(Motion().Clock.Time*3),0,.5f*Alpha,0,false);
            else
            {
                // Honest gap: the item exists and its model could not be photographed.
                Pen.Line({{X+W*.5f-13,Y+H*.5f-21},{X+W*.5f+13,Y+H*.5f+5}},Fog.CopyWithNewOpacity(.55f*Alpha),2);
                Pen.Line({{X+W*.5f+13,Y+H*.5f-21},{X+W*.5f-13,Y+H*.5f+5}},Fog.CopyWithNewOpacity(.55f*Alpha),2);
                Pen.Label(X+W*.5f,Y+H*.5f+24,bLarge ? 15 : 13,TEXT("No photo"),Fog.CopyWithNewOpacity(Alpha),W-12,true);
            }
        }

        TArray<FString> Wrap(const FString& Source,float Px,float Limit)
        {
            TArray<FString> Words,Lines;
            ShadyportText::Show(Source).ParseIntoArray(Words,TEXT(" "));
            for (const auto& Word:Words)
            {
                if (!Lines.IsEmpty() && FPen::Width(Lines.Last()+TEXT(" ")+Word,Px,ShadyportType::EFace::Text)<=Limit) Lines.Last()+=TEXT(" ")+Word;
                else Lines.Add(Word);
            }
            return Lines;
        }

        // Names squeeze a little. Longer ones are cut, so they never leave the card.
        FString Trim(const FString& Source,float Px,float Limit,ShadyportType::EFace Face=ShadyportType::EFace::Label)
        {
            FString Text=ShadyportText::Show(Source);
            if (FPen::Width(Text,Px,Face)<=Limit*1.25f) return Text;
            while (Text.Len()>1 && FPen::Width(Text+TEXT("…"),Px,Face)>Limit) Text.LeftChopInline(1);
            return Text.TrimEnd()+TEXT("…");
        }

        void Edge(const FPen& Pen,float X,float Y,float W,float H,FLinearColor C,float Weight,float Radius)
        {
            const FSlateRoundedBoxBrush Brush(FLinearColor::Transparent,Radius,C,Weight);
            FSlateDrawElement::MakeBox(Pen.Out,++Pen.L,Pen.At(X,Y,W,H),&Brush,ESlateDrawEffect::None,FLinearColor(0,0,0,.004f));
        }
    }

    FMotion& Motion()
    {
        static FMotion One;
        return One;
    }

    FVector2D Pointer(const AShadyportPlayerController& PC)
    {
        float X=0,Y=0;
        int32 W=0,H=0;
        PC.GetViewportSize(W,H);
        const float K=FMath::Min(W/1280.f,H/720.f);
        if (K<=0 || !PC.GetMousePosition(X,Y)) return {-1,-1};
        return {(X-W*.5)/K+640.,(Y-H*.5)/K+360.};
    }

    FVector2D CardCentre(int32 I)
    {
        return {Left+(I%Columns)*StepX+CardW*.5,Top+(I/Columns)*StepY+CardH*.5};
    }

    FHit Under(const FPage& Page,FVector2D Pt)
    {
        if (In(Pt,1132,36,90,44)) return {EZone::Back,0};
        if (Page.Tabs.Num()>1 && Pt.Y>=TabTop && Pt.Y<TabTop+TabH)
        {
            const int32 I=FMath::FloorToInt((Pt.X-Left)/TabWidth(Page));
            if (Page.Tabs.IsValidIndex(I)) return {EZone::Tab,I};
        }
        if (Page.bSearch && In(Pt,SearchX(Page),TabTop,Left+GridW-SearchX(Page),TabH)) return {EZone::Search,0};
        if (Page.Cards.IsValidIndex(Page.Row) && In(Pt,PanelX,ActionY,PanelW,ActionH)) return {EZone::Action,0};
        if (!Page.Second.IsEmpty() && In(Pt,PanelX,SecondY,PanelW,SecondH)) return {EZone::Second,0};
        if (Pt.Y>=Top && Pt.Y<Floor(Page) && Pt.X>=Left && Pt.X<Left+GridW)
        {
            const float Y=Pt.Y-Top+Motion().Scroll.X,X=Pt.X-Left;
            const int32 C=int32(X/StepX),R=int32(Y/StepY),I=R*Columns+C;
            if (X-C*StepX<CardW && Y-R*StepY<CardH && Page.Cards.IsValidIndex(I)) return {EZone::Card,I};
        }
        return {};
    }

    bool Move(const FKey& Key,int32& Row,int32 Count)
    {
        const bool bBack=Key==EKeys::Left || Key==EKeys::Up || Key==EKeys::PageUp || Key==EKeys::MouseScrollUp;
        const bool bNext=Key==EKeys::Right || Key==EKeys::Down || Key==EKeys::PageDown || Key==EKeys::MouseScrollDown;
        if (!bBack && !bNext && Key!=EKeys::Home && Key!=EKeys::End) return false;
        if (Count<=0) { Row=0; return true; }
        if (Key==EKeys::Home) Row=0;
        else if (Key==EKeys::End) Row=Count-1;
        else if (Key==EKeys::Left || Key==EKeys::Right) Row=(Row+Count+(bNext ? 1 : -1))%Count;
        else
        {
            const int32 Step=Columns*(Key==EKeys::PageUp || Key==EKeys::PageDown ? 3 : 1);
            if (bNext) Row=Row/Columns<(Count-1)/Columns ? FMath::Min(Count-1,Row+Step) : Row;
            else Row=Row>=Step ? Row-Step : Row%Columns;
        }
        return true;
    }

    void Fire() { Motion().Shot.Fire(PanelX,ActionY,PanelW,ActionH); }

    void Paint(const FPage& Page,FVector2D Pt,const FPen& Pen)
    {
        FMotion& M=Motion();
        const float Dt=M.Clock.Tick();
        const int32 Count=Page.Cards.Num();
        const float Bottom=Floor(Page);
        const float TabGoal=Left+TabWidth(Page)*Page.Tab;
        const FVector2f Goal(Left+(Page.Row%Columns)*StepX,(Page.Row/Columns)*StepY);
        if (M.Clock.bFresh || M.Title!=Page.Title)
        {
            M.Title=Page.Title;
            M.Entered=0;
            M.Tab=Page.Tab;
            M.Row=Page.Row;
            M.TabX.Set(TabGoal);
            M.Spin.Set(-1.2f);
            M.Scroll.Set(Wanted(Page.Row,Count,0,Bottom));
            M.FocusX.Set(Goal.X);
            M.FocusY.Set(Goal.Y);
        }
        if (M.Tab!=Page.Tab)
        {
            M.Tab=Page.Tab;
            M.Row=Page.Row;
            M.Moved=0;
            M.Scroll.Set(Wanted(Page.Row,Count,0,Bottom));
            M.FocusX.Set(Goal.X);
            M.FocusY.Set(Goal.Y);
        }
        if (M.Row!=Page.Row) { M.Row=Page.Row; M.Moved=0; }
        M.Entered+=Dt;
        M.Moved+=Dt;
        M.Shot.T+=Dt;
        M.TabX.To(TabGoal,Dt);
        M.Spin.To(-(Page.Tab*3+Page.Row)*Notch,Dt,360,24);
        M.Scroll.To(Wanted(Page.Row,Count,M.Scroll.X,Bottom),Dt,420,40);
        M.FocusX.To(Goal.X,Dt,900,56);
        M.FocusY.To(Goal.Y,Dt,900,56);
        const float In1=Out(M.Entered,0,.28f),In2=Out(M.Entered,.06f,.36f);
        const FHit Over=Under(Page,Pt);

        // The wall behind the cylinder. It covers the whole screen, whatever its shape.
        const FVector2f Size=FVector2f(Pen.G.GetLocalSize())/Pen.S;
        const float X0=640-Size.X*.5f,Y0=360-Size.Y*.5f;
        Pen.Shade(X0,Y0,Size.X,Size.Y,RGB(0x0E1C30,.97f*In1),RGB(0x060D18,.985f*In1));
        Pen.Shade(X0,Y0,Size.X*.6f,Size.Y,RGB(0x1B3556,.34f*In1),RGB(0x1B3556,0),true);

        Pen.Heading(*Page.Title,M.Spin.X,In1);
        const bool bBack=Over.Is(EZone::Back);
        Pen.Chevron(1148,58,-1,Gold.CopyWithNewOpacity(In1));
        Pen.Label(1161,58,19,TEXT("BACK"),(bBack ? Gold : Ivory).CopyWithNewOpacity(In1),60,false,true);
        if (!Page.Corner.IsEmpty())
            Pen.Label(1118-FPen::Width(Page.Corner,17),58,17,Page.Corner,Fog.CopyWithNewOpacity(In1),0,false,true);

        // Sections ride on the round, as in Settings.
        if (Page.Tabs.Num()>1)
        {
            const float W=TabWidth(Page);
            Pen.Round(M.TabX.X-6,TabTop+2,W-4,TabH-6,In1);
            for (int32 I=0;I<Page.Tabs.Num();++I)
            {
                const bool bOn=I==Page.Tab,bOver=Over.Is(EZone::Tab,I);
                Pen.Label(Left+W*I-4+(W-38)*.5f,TabTop+TabH*.5f-1,17,ShadyportType::Upper(ShadyportText::Show(Page.Tabs[I])),
                    (bOn ? Ink : bOver ? Gold : Ivory).CopyWithNewOpacity(In1),W-50,true,!bOn);
            }
        }
        if (Page.bSearch)
        {
            const float X=SearchX(Page),W=Left+GridW-X;
            const bool bLit=Page.bTyping || Over.Is(EZone::Search);
            Pen.Box(X,TabTop,W,TabH,Deep.CopyWithNewOpacity(.72f*In1),6);
            Edge(Pen,X,TabTop,W,TabH,(bLit ? Gold : Steel).CopyWithNewOpacity(In1),bLit ? 2 : 1,6);
            const float CX=X+20,CY=TabTop+TabH*.5f-1;
            TArray<FVector2f> Lens;
            for (int32 I=0;I<=18;++I) Lens.Add({CX+5.5f*FMath::Cos(UE_TWO_PI*I/18),CY+5.5f*FMath::Sin(UE_TWO_PI*I/18)});
            Pen.Line(MoveTemp(Lens),Fog,1.6f);
            Pen.Line({{CX+4,CY+4},{CX+9,CY+9}},Fog,2);
            if (Page.Query.IsEmpty() && !Page.bTyping) Pen.Label(X+38,TabTop+TabH*.5f,16,TEXT("Search"),Fog.CopyWithNewOpacity(In1),W-50);
            else
            {
                Pen.Label(X+38,TabTop+TabH*.5f,16,Page.Query,Ivory,W-54);
                if (Page.bTyping && FMath::Fmod(M.Clock.Time,1.)<.55)
                    Pen.Box(X+40+FMath::Min(W-54,Page.Query.IsEmpty() ? 0.f : FPen::Width(Page.Query,16)),TabTop+10,2,TabH-20,Gold);
            }
        }

        // Grid. Only the cards in view ask for their photograph.
        if (!Count) Pen.Note(Left+4,Top+40,18,Page.Empty,Fog,GridW);
        Pen.Out.PushClip(FSlateClippingZone(Pen.G.MakeChild(FVector2f(GridW+16,Bottom-Top+12),
            FSlateLayoutTransform(Pen.S,Pen.Origin+FVector2f(Left-8,Top-6)*Pen.S))));
        for (int32 I=0;I<Count;++I)
        {
            const auto& Card=Page.Cards[I];
            const float Wait=.02f*FMath::Min(12,I),Show=Out(M.Entered,.05f+Wait,.3f+Wait);
            const float X=Left+(I%Columns)*StepX,Y=Top+(I/Columns)*StepY-M.Scroll.X+14*(1-Show);
            if (Y+CardH<Top-8 || Y>Bottom+8) continue;
            const bool bOn=I==Page.Row,bOver=Over.Is(EZone::Card,I);
            Pen.Box(X,Y,CardW,CardH,(bOn ? RGB(0x24364F) : bOver ? RGB(0x1E3048) : RGB(0x122033)).CopyWithNewOpacity(.96f*Show),6);
            if (Card.bEmpty)
            {
                Pen.Label(X+CardW*.5f,Y+(CardH-Foot)*.5f,16,Card.Name,Fog.CopyWithNewOpacity(.7f*Show),CardW-20,true);
            }
            else
            {
                Photograph(Pen,Card,false,X,Y,CardW,CardH-Foot,Show);
                const float PriceW=Card.Price.IsEmpty() ? 0.f : FPen::Width(Card.Price,15)+8;
                Pen.Label(X+12,Y+CardH-Foot*.5f,17,Trim(Card.Name,17,CardW-22-PriceW),(bOn ? Gold : Ivory).CopyWithNewOpacity(Show),CardW-22-PriceW);
                if (PriceW>0) Pen.Label(X+CardW-4-PriceW,Y+CardH-Foot*.5f,15,Card.Price,Fog.CopyWithNewOpacity(Show),0);
            }
            if (!Card.Mark.IsEmpty())
            {
                const FString Mark=ShadyportType::Upper(ShadyportText::Show(Card.Mark));
                const float W=FPen::Width(Mark,12)+16;
                Pen.Box(X+8,Y+8,W,20,Gold.CopyWithNewOpacity(Show),4);
                Pen.Label(X+8+W*.5f,Y+18,12,Mark,Ink,0,true);
            }
            if (!Card.Corner.IsEmpty())
            {
                const float W=FMath::Max(22.f,FPen::Width(Card.Corner,13)+12);
                Pen.Box(X+CardW-8-W,Y+8,W,21,Deep.CopyWithNewOpacity(.85f*Show),4);
                Pen.Label(X+CardW-8-W*.5f,Y+18.5f,13,Card.Corner,Ivory,0,true);
            }
            if (bOver && !bOn) Edge(Pen,X,Y,CardW,CardH,Ivory.CopyWithNewOpacity(.5f),1.5f,6);
        }
        if (Count)
        {
            const float Pop=3*(1-Part(M.Moved,0,.16f));
            Edge(Pen,M.FocusX.X-Pop,Top+M.FocusY.X-M.Scroll.X-Pop,CardW+2*Pop,CardH+2*Pop,Gold.CopyWithNewOpacity(In2),3,7);
        }
        Pen.Out.PopClip();
        if (const float Far=Reach(Count,Bottom); Far>0)
        {
            const float High=Bottom-Top,Part=High*High/(High+Far);
            Pen.Box(Left+GridW+10,Top,3,High,Ivory.CopyWithNewOpacity(.12f*In2),1.5f);
            Pen.Box(Left+GridW+10,Top+(High-Part)*FMath::Clamp(M.Scroll.X/Far,0.f,1.f),3,Part,Gold.CopyWithNewOpacity(In2),1.5f);
        }

        // Detail of the card under the pointer, or of the chosen one.
        const int32 Seen=Over.Zone==EZone::Card ? Over.Index : Page.Row;
        if (Page.Cards.IsValidIndex(Seen))
        {
            const auto& Card=Page.Cards[Seen];
            const float X=PanelX+24*(1-In2);
            Pen.Box(X,Top,PanelW,Deck-Top,RGB(0x0F1C2E,.9f*In2),8);
            if (Card.bEmpty && Page.Title==TEXT("Economy") && !Page.Corner.IsEmpty())
                Pen.Label(X+PanelW*.5f,Top+PhotoH*.5f,24,Page.Corner,Gold.CopyWithNewOpacity(In2),PanelW-24,true);
            else Photograph(Pen,Card,true,X,Top,PanelW,PhotoH,In2);
            Pen.Box(X,Top+PhotoH,PanelW,3,Gold.CopyWithNewOpacity(In2));
            Pen.Title(X+18,Top+PhotoH+36,30,Trim(ShadyportType::Upper(ShadyportText::Show(Card.Name)),30,PanelW-36,ShadyportType::EFace::Title),Ivory.CopyWithNewOpacity(In2),PanelW-36,false,true);
            const bool bTint=Card.Tint.A>0;
            if (bTint) Pen.Box(X+18,Top+PhotoH+62,11,11,Card.Tint.CopyWithNewOpacity(In2),3);
            Pen.Note(X+(bTint ? 36 : 18),Top+PhotoH+68,16,Card.Detail,Fog.CopyWithNewOpacity(In2),PanelW-(bTint ? 54 : 36));
            if (!Card.Price.IsEmpty()) Pen.Label(X+18,Top+PhotoH+103,28,Card.Price,Gold.CopyWithNewOpacity(In2),PanelW-36);
            const auto Body=Wrap(Card.Body,15,PanelW-40);
            for (int32 I=0;I<Body.Num();++I)
                Pen.Note(X+18,Top+PhotoH+130+I*19,15,Body[I],Ivory.CopyWithNewOpacity(In2),PanelW-36);
            const auto Lines=Wrap(Page.Status.IsEmpty() ? Page.Note : Page.Status,15,PanelW-40);
            for (int32 I=0;I<Lines.Num();++I)
                Pen.Note(X+18,ActionY-(Body.IsEmpty() ? 38 : 17)+(I-Lines.Num()+1)*20,15,Lines[I],(Page.Status.IsEmpty() ? Fog : Ivory).CopyWithNewOpacity(In2),PanelW-36);

            const FString Verb=Page.Action ? Page.Action(Seen) : FString();
            if (!Verb.IsEmpty())
            {
                // While a round is in flight the next one slides in.
                const float Load=Out(M.Shot.T,.16f,.42f),Push=Over.Is(EZone::Action) ? 5.f : 0.f;
                Pen.Round(X+14-40*(1-Load)+Push,ActionY,PanelW-28,ActionH,In2*Load);
                Pen.Label(X+(PanelW-34)*.5f+Push,ActionY+ActionH*.5f,22,ShadyportType::Upper(ShadyportText::Show(Verb)),Ink.CopyWithNewOpacity(In2*Load),PanelW-110,true);
            }
        }
        if (Page.Load.Cells)
        {
            const auto& Load=Page.Load;
            const float Y=Bottom+14;
            Pen.Box(Left,Y,GridW,Deck-Y,RGB(0x0F1C2E,.9f*In2),8);
            Pen.Label(Left+18,Y+25,19,Load.Name,Ivory.CopyWithNewOpacity(In2),210);
            Pen.Label(Left+18,Y+47,15,FString::Printf(TEXT("%d of %d slots"),Load.Used,Load.Cells),Fog.CopyWithNewOpacity(In2),210);
            const float Cell=FMath::Min(34.f,(310.f-6*(Load.Cells-1))/Load.Cells);
            for (int32 I=0;I<Load.Cells;++I)
                Pen.Box(Left+236+I*(Cell+6),Y+20,Cell,28,
                    I<Load.Own ? Ivory.CopyWithNewOpacity(In2) : I<Load.Used ? Gold.CopyWithNewOpacity(In2) : Deep.CopyWithNewOpacity(.85f*In2),4);
            Pen.Label(Left+566,Y+25,17,Load.Value,Gold.CopyWithNewOpacity(In2),196);
            Pen.Note(Left+566,Y+47,15,Load.Goods,Fog.CopyWithNewOpacity(In2),196);
            Pen.Note(Left+18,Y+75,15,Load.Note,Fog.CopyWithNewOpacity(In2),GridW-36);
        }
        if (!Page.Second.IsEmpty())
        {
            const bool bLit=Page.bSecondLive && Over.Is(EZone::Second);
            Edge(Pen,PanelX+14,SecondY-4,PanelW-28,SecondH-2,(bLit ? Gold : Steel).CopyWithNewOpacity(In2),1.5f,5);
            Pen.Label(PanelX+PanelW*.5f,SecondY+SecondH*.5f-5,15,Page.Second,
                (bLit ? Gold : Page.bSecondLive ? Ivory : Fog.CopyWithNewOpacity(.6f)).CopyWithNewOpacity(In2*(Page.bSecondLive ? 1.f : .6f)),PanelW-48,true);
        }
        TArray<ShadyportDrumMenu::FHint> Keys;
        for (const auto& H:Page.Hints) Keys.Add({*H.Key,*H.Action});
        Pen.Hints(Left,684,Keys,false,In2);
        M.Shot.Paint(Pen);
    }

    namespace
    {
        bool Open(const AShadyportPlayerController& PC,FPage& Page)
        {
            const auto* GS=PC.GetWorld() ? PC.GetWorld()->GetGameState<AShadyportGameState>() : nullptr;
            if (PC.SettingsOpen()) return false;
            if (GS && GS->Block && GS->Block->Shop.Open() && GS->Block->Shop.View!=FShadyportBlockShop::EView::Showroom) { GS->Block->Shop.Page(PC,Page); return true; }
            if (PC.Trading()) { ShadyportTrade::Page(PC,Page); return true; }
            if (PC.Admin && PC.Admin->bOpen) { PC.Admin->Page(Page); return true; }
            return false;
        }
    }

    void Show(AShadyportPlayerController& PC)
    {
        if (!PC.StoreView) PC.StoreView=CreateWidget<UShadyportStoreWidget>(&PC,UShadyportStoreWidget::StaticClass());
        if (!PC.StoreView || PC.StoreView->IsInViewport()) return;
        Warm();
        PC.StoreView->SetVisibility(ESlateVisibility::HitTestInvisible);
        PC.StoreView->AddToViewport(40);
    }
}

TSharedRef<SWidget> UShadyportStoreWidget::RebuildWidget() { return SNew(SBox); }

void UShadyportStoreWidget::NativeTick(const FGeometry& Geometry,float DeltaTime)
{
    Super::NativeTick(Geometry,DeltaTime);
    const auto* PC=GetOwningPlayer<AShadyportPlayerController>();
    ShadyportStore::FPage Page;
    if (!PC || !ShadyportStore::Open(*PC,Page)) RemoveFromParent();
}

int32 UShadyportStoreWidget::NativePaint(const FPaintArgs& Args,const FGeometry& Geometry,const FSlateRect& Cull,
    FSlateWindowElementList& Out,int32 Layer,const FWidgetStyle& Style,bool bEnabled) const
{
    Layer=Super::NativePaint(Args,Geometry,Cull,Out,Layer,Style,bEnabled);
    const auto* PC=GetOwningPlayer<AShadyportPlayerController>();
    ShadyportStore::FPage Page;
    if (!PC || !ShadyportStore::Open(*PC,Page)) return Layer;
    const FVector2f Size(Geometry.GetLocalSize());
    const float Scale=FMath::Min(Size.X/1280.f,Size.Y/720.f);
    if (Scale<=0) return Layer;
    Out.PushClip(FSlateClippingZone(Geometry));
    const ShadyportDrumMenu::FPen Pen(Geometry,Out,Layer,Scale,nullptr);
    ShadyportStore::Paint(Page,ShadyportStore::Pointer(*PC),Pen);
    Out.PopClip();
    return Layer;
}
