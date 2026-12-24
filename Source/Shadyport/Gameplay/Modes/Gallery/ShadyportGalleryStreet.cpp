#include "ShadyportGallery.h"
#include "ShadyportFitting.h"
#include "ShadyportDrumMenu.h"
#include "ShadyportStreet.h"
#include "ShadyportRavenPaint.h"
#include "ShadyportRavenScars.h"
#include "ShadyportSfx.h"
#include "ShadyportWardrobeIcons.h"
#include "ShadyportWardrobeSet.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"

// Page of the Wardrobe: the street characters and everything that can be changed on them.
// What changes the look is a photograph on the wall. A colour is paint on a palette (UI/ShadyportWardrobeSet.cpp).
// Units are 1280 by 720.
namespace StreetPage
{
    using namespace ShadyportStreet;
    enum ESection : int32 { Characters, Physique, Faces, Haircut, BeardCut, Paint, Scars, Tattoos, Clothing, FaceInk, Sections };
    const TCHAR* const Names[Sections]={TEXT("Full look"),TEXT("Body"),TEXT("Face"),TEXT("Hair"),TEXT("Beard"),TEXT("Makeup"),TEXT("Marks"),TEXT("Body tattoos"),TEXT("Clothing"),TEXT("Face tattoos")};
    // The field that Left and Right go through in each section.
    constexpr int32 Main[Sections]={INDEX_NONE,Body,Face,Cut,Beard,Makeup,Mark,INDEX_NONE,INDEX_NONE,INDEX_NONE};
    constexpr float Left=38.4f, Right=1241.6f, Bottom=676;
    // The two characters side by side, in centimetres, and the middle of the pair in the picture.
    constexpr double PairSide=42, PairMiddle=905;
    // Raven stands on the left and Hush on the right.
    double SideOf(int32 Card) { return Card ? -PairSide : PairSide; }
    constexpr float IconY=160.6f, IconSide=44, IconStep=49.1f;
    constexpr float Grid=104, GridRight=567, HeadMid=144;
    constexpr float UndoW=110, UndoX=Right-UndoW, UndoY=621, TurnWide=84;
    constexpr int32 PhotoColumns=4;

    bool IsRaven(const FLook& Look) { return Look[Sex]==1; }

    // A zone of the body tattoos: its photographs, its designs and the camera that shows it.
    // Eye and Aim are fractions of her height. Across leaves the photographs clear of the arms.
    struct FZone { const TCHAR* Name; const TCHAR* Print; const TCHAR* Designs[ZoneTattoos]; double Turn,Far,Eye,Aim,Angle,Across; };
    const FZone ZoneList[EZone::Count]={
        {TEXT("Left arm"),TEXT("InkArmL"),{TEXT("Koi"),TEXT("Roses"),TEXT("Cards"),TEXT("Geometric"),TEXT("Octopus")},56,230,.74,.695,32,830},
        {TEXT("Right arm"),TEXT("InkArmR"),{TEXT("Dragon"),TEXT("Clockwork"),TEXT("Tiger"),TEXT("Mandalas"),TEXT("Flames")},-56,230,.74,.695,32,1110},
        {TEXT("Left leg"),TEXT("InkLegL"),{TEXT("Lighthouse"),TEXT("Skull"),TEXT("Scorpion"),TEXT("Tribal"),TEXT("Revolver")},48,230,.26,.23,30,850},
        {TEXT("Right leg"),TEXT("InkLegR"),{TEXT("Cobra"),TEXT("Skyline"),TEXT("Compass"),TEXT("Mantis"),TEXT("Triangles")},-48,230,.26,.23,30,1030},
        {TEXT("Torso"),TEXT("InkTorso"),{TEXT("Chandelier"),TEXT("Sacred heart"),TEXT("Wolf"),TEXT("Swallows"),TEXT("Snake and dagger")},0,230,.64,.632,30,1040},
        {TEXT("Lower back"),TEXT("InkBack"),{TEXT("Phoenix"),TEXT("Samurai"),TEXT("Moon phases"),TEXT("Tree"),TEXT("Reaper")},180,230,.64,.632,30,1040},
        {TEXT("Neck"),TEXT("InkNeck"),{TEXT("Rose"),TEXT("Moth"),TEXT("Razors"),TEXT("Panther"),TEXT("Lace")},50,195,.91,.90,24,970},
        {TEXT("Head"),TEXT("InkHead"),{TEXT("Mandala"),TEXT("Web"),TEXT("Crow"),TEXT("Circuit"),TEXT("Centipede")},90,195,.99,.965,28,930},
        {TEXT("Left hand"),TEXT("InkHandL"),{TEXT("Eye"),TEXT("Bones"),TEXT("Web"),TEXT("Mandala"),TEXT("Rose")},78,230,.60,.565,22,1120},
        {TEXT("Right hand"),TEXT("InkHandR"),{TEXT("Eye"),TEXT("Bones"),TEXT("Web"),TEXT("Mandala"),TEXT("Rose")},-75,230,.60,.565,22,880}};
    const TCHAR* const FaceNames[FaceTattoos]={TEXT("Dagger"),TEXT("Moon"),TEXT("Spider"),TEXT("Rose"),TEXT("Ornament"),TEXT("Spade"),TEXT("Stars"),TEXT("Tears"),TEXT("Chin lines")};
    // Hush has his own designs. The shirt covers his chest and back.
    const FZone HushZones[EZone::Count]={
        {TEXT("Left arm"),TEXT("InkArmL"),{TEXT("Samurai"),TEXT("Skulls and smoke"),TEXT("Bank robbery"),TEXT("Black waves"),TEXT("Forest wolf")},56,230,.74,.695,32,830},
        {TEXT("Right arm"),TEXT("InkArmR"),{TEXT("Eagle and snake"),TEXT("Engine"),TEXT("Longship"),TEXT("Steel and cables"),TEXT("Chess")},-56,230,.74,.695,32,1110},
        {TEXT("Left leg"),TEXT("InkLegL"),{TEXT("Sailing ship"),TEXT("Lantern"),TEXT("Shark"),TEXT("Broken chain"),TEXT("Money roses")},48,230,.26,.23,30,850},
        {TEXT("Right leg"),TEXT("InkLegR"),{TEXT("Gorilla"),TEXT("Drift"),TEXT("Boxing gloves"),TEXT("Crocodile"),TEXT("Wire and blades")},-48,230,.26,.23,30,1030},
        {nullptr,nullptr,{},0,0,0,0,0,0},
        {nullptr,nullptr,{},0,0,0,0,0,0},
        {TEXT("Neck"),TEXT("InkNeck"),{TEXT("Winged skull"),TEXT("Bunch of keys"),TEXT("Wolf"),TEXT("Falcon"),TEXT("Chain")},50,195,.91,.90,24,970},
        {TEXT("Head"),TEXT("InkHead"),{TEXT("Rattlesnake"),TEXT("Skull"),TEXT("Eagle"),TEXT("Flames"),TEXT("Barbed wire")},90,195,.99,.965,28,930},
        {TEXT("Left hand"),TEXT("InkHandL"),{TEXT("Skull"),TEXT("Broken watch"),TEXT("Scorpion"),TEXT("Padlock"),TEXT("Lion")},78,230,.60,.565,22,1120},
        {TEXT("Right hand"),TEXT("InkHandR"),{TEXT("Skull"),TEXT("Broken watch"),TEXT("Scorpion"),TEXT("Padlock"),TEXT("Lion")},-75,230,.60,.565,22,880}};
    const TCHAR* const HushFaceNames[FaceTattoos]={TEXT("Lightning"),TEXT("Crown"),TEXT("Blade"),TEXT("Bones"),TEXT("Skull"),TEXT("Wire"),TEXT("Dice"),TEXT("Web"),TEXT("Bullet")};
    const FZone& ZoneOf(const FLook& Look,int32 Zone) { return (IsRaven(Look) ? ZoneList : HushZones)[Zone]; }
    bool HasInk(const FLook& Look) { return IsRaven(Look) ? RavenTattoosAvailable() : HushTattoosAvailable(); }
    // The turn that shows the design. Two of the head are behind, and the lace is in front.
    double ZoneTurn(const FLook& Look,int32 Zone)
    {
        const int32 Design=Look[BodyInk+Zone];
        if (!IsRaven(Look)) return HushZones[Zone].Turn;
        if (Zone==EZone::Head && (Design==1 || Design==4)) return 180;
        return Zone==EZone::Neck && Design==5 ? 0 : ZoneList[Zone].Turn;
    }
    bool InZone(int32 Section,const FLook& Look,int32 Area) { return Section==Tattoos && HasInk(Look) && Area>=0 && Area<EZone::Count && ZoneOf(Look,Area).Name; }
    FLook SelectFace(FLook Look,int32 Design)
    {
        for (int32 I=FaceTattoo;I<Count;++I) if (Look[I]==Design) { Look[I]=0; return Look; }
        for (int32 I=FaceTattoo;I<Count;++I) if (!Look[I]) { Look[I]=Design; break; }
        return Look;
    }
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
            if (RavenFacesAvailable()) Result.Add(Faces);
            Result.Add(Haircut);
            if (RavenLayersAvailable()) Result.Append({Scars,Paint});
            if (RavenTattoosAvailable()) Result.Insert({FaceInk,Tattoos},Result.Num()-2);
            if (StreetFitting::Installed()) Result.Add(Clothing);
            return Result;
        }();
        return Pages;
    }
    const TArray<int32>& PagesFor(bool Raven)
    {
        static const TArray<int32> His=[]{
            // The order of Raven, with the beard after the hair.
            TArray<int32> Result={Characters};
            if (HushTypesAvailable()) Result.Add(Faces);
            if (HairChoices(false).Num()>1) Result.Add(Haircut);
            if (HushFaceAvailable()) Result.Add(BeardCut);
            if (HushTattoosAvailable()) Result.Append({FaceInk,Tattoos});
            if (HushScarsAvailable()) Result.Add(Scars);
            if (StreetFitting::Installed()) Result.Add(Clothing);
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
    // The beards or the scars of Hush. Empty in any other section.
    TConstArrayView<FOption> HushFaceList(int32 Section,const FLook& Look)
    {
        if (IsRaven(Look)) return {};
        if (Section==BeardCut && HushFaceAvailable()) return HushBeards;
        if (Section==Scars && HushScarsAvailable()) return HushScars;
        return {};
    }
    // The skin tones from light to dark. The first value is the look he starts with.
    bool HushFacePage(int32 Section,const FLook& Look) { return Section==Faces && !IsRaven(Look) && HushTypesAvailable(); }
    // A face comes with the skin of its photograph. The palette changes it afterwards.
    FLook SelectType(FLook Look,int32 Type)
    {
        constexpr int32 TypeSkins[HushFaceCount]={0,3,1,4,5,7,1,6};
        Look[Face]=Type;
        Look[Skin]=TypeSkins[Type];
        return Look;
    }
    bool HushClose(int32 Section,const FLook& Look) { return HushFacePage(Section,Look) || !HushFaceList(Section,Look).IsEmpty() || (Section==FaceInk && !IsRaven(Look) && HushTattoosAvailable()); }
    // Every choice is worn and kept at once.
    void Keep(const FLook& Look,int32 Pieces,FString& Status)
    {
        if (!StreetFitting::Save(Look,Pieces)) Status=TEXT("Could not save the look");
    }

    // The strands catch more light than their base colour, so the box is brighter.
    FLinearColor HushSwatch(int32 Field,int32 Choice)
    {
        const FLinearColor C=HushTone(Field,Choice);
        return (C*(Field==Hair || Field==Tips ? 1.7f : Field==Eyes ? 1.5f : Field==Brows ? 1.4f : 1.f)).GetClamped();
    }
    FLinearColor RavenSwatch(int32 Field,int32 Choice) { return (RavenTone(Field,Choice)*(Field==Hair || Field==Tips ? 1.7f : Field==Eyes ? 1.5f : 1.4f)).GetClamped(); }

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
            case FaceInk: return WardrobeIcons::FaceTattoos;
            case Clothing: return WardrobeIcons::Clothing;
            default: return WardrobeIcons::Look;
        }
    }

    // One photograph and the look it leads to.
    constexpr int32 SameArea=-2;
    struct FPick { FString Name,Print; FLook Next; int32 Pieces=INDEX_NONE; bool bOn=false,bFull=false; int32 Area=SameArea,Open=INDEX_NONE; };
    // A palette. Each well is one value of the field.
    struct FPalette { int32 Field; const TCHAR* Name; FString File; TArray<FLinearColor> Paints; FVector2D At; };
    struct FPage { TArray<FPick> Picks; TArray<FPalette> Palettes; const TCHAR* Note=nullptr; float NoteY=331; };

    // The pictures of the palettes were made with these places: the wells, and the tape with the name.
    constexpr float WellRadius=21.5f;
    constexpr float Wells[][2]={{35,69.2f},{87.5f,62.8f},{140,62.7f},{192.5f,68.7f},{39,115.6f},{91.5f,113.2f},{144,113.4f},{196.5f,116},
        {35,166.9f},{87.5f,164.3f},{140,164.3f},{192.5f,166.7f},{39,217.6f},{91.5f,215.2f}};
    // The wide board of the hair, for more than fourteen colours, and of the brows of Hush.
    constexpr float WideWells[][2]={
        {29,62},{67.6f,59.8f},{106.2f,58.4f},{144.8f,58},{183.4f,58.4f},{222,59.8f},{260.6f,62},
        {29,97.1f},{67.6f,96.2f},{106.2f,95.7f},{144.8f,95.5f},{183.4f,95.7f},{222,96.2f},{260.6f,97.1f},
        {29,134.6f},{67.6f,133.7f},{106.2f,133.2f},{144.8f,133},{183.4f,133.2f},{222,133.7f},{260.6f,134.6f},
        {29,172.1f},{67.6f,171.2f},{106.2f,170.7f},{144.8f,170.5f}};
    bool Wide(const FPalette& Palette) { return Palette.Paints.Num()>int32(UE_ARRAY_COUNT(Wells)) || Palette.Paints.Num()==HushBrowColours || Palette.File.EndsWith(TEXT("Wide")); }
    FVector2D BoardSize(const FPalette& Palette) { return Wide(Palette) ? FVector2D(290,Palette.Paints.Num()<=HushBrowColours ? 175 : 250) : FVector2D(230,Palette.Paints.Num()>7 ? 312 : 208); }
    FVector2D WellAt(const FPalette& Palette,int32 K) { const auto& W=Wide(Palette) ? WideWells[K] : Wells[K]; return FVector2D(W[0],W[1]); }
    float WellSize(const FPalette& Palette) { return Wide(Palette) ? 16.5f : WellRadius; }

    // Files are <Hush or Raven><section><place in the list>, so a new photograph only replaces its file.
    FPage PageOf(int32 Section,const FLook& Look,int32 Pieces,int32 Area=INDEX_NONE)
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
        const auto Mix=[&](int32 Field,const TCHAR* Name,const TCHAR* File,int32 N,float Y,TFunctionRef<FLinearColor(int32)> Colour,float X=735)
        {
            FPalette& Palette=Page.Palettes.Add_GetRef({Field,Name,File,{},FVector2D(X,Y)});
            for (int32 I=0;I<FMath::Min(N,int32(UE_ARRAY_COUNT(WideWells)));++I) Palette.Paints.Add(Colour(I));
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
        else if (HushFacePage(Section,Look))
        {
            // The space at the end gives the names their masculine form in Portuguese.
            static const TCHAR* const Models[HushFaceCount]={TEXT("European "),TEXT("Mediterranean "),TEXT("Asian "),TEXT("Latino"),TEXT("Polynesian "),TEXT("African "),TEXT("Slavic "),TEXT("Caribbean ")};
            for (int32 I=0;I<HushFaceCount;++I) Add(Models[I],TEXT("Face"),I,SelectType(Look,I),Look[Face]==I);
            Mix(Skin,TEXT("SKIN"),TEXT("PaletteHushSkinWide"),HushSkinTones,236,[](int32 I){ return HushSwatch(Skin,I); },745);
            if (HushTattoosAvailable())
            {
                Mix(Eyes,TEXT("EYES"),TEXT("PaletteHushEyesWide"),HushEyeColours,407,[](int32 I){ return HushSwatch(Eyes,I); },745);
                // The first well leaves the brows with the colour of the hair.
                Mix(Brows,TEXT("BROWS"),TEXT("PaletteHushBrows"),HushBrowColours,562,[](int32 I){ return I ? HushSwatch(Brows,I) : FLinearColor(.06f,.045f,.035f); },330);
            }
        }
        else if (bRaven && Section==Faces && RavenFacesAvailable())
        {
            static const TCHAR* const Models[RavenFaceCount]={TEXT("European"),TEXT("Mediterranean"),TEXT("Asian"),TEXT("Latina"),TEXT("Polynesian"),TEXT("African"),TEXT("Slavic"),TEXT("Caribbean")};
            for (int32 I=0;I<RavenFaceCount;++I)
            {
                FLook Next=Look;
                Next[Face]=I;
                Add(Models[I],TEXT("Face"),I,Next,Look[Face]==I);
            }
            // The first well is the skin she comes with.
            Mix(Skin,TEXT("SKIN"),TEXT("PaletteRavenSkin"),Limit(Skin,1),RavenColoursAvailable() ? 252 : 330,[](int32 I){ return I ? Swatch(Skin,I-1) : FLinearColor::FromSRGBColor(FColor(208,160,131)); });
            if (RavenColoursAvailable()) Mix(Eyes,TEXT("EYES"),TEXT("PaletteRavenEyes"),RavenEyeColours,472,[](int32 I){ return RavenSwatch(Eyes,I); });
        }
        else if (bRaven && Section==Scars && RavenScars::Installed())
        {
            for (int32 I=0;I<RavenScars::Choices;++I) Add(RavenScars::Names[I],TEXT("Mark"),I,RavenScars::Select(Look,I),RavenScars::Selected(Look)==I);
        }
        else if (bRaven && Section==Paint && RavenPaint::Installed())
        {
            for (int32 I=RavenPaint::First();I<RavenPaint::Choices;++I)
                Add(RavenPaint::Styles[I-1].Name,TEXT("Makeup"),I,RavenPaint::Select(Look,I),RavenPaint::Selected(Look)==I);
            // A full-colour paint brings its own colours.
            if (Look[Makeup] && !RavenPaint::FullColour(Look))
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
        else if (Section==Tattoos && HasInk(Look))
        {
            const auto Sleeve=[&](int32 Zone){ return bRaven && Zone==EZone::ArmR && RavenArmAvailable() && !Look[HideArm]; };
            if (!InZone(Section,Look,Area))
            {
                // The body, zone by zone, with what each one wears. A photograph opens its zone.
                for (int32 Zone=0;Zone<EZone::Count;++Zone)
                {
                    if (!ZoneOf(Look,Zone).Name) continue;
                    const int32 Design=Look[BodyInk+Zone];
                    FPick& Pick=Add(ZoneOf(Look,Zone).Name,ZoneOf(Look,Zone).Print,Design,Look,Design>0 || Sleeve(Zone));
                    Pick.Area=Zone;
                    if (Sleeve(Zone)) Pick.Print=TEXT("RavenTattoo1");
                }
            }
            else
            {
                const FZone& Zone=ZoneOf(Look,Area);
                for (int32 I=0;I<=ZoneTattoos;++I)
                {
                    FLook Next=Look;
                    Next[BodyInk+Area]=I;
                    if (bRaven && Area==EZone::ArmR) Next[HideArm]=1;
                    Add(I ? Zone.Designs[I-1] : TEXT("None"),Zone.Print,I,Next,Look[BodyInk+Area]==I && !Sleeve(Area));
                }
                if (bRaven && Area==EZone::ArmR && RavenArmAvailable())
                {
                    FLook Next=Look;
                    Next[BodyInk+Area]=0;
                    Next[HideArm]=0;
                    Add(TEXT("Sleeve"),TEXT("Tattoo"),1,Next,Sleeve(Area));
                }
                if (Area==EZone::Head && (bRaven ? !Look[HideHair] && RavenTipsAvailable(Look) : HushTipsAvailable(Look)))
                {
                    Page.Note=TEXT("Seen with shaved hair");
                    Page.NoteY=478;
                }
            }
        }
        else if (Section==FaceInk && HasInk(Look))
        {
            FLook Clean=Look;
            if (bRaven) Clean[HideHeart]=1;
            for (int32 I=FaceTattoo;I<Count;++I) Clean[I]=0;
            const int32 Worn=FaceTattooCount(Look);
            Add(TEXT("None"),TEXT("InkFace"),0,Clean,!Worn);
            const auto Face=[&](const TCHAR* Name,const TCHAR* Set,int32 Number,const FLook& Next,bool bOn)
            { Add(Name,Set,Number,Next,bOn).bFull=!bOn && Worn>=FacePlaces; };
            for (int32 I=1;I<=FaceTattoos;++I)
            {
                bool bOn=false;
                for (int32 J=FaceTattoo;J<Count;++J) bOn|=Look[J]==I;
                Face((bRaven ? FaceNames : HushFaceNames)[I-1],TEXT("InkFace"),I,SelectFace(Look,I),bOn);
            }
            if (bRaven)
            {
                FLook Next=Look;
                Next[HideHeart]=1-Look[HideHeart];
                Face(TEXT("Heart"),TEXT("Tattoo"),0,Next,!Look[HideHeart]);
            }
        }
        if (bRaven && Section==Haircut && RavenColoursAvailable())
        {
            Mix(Hair,TEXT("HAIR COLOUR"),TEXT("PaletteRavenHair24"),RavenHairColours,241,[](int32 I){ return RavenSwatch(Hair,I); },745);
            // The third row of the wall is free on this page.
            Mix(Brows,TEXT("BROWS"),TEXT("PaletteRavenBrows"),RavenBrowColours,562,[](int32 I){ return RavenSwatch(Brows,I); },372);
            if (RavenTipsAvailable(Look))
                Mix(Tips,TEXT("HIGHLIGHTS"),TEXT("PaletteRavenTips"),RavenHairColours+1,498,[&Look](int32 I){ return I ? RavenSwatch(Tips,I) : RavenSwatch(Hair,Look[Hair]); },745);
        }
        if (!bRaven && HushColoursAvailable() && Section==BeardCut)
        {
            // The beard has its own colour. The first well keeps the one of the hair.
            Mix(BeardColor,TEXT("BEARD COLOUR"),TEXT("PaletteHushTips"),HushHairColours+1,570,[&Look](int32 I){ return HushSwatch(Hair,I ? I-1 : Look[Hair]); },440);
        }
        if (!bRaven && HushColoursAvailable() && Section==Haircut)
        {
            const bool bTips=HushTipsAvailable(Look);
            Mix(Hair,TEXT("HAIR COLOUR"),TEXT("PaletteHushHair24"),HushHairColours,bTips ? 241 : 375,[](int32 I){ return HushSwatch(Hair,I); },745);
            if (bTips) Mix(Tips,TEXT("HIGHLIGHTS"),TEXT("PaletteHushTips"),HushHairColours+1,498,[&Look](int32 I){ return I ? HushSwatch(Tips,I) : HushSwatch(Hair,Look[Hair]); },745);
        }
        return Page;
    }
    // One photograph is worn at a time, and the arrows and the wheel go through them.
    bool Listed(int32 Section) { return Section!=Characters && Section!=Tattoos && Section!=FaceInk && Section!=Clothing; }

    // Place of the current choice in a section that is one list, for the counter beside its name.
    bool Ordinal(int32 Section,const FLook& Look,int32 Area,int32& At,int32& N)
    {
        At=INDEX_NONE;
        N=0;
        if (InZone(Section,Look,Area))
        {
            const FPage Page=PageOf(Section,Look,0,Area);
            N=Page.Picks.Num();
            At=Page.Picks.IndexOfByPredicate([](const FPick& Pick){ return Pick.bOn; });
        }
        else if (Section==Haircut)
        {
            const auto& Choices=HairChoices(IsRaven(Look));
            N=Choices.Num();
            At=Choices.IndexOfByKey(CurrentHair(Look));
        }
        else if (const auto List=HushFaceList(Section,Look); !List.IsEmpty()) { N=List.Num()+1; At=Look[Main[Section]]; }
        else if (HushFacePage(Section,Look)) { N=HushFaceCount; At=Look[Face]; }
        else if (IsRaven(Look) && Section==Faces && RavenFacesAvailable()) { N=RavenFaceCount; At=Look[Face]; }
        else if (IsRaven(Look) && Section==Scars && RavenScars::Installed()) { N=RavenScars::Choices; At=RavenScars::Selected(Look); }
        else if (IsRaven(Look) && Section==Paint && RavenPaint::Installed()) { N=RavenPaint::Choices-RavenPaint::First(); At=RavenPaint::Selected(Look)-RavenPaint::First(); }
        return N>1 && At>=0;
    }

    // Where the turning mark of the character sits: at the feet, or low on the picture in a close view.
    FVector2f TurnAt(const AShadyportWardrobeSet& Set)
    {
        FVector2D Middle(960,360),Feet(0,1000);
        Set.Project(Set.Place()+FVector(0,0,120),Middle);
        Set.Project(Set.Place(),Feet);
        return FVector2f(float(Middle.X),float(FMath::Clamp(Feet.Y,600.,double(Bottom)-4)));
    }

    // Which of the two characters is there.
    int32 PersonAt(const AShadyportWardrobeSet& Set,FVector2D At)
    {
        for (int32 Card=0;Card<2;++Card)
        {
            const FVector Stand=AShadyportWardrobeSet::Mark+FVector(0,SideOf(Card),0);
            FVector2D Low,High;
            if (Set.Project(Stand+FVector(0,-PairSide,-8),Low) && Set.Project(Stand+FVector(0,PairSide,192),High) &&
                At.X>=Low.X && At.X<High.X && At.Y>=High.Y && At.Y<=Low.Y) return Card;
        }
        return INDEX_NONE;
    }
}

bool AShadyportGallery::RavenCloseUp() const
{
    using namespace StreetPage;
    if (bFitting && (HushClose(StreetSection,Street) || InZone(StreetSection,Street,StreetArea))) return true;
    return bFitting && IsRaven(Street) && (StreetSection==Faces || StreetSection==Paint ||
        StreetSection==Scars || StreetSection==Haircut || StreetSection==FaceInk || InZone(StreetSection,Street,StreetArea));
}

double AShadyportGallery::StreetSide() const
{
    return StreetOther ? StreetPage::SideOf(StreetPage::IsRaven(Street)) : 0;
}

// Both characters, each with the look it was left with. Nothing is saved here.
void AShadyportGallery::PairStreet()
{
    using namespace StreetPage;
    if (!StreetOther || !StreetRig || !WardrobeSet) return;
    if (ClipIndex>=0)
    {
        ClipIndex=-1;
        // Back to the standing pose that Apply gives a new body.
        if (auto* Idle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle")))
        {
            StreetRig->PlayAnimation(Idle,false);
            StreetRig->Stop();
        }
    }
    const int32 Card=IsRaven(Street);
    if (const FLook Look=LastLook(1-Card); Look!=StreetOtherLook)
    {
        StreetOtherLook=Look;
        ShadyportStreet::Apply(*StreetOther,Look);
        StreetFitting::Dress(*StreetOther,Look,0);
    }
    StreetOther->SetRelativeLocationAndRotation(AShadyportWardrobeSet::Mark+FVector(0,SideOf(1-Card),Card ? 2.4 : 0),FRotator(0,16+90,0));
    StreetOther->SetComponentTickEnabled(true);
    StreetOther->SetVisibility(true,true);
    bStreetPair=true;
    StreetFocus=Card;
    StreetCut=WardrobeSet->Age();
    WardrobeSet->Lead(SideOf(Card),true);
    OpenStreetSection(Characters);
}

// The chosen character becomes the one of the player.
void AShadyportGallery::EnterStreet(int32 Card)
{
    using namespace StreetPage;
    if (!bStreetPair || !StreetOther || !StreetRig || !WardrobeSet) return;
    ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Latch);
    bStreetPair=false;
    const bool bOther=Card!=int32(IsRaven(Street));
    if (bOther)
    {
        Swap(StreetRig,StreetOther);
        Swap(Street,StreetOtherLook);
        StreetPieces=0;
        StreetHistory.Reset();
        StreetOther->AttachToComponent(WardrobeSet->GetRootComponent(),FAttachmentTransformRules::KeepRelativeTransform);
        StreetRig->AttachToComponent(WardrobeSet->Stand(),FAttachmentTransformRules::KeepRelativeTransform);
        StreetRig->SetRelativeLocationAndRotation(FVector::ZeroVector,FRotator(0,90,0));
    }
    StreetOther->SetVisibility(false,true);
    StreetOther->SetComponentTickEnabled(false);
    StreetCut=WardrobeSet->Age();
    WardrobeSet->Lead(SideOf(Card),true);
    OpenStreetSection(Characters);
    if (bOther) Keep(Street,StreetPieces,Status);
}

// The lamps go to the character the player looks at.
void AShadyportGallery::FocusStreet(int32 Card)
{
    if (!bStreetPair || !WardrobeSet || Card==StreetFocus) return;
    StreetFocus=Card;
    WardrobeSet->Lead(StreetPage::SideOf(Card));
}

void AShadyportGallery::FrameStreet()
{
    using namespace StreetPage;
    Zoom=1;
    Yaw=16;
    // The bind pose of the portraits is a frontal study.
    if (InZone(StreetSection,Street,StreetArea)) Yaw=ZoneTurn(Street,StreetArea);
    else if (StreetSection==FaceInk) Yaw=18;
    else if (RavenCloseUp()) Yaw=StreetSection==Haircut || StreetSection==BeardCut ? 20 : 0;
    AimStreet();
}

// The character stays at the same place across the picture whatever the zoom.
void AShadyportGallery::AimStreet(float Seconds)
{
    using namespace StreetPage;
    if (!WardrobeSet) return;
    struct FView { double Far,Eye,Aim,Angle,Across; };
    const FVector Mark=AShadyportWardrobeSet::Mark+FVector(0,bStreetPair ? 0 : StreetSide(),0);
    WardrobeSet->Seat(StreetSide());
    const double Tall=ShadyportStreet::Height(Street),Part=Tall/183.;
    // Beside a palette the character moves to the right.
    const FPage Page=PageOf(StreetSection,Street,StreetPieces,StreetArea);
    const double Across=StreetSection==Faces || StreetSection==StreetPage::Paint || !Page.Palettes.IsEmpty() ? 1030 : 960;
    const FView Portrait{195,Tall*.946,Tall*.938,30,Across};
    FView Pose{470,120*Part,98*Part,46,890};
    if (bStreetPair) Pose={510,118,83,46,PairMiddle};
    else if (InZone(StreetSection,Street,StreetArea))
    {
        const FZone& Zone=ZoneOf(Street,StreetArea);
        // The mandala is on the crown, so it is seen from above.
        const bool bCrown=IsRaven(Street) && StreetArea==EZone::Head && Street[ShadyportStreet::BodyInk+StreetArea]==1;
        Pose={Zone.Far,Tall*(bCrown ? 1.55 : Zone.Eye),Tall*Zone.Aim,Zone.Angle,Zone.Across};
    }
    else if (StreetSection==Haircut && !IsRaven(Street)) Pose={195,163,160,56,1023};
    // Lower than the portrait of Raven, so the beards and the throat are in the picture.
    else if (HushClose(StreetSection,Street)) Pose={195,171,168,30,Across};
    else if (RavenCloseUp()) Pose=StreetSection==Haircut ? FView{195,Tall*.95,Tall*.935,36,Page.Palettes.IsEmpty() ? 980. : 1064.} : Portrait;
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
        const double Side=Mark.Y-(View.Across-640)/640*Slope*View.Far;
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
    // The wall is empty until a character is chosen.
    const FPage Page=bStreetPair ? FPage() : PageOf(StreetSection,Street,StreetPieces,StreetArea);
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
        Boards.Add({Palette.File,Wide(Palette) ? *(Palette.File+TEXT("Dab")) : bBig ? TEXT("PaletteHushHairDab") : TEXT("PaletteRavenDab"),Palette.At,BoardSize(Palette),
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
    if (Pieces==INDEX_NONE) Pieces=StreetPieces;
    if (!StreetRig || (Next==Street && StreetPieces==Pieces)) return;
    if (Pieces && Pieces!=StreetPieces && !StreetFitting::Installed())
    {
        Status=TEXT("Clothing is not installed on this PC");
        return;
    }
    if (StreetHistory.Num()>=24) StreetHistory.RemoveAt(0);
    StreetHistory.Add(FStreetEdit{Street,StreetPieces});
    bool bReframe=StreetSection==StreetPage::Clothing && (StreetPieces==StreetFitting::Wave || Pieces==StreetFitting::Wave);
    // Some designs of the head and the neck are on another side.
    if (StreetPage::InZone(StreetSection,Street,StreetArea) && (StreetArea==ShadyportStreet::EZone::Head || StreetArea==ShadyportStreet::EZone::Neck))
        bReframe|=Street[ShadyportStreet::BodyInk+StreetArea]!=Next[ShadyportStreet::BodyInk+StreetArea];
    const bool bChangedBase=Street[ShadyportStreet::Sex]!=Next[ShadyportStreet::Sex];
    StreetPieces=Pieces;
    Street=Next;
    ShadyportStreet::Check(Street);
    Status.Reset();
    ShadyportStreet::Apply(*StreetRig,Street);
    StreetFitting::Dress(*StreetRig,Street,StreetPieces);
    StreetPage::Keep(Street,StreetPieces,Status);
    ShadyportSfx::Menu(this,ShadyportSfx::EMenu::Move);
    if (!StreetPage::PagesFor(StreetPage::IsRaven(Street)).Contains(StreetSection)) OpenStreetSection(StreetPage::Characters);
    else if (bReframe || bChangedBase) FrameStreet();
    else HangStreet();
}

void AShadyportGallery::ChooseStreet(int32 Field,int32 Choice)
{
    auto Next=Street;
    if (Field==ShadyportStreet::Sex && Choice==0) Next=ShadyportStreet::LastLook(0);
    else if (Field==ShadyportStreet::Sex) ShadyportStreet::SetSex(Next,Choice);
    else Next[Field]=Choice;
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
    if (bStreetPair)
    {
        if (Key==EKeys::Escape || Key==EKeys::RightMouseButton)
        {
            ShadyportSfx::Menu(this,EMenu::Back);
            ClearStage();
            SwitchView(EGalleryView::Menu);
        }
        else if (Key==EKeys::Left || Key==EKeys::Right || Key==EKeys::A || Key==EKeys::D)
        {
            const int32 Card=Key==EKeys::Left || Key==EKeys::A;
            if (Card!=StreetFocus) ShadyportSfx::Menu(this,EMenu::Move);
            FocusStreet(Card);
        }
        else if (Key==EKeys::Enter || Key==EKeys::SpaceBar) EnterStreet(StreetFocus);
        return true;
    }
    const bool bZone=InZone(StreetSection,Street,StreetArea);
    if (bZone && (Key==EKeys::Escape || Key==EKeys::RightMouseButton))
    {
        // Back to the whole body first.
        ShadyportSfx::Menu(this,EMenu::Back);
        StreetArea=INDEX_NONE;
        FrameStreet();
    }
    else if (Key==EKeys::Escape || Key==EKeys::RightMouseButton)
    {
        ShadyportSfx::Menu(this,EMenu::Back);
        if (StreetOther) PairStreet();
        else
        {
            ClearStage();
            SwitchView(EGalleryView::Menu);
        }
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
        Keep(Street,StreetPieces,Status);
        if (!StreetPage::PagesFor(StreetPage::IsRaven(Street)).Contains(StreetSection)) OpenStreetSection(StreetPage::Characters);
        else if (bReframe || bChangedBase) FrameStreet();
        else HangStreet();
    }
    else if (Key==EKeys::Tab) Turn(IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift) ? -1 : 1);
    else if (Key==EKeys::Q || Key==EKeys::E)
    {
        Yaw+=Key==EKeys::Q ? 45 : -45;
        ShadyportSfx::Menu(this,EMenu::Value);
    }
    else if (Key==EKeys::MouseScrollUp || Key==EKeys::MouseScrollDown)
    {
        // On the wall the wheel goes through the photographs.
        if (Listed(StreetSection) || bZone) return StreetKey(Key==EKeys::MouseScrollUp ? EKeys::Left : EKeys::Right);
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
        if (bZone)
        {
            ShadyportSfx::Menu(this,EMenu::Tab);
            do StreetArea=(StreetArea+EZone::Count+(Key==EKeys::Up ? -1 : 1))%EZone::Count; while (!ZoneOf(Street,StreetArea).Name);
            FrameStreet();
            return true;
        }
        Turn(Key==EKeys::Up ? -1 : 1);
    }
    else if (Key==EKeys::Left || Key==EKeys::Right)
    {
        if (bZone)
        {
            const FPage Page=PageOf(StreetSection,Street,StreetPieces,StreetArea);
            const int32 N=Page.Picks.Num(),Now=Page.Picks.IndexOfByPredicate([](const FPick& Pick){ return Pick.bOn; });
            WearStreet(Page.Picks[(FMath::Max(Now,0)+N+(Key==EKeys::Left ? -1 : 1))%N].Next);
            return true;
        }
        // Several photographs can be worn at a time, so the arrows choose none of them.
        if (HasInk(Street) && (StreetSection==Tattoos || StreetSection==FaceInk)) return true;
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
        if (HushFacePage(StreetSection,Street))
        {
            WearStreet(SelectType(Street,(Street[Face]+HushFaceCount+(Key==EKeys::Left ? -1 : 1))%HushFaceCount));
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
            const int32 From=RavenPaint::First(), N=RavenPaint::Choices-From;
            WearStreet(RavenPaint::Select(Street,From+(RavenPaint::Selected(Street)-From+Step+N)%N));
            return true;
        }
        if (IsRaven(Street) && StreetSection!=Characters && !(StreetSection==Faces && RavenFacesAvailable()) && StreetSection!=Clothing)
        {
            const int32 Layer=RavenField(StreetSection);
            if (Layer!=INDEX_NONE) ChooseStreet(Layer,1-Street[Layer]);
            return true;
        }
        const int32 Step=Key==EKeys::Left ? -1 : 1, Field=Main[StreetSection];
        if (StreetSection==Clothing)
        {
            const int32 CountFits=StreetFitting::HasWave() ? 6 : 4;
            WearStreet(Street,(StreetPieces+Step+CountFits)%CountFits);
            return true;
        }
        if (Field!=INDEX_NONE)
        {
            const int32 N=Limit(Field,Street[Sex]);
            if (N>0) ChooseStreet(Field,(Street[Field]+N+Step)%N);
            return true;
        }
        // The character is chosen on the page with both.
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
    const FPage Page=P.bStreetPair ? FPage() : PageOf(Section,P.Street,P.StreetPieces,P.StreetArea);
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
            if (!P.WardrobeSet->Spot(I,FVector2D(48,23),From) || !P.WardrobeSet->Spot(I,FVector2D(BoardSize(Palette).X-48,19.3),To)) continue;
            Along(From,To,15,Palette.Name,RGB(0x17130C));
            for (int32 K=0;K<Palette.Paints.Num();++K)
            {
                const FVector2D Well=WellAt(Palette,K);
                const float Reach=WellSize(Palette);
                FVector2D Middle;
                if (!P.WardrobeSet->Spot(I,Well,Middle)) continue;
                const bool bOn=P.Street[Palette.Field]==K;
                if (!bOn && FVector2D::Distance(HoverPos,Middle)>Reach) continue;
                TArray<FVector2f> Ring;
                for (int32 A=0;A<=32;++A)
                {
                    FVector2D Point=Middle;
                    P.WardrobeSet->Spot(I,Well+FVector2D(FMath::Cos(A*UE_PI/16),FMath::Sin(A*UE_PI/16))*Reach,Point);
                    Ring.Add(FVector2f(Point));
                }
                D.Line(MoveTemp(Ring),(bOn ? Gold : White).CopyWithNewOpacity(Near),bOn ? 3.2f : 2.f);
            }
        }
    }

    Say(Left,50,37.6f,ShadyportText::Show(TEXT("WARDROBE")),White,0,true,true);
    // The picture opens from black while the lamps and the photographs arrive, and again when a character is chosen or left.
    const auto Curtain=[&]
    {
        if (!P.WardrobeSet) return;
        const float Age=P.WardrobeSet->Age();
        const float Black=FMath::Max(1-ShadyportDrumMenu::Smooth(Age,.05f,.4f),P.StreetCut>=0 ? 1-ShadyportDrumMenu::Smooth(Age-P.StreetCut,.03f,.34f) : 0.f);
        if (Black>.005f) D.Box(-Ex,-Ey,1280+2*Ex,720+2*Ey,FLinearColor(0,0,0,Black));
    };
    if (P.bStreetPair && P.WardrobeSet)
    {
        // Both have their name at the feet. The one the player looks at also has gold around them and the key that opens the page.
        for (int32 Card=0;Card<2;++Card)
        {
            FVector2D Feet;
            if (!P.WardrobeSet->Project(AShadyportWardrobeSet::Mark+FVector(-46,SideOf(Card),0),Feet)) continue;
            Say(Feet.X,Feet.Y+21,24,Capitals(Card ? ShadyportStreet::RavenName : ShadyportStreet::HushName),Card==P.StreetFocus ? White : Quiet,.5f,true,true);
        }
        const FVector Stand=AShadyportWardrobeSet::Mark+FVector(0,SideOf(P.StreetFocus),0);
        TArray<FVector2f> Arc;
        for (int32 I=0;I<=24;++I)
        {
            // The near half of a circle on the floor, in front of the boots.
            const double A=UE_PI*I/24;
            FVector2D At;
            if (P.WardrobeSet->Project(Stand+FVector(-46*FMath::Sin(A),40*FMath::Cos(A),0),At)) Arc.Add(FVector2f(At));
        }
        if (Arc.Num()==25)
        {
            const FVector2f Centre=Arc[12];
            D.Line(MoveTemp(Arc),Gold,3.f);
            const float Wide=ShadyportDrumMenu::FPen::Width(TEXT("Enter"),14.3f/ShadyportType::Fit(LabelFace));
            const float More=ShadyportDrumMenu::FPen::Width(ShadyportText::Show(TEXT("Customize")),14.25f/ShadyportType::Fit(LabelFace));
            Key(Centre.X-(Wide+7+More)*.5f,FMath::Min(Centre.Y+47,Bottom+22),TEXT("Enter"),TEXT("Customize"),true);
        }
        Key(Left,Bottom,TEXT("Esc"),TEXT("Back"),Hot(Left-8,Bottom-16,110,32));
        Curtain();
        return Layer;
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

    Say(Grid,HeadMid,20,Capitals(InZone(Section,P.Street,P.StreetArea) ? ZoneOf(P.Street,P.StreetArea).Name : Names[Section]),White,0,true,true);
    int32 At=0,Total=0;
    if (Ordinal(Section,P.Street,P.StreetArea,At,Total))
    {
        D.Chevron(GridRight-5,HeadMid,1,Hot(GridRight-18,HeadMid-14,26,28) ? Gold : White);
        Say(GridRight-44,HeadMid,16.8f,FString::Printf(TEXT("%d / %d"),At+1,Total),Quiet,.5f,false,true);
        D.Chevron(GridRight-83,HeadMid,-1,Hot(GridRight-96,HeadMid-14,26,28) ? Gold : White);
    }

    if (Section==FaceInk) Say(GridRight,HeadMid,16.8f,FString::Printf(TEXT("%d / %d"),FaceTattooCount(P.Street),FacePlaces),Quiet,1,false,true);
    if (Page.Note) D.Note(Grid+48,Page.NoteY,15,Page.Note,Quiet.CopyWithNewOpacity(Near),0,false,true);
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

    if (!P.StreetHistory.IsEmpty()) Key(UndoX+6,UndoY+12,TEXT("Z"),TEXT("Undo"),Hot(UndoX,UndoY,UndoW,24));
    if (!P.Status.IsEmpty())
        D.Note(Right-248,UndoY-14,15,P.Status.Contains(TEXT("_")) ? FString(TEXT("In motion")) : P.Status,Gold,248,false,true);
    Key(Left,Bottom,TEXT("Esc"),TEXT("Back"),Hot(Left-8,Bottom-16,110,32));

    Curtain();
    return Layer;
}

void UShadyportGalleryUI::StreetPoint(AShadyportGallery& P)
{
    if (!P.WardrobeSet) return;
    if (!P.bStreetPair) P.StreetHover=P.WardrobeSet->PhotoAt(HoverPos);
    else if (const int32 Card=StreetPage::PersonAt(*P.WardrobeSet,HoverPos); Card!=INDEX_NONE) P.FocusStreet(Card);
}

// Returns true when the click belongs to the page. Elsewhere it starts a rotation.
bool UShadyportGalleryUI::StreetClick(AShadyportGallery& P,FVector2D V)
{
    using namespace StreetPage;
    const auto Hit=[&](float X,float Y,float Wide,float High){ return ShadyportHaze::In(V,X,Y,Wide,High); };
    const auto Press=[&](FKey Key){ P.Action(Key); return true; };
    const int32 Section=P.StreetSection;
    if (Hit(Left-8,Bottom-16,110,32)) return Press(EKeys::Escape);
    if (P.bStreetPair)
    {
        if (const int32 Card=P.WardrobeSet ? PersonAt(*P.WardrobeSet,V) : INDEX_NONE; Card!=INDEX_NONE) P.EnterStreet(Card);
        return true;
    }
    if (!P.StreetHistory.IsEmpty() && Hit(UndoX,UndoY,UndoW,24)) return Press(EKeys::Z);
    int32 At=0,Total=0;
    if (Ordinal(Section,P.Street,P.StreetArea,At,Total))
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
    const auto& Pages=PagesFor(IsRaven(P.Street));
    for (int32 I=0;I<Pages.Num();++I)
        if (Hit(Left,IconY+I*IconStep,IconSide,IconSide))
        {
            if (Pages[I]!=Section) ShadyportSfx::Menu(&P,ShadyportSfx::EMenu::Tab);
            P.OpenStreetSection(Pages[I]);
            return true;
        }
    if (!P.WardrobeSet || !P.WardrobeSet->Settled() || FMath::Abs(1-P.Zoom)>.08) return false;
    const FPage Page=PageOf(Section,P.Street,P.StreetPieces,P.StreetArea);
    for (int32 I=0;I<Page.Palettes.Num();++I)
        for (int32 K=0;K<Page.Palettes[I].Paints.Num();++K)
        {
            FVector2D Middle;
            if (!P.WardrobeSet->Spot(I,WellAt(Page.Palettes[I],K),Middle) || FVector2D::Distance(V,Middle)>WellSize(Page.Palettes[I])) continue;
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
        if (Pick.bFull)
        {
            P.Status=TEXT("Up to 3 face tattoos");
            return true;
        }
        P.WearStreet(Pick.Next,Pick.Pieces);
        if (Pick.Area!=SameArea && P.StreetArea!=Pick.Area)
        {
            ShadyportSfx::Menu(&P,ShadyportSfx::EMenu::Tab);
            P.StreetArea=Pick.Area;
            P.FrameStreet();
        }
        return true;
    }
    return false;
}
