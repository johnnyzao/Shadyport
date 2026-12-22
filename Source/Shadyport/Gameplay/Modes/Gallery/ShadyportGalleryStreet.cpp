#include "ShadyportGallery.h"
#include "ShadyportFitting.h"
#include "ShadyportDrumMenu.h"
#include "ShadyportStreet.h"
#include "ShadyportRavenPaint.h"
#include "ShadyportRavenScars.h"
#include "ShadyportSfx.h"
#include "ShadyportWardrobeIcons.h"
#include "ShadyportWardrobeSet.h"
#include "Components/SkeletalMeshComponent.h"

// Page of the Wardrobe: the street characters and everything that can be changed on them.
// What changes the look is a photograph on the wall. A colour is paint on a palette (UI/ShadyportWardrobeSet.cpp).
// Units are 1280 by 720.
namespace StreetPage
{
    using namespace ShadyportStreet;
    enum ESection : int32 { Characters, Physique, Faces, Haircut, BeardCut, Paint, Scars, Tattoos, Clothing, Sections };
    const TCHAR* const Names[Sections]={TEXT("Full look"),TEXT("Body"),TEXT("Face"),TEXT("Hair"),TEXT("Beard"),TEXT("Makeup"),TEXT("Marks"),TEXT("Tattoos"),TEXT("Clothing")};
    // The field that Left and Right go through in each section.
    constexpr int32 Main[Sections]={INDEX_NONE,Body,Face,Cut,Beard,Makeup,Mark,INDEX_NONE,INDEX_NONE};
    constexpr float Left=38.4f, Right=1241.6f, Bottom=676;
    constexpr float HeroY=83.5f, HeroW=122, HeroStep=124.6f, HeroH=32;
    constexpr float IconY=160.6f, IconSide=44, IconStep=49.1f;
    constexpr float Grid=104, GridRight=567, HeadMid=144;
    constexpr float SaveW=248, SaveX=Right-SaveW, SaveY=601, SaveH=44;
    constexpr float UndoY=574, TurnWide=84;
    constexpr int32 PhotoColumns=4;

    bool IsRaven(const FLook& Look) { return Look[Sex]==1; }
    // INDEX_NONE is no hair.
    const TArray<int32>& HairChoices(bool Raven)
    {
        static const TArray<int32> Hers=[]{
            TArray<int32> Result={INDEX_NONE};
            for (int32 I=0;I<int32(UE_ARRAY_COUNT(RavenCuts));++I)
                if (RavenCutAvailable(I)) Result.Add(I);
            return Result;
        }();
        static const TArray<int32> His=[]{
            TArray<int32> Result={INDEX_NONE};
            for (int32 I=0;I<int32(UE_ARRAY_COUNT(HushCuts));++I)
                if (HushCutAvailable(I)) Result.Add(I);
            return Result;
        }();
        return Raven ? Hers : His;
    }
    int32 CurrentHair(const FLook& Look)
    {
        if (!IsRaven(Look)) return HairChoices(false).Contains(Look[Cut]-1) ? Look[Cut]-1 : INDEX_NONE;
        return Look[HideHair] ? INDEX_NONE : HairChoices(true).Contains(Look[Cut]) ? Look[Cut] : 0;
    }
    const TCHAR* HairName(bool Raven,int32 Index)
    {
        return Index==INDEX_NONE ? TEXT("No hair") : Raven ? RavenCuts[Index].Name : HushCuts[Index].Name;
    }
    FLook SelectHair(FLook Look,int32 Index)
    {
        if (!IsRaven(Look))
        {
            Look[Cut]=Index+1;
            return Look;
        }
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
        static const TArray<int32> His=[]{
            TArray<int32> Result={Characters};
            if (HairChoices(false).Num()>1) Result.Add(Haircut);
            if (HushFaceAvailable()) Result.Add(BeardCut);
            if (HushColoursAvailable()) Result.Add(Faces);
            if (HushScarsAvailable()) Result.Add(Scars);
            return Result;
        }();
        return Raven ? RavenPages() : His;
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
    int32 HeroCount() { return int32(HushAvailable())+int32(RavenAvailable()); }
    int32 HeroAt(int32 Card) { return Card==0 && HushAvailable() ? Heroes : 1; }
    // The beards or the scars of Hush. Empty in any other section.
    TConstArrayView<FOption> HushFaceList(int32 Section,const FLook& Look)
    {
        if (IsRaven(Look)) return {};
        if (Section==BeardCut && HushFaceAvailable()) return HushBeards;
        if (Section==Scars && HushScarsAvailable()) return HushScars;
        return {};
    }
    // The skin tones from light to dark. The first value is the look he starts with.
    constexpr int32 SkinOrder[HushSkinTones]={1,0,2,3,4,5,6,7};
    const TCHAR* const HushSkinNames[HushSkinTones]={TEXT("Fair"),TEXT("Pale"),TEXT("Golden"),TEXT("Olive"),TEXT("Bronze"),TEXT("Brown"),TEXT("Dark"),TEXT("Deep")};
    bool HushSkinPage(int32 Section,const FLook& Look) { return Section==Faces && !IsRaven(Look) && HushColoursAvailable(); }
    bool HushClose(int32 Section,const FLook& Look) { return HushSkinPage(Section,Look) || !HushFaceList(Section,Look).IsEmpty(); }
    // Going back to Hush keeps the look that was saved.
    FLook Preset(int32 Index,const FLook& Saved) { return Index==Heroes && IsHush(Saved) ? Saved : Hero(Index); }
    bool Selected(const FLook& Look,int32 Index)
    {
        return IsRaven(Look) ? IsRaven(Hero(Index)) : Index==Heroes;
    }

    // The strands catch more light than their base colour, so the box is brighter.
    FLinearColor HushSwatch(int32 Field,int32 Choice)
    {
        const FLinearColor C=HushTone(Field,Choice);
        return Field==Hair ? (C*1.7f).GetClamped() : C;
    }

    int32 Icon(int32 Section)
    {
        switch (Section)
        {
            case Faces: return WardrobeIcons::Face;
            case Haircut: return WardrobeIcons::Hair;
            case BeardCut: return WardrobeIcons::Beard;
            case Paint: return WardrobeIcons::Makeup;
            case Scars: return WardrobeIcons::Marks;
            case Tattoos: return WardrobeIcons::Tattoos;
            case Clothing: return WardrobeIcons::Clothing;
            default: return WardrobeIcons::Look;
        }
    }

    // One photograph and the look it leads to.
    constexpr int32 SameArea=-2;
    struct FPick { FString Name,Print; FLook Next; int32 Pieces=INDEX_NONE; bool bOn=false; int32 Area=SameArea,Open=INDEX_NONE; };
    // A palette. Each well is one value of the field.
    struct FPalette { int32 Field; const TCHAR* Name; FString File; TArray<FLinearColor> Paints; FVector2D At; };
    struct FPage { TArray<FPick> Picks; TArray<FPalette> Palettes; const TCHAR* Note=nullptr; };

    // The pictures of the palettes were made with these places: the wells, and the tape with the name.
    constexpr float WellRadius=21.5f;
    constexpr float Wells[][2]={{35,69.2f},{87.5f,62.8f},{140,62.7f},{192.5f,68.7f},{39,115.6f},{91.5f,113.2f},{144,113.4f},{196.5f,116},
        {35,166.9f},{87.5f,164.3f},{140,164.3f},{192.5f,166.7f},{39,217.6f},{91.5f,215.2f}};
    FVector2D BoardSize(const FPalette& Palette) { return FVector2D(230,Palette.Paints.Num()>7 ? 312 : 208); }

    // Files are <Hush or Raven><section><place in the list>, so a new photograph only replaces its file.
    FPage PageOf(int32 Section,const FLook& Look,int32 Pieces)
    {
        FPage Page;
        const bool bRaven=IsRaven(Look);
        const auto Add=[&](const TCHAR* Name,const TCHAR* Set,int32 Number,const FLook& Next,bool bOn) -> FPick&
        {
            FPick& Pick=Page.Picks.AddDefaulted_GetRef();
            Pick.Name=Name;
            Pick.Print=FString::Printf(TEXT("%s%s%d"),bRaven ? TEXT("Raven") : TEXT("Hush"),Set,Number);
            Pick.Next=Next;
            Pick.bOn=bOn;
            return Pick;
        };
        const auto Mix=[&](int32 Field,const TCHAR* Name,const TCHAR* File,int32 N,float Y,TFunctionRef<FLinearColor(int32)> Colour)
        {
            FPalette& Palette=Page.Palettes.Add_GetRef({Field,Name,File,{},FVector2D(735,Y)});
            for (int32 I=0;I<FMath::Min(N,int32(UE_ARRAY_COUNT(Wells)));++I) Palette.Paints.Add(Colour(I));
        };
        if (Section==Characters)
        {
            // The look as it is: the chosen photograph of every section, which opens it.
            for (const int32 Other : PagesFor(bRaven))
            {
                if (Other==Characters) continue;
                const FPage Its=PageOf(Other,Look,Pieces);
                if (Its.Picks.IsEmpty()) continue;
                const FPick* Worn=Its.Picks.FindByPredicate([](const FPick& Pick){ return Pick.bOn; });
                FPick& Pick=Add(Names[Other],TEXT(""),0,Look,false);
                Pick.Print=(Worn ? *Worn : Its.Picks[0]).Print;
                Pick.Open=Other;
            }
        }
        else if (Section==Haircut)
        {
            for (const int32 Choice : HairChoices(bRaven)) Add(HairName(bRaven,Choice),TEXT("Hair"),Choice+1,SelectHair(Look,Choice),CurrentHair(Look)==Choice);
        }
        else if (const auto List=HushFaceList(Section,Look); !List.IsEmpty())
        {
            for (int32 I=0;I<=List.Num();++I)
            {
                FLook Next=Look;
                Next[Main[Section]]=I;
                Add(I ? List[I-1].Name : TEXT("None"),Section==BeardCut ? TEXT("Beard") : TEXT("Mark"),I,Next,Look[Main[Section]]==I);
            }
        }
        else if (HushSkinPage(Section,Look))
        {
            for (const int32 Tone : SkinOrder)
            {
                FLook Next=Look;
                Next[Skin]=Tone;
                Add(HushSkinNames[Tone],TEXT("Skin"),Tone,Next,Look[Skin]==Tone);
            }
        }
        else if (bRaven && Section==Faces && RavenFacesAvailable())
        {
            static const TCHAR* const Models[RavenFaceCount]={TEXT("Original"),TEXT("R1"),TEXT("R2"),TEXT("R3"),TEXT("R4"),TEXT("R5"),TEXT("R6"),TEXT("R7")};
            for (int32 I=0;I<RavenFaceCount;++I)
            {
                FLook Next=Look;
                Next[Face]=I;
                Add(Models[I],TEXT("Face"),I,Next,Look[Face]==I);
            }
            // The first well is the skin she comes with.
            Mix(Skin,TEXT("SKIN"),TEXT("PaletteRavenSkin"),Limit(Skin,1),330,[](int32 I){ return I ? Swatch(Skin,I-1) : FLinearColor::FromSRGBColor(FColor(208,160,131)); });
        }
        else if (bRaven && Section==Scars && RavenScars::Installed())
        {
            for (int32 I=0;I<RavenScars::Choices;++I) Add(RavenScars::Names[I],TEXT("Mark"),I,RavenScars::Select(Look,I),RavenScars::Selected(Look)==I);
        }
        else if (bRaven && Section==Paint && RavenPaint::Installed())
        {
            for (int32 I=0;I<RavenPaint::Choices;++I)
                Add(I ? RavenPaint::Styles[I-1].Name : TEXT("Original"),TEXT("Makeup"),I,RavenPaint::Select(Look,I),RavenPaint::Selected(Look)==I);
            // The original makeup is painted on the skin and has no colours of its own.
            if (Look[Makeup])
            {
                Mix(Shadow,TEXT("EYESHADOW"),TEXT("PaletteRavenShadow"),Limit(Shadow,1),252,[](int32 I){ return RavenPaint::Colour(Shadow,I); });
                Mix(Lips,TEXT("LIPSTICK"),TEXT("PaletteRavenLips"),Limit(Lips,1),472,[](int32 I){ return RavenPaint::Colour(Lips,I); });
            }
        }
        else if (Section==Clothing)
        {
            const TCHAR* const Parts[]={TEXT("Jacket"),TEXT("Mask"),TEXT("Wave")};
            for (int32 I=0;I<3;++I)
            {
                const int32 Bit=1<<I;
                Add(Parts[I],TEXT("Clothing"),I,Look,(Pieces&Bit)!=0).Pieces=I==0 ? Pieces^Bit : (Pieces&~StreetFitting::FaceSlot)|((Pieces&Bit) ? 0 : Bit);
            }
            Page.Note=TEXT("Wardrobe only");
        }
        else if (bRaven && Section==Tattoos)
        {
            const auto Worn=[&](const TCHAR* Name,int32 Number,int32 Field,int32 Area)
            {
                FLook Next=Look;
                Next[Field]=1-Look[Field];
                Add(Name,TEXT("Tattoo"),Number,Next,!Look[Field]).Area=Area;
            };
            Worn(TEXT("Heart"),0,HideHeart,INDEX_NONE);
            if (RavenArmAvailable()) Worn(TEXT("Right arm"),1,HideArm,4);
        }
        if (!bRaven && HushColoursAvailable() && (Section==Haircut || Section==BeardCut))
            Mix(Hair,TEXT("HAIR COLOUR"),TEXT("PaletteHushHair"),HushHairColours,375,[](int32 I){ return HushSwatch(Hair,I); });
        return Page;
    }
    // One photograph is worn at a time, and the arrows and the wheel go through them.
    bool Listed(int32 Section) { return Section!=Characters && Section!=Tattoos && Section!=Clothing; }

    // Place of the current choice in a section that is one list, for the counter beside its name.
    bool Ordinal(int32 Section,const FLook& Look,int32& At,int32& N)
    {
        At=INDEX_NONE;
        N=0;
        if (Section==Haircut)
        {
            const auto& Choices=HairChoices(IsRaven(Look));
            N=Choices.Num();
            At=Choices.IndexOfByKey(CurrentHair(Look));
        }
        else if (const auto List=HushFaceList(Section,Look); !List.IsEmpty()) { N=List.Num()+1; At=Look[Main[Section]]; }
        else if (HushSkinPage(Section,Look)) { N=HushSkinTones; At=MakeArrayView(SkinOrder).Find(Look[Skin]); }
        else if (IsRaven(Look) && Section==Faces && RavenFacesAvailable()) { N=RavenFaceCount; At=Look[Face]; }
        else if (IsRaven(Look) && Section==Scars && RavenScars::Installed()) { N=RavenScars::Choices; At=RavenScars::Selected(Look); }
        else if (IsRaven(Look) && Section==Paint && RavenPaint::Installed()) { N=RavenPaint::Choices; At=RavenPaint::Selected(Look); }
        return N>1 && At>=0;
    }

    // Where the turning mark of the character sits: at the feet, or low on the picture in a close view.
    FVector2f TurnAt(const AShadyportWardrobeSet& Set)
    {
        FVector2D Middle(960,360),Feet(0,1000);
        Set.Project(AShadyportWardrobeSet::Mark+FVector(0,0,120),Middle);
        Set.Project(AShadyportWardrobeSet::Mark,Feet);
        return FVector2f(float(Middle.X),float(FMath::Clamp(Feet.Y,600.,double(Bottom)-4)));
    }
}

bool AShadyportGallery::RavenCloseUp() const
{
    using namespace StreetPage;
    if (bFitting && HushClose(StreetSection,Street)) return true;
    return bFitting && IsRaven(Street) && (StreetSection==Faces || StreetSection==Paint ||
        StreetSection==Scars || StreetSection==Haircut || (StreetSection==Tattoos && StreetArea!=4));
}

void AShadyportGallery::FrameStreet()
{
    using namespace StreetPage;
    Zoom=1;
    Yaw=16;
    // The bind pose of the portraits is a frontal study.
    if (RavenCloseUp()) Yaw=StreetSection==Haircut || StreetSection==BeardCut ? 20 : 0;
    else if (StreetSection==Tattoos && StreetArea==4) Yaw=-56;
    AimStreet();
}

// The character stays at the same place across the picture whatever the zoom.
void AShadyportGallery::AimStreet(float Seconds)
{
    using namespace StreetPage;
    if (!WardrobeSet) return;
    struct FView { double Far,Eye,Aim,Angle,Across; };
    const double Tall=ShadyportStreet::Height(Street),Part=Tall/183.;
    // Beside a palette the character moves to the right.
    const FPage Page=PageOf(StreetSection,Street,StreetPieces);
    const double Across=StreetSection==Faces || StreetSection==StreetPage::Paint || !Page.Palettes.IsEmpty() ? 1030 : 960;
    const FView Portrait{195,Tall*.946,Tall*.938,30,Across};
    FView Pose{470,120*Part,98*Part,46,890};
    if (StreetSection==Haircut && !IsRaven(Street)) Pose={195,163,160,56,1023};
    // Lower than the portrait of Raven, so the beards and the throat are in the picture.
    else if (HushClose(StreetSection,Street)) Pose={195,171,168,30,Across};
    else if (RavenCloseUp()) Pose=StreetSection==Haircut ? FView{195,Tall*.95,Tall*.935,36,980} : Portrait;
    else if (StreetSection==Tattoos) Pose={230,Tall*.76,Tall*.745,32,940};
    else if (StreetSection==Clothing) Pose=StreetPieces==StreetFitting::Wave ? Portrait : FView{330,Tall*.74,Tall*.70,34,920};
    const auto Shoot=[&](FView View,double Closer)
    {
        if (StreetSection==Characters)
        {
            // Closer on the whole body goes to the face, not to the belt.
            const double Close=FMath::Clamp((1-Closer)/.65,0.,1.);
            View.Eye=FMath::Lerp(View.Eye,Tall*.93,Close);
            View.Aim=FMath::Lerp(View.Aim,Tall*.91,Close);
        }
        const double Slope=FMath::Tan(FMath::DegreesToRadians(View.Angle*.5))*Closer;
        const FVector Mark=AShadyportWardrobeSet::Mark;
        const double Side=-(View.Across-640)/640*Slope*View.Far;
        AShadyportWardrobeSet::FShot Shot;
        Shot.Eye=FVector(Mark.X-View.Far,Side,View.Eye);
        Shot.Aim=FVector(Mark.X,Side,View.Aim);
        Shot.Angle=FMath::RadiansToDegrees(2*FMath::Atan(Slope));
        return Shot;
    };
    WardrobeSet->Frame(Shoot(Pose,Zoom),Seconds);
    // The wall hangs for the picture before any zoom.
    StreetShot=Shoot(Pose,1);
    HangStreet();
    StreetHover=INDEX_NONE;
}

// Puts the photographs and the palettes of the section on the wall, and marks the chosen ones.
void AShadyportGallery::HangStreet()
{
    using namespace StreetPage;
    if (!WardrobeSet) return;
    const FPage Page=PageOf(StreetSection,Street,StreetPieces);
    TArray<FString> Prints;
    StreetChosen=0;
    for (int32 I=0;I<FMath::Min(Page.Picks.Num(),AShadyportWardrobeSet::Photos);++I)
    {
        Prints.Add(Page.Picks[I].Print);
        if (Page.Picks[I].bOn) StreetChosen|=1u<<I;
    }
    TArray<AShadyportWardrobeSet::FBoard> Boards;
    for (const FPalette& Palette : Page.Palettes)
    {
        const bool bBig=Palette.Paints.Num()>7;
        const int32 Now=Street[Palette.Field];
        Boards.Add({Palette.File,bBig ? TEXT("PaletteHushHairDab") : TEXT("PaletteRavenDab"),Palette.At,BoardSize(Palette),
            Palette.Paints.IsValidIndex(Now) ? Palette.Paints[Now] : FLinearColor::White});
    }
    WardrobeSet->Hang(Prints,Boards,StreetShot);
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
    if (!StreetPage::IsRaven(Next) && ShadyportStreet::HushAvailable()) Pieces=0;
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
    ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Move);
    if (!StreetPage::PagesFor(StreetPage::IsRaven(Street)).Contains(StreetSection)) OpenStreetSection(StreetPage::Characters);
    else if (bReframe || bChangedBase) FrameStreet();
    else HangStreet();
}

void AShadyportGallery::ChooseStreet(int32 Field,int32 Choice)
{
    auto Next=Street;
    if (Field==ShadyportStreet::Sex && Choice==0 && ShadyportStreet::HushAvailable()) Next=StreetPage::Preset(ShadyportStreet::Heroes,StreetSaved);
    else if (Field==ShadyportStreet::Sex) ShadyportStreet::SetSex(Next,Choice);
    else
    {
        // Tips that match the hair keep following its colour.
        if (Field==ShadyportStreet::Hair && !ShadyportStreet::IsHush(Next) && Next[ShadyportStreet::Tips]==Next[ShadyportStreet::Hair]) Next[ShadyportStreet::Tips]=Choice;
        Next[Field]=Choice;
    }
    WearStreet(Next);
}

// Returns false for the animation key.
bool AShadyportGallery::StreetKey(FKey Key)
{
    using namespace StreetPage;
    using ShadyportSfx::EMenu;
    const auto Turn=[this](int32 Pages)
    {
        const auto& List=PagesFor(IsRaven(Street));
        const int32 N=List.Num();
        if (N>1) ShadyportSfx::Menu(this,EMenu::Tab);
        OpenStreetSection(List[(List.IndexOfByKey(StreetSection)+N+Pages)%N]);
    };
    if (Key==EKeys::Escape || Key==EKeys::RightMouseButton)
    {
        ShadyportSfx::Menu(this,EMenu::Back);
        ClearStage();
        SwitchView(EGalleryView::Menu);
    }
    else if (Key==EKeys::Enter)
    {
        const bool bDone=StreetFitting::Save(Street,StreetPieces);
        if (bDone && (Street!=StreetSaved || StreetPieces!=StreetPiecesSaved)) ShadyportSfx::Menu(this,EMenu::Latch);
        if (bDone) { StreetSaved=Street; StreetPiecesSaved=StreetPieces; }
        Status=bDone ? TEXT("Look saved") : TEXT("Could not save the look");
    }
    else if (Key==EKeys::Z)
    {
        if (StreetHistory.IsEmpty() || !StreetRig) return true;
        const auto Previous=StreetHistory.Pop();
        ShadyportSfx::Menu(this,EMenu::Back);
        const bool bChangedBase=Street[Sex]!=Previous.Look[Sex];
        Street=Previous.Look;
        const bool bReframe=StreetSection==Clothing && (StreetPieces==StreetFitting::Wave || Previous.Pieces==StreetFitting::Wave);
        StreetPieces=Previous.Pieces;
        Status.Reset();
        ShadyportStreet::Apply(*StreetRig,Street);
        StreetFitting::Dress(*StreetRig,Street,StreetPieces);
        if (!StreetPage::PagesFor(StreetPage::IsRaven(Street)).Contains(StreetSection)) OpenStreetSection(StreetPage::Characters);
        else if (bReframe || bChangedBase) FrameStreet();
        else HangStreet();
    }
    else if (Key==EKeys::BackSpace) WearStreet(StreetSaved,StreetPiecesSaved);
    else if (Key==EKeys::Tab) Turn(IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift) ? -1 : 1);
    else if (Key==EKeys::Q || Key==EKeys::E)
    {
        Yaw+=Key==EKeys::Q ? 45 : -45;
        ShadyportSfx::Menu(this,EMenu::Value);
    }
    else if (Key==EKeys::MouseScrollUp || Key==EKeys::MouseScrollDown)
    {
        // On the wall the wheel goes through the photographs.
        if (Listed(StreetSection)) return StreetKey(Key==EKeys::MouseScrollUp ? EKeys::Left : EKeys::Right);
        const bool bBody=StreetSection==Characters;
        Zoom=FMath::Clamp(Key==EKeys::MouseScrollUp ? Zoom/1.12 : Zoom*1.12,bBody ? .35 : .6,bBody ? 1. : 1.4);
        AimStreet(.2f);
    }
    else if ((Key==EKeys::Up || Key==EKeys::Down) && Listed(StreetSection))
    {
        const FPage Page=PageOf(StreetSection,Street,StreetPieces);
        const int32 At=Page.Picks.IndexOfByPredicate([](const FPick& Pick){ return Pick.bOn; }),Last=Page.Picks.Num()-1;
        int32 Next=At+(Key==EKeys::Up ? -PhotoColumns : PhotoColumns);
        // The last row is short: from the column without a photograph below, go to the last one.
        if (Next>Last && At/PhotoColumns<Last/PhotoColumns) Next=Last;
        if (At!=INDEX_NONE && Page.Picks.IsValidIndex(Next)) WearStreet(Page.Picks[Next].Next);
    }
    else if (Key==EKeys::Up || Key==EKeys::Down)
    {
        if (StreetSection==Tattoos && RavenArmAvailable() && (StreetArea==4)==(Key==EKeys::Up))
        {
            StreetArea=Key==EKeys::Up ? INDEX_NONE : 4;
            FrameStreet();
            return true;
        }
        Turn(Key==EKeys::Up ? -1 : 1);
        if (StreetSection==Tattoos && RavenArmAvailable() && Key==EKeys::Up) { StreetArea=4; FrameStreet(); }
    }
    else if (Key==EKeys::Left || Key==EKeys::Right)
    {
        if (StreetSection==Haircut && (IsRaven(Street) || HushAvailable()))
        {
            const auto& Choices=HairChoices(IsRaven(Street));
            const int32 I=Choices.IndexOfByKey(CurrentHair(Street));
            WearStreet(SelectHair(Street,Choices[(I+Choices.Num()+(Key==EKeys::Left ? -1 : 1))%Choices.Num()]));
            return true;
        }
        if (const auto List=HushFaceList(StreetSection,Street); !List.IsEmpty())
        {
            const int32 N=List.Num()+1,Now=FMath::Clamp(Street[Main[StreetSection]],0,N-1);
            ChooseStreet(Main[StreetSection],(Now+N+(Key==EKeys::Left ? -1 : 1))%N);
            return true;
        }
        if (HushSkinPage(StreetSection,Street))
        {
            const int32 Now=FMath::Max(0,MakeArrayView(SkinOrder).Find(Street[Skin]));
            ChooseStreet(Skin,SkinOrder[(Now+HushSkinTones+(Key==EKeys::Left ? -1 : 1))%HushSkinTones]);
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
            const int32 N=Limit(Field,Street[Sex]);
            if (N>0) ChooseStreet(Field,(Street[Field]+N+Step)%N);
            return true;
        }
        const bool bInk=StreetSection==Tattoos;
        const int32 N=bInk ? InkSets : HeroCount();
        if (!N) return true;
        auto Try=[&](int32 I){ auto Next=Street; if (bInk) InkSet(Next,I); else Next=Preset(HeroAt(I),StreetSaved); return Next; };
        int32 Now=0;
        while (Now<N && (bInk ? Try(Now)!=Street : !Selected(Street,HeroAt(Now)))) ++Now;
        WearStreet(Try(Now==N ? 0 : (Now+N+Step)%N));
    }
    else if (Key==EKeys::R) FrameStreet();
    else return false;
    return true;
}

int32 UShadyportGalleryUI::PaintStreet(const AShadyportGallery& P,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer) const
{
    using namespace StreetPage;
    using ShadyportHaze::RGB;
    const auto Size=G.GetLocalSize();
    const ShadyportDrumMenu::FPen D(G,Out,Layer,FMath::Max(.01f,float(FMath::Min(Size.X/1280.,Size.Y/720.))),nullptr);
    const float Ex=D.Origin.X/D.S,Ey=D.Origin.Y/D.S;
    const FLinearColor Gold=ShadyportDrumMenu::Gold,White=FLinearColor::White,GoldInk=RGB(0x140F04),Dark=RGB(0x0B0F16,.88f),
        Raised=RGB(0x1D2430,.94f),Soft=RGB(0xCFD5DC),Quiet=RGB(0xC6CFD9);
    constexpr auto LabelFace=ShadyportType::EFace::Label;
    const auto Hot=[&](float X,float Y,float Wide,float High){ return ShadyportHaze::In(HoverPos,X,Y,Wide,High); };
    const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
    const auto Capitals=[](const FString& Source){ return ShadyportType::Upper(ShadyportText::Show(Source)); };
    // Condensed face, Px high. Align is 0 from the left, .5 centred and 1 to the right of X. Returns the width.
    const auto Say=[&](float X,float Mid,float Px,const FString& Text,FLinearColor Colour,float Align=0,bool bItalic=false,bool bShadow=false,float Limit=0,float Angle=0)
    {
        FSlateFontInfo Font=ShadyportType::Font(LabelFace,Px*.75f/ShadyportType::Fit(LabelFace));
        if (bItalic) Font.SkewAmount=.2f;
        const FVector2f Ext(Measure->Measure(Text,Font));
        const float K=Limit>0 && Ext.X>Limit ? Limit/Ext.X : 1.f;
        const auto Put=[&](FVector2f Offset,FLinearColor C)
        {
            const FVector2f At=D.Origin+(FVector2f(X-Ext.X*K*Align,Mid-Ext.Y*K*.5f)+Offset)*D.S;
            FSlateDrawElement::MakeText(Out,++Layer,G.ToPaintGeometry(Ext,FSlateLayoutTransform(D.S*K,At),FSlateRenderTransform(FQuat2D(Angle)),FVector2f(.5f,.5f)),
                Text,Font,ESlateDrawEffect::None,C);
        };
        if (bShadow) Put(FVector2f(1,2),RGB(0x02060A,.6f*Colour.A));
        Put(FVector2f::ZeroVector,Colour);
        return Ext.X*K;
    };
    // The slanted segment of the tabs, the choices and the save button.
    const auto Slab=[&](float X,float Y,float Wide,float High,FLinearColor Colour)
    {
        const float K=High*.1247f;
        D.Shape({{X+K,Y},{X+Wide+K,Y},{X+Wide-K,Y+High},{X-K,Y+High}},Colour,Colour);
    };
    // A key and what it does, beside the thing it controls.
    const auto Key=[&](float X,float Mid,const TCHAR* Name,const TCHAR* Does,bool bOver)
    {
        const float Wide=Say(X,Mid,14.3f,Name,White,0,false,true);
        D.Note(X+Wide+7,Mid,14.25f,Does,bOver ? Gold : Quiet,0,false,true);
    };

    const int32 Section=P.StreetSection;
    const bool bRaven=IsRaven(P.Street);
    const float Arrived=P.WardrobeSet ? ShadyportDrumMenu::Smooth(P.WardrobeSet->Arrival(),.72f,1.f) : 1.f;
    D.Shade(-Ex,-Ey,384+Ex,720+2*Ey,RGB(0x060A12,.72f),RGB(0x060A12,0),true);
    D.Shade(-Ex,-Ey,1280+2*Ex,173+Ey,RGB(0x060A12,.66f),RGB(0x060A12,0));

    // The names go on the white strip of the photographs and on the tape of the palettes. The chosen ones are ringed in gold.
    const FPage Page=PageOf(Section,P.Street,P.StreetPieces);
    const float Near=Arrived*(1-ShadyportDrumMenu::Smooth(float(FMath::Abs(1-P.Zoom)),.04f,.10f));
    const auto Along=[&](FVector2D From,FVector2D To,float Px,const FString& Text,FLinearColor Colour)
    {
        const FVector2D Middle=(From+To)*.5;
        Say(float(Middle.X),float(Middle.Y),Px,Capitals(Text),Colour.CopyWithNewOpacity(Near),.5f,false,false,float((To-From).Size()),float(FMath::Atan2(To.Y-From.Y,To.X-From.X)));
    };
    if (P.WardrobeSet && Near>.01f)
    {
        for (int32 I=0;I<Page.Picks.Num();++I)
        {
            FVector2D C[4];
            if (!P.WardrobeSet->Corners(I,C)) continue;
            const FVector2D From=FMath::Lerp(C[0],C[3],.905),To=FMath::Lerp(C[1],C[2],.905);
            Along(FMath::Lerp(From,To,.04),FMath::Lerp(From,To,.96),13.8f,Page.Picks[I].Name,RGB(0x17130C));
            if (!Page.Picks[I].bOn) continue;
            TArray<FVector2f> Ring;
            for (int32 K=0;K<6;++K) Ring.Add(FVector2f(C[K%4]));
            D.Line(MoveTemp(Ring),Gold.CopyWithNewOpacity(Near),3.f);
        }
        for (int32 I=0;I<Page.Palettes.Num();++I)
        {
            const FPalette& Palette=Page.Palettes[I];
            FVector2D From,To;
            if (!P.WardrobeSet->Spot(I,FVector2D(48,23),From) || !P.WardrobeSet->Spot(I,FVector2D(182,19.3),To)) continue;
            Along(From,To,15,Palette.Name,RGB(0x17130C));
            for (int32 K=0;K<Palette.Paints.Num();++K)
            {
                const FVector2D Well(Wells[K][0],Wells[K][1]);
                FVector2D Middle;
                if (!P.WardrobeSet->Spot(I,Well,Middle)) continue;
                const bool bOn=P.Street[Palette.Field]==K;
                if (!bOn && FVector2D::Distance(HoverPos,Middle)>WellRadius) continue;
                TArray<FVector2f> Ring;
                for (int32 A=0;A<=32;++A)
                {
                    FVector2D Point=Middle;
                    P.WardrobeSet->Spot(I,Well+FVector2D(FMath::Cos(A*UE_PI/16),FMath::Sin(A*UE_PI/16))*WellRadius,Point);
                    Ring.Add(FVector2f(Point));
                }
                D.Line(MoveTemp(Ring),(bOn ? Gold : White).CopyWithNewOpacity(Near),bOn ? 3.2f : 2.f);
            }
        }
    }

    Say(Left,50,37.6f,ShadyportText::Show(TEXT("WARDROBE")),White,0,true,true);
    for (int32 I=0;I<HeroCount();++I)
    {
        const float X=Left+4+I*HeroStep;
        const bool bOn=Selected(P.Street,HeroAt(I));
        Slab(X,HeroY,HeroW,HeroH,bOn ? Gold : Hot(X,HeroY,HeroW,HeroH) ? Raised : Dark);
        Say(X+HeroW*.5f,HeroY+HeroH*.5f,17.9f,Capitals(HeroName(HeroAt(I))),bOn ? GoldInk : Soft,.5f,true);
    }

    const auto& Pages=PagesFor(bRaven);
    for (int32 I=0;I<Pages.Num();++I)
    {
        const float Y=IconY+I*IconStep;
        const bool bOn=Pages[I]==Section,bOver=Hot(Left,Y,IconSide,IconSide);
        D.Box(Left,Y,IconSide,IconSide,bOn ? Gold : bOver ? Raised : Dark);
        constexpr float Drawn=25.6f;
        for (const auto& Stroke : WardrobeIcons::Strokes())
        {
            if (Stroke.Icon!=Icon(Pages[I])) continue;
            TArray<FVector2f> Points=Stroke.Points;
            for (FVector2f& Point : Points) Point=FVector2f(Left+(IconSide-Drawn)*.5f,Y+(IconSide-Drawn)*.5f)+Point*(Drawn/24);
            D.Line(MoveTemp(Points),bOn ? GoldInk : bOver ? White : Soft,2.f);
        }
    }
    if (Pages.Num()>1) Say(Left+IconSide*.5f,IconY+Pages.Num()*IconStep+8,14.3f,TEXT("Tab"),Quiet,.5f,false,true);

    Say(Grid,HeadMid,20,Capitals(Names[Section]),White,0,true,true);
    int32 At=0,Total=0;
    if (Ordinal(Section,P.Street,At,Total))
    {
        D.Chevron(GridRight-5,HeadMid,1,Hot(GridRight-18,HeadMid-14,26,28) ? Gold : White);
        Say(GridRight-44,HeadMid,16.8f,FString::Printf(TEXT("%d / %d"),At+1,Total),Quiet,.5f,false,true);
        D.Chevron(GridRight-83,HeadMid,-1,Hot(GridRight-96,HeadMid-14,26,28) ? Gold : White);
    }

    if (Page.Note) D.Note(Grid+48,331,15,Page.Note,Quiet.CopyWithNewOpacity(Near),0,false,true);
    // The names of the sections come out over the page.
    for (int32 I=0;I<Pages.Num();++I)
    {
        const float Y=IconY+I*IconStep;
        if (Pages[I]==Section || !Hot(Left,Y,IconSide,IconSide)) continue;
        const FString Name=Capitals(Names[Pages[I]]);
        const float Wide=ShadyportDrumMenu::FPen::Width(Name,15.2f/ShadyportType::Fit(LabelFace));
        D.Box(Left+IconSide+7,Y+8,Wide+20,28,RGB(0x0B0F16,.96f));
        Say(Left+IconSide+17,Y+22,15.2f,Name,White);
    }

    // The turning mark: an arrow around the feet, with the key at each end.
    if (P.StreetRig && P.WardrobeSet && Arrived>.01f)
    {
        const FVector2f Centre=TurnAt(*P.WardrobeSet);
        TArray<FVector2f> Arc;
        for (int32 I=0;I<=16;++I)
        {
            const float A=FMath::DegreesToRadians(22.f+I*8.5f);
            Arc.Add(Centre+FVector2f(FMath::Cos(A)*(TurnWide-18),FMath::Sin(A)*13));
        }
        const FVector2f E=Arc[0],Q=Arc.Last();
        const bool bQ=Hot(Centre.X-TurnWide-16,Centre.Y-18,34,36),bE=Hot(Centre.X+TurnWide-18,Centre.Y-18,34,36);
        const FLinearColor Mark=White.CopyWithNewOpacity(.62f*Arrived);
        D.Line(MoveTemp(Arc),Mark,2.f);
        D.Line({Q+FVector2f(-1,7),Q,Q+FVector2f(8,1)},Mark,2.f);
        D.Line({E+FVector2f(1,7),E,E+FVector2f(-8,1)},Mark,2.f);
        Say(Centre.X-TurnWide,Centre.Y,15.5f,TEXT("Q"),(bQ ? Gold : White).CopyWithNewOpacity(Arrived),.5f,false,true);
        Say(Centre.X+TurnWide,Centre.Y,15.5f,TEXT("E"),(bE ? Gold : White).CopyWithNewOpacity(Arrived),.5f,false,true);
    }

    const bool bDirty=P.Street!=P.StreetSaved || P.StreetPieces!=P.StreetPiecesSaved;
    Slab(SaveX,SaveY,SaveW,SaveH,!bDirty ? Dark : Hot(SaveX,SaveY,SaveW,SaveH) ? RGB(0xFFD152) : Gold);
    if (bDirty)
    {
        const FString Text=Capitals(TEXT("Save look"));
        constexpr float Cap=44;
        const float Wide=FMath::Min(ShadyportDrumMenu::FPen::Width(Text,20/ShadyportType::Fit(LabelFace)),SaveW-Cap-34);
        const float X=SaveX+(SaveW-Wide-Cap-11)*.5f,Mid=SaveY+SaveH*.5f;
        D.Box(X,Mid-10,Cap,20,GoldInk);
        Say(X+Cap*.5f,Mid,13.8f,TEXT("ENTER"),Gold,.5f);
        Say(X+Cap+11,Mid,20,Text,GoldInk,0,true,false,Wide);
    }
    else Say(SaveX+SaveW*.5f,SaveY+SaveH*.5f,20,Capitals(TEXT("Look saved")),RGB(0x8F99A5),.5f,true,false,SaveW-30);
    if (!P.StreetHistory.IsEmpty()) Key(SaveX+6,UndoY+12,TEXT("Z"),TEXT("Undo"),Hot(SaveX,UndoY,110,24));
    // The button already says that the look was saved.
    if (!P.Status.IsEmpty() && P.Status!=TEXT("Look saved"))
        D.Note(SaveX+6,UndoY-14,15,P.Status.Contains(TEXT("_")) ? FString(TEXT("In motion")) : P.Status,Gold,SaveW,false,true);
    Key(Left,Bottom,TEXT("Esc"),TEXT("Back"),Hot(Left-8,Bottom-16,110,32));

    // The picture opens from black while the lamps and the photographs arrive.
    if (P.WardrobeSet)
        if (const float Black=1-ShadyportDrumMenu::Smooth(P.WardrobeSet->Age(),.05f,.4f); Black>.005f)
            D.Box(-Ex,-Ey,1280+2*Ex,720+2*Ey,FLinearColor(0,0,0,Black));
    return Layer;
}

// Returns true when the click belongs to the page. Elsewhere it starts a rotation.
bool UShadyportGalleryUI::StreetClick(AShadyportGallery& P,FVector2D V)
{
    using namespace StreetPage;
    const auto Hit=[&](float X,float Y,float Wide,float High){ return ShadyportHaze::In(V,X,Y,Wide,High); };
    const auto Press=[&](FKey Key){ P.Action(Key); return true; };
    const int32 Section=P.StreetSection;
    if (Hit(Left-8,Bottom-16,110,32)) return Press(EKeys::Escape);
    if (Hit(SaveX,SaveY,SaveW,SaveH)) return Press(EKeys::Enter);
    if (!P.StreetHistory.IsEmpty() && Hit(SaveX,UndoY,110,24)) return Press(EKeys::Z);
    int32 At=0,Total=0;
    if (Ordinal(Section,P.Street,At,Total))
    {
        if (Hit(GridRight-96,HeadMid-14,26,28)) return Press(EKeys::Left);
        if (Hit(GridRight-18,HeadMid-14,26,28)) return Press(EKeys::Right);
    }
    if (P.StreetRig && P.WardrobeSet)
    {
        const FVector2f Centre=TurnAt(*P.WardrobeSet);
        if (Hit(Centre.X-TurnWide-16,Centre.Y-18,34,36)) return Press(EKeys::Q);
        if (Hit(Centre.X+TurnWide-18,Centre.Y-18,34,36)) return Press(EKeys::E);
    }
    for (int32 I=0;I<HeroCount();++I)
        if (Hit(Left+4+I*HeroStep,HeroY,HeroW,HeroH))
        {
            if (!Selected(P.Street,HeroAt(I))) P.WearStreet(Preset(HeroAt(I),P.StreetSaved));
            return true;
        }
    const auto& Pages=PagesFor(IsRaven(P.Street));
    for (int32 I=0;I<Pages.Num();++I)
        if (Hit(Left,IconY+I*IconStep,IconSide,IconSide))
        {
            if (Pages[I]!=Section) ShadyportSfx::Menu(&P,ShadyportSfx::EMenu::Tab);
            P.OpenStreetSection(Pages[I]);
            return true;
        }
    if (!P.WardrobeSet || !P.WardrobeSet->Settled() || FMath::Abs(1-P.Zoom)>.08) return false;
    const FPage Page=PageOf(Section,P.Street,P.StreetPieces);
    for (int32 I=0;I<Page.Palettes.Num();++I)
        for (int32 K=0;K<Page.Palettes[I].Paints.Num();++K)
        {
            FVector2D Middle;
            if (!P.WardrobeSet->Spot(I,FVector2D(Wells[K][0],Wells[K][1]),Middle) || FVector2D::Distance(V,Middle)>WellRadius) continue;
            P.ChooseStreet(Page.Palettes[I].Field,K);
            return true;
        }
    if (const int32 Photo=P.WardrobeSet->PhotoAt(V); Page.Picks.IsValidIndex(Photo))
    {
        const FPick& Pick=Page.Picks[Photo];
        if (Pick.Open!=INDEX_NONE)
        {
            ShadyportSfx::Menu(&P,ShadyportSfx::EMenu::Tab);
            P.OpenStreetSection(Pick.Open);
            return true;
        }
        P.WearStreet(Pick.Next,Pick.Pieces);
        if (Pick.Area!=SameArea && P.StreetArea!=Pick.Area) { P.StreetArea=Pick.Area; P.FrameStreet(); }
        return true;
    }
    return false;
}
