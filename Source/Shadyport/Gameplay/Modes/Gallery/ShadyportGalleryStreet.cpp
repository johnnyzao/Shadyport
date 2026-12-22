#include "ShadyportGallery.h"
#include "ShadyportFitting.h"
#include "ShadyportHaze.h"
#include "ShadyportStreet.h"
#include "ShadyportRavenPaint.h"
#include "ShadyportRavenScars.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Texture2D.h"

// Page of the Wardrobe: the street characters and everything that can be changed on them.
namespace StreetPage
{
    using namespace ShadyportStreet;
    enum ESection : int32 { Characters, Physique, Faces, Haircut, BeardCut, Paint, Scars, Tattoos, Clothing, Sections };
    const TCHAR* const Names[Sections]={TEXT("Characters"),TEXT("Body"),TEXT("Face"),TEXT("Hair"),TEXT("Beard"),TEXT("Makeup"),TEXT("Marks"),TEXT("Tattoos"),TEXT("Clothing")};
    // The field shown as cards in each section.
    constexpr int32 Main[Sections]={INDEX_NONE,Body,Face,Cut,Beard,Makeup,Mark,INDEX_NONE,INDEX_NONE};
    constexpr float Rail=24, RailW=112, Top=167, Grid=152, StepX=100, StepY=80, W=94, H=74;
    constexpr int32 SheetRows=9;

    bool IsRaven(const FLook& Look) { return Look[Sex]==1; }
    const TArray<int32>& HairChoices()
    {
        static const TArray<int32> Choices=[]{
            TArray<int32> Result={INDEX_NONE};
            for (int32 I=0;I<int32(UE_ARRAY_COUNT(RavenCuts));++I)
                if (RavenCutAvailable(I)) Result.Add(I);
            return Result;
        }();
        return Choices;
    }
    int32 CurrentHair(const FLook& Look)
    {
        return Look[HideHair] ? INDEX_NONE : HairChoices().Contains(Look[Cut]) ? Look[Cut] : 0;
    }
    FLook SelectHair(FLook Look,int32 Index)
    {
        Look[HideHair]=Index==INDEX_NONE;
        if (Index!=INDEX_NONE) Look[Cut]=Index;
        return Look;
    }

    const TArray<int32>& RavenPages()
    {
        static const TArray<int32> Pages=[]{
            TArray<int32> Result={Characters};
            Result.Append({Faces,Haircut});
            if (RavenLayersAvailable()) Result.Append({Tattoos,Scars,Paint});
            if (StreetFitting::RavenInstalled()) Result.Add(Clothing);
            return Result;
        }();
        return Pages;
    }
    const TArray<int32>& PagesFor(bool Raven)
    {
        static const TArray<int32> Seven={Characters,Faces,Haircut,BeardCut};
        static const TArray<int32> Empty={Characters};
        return Raven ? RavenPages() : Fit07FEnabled() ? Seven : Empty;
    }
    int32 SevenCount(int32 Field) { return Field==Face ? 8 : Field==Cut ? 6 : 7; }
    const TCHAR* SevenName(int32 Field,int32 I)
    {
        static const TCHAR* FaceNames[]={ShadyportStreet::HushName,TEXT("Breakwater"),TEXT("Needle"),TEXT("Cove"),TEXT("Keel"),TEXT("Granite"),TEXT("Delta"),TEXT("Harbour")};
        static const TCHAR* HairNames[]={TEXT("None"),TEXT("Breakwater"),TEXT("Keel"),TEXT("Tide"),TEXT("Divide"),TEXT("High Sweep")};
        static const TCHAR* BeardNames[]={TEXT("None"),TEXT("Anchor"),TEXT("Chevron"),TEXT("Circle"),TEXT("English"),TEXT("Horseshoe"),TEXT("Timber")};
        return Field==Face ? FaceNames[I] : Field==Cut ? HairNames[I] : BeardNames[I];
    }
    int32 RavenCount() { return RavenPages().Num(); }
    int32 RavenField(int32 Page)
    {
        switch (Page)
        {
            case Haircut: return HideHair;
            case Tattoos: return HideHeart;
            case Scars: return HideScar;
            case Paint: return HideMakeup;
            default: return INDEX_NONE;
        }
    }
    int32 RavenIndex(int32 Page)
    {
        for (int32 I=0;I<RavenCount();++I) if (RavenPages()[I]==Page) return I;
        return INDEX_NONE;
    }
    // Without the private base the Raven card is not offered.
    int32 HeroCount() { return int32(Fit07FEnabled())+int32(RavenAvailable()); }
    int32 HeroAt(int32 Card) { return Card==0 && Fit07FEnabled() ? Heroes : 1; }
    bool Selected(const FLook& Look,int32 Index)
    {
        return IsRaven(Look) ? IsRaven(Hero(Index)) : Index==Heroes;
    }

    struct FSwatchBox { int32 Field,Value; float X,Y,Side; };
    struct FPalette { int32 Field; const TCHAR* Name; float X,Y; int32 Columns; float Side,Step; };

    float Bottom(int32 Section,int32 Sex)
    {
        const int32 Field=Main[Section];
        const int32 Cards=Field==INDEX_NONE ? Heroes : Limit(Field,Sex);
        return Top+FMath::DivideAndRoundUp(Cards,4)*StepY;
    }
    TArray<FPalette> Palettes(int32 Section,int32 Sex)
    {
        if (Sex==1 && Section==Paint && RavenPaint::Installed())
            return {{Shadow,TEXT("EYESHADOW"),Grid,Top+210,7,30,36},{Lips,TEXT("LIPSTICK"),Grid,Top+274,7,30,36}};
        if (Sex==1 && RavenFacesAvailable() && Section==Faces)
            return {{Skin,TEXT("SKIN"),Grid,Top+152,6,30,34}};
        if (Sex==1 || Fit07FEnabled()) return {};
        const float Y=Bottom(Section,Sex)+12;
        switch (Section)
        {
            case Physique: return {{Skin,TEXT("SKIN"),Grid,Y+56,6,30,34}};
            case Faces: return {{Eyes,TEXT("EYES"),Grid,Y,6,30,34},{Brows,TEXT("EYEBROWS"),Grid,Y+62,15,22,26}};
            case Haircut: return {{Hair,TEXT("HAIR COLOR"),Grid,Y,15,22,26},{Tips,TEXT("TIPS"),Grid,Y+78,15,22,26}};
            case BeardCut: return {{BeardColor,TEXT("BEARD COLOR"),Grid,Y,15,22,26}};
            case Paint: return {{Shadow,TEXT("EYESHADOW"),Grid+412,Top-3,1,30,34},{Lips,TEXT("LIPSTICK"),Grid+412,Top+232,1,30,34}};
            default: return {};
        }
    }
    template<class F> void Swatches(int32 Section,int32 Sex,F Visit)
    {
        const int32 First=Section==Paint ? 0 : Sex;
        for (const FPalette& P : Palettes(Section,Sex))
            for (int32 I=First;I<Limit(P.Field,Sex);++I)
                Visit(FSwatchBox{P.Field,I,P.X+((I-First)%P.Columns)*P.Step,P.Y+18+((I-First)/P.Columns)*P.Step,P.Side});
    }
    struct FChip { int32 Area,Choice; float X,Y,Width; };
    // Area INDEX_NONE holds the complete sets.
    template<class F> void Chips(F Visit)
    {
        for (int32 I=0;I<=InkSets;++I) Visit(FChip{INDEX_NONE,I-1,Grid+I*104.f,Top+18,98});
        for (int32 A=0;A<InkAreas;++A)
            for (int32 I=0;I<Limit(InkFace+A,0);++I) Visit(FChip{A,I,Grid+I*84.f,Top+76+A*56.f,80});
    }
    // Position in the sheet of thumbnails. See ShadyportStreetProbe.
    int32 Thumb(int32 Field,int32 Choice)
    {
        if (Field==INDEX_NONE) return Choice==Heroes ? INDEX_NONE : Choice;
        int32 Base=Heroes;
        for (const int32 F : {Body,Face,Cut,Beard,Makeup,Mark})
        {
            const int32 Skip=F==Body || F==Face ? 0 : 1;
            if (F==Field) return Choice<Skip ? INDEX_NONE : Base+Choice-Skip;
            Base+=Limit(F,0)-Skip;
        }
        return INDEX_NONE;
    }
}

bool AShadyportGallery::RavenCloseUp() const
{
    using namespace StreetPage;
    return bFitting && IsRaven(Street) && (StreetSection==Faces || StreetSection==Paint ||
        StreetSection==Scars || StreetSection==Haircut || (StreetSection==Tattoos && StreetArea!=4));
}

void AShadyportGallery::FrameStreet()
{
    using namespace StreetPage;
    const double Tall=ShadyportStreet::Height(Street);
    struct FFrame { double Lift,Zoom,Yaw,Pitch; };
    static constexpr FFrame Frames[Sections]={{.475,.812,17,3},{.475,.812,17,3},{.905,.2,12,1},{.925,.225,28,2},{.895,.19,14,1},{.912,.18,6,1},{.905,.195,10,1},{.70,.49,14,2},{.713,.48,12,2}};
    FFrame F=Frames[StreetSection];
    if (StreetSection==Clothing && StreetPieces==StreetFitting::Wave) F=Frames[Faces];
    if (IsRaven(Street) && StreetSection==Tattoos) F=StreetArea==4 ? FFrame{.745,.314,-56,1} : Frames[Faces];
    else if (StreetSection==Tattoos)
    {
        static constexpr FFrame Areas[InkAreas]={{.905,.195,8,1},{.845,.2,12,1},{.75,.31,6,1},{.75,.33,186,1},{.62,.42,48,1},{.62,.42,-48,1}};
        if (StreetArea>=0 && StreetArea<InkAreas) F=Areas[StreetArea];
    }
    // A longer portrait lens keeps the nose and jaw at a similar scale to the frontal study.
    if (RavenCloseUp())
        F=StreetSection==Haircut ? FFrame{.946,.36,20,2} : FFrame{.946,.267,0,.716};
    Lift=Tall*F.Lift;
    Zoom=F.Zoom;
    Yaw=F.Yaw;
    Pitch=F.Pitch;
}

void AShadyportGallery::OpenStreetSection(int32 Section)
{
    StreetSection=(Section+StreetPage::Sections)%StreetPage::Sections;
    if (!StreetPage::PagesFor(StreetPage::IsRaven(Street)).Contains(StreetSection)) StreetSection=StreetPage::Characters;
    StreetArea=INDEX_NONE;
    Status.Reset();
    FrameStreet();
}

void AShadyportGallery::WearStreet(const ShadyportStreet::FLook& Next,int32 Pieces)
{
    if (!StreetPage::IsRaven(Next) && ShadyportStreet::Fit07FEnabled()) Pieces=0;
    if (Pieces==INDEX_NONE)
    {
        const bool bSwitchToRaven=StreetPage::IsRaven(Next) && !StreetPage::IsRaven(Street);
        Pieces=bSwitchToRaven && StreetSection!=StreetPage::Clothing ? 0 : StreetPieces;
    }
    if (!StreetRig || (Next==Street && StreetPieces==Pieces)) return;
    if (Pieces && Pieces!=StreetPieces && !(StreetPage::IsRaven(Next) ? StreetFitting::RavenInstalled() : StreetFitting::Installed()))
    {
        Status=TEXT("Clothing is not installed on this PC");
        return;
    }
    if (StreetHistory.Num()>=24) StreetHistory.RemoveAt(0);
    StreetHistory.Add(FStreetEdit{Street,StreetPieces});
    const bool bReframe=StreetSection==StreetPage::Clothing && (StreetPieces==StreetFitting::Wave || Pieces==StreetFitting::Wave);
    const bool bChangedBase=Street[ShadyportStreet::Sex]!=Next[ShadyportStreet::Sex];
    StreetPieces=Pieces;
    Street=Next;
    ShadyportStreet::Check(Street);
    Status.Reset();
    ShadyportStreet::Apply(*StreetRig,Street);
    StreetFitting::Dress(*StreetRig,Street,StreetPieces);
    if (!StreetPage::PagesFor(StreetPage::IsRaven(Street)).Contains(StreetSection)) OpenStreetSection(StreetPage::Characters);
    else if (bReframe || bChangedBase) FrameStreet();
}

void AShadyportGallery::ChooseStreet(int32 Field,int32 Choice)
{
    auto Next=Street;
    if (Field==ShadyportStreet::Sex && Choice==0 && ShadyportStreet::Fit07FEnabled()) Next=ShadyportStreet::Hero(ShadyportStreet::Heroes);
    else if (Field==ShadyportStreet::Sex) ShadyportStreet::SetSex(Next,Choice);
    else
    {
        // Tips that match the hair keep following its colour.
        if (Field==ShadyportStreet::Hair && Next[ShadyportStreet::Tips]==Next[ShadyportStreet::Hair]) Next[ShadyportStreet::Tips]=Choice;
        Next[Field]=Choice;
    }
    WearStreet(Next);
}

// Returns false for the shared camera and animation keys.
bool AShadyportGallery::StreetKey(FKey Key)
{
    using namespace StreetPage;
    if (Key==EKeys::Escape || Key==EKeys::RightMouseButton)
    {
        ClearStage();
        SwitchView(EGalleryView::Menu);
    }
    else if (Key==EKeys::Enter)
    {
        const bool bDone=StreetFitting::Save(Street,StreetPieces);
        if (bDone) { StreetSaved=Street; StreetPiecesSaved=StreetPieces; }
        Status=bDone ? TEXT("Look saved") : TEXT("Could not save the look");
    }
    else if (Key==EKeys::Z)
    {
        if (StreetHistory.IsEmpty() || !StreetRig) return true;
        const auto Previous=StreetHistory.Pop();
        const bool bChangedBase=Street[Sex]!=Previous.Look[Sex];
        Street=Previous.Look;
        const bool bReframe=StreetSection==Clothing && (StreetPieces==StreetFitting::Wave || Previous.Pieces==StreetFitting::Wave);
        StreetPieces=Previous.Pieces;
        Status.Reset();
        ShadyportStreet::Apply(*StreetRig,Street);
        StreetFitting::Dress(*StreetRig,Street,StreetPieces);
        if (!StreetPage::PagesFor(StreetPage::IsRaven(Street)).Contains(StreetSection)) OpenStreetSection(StreetPage::Characters);
        else if (bReframe || bChangedBase) FrameStreet();
    }
    else if (Key==EKeys::BackSpace) WearStreet(StreetSaved,StreetPiecesSaved);
    else if (Key==EKeys::Up || Key==EKeys::Down)
    {
        if (StreetSection==Tattoos && RavenArmAvailable() && (StreetArea==4)==(Key==EKeys::Up))
        {
            StreetArea=Key==EKeys::Up ? INDEX_NONE : 4;
            FrameStreet();
            return true;
        }
        const auto& Pages=PagesFor(IsRaven(Street));
        const int32 N=Pages.Num();
        OpenStreetSection(Pages[(Pages.IndexOfByKey(StreetSection)+N+(Key==EKeys::Up ? -1 : 1))%N]);
        if (StreetSection==Tattoos && RavenArmAvailable() && Key==EKeys::Up) { StreetArea=4; FrameStreet(); }
    }
    else if (Key==EKeys::Up || Key==EKeys::Down) OpenStreetSection(StreetSection+(Key==EKeys::Up ? -1 : 1));
    else if (Key==EKeys::Left || Key==EKeys::Right)
    {
        if (IsRaven(Street) && StreetSection==Haircut)
        {
            const auto& Choices=HairChoices();
            const int32 I=Choices.IndexOfByKey(CurrentHair(Street));
            WearStreet(SelectHair(Street,Choices[(I+Choices.Num()+(Key==EKeys::Left ? -1 : 1))%Choices.Num()]));
            return true;
        }
        if (IsRaven(Street) && StreetSection==Scars && RavenScars::Installed())
        {
            const int32 Step=Key==EKeys::Left ? -1 : 1;
            WearStreet(RavenScars::Select(Street,(RavenScars::Selected(Street)+Step+RavenScars::Choices)%RavenScars::Choices));
            return true;
        }
        if (IsRaven(Street) && StreetSection==Paint && RavenPaint::Installed())
        {
            const int32 Step=Key==EKeys::Left ? -1 : 1;
            WearStreet(RavenPaint::Select(Street,(RavenPaint::Selected(Street)+Step+RavenPaint::Choices)%RavenPaint::Choices));
            return true;
        }
        if (IsRaven(Street) && StreetSection!=Characters && !(StreetSection==Faces && RavenFacesAvailable()) && StreetSection!=Clothing)
        {
            const int32 Layer=StreetSection==Tattoos && StreetArea==4 ? HideArm : RavenField(StreetSection);
            if (Layer!=INDEX_NONE) ChooseStreet(Layer,1-Street[Layer]);
            return true;
        }
        const int32 Step=Key==EKeys::Left ? -1 : 1, Field=Main[StreetSection];
        if (StreetSection==Clothing)
        {
            const int32 CountFits=(IsRaven(Street) || StreetFitting::HasWave()) ? 6 : 4;
            WearStreet(Street,(StreetPieces+Step+CountFits)%CountFits);
            return true;
        }
        if (Field!=INDEX_NONE)
        {
            const int32 N=IsRaven(Street) ? Limit(Field,Street[Sex]) : SevenCount(Field);
            if (N>0) ChooseStreet(Field,(Street[Field]+N+Step)%N);
            return true;
        }
        const bool bInk=StreetSection==Tattoos;
        const int32 N=bInk ? InkSets : HeroCount();
        if (!N) return true;
        auto Try=[&](int32 I){ auto Next=Street; if (bInk) InkSet(Next,I); else Next=Hero(HeroAt(I)); return Next; };
        int32 Now=0;
        while (Now<N && (bInk ? Try(Now)!=Street : !Selected(Street,HeroAt(Now)))) ++Now;
        WearStreet(Try(Now==N ? 0 : (Now+N+Step)%N));
    }
    else if (Key==EKeys::R) FrameStreet();
    else return Key==EKeys::Tab;
    return true;
}

int32 UShadyportGalleryUI::PaintStreet(const AShadyportGallery& P,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer) const
{
    using namespace ShadyportHaze;
    using namespace StreetPage;
    const auto Size=G.GetLocalSize();
    const FPaper D(G,Out,Layer,FMath::Max(.01f,float(FMath::Min(Size.X/1280.,Size.Y/720.))),nullptr);
    const float Ex=D.Origin.X/D.S,Ey=D.Origin.Y/D.S;
    const auto Clear=Night.CopyWithNewOpacity(0),Line=Ivory.CopyWithNewOpacity(.12f);
    const auto Hot=[&](float X,float Y,float Wide,float Tall){return In(HoverPos,X,Y,Wide,Tall);};
    const int32 Section=P.StreetSection,Sex=P.Street[ShadyportStreet::Sex];
    D.Shade(-Ex,-Ey,790+Ex,720+2*Ey,RGB(0x060D18,.88f),Clear,true);
    D.Shade(-Ex,-Ey,1280+2*Ex,132+Ey,RGB(0x08111E,.65f),Clear);
    D.Shade(-Ex,565,1280+2*Ex,155+Ey,Clear,RGB(0x060D18,.83f));
    D.Chevron(37,54,-1,Hot(20,30,169,45) ? Gold : Ivory);
    D.Label(56,54,17,TEXT("BACK"),Hot(20,30,169,45) ? Gold : Ivory,147);
    D.Title(26,113,29,ShadyportType::Upper(Names[Section]),Ivory,265);
    D.Box(26,144,544,1,Line);
    D.Box(26,142,38,3,Gold);
    const bool bRaven=IsRaven(P.Street);
    for (int32 I=0;I<PagesFor(bRaven).Num();++I)
    {
        const float Y=Top+I*40;
        const int32 Page=PagesFor(bRaven)[I];
        const bool On=Page==Section,Over=Hot(Rail,Y,RailW,34);
        D.Box(Rail,Y,RailW,34,On ? Gold : Over ? RGB(0x21405A) : Night.CopyWithNewOpacity(.92f),4);
        D.Label(Rail+13,Y+17,15,Names[Page],On ? Night : Ivory,RailW-22);
    }
    const auto Panel=[&](float X,float Y,float Wide,float Tall,bool On)
    {
        const bool Over=Hot(X,Y,Wide,Tall);
        D.Box(X-1,Y-1,Wide+2,Tall+2,On ? Gold : Over ? Ivory.CopyWithNewOpacity(.5f) : Line,4);
        D.Box(X,Y,Wide,Tall,RGB(0x15263A),3);
    };
    const auto Card=[&](int32 Field,int32 I,const TCHAR* Name,bool On)
    {
        const float X=Grid+I%4*StepX,Y=Top+I/4*StepY;
        if (Field==INDEX_NONE) I=HeroAt(I);
        Panel(X,Y,W,H,On);
        const bool Portrait=Field==INDEX_NONE;
        UTexture2D* Photo=Portrait ? (I==Heroes ? P.HushPortrait.Get() : P.RavenPortrait.Get()) : nullptr;
        const int32 Image=Portrait || !bRaven ? INDEX_NONE : Thumb(Field,I);
        if (Photo || (P.StreetSheet && Image!=INDEX_NONE))
        {
            if (Portrait)
            {
                // Face framing from the native 1280 x 720 wardrobe capture.
                FSlateBrush Brush;
                Brush.SetResourceObject(Photo);
                Brush.SetUVRegion(I==Heroes ? FBox2f(FVector2f(.463f,.150f),FVector2f(.863f,.710f)) :
                    FBox2f(FVector2f(.483f,.247f),FVector2f(.835f,.740f)));
                FSlateDrawElement::MakeBox(Out,++Layer,D.At(X,Y,W,H),&Brush,ESlateDrawEffect::None,FLinearColor::White);
            }
            else D.Sprite(P.StreetSheet,Image,SheetRows,X,Y,W,H);
            D.Shade(X,Y+H-27,W,27,Clear,Night.CopyWithNewOpacity(.94f));
            D.Label(X+W*.5f,Y+H-9,12,Name,On ? Gold : Ivory,W-8,true,true);
        }
        else D.Label(X+W*.5f,Y+H*.5f,14,Name,On ? Gold : Ivory,W-10,true);
        if (On)
        {
            D.Box(X+4,Y+4,14,14,Gold,7);
            D.Line({{X+7.5f,Y+10.5f},{X+10.5f,Y+13.5f},{X+15.f,Y+8.5f}},Night,1.8f);
        }
    };
    const auto Chip=[&](float X,float Y,float Wide,const TCHAR* Name,bool On)
    {
        const bool Over=Hot(X,Y,Wide,28);
        D.Box(X,Y,Wide,28,On ? Gold : Over ? RGB(0x21405A) : RGB(0x15263A,.95f),4);
        D.Label(X+Wide*.5f,Y+14,13,Name,On ? Night : Ivory,Wide-10,true);
    };
    const int32 Field=Main[Section];
    if (bRaven && RavenFacesAvailable() && Section==Faces)
        Chip(Grid+212,Top+170,84,TEXT("Original"),P.Street[Skin]==0);
    if (bRaven && Section==Faces && RavenFacesAvailable())
    {
        for (int32 I=0;I<RavenFaceCount;++I)
            Chip(Grid+(I%2)*152,Top+(I/2)*36,144,I ? *FString::Printf(TEXT("R%d"),I) : TEXT("Original"),P.Street[Face]==I);
    }
    else if (bRaven && Section==Haircut)
    {
        const auto& Choices=HairChoices();
        for (int32 I=0;I<Choices.Num();++I)
            Chip(Grid+(I%2)*152,Top+(I/2)*40,144,Choices[I]==INDEX_NONE ? TEXT("No hair") : RavenCuts[Choices[I]].Name,
                CurrentHair(P.Street)==Choices[I]);
    }
    else if (bRaven && Section==Scars && RavenScars::Installed())
    {
        for (int32 I=0;I<RavenScars::Choices;++I)
            Chip(Grid+(I%2)*152,Top+(I/2)*40,144,RavenScars::Names[I],RavenScars::Selected(P.Street)==I);
    }
    else if (bRaven && Section==Paint && RavenPaint::Installed())
    {
        for (int32 I=0;I<RavenPaint::Choices;++I)
            Chip(Grid+(I%2)*152,Top+(I/2)*40,144,I ? RavenPaint::Styles[I-1].Name : TEXT("Original"),RavenPaint::Selected(P.Street)==I);
    }
    else if (bRaven && Section!=Characters && Section!=Clothing)
    {
        const int32 Toggle=RavenField(Section);
        const TCHAR* Label=Section==Tattoos ? TEXT("Heart tattoo") : Section==Scars ? TEXT("Scar") : ShadyportStreet::RavenName;
        D.Label(Grid,Top+17,15,Label,Section==Tattoos && P.StreetArea!=4 ? Gold : Ivory,380);
        if (Section==Tattoos && RavenArmAvailable())
        {
            D.Label(Grid,Top+113,15,TEXT("Right arm"),P.StreetArea==4 ? Gold : Ivory,380);
            for (int32 I=0;I<2;++I) Chip(Grid+I*152,Top+144,144,I ? TEXT("Off") : TEXT("On"),P.Street[HideArm]==I);
        }
        if (Toggle!=INDEX_NONE)
            for (int32 I=0;I<2;++I) Chip(Grid+I*152,Top+48,144,I ? TEXT("Off") : TEXT("On"),P.Street[Toggle]==I);
    }
    else if (Section==Clothing)
    {
        const bool bWave=bRaven || StreetFitting::HasWave();
        const float Width=bWave ? 94.f : 144.f;
        Chip(Grid,Top,Width,TEXT("Jacket"),(P.StreetPieces&StreetFitting::Jacket)!=0);
        Chip(Grid+Width+8,Top,Width,TEXT("Mask"),(P.StreetPieces&StreetFitting::Mask)!=0);
        if (bWave) Chip(Grid+2*(Width+8),Top,Width,TEXT("Wave"),(P.StreetPieces&StreetFitting::Wave)!=0);
        for (int32 I=0;I<(RavenAvailable() ? 2 : 1);++I) Chip(Grid+I*152,Top+48,144,I ? ShadyportStreet::RavenName : ShadyportStreet::HushName,Sex==I);
        D.Label(Grid,Top+106,14,TEXT("Wardrobe only"),Fog,380);
    }
    else if (!bRaven && Section!=Characters)
    {
        for (int32 I=0;I<SevenCount(Field);++I) Card(Field,I,SevenName(Field,I),P.Street[Field]==I);
    }
    else if (Section==Characters)
    {
        for (int32 I=0;I<HeroCount();++I)
            Card(INDEX_NONE,I,HeroName(HeroAt(I)),Selected(P.Street,HeroAt(I)));


    }
    else if (Section==Tattoos)
    {
        D.Label(Grid,Top+6,12,TEXT("COMPLETE SETS"),Ivory);
        for (int32 A=0;A<InkAreas;++A) D.Label(Grid,Top+64+A*56,12,InkAreaName(A),Ivory);
        Chips([&](const FChip& C)
        {
            if (C.Area!=INDEX_NONE)
            {
                Chip(C.X,C.Y,C.Width,Options(InkFace+C.Area)[C.Choice].Name,P.Street[InkFace+C.Area]==C.Choice);
                return;
            }
            auto Set=P.Street;
            InkSet(Set,C.Choice);
            Chip(C.X,C.Y,C.Width,C.Choice<0 ? TEXT("None") : InkSetName(C.Choice),Set==P.Street);
        });
    }
    else
    {
        const auto List=Options(Field);
        for (int32 I=0;I<List.Num();++I) Card(Field,I,List[I].Name,P.Street[Field]==I);
    }
    if (Section==Physique)
        for (int32 I=0;I<(RavenAvailable() ? 2 : 1);++I) Chip(Grid+I*104,Bottom(Section,Sex)+14,98,I ? ShadyportStreet::RavenName : ShadyportStreet::HushName,Sex==I);
    if (!(bRaven && Section==Paint && !P.Street[Makeup]))
    {
        for (const FPalette& Item : Palettes(Section,Sex)) D.Label(Item.X,Item.Y+6,12,Item.Name,Ivory,110);
        Swatches(Section,Sex,[&](const FSwatchBox& S)
        {
            const bool On=P.Street[S.Field]==S.Value;
            if (On || Hot(S.X,S.Y,S.Side,S.Side)) D.Box(S.X-2,S.Y-2,S.Side+4,S.Side+4,On ? Gold : Ivory,4);
            D.Box(S.X,S.Y,S.Side,S.Side,bRaven && Section==Paint ? RavenPaint::Colour(S.Field,S.Value) : Swatch(S.Field,S.Value-Sex),3);
        });
    }
    const bool Dirty=P.Street!=P.StreetSaved || P.StreetPieces!=P.StreetPiecesSaved;
    if (!P.Status.IsEmpty()) D.Note(27,595,16,P.Status.Contains(TEXT("_")) ? FString(TEXT("In motion")) : P.Status,Gold,530,false,true);
    else if (Dirty) D.Note(27,595,15,TEXT("Unsaved changes"),Ivory,410,false,true);
    D.Box(27,612,386,1,Line);
    D.Box(27,624,174,44,Hot(27,624,174,44) ? Ivory : Gold,4);
    D.Label(114,646,17,TEXT("Save look"),Night,159,true);
    D.Label(267,646,16,TEXT("Undo"),P.StreetHistory.IsEmpty() ? Fog : Hot(219,624,96,44) ? Gold : Ivory,75,true);
    D.Label(370,646,16,TEXT("Reset"),Hot(327,624,86,44) ? Gold : Ivory,81,true);
    D.Label(1163,645,15,TEXT("Rotate"),Hot(1125,624,75,43) ? Gold : Ivory,70,true,true);
    D.Label(1234,645,15,TEXT("Animate"),Hot(1200,624,74,43) ? Gold : Ivory,72,true,true);
    return Layer;
}

// Returns true when the click belongs to the page. Elsewhere it starts a rotation.
bool UShadyportGalleryUI::StreetClick(AShadyportGallery& P,FVector2D V)
{
    using namespace StreetPage;
    const auto Hit=[&](float X,float Y,float Wide,float Tall){return ShadyportHaze::In(V,X,Y,Wide,Tall);};
    const int32 Section=P.StreetSection,Sex=P.Street[ShadyportStreet::Sex];
    if (Hit(20,30,169,45)) { P.Action(EKeys::Escape); return true; }
    if (Hit(27,624,174,44)) { P.Action(EKeys::Enter); return true; }
    if (Hit(219,624,96,44)) { P.Action(EKeys::Z); return true; }
    if (Hit(327,624,86,44)) { P.Action(EKeys::BackSpace); return true; }
    if (Hit(1125,624,75,43)) { P.Yaw=FMath::UnwindDegrees(P.Yaw+45.); return true; }
    if (Hit(1200,624,74,43)) { P.Action(EKeys::SpaceBar); return true; }
    const bool bRaven=IsRaven(P.Street);
    for (int32 I=0;I<PagesFor(bRaven).Num();++I)
        if (Hit(Rail,Top+I*40,RailW,34)) { P.OpenStreetSection(PagesFor(bRaven)[I]); return true; }
    if (bRaven && RavenFacesAvailable() && Section==Faces)
    {
        if (Section==Faces)
            for (int32 I=0;I<RavenFaceCount;++I)
                if (Hit(Grid+(I%2)*152,Top+(I/2)*36,144,28)) { P.ChooseStreet(Face,I); return true; }
        if (Hit(Grid+212,Top+170,84,28)) { P.ChooseStreet(Skin,0); return true; }
        bool bPicked=false;
        Swatches(Section,Sex,[&](const FSwatchBox& S)
        {
            if (Hit(S.X,S.Y,S.Side,S.Side)) { P.ChooseStreet(Skin,S.Value); bPicked=true; }
        });
        if (bPicked || Section==Faces) return bPicked || V.X<600;
    }
    if (bRaven && Section==Haircut)
    {
        const auto& Choices=HairChoices();
        for (int32 I=0;I<Choices.Num();++I)
            if (Hit(Grid+(I%2)*152,Top+(I/2)*40,144,28))
            {
                P.WearStreet(SelectHair(P.Street,Choices[I]));
                return true;
            }
        return V.X<600;
    }
    if (bRaven && Section==Scars && RavenScars::Installed())
    {
        for (int32 I=0;I<RavenScars::Choices;++I)
            if (Hit(Grid+(I%2)*152,Top+(I/2)*40,144,28))
            {
                P.WearStreet(RavenScars::Select(P.Street,I));
                return true;
            }
        return V.X<600;
    }
    if (bRaven && Section==Paint && RavenPaint::Installed())
    {
        for (int32 I=0;I<RavenPaint::Choices;++I)
            if (Hit(Grid+(I%2)*152,Top+(I/2)*40,144,28))
            {
                P.WearStreet(RavenPaint::Select(P.Street,I));
                return true;
            }
        if (P.Street[Makeup]) Swatches(Section,Sex,[&](const FSwatchBox& S)
        {
            if (Hit(S.X-2,S.Y-2,S.Side+4,S.Side+4)) P.ChooseStreet(S.Field,S.Value);
        });
        return V.X<600;
    }
    if (bRaven && Section!=Characters && Section!=Clothing)
    {
        const int32 Toggle=RavenField(Section);
        if (Toggle!=INDEX_NONE)
        {
            const bool bArm=Section==Tattoos && RavenArmAvailable() && V.Y>=Top+96;
            const float Y=Top+(bArm ? 96 : 0);
            if (Section==Tattoos && Hit(Grid,Y,296,76))
            {
                P.StreetArea=bArm ? 4 : INDEX_NONE;
                P.FrameStreet();
            }
            for (int32 I=0;I<2;++I)
                if (Hit(Grid+I*152,Y+48,144,28)) { P.ChooseStreet(bArm ? HideArm : Toggle,I); return true; }
        }
        return V.X<600;
    }

    if (Section==Clothing)
    {
        const bool bWave=bRaven || StreetFitting::HasWave();
        const float Width=bWave ? 94.f : 144.f;
        for (int32 I=0;I<(bWave ? 3 : 2);++I)
        {
            if (!Hit(Grid+I*(Width+8),Top,Width,28)) continue;
            const int32 Bit=1<<I;
            const int32 Next=I==0 ? P.StreetPieces^Bit :
                (P.StreetPieces&~StreetFitting::FaceSlot) | ((P.StreetPieces&Bit) ? 0 : Bit);
            P.WearStreet(P.Street,Next);
            return true;
        }
        for (int32 I=0;I<(RavenAvailable() ? 2 : 1);++I)
        {
            if (Hit(Grid+I*152,Top+48,144,28)) { P.ChooseStreet(ShadyportStreet::Sex,I); P.FrameStreet(); return true; }
        }
        return false;
    }
    bool bFound=false;
    Swatches(Section,Sex,[&](const FSwatchBox& S)
    {
        if (!bFound && Hit(S.X-2,S.Y-2,S.Side+4,S.Side+4)) { bFound=true; P.ChooseStreet(S.Field,S.Value); }
    });
    if (bFound) return true;
    if (Section==Tattoos)
    {
        Chips([&](const FChip& C)
        {
            if (bFound || !Hit(C.X,C.Y,C.Width,28)) return;
            bFound=true;
            auto Next=P.Street;
            if (C.Area==INDEX_NONE) InkSet(Next,C.Choice);
            else Next[InkFace+C.Area]=C.Choice;
            P.WearStreet(Next);
            if (P.StreetArea!=C.Area) { P.StreetArea=C.Area; P.FrameStreet(); }
        });
        return bFound || V.X<600;
    }
    if (Section==Physique)
        for (int32 I=0;I<(RavenAvailable() ? 2 : 1);++I)
            if (Hit(Grid+I*104,Bottom(Section,Sex)+14,98,28)) { P.ChooseStreet(ShadyportStreet::Sex,I); P.FrameStreet(); return true; }


    const int32 Field=Main[Section];
    const int32 Cards=Field==INDEX_NONE ? HeroCount() : bRaven ? Limit(Field,Sex) : SevenCount(Field);
    for (int32 I=0;I<Cards;++I)
        if (Hit(Grid+I%4*StepX,Top+I/4*StepY,W,H))
        {
            if (Field==INDEX_NONE) { if (!Selected(P.Street,HeroAt(I))) P.WearStreet(Hero(HeroAt(I))); P.FrameStreet(); }
            else P.ChooseStreet(Field,I);
            return true;
        }
    return V.X<600;
}
