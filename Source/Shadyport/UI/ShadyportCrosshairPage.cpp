#include "ShadyportCrosshairPage.h"
#include "ShadyportFonts.h"
#include "ShadyportSettingsBoard.h"
#include "ShadyportText.h"
#include "HAL/PlatformApplicationMisc.h"

namespace ShadyportCrosshairPage
{
    using namespace ShadyportCrosshair;
    using namespace ShadyportSettingsPlane;
    using ShadyportSettingsBoard::FPen;
    using ShadyportType::EFace;

    namespace
    {
        const FColor Palette[]={
            {248,250,255},{74,216,232},{184,242,90},{255,107,61},{255,210,50},{22,34,55},
            {0,255,0},{255,255,0},{0,255,255},{255,0,255},{255,0,0},{0,0,0}
        };
        // Night, sky, sand and vegetation.
        const FColor Scenes[][2]={
            {{20,36,56},{8,17,30}},{{168,208,230},{112,166,200}},{{226,206,168},{186,158,118}},{{86,112,74},{42,62,44}}
        };
        constexpr int32 SceneCount=UE_ARRAY_COUNT(Scenes);
        constexpr const TCHAR* Targets[]={TEXT("Crosshair"),TEXT("Outline")};

        TArray<int32> Rows(const FStyle& S)
        {
            TArray<int32> R={Shape};
            if (S.Shape==EShape::Dot) R.Add(Size);
            else
            {
                R.Append({Motion,Length,Thickness});
                if (S.Shape==EShape::Cross || S.Shape==EShape::Quadrant) R.Add(Gap);
                R.Add(CentreDot);
                if (S.Shape==EShape::Cross) R.Add(Tee);
            }
            R.Add(Outline);
            R.Add(Ally);
            return R;
        }

        const TCHAR* Label(int32 Row,const FStyle& S)
        {
            switch (Row)
            {
            case Shape: return TEXT("Shape");
            case Motion: return TEXT("Movement");
            case Size: return TEXT("Size");
            case Length: return S.Shape==EShape::Cross ? TEXT("Length") : S.Shape==EShape::Square ? TEXT("Size") : TEXT("Radius");
            case Thickness: return TEXT("Thickness");
            case Gap: return TEXT("Gap");
            case CentreDot: return TEXT("Center dot");
            case Tee: return TEXT("T shape");
            case Outline: return TEXT("Outline");
            default: return TEXT("Ally warning on crosshair");
            }
        }

        TArray<const TCHAR*> Choices(int32 Row)
        {
            switch (Row)
            {
            case Shape: return {TEXT("Dot"),TEXT("Cross"),TEXT("Quadrant"),TEXT("Circle"),TEXT("Square")};
            case Motion: return {TEXT("Static"),TEXT("When firing"),TEXT("Dynamic")};
            case Outline: return {TEXT("None"),TEXT("Full"),TEXT("Half")};
            default: return {};
            }
        }
        int32 Chosen(int32 Row,const FStyle& S)
        {
            return Row==Shape ? int32(S.Shape) : Row==Motion ? int32(S.Motion) : int32(S.Outline);
        }
        void Choose(int32 Row,int32 Choice,FStyle& S)
        {
            if (Row==Shape) S.Shape=EShape(Choice);
            else if (Row==Motion) S.Motion=EMotion(Choice);
            else S.Outline=EOutline(Choice);
        }

        bool* Toggle(int32 Row,FStyle& S)
        {
            return Row==CentreDot ? &S.bCentreDot : Row==Tee ? &S.bTee : Row==Ally ? &S.bAllyWarning : nullptr;
        }

        struct FRange
        {
            int32* Value=nullptr;
            int32 Low=0,High=0,Step=1;
        };
        FRange Range(int32 Row,FStyle& S)
        {
            switch (Row)
            {
            case Size: return {&S.DotSize,MinSize,MaxSize,SizeStep};
            case Length: return {&S.Length,S.Shape==EShape::Cross ? 0 : 2,MaxLength,1};
            case Thickness: return {&S.Thickness,1,MaxThickness,1};
            case Gap: return {&S.Gap,S.Shape==EShape::Cross ? MinGap : 0,MaxGap,1};
            default: return {};
            }
        }

        FColor& TargetColour(FStyle& S,int32 Target) { return Target==0 ? S.Color : S.OutlineColor; }
        uint8 Byte(float X) { return uint8(FMath::Clamp(FMath::RoundToInt(X*255.f),0,255)); }

        // The picker works on display values, so the colour matches its hexadecimal code.
        FColor FromHSV(float H,float S,float V,float A=1.f)
        {
            const FLinearColor C=FLinearColor(H,S,V).HSVToLinearRGB();
            return FColor(Byte(C.R),Byte(C.G),Byte(C.B),Byte(A));
        }

        int32 HexDigit(const FKey& Key)
        {
            static const FKey Keys[]={
                EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,
                EKeys::Eight,EKeys::Nine,EKeys::A,EKeys::B,EKeys::C,EKeys::D,EKeys::E,EKeys::F,
                EKeys::NumPadZero,EKeys::NumPadOne,EKeys::NumPadTwo,EKeys::NumPadThree,EKeys::NumPadFour,
                EKeys::NumPadFive,EKeys::NumPadSix,EKeys::NumPadSeven,EKeys::NumPadEight,EKeys::NumPadNine};
            for (int32 I=0;I<UE_ARRAY_COUNT(Keys);++I) if (Keys[I]==Key) return I%16;
            return INDEX_NONE;
        }

        // Keeps the alpha already in Out.
        bool ReadHex(FString Text,FColor& Out)
        {
            Text.TrimStartAndEndInline();
            Text.RemoveFromStart(TEXT("#"));
            if (Text.Len()!=6) return false;
            for (const TCHAR C : Text) if (!FChar::IsHexDigit(C)) return false;
            const uint32 RGB=FParse::HexNumber(*Text);
            Out=FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB),Out.A);
            return true;
        }

    }

    TArray<FControl> FEditor::Controls() const
    {
        TArray<FControl> List;
        if (!HasRows()) return List;
        FStyle S=Current();
        for (const int32 Row : Rows(S))
        {
            FControl& C=List.AddDefaulted_GetRef();
            C.Id=Row;
            C.Name=ShadyportText::Show(Label(Row,S));
            if (const bool* Flag=Toggle(Row,S))
            {
                C.At=*Flag;
                C.Value=ShadyportText::Show(*Flag ? TEXT("On") : TEXT("Off"));
            }
            else if (const auto Names=Choices(Row);Names.Num())
            {
                C.Kind=EControl::Knob;
                C.Index=Chosen(Row,S);
                C.Marks=Names.Num();
                C.At=float(C.Index)/(C.Marks-1);
                C.Value=ShadyportText::Show(Names[C.Index]);
                C.bFirst=!C.Index;
                C.bLast=C.Index==C.Marks-1;
            }
            else
            {
                const FRange R=Range(Row,S);
                const int32 Notches=(R.High-R.Low)/R.Step;
                C.Kind=EControl::Fader;
                C.Marks=Notches<13 ? Notches+1 : 11;
                C.At=FMath::Clamp(float(*R.Value-R.Low)/(R.High-R.Low),0.f,1.f);
                C.Value=FString::FromInt(*R.Value)+(Row==Size ? TEXT("%") : TEXT(" px"));
                C.bFirst=*R.Value<=R.Low;
                C.bLast=*R.Value>=R.High;
            }
        }
        return List;
    }

    FBox2D FEditor::Area(int32 Item) const
    {
        if (Item<RowEnd)
        {
            const int32 At=HasRows() ? Rows(Current()).Find(Item) : INDEX_NONE;
            return At==INDEX_NONE ? FBox2D(ForceInit) : RowArea(RowTop()+RowStep()*At);
        }
        if (!HasSheet()) return Item==Preview ? Box(530,870,740,88) : FBox2D(ForceInit);
        if (Picking() ? Item<Preview : Item>=Plane) return FBox2D(ForceInit);
        // One column of paper in the menu, and two in the match.
        const double X=bMatch ? 530 : 1366,Y=bMatch ? 252 : 173,High=bMatch ? 230 : 200,X2=bMatch ? 928 : X;
        const double Cells=Y+High+88,Colours=bMatch ? Y-16 : Cells+138,Pick=bMatch ? Y : Y+High+16;
        const auto Pair=[](double PX,double PY,int32 I) { return Box(PX+I*174,PY,166,37); };
        const auto Cell=[](double PX,double PY,int32 I) { return Box(PX+I*57.7,PY,51.5,48); };
        if (Item>=Colour && Item<ColourEnd) return Box(X2,Colours+43+(Item-Colour)*46,340,37);
        if (Item>=Copy && Item<ActionEnd) return Pair(X2,Colours+169+(Item-Copy)/2*46,(Item-Copy)%2);
        if (Item>=Preset && Item<Stored) return Cell(X,Cells,Item-Preset);
        if (Item>=Stored && Item<Backdrop) return Cell(X,Cells+90,Item-Stored);
        if (Item>=Backdrop && Item<ToggleEnd) return Pair(X,Y+High+9,Item-Backdrop);
        if (Item>=Swatch && Item<Close) return Box(X2+(Item-Swatch)%6*57.7,Pick+222+(Item-Swatch)/6*33,51.5,27);
        switch (Item)
        {
        case Preview: return Box(X,Y,340,High);
        case Plane: return Box(X2,Pick+26,340,128);
        case HueBar: return Box(X2,Pick+163,340,20);
        case AlphaBar: return Box(X2,Pick+192,340,20);
        case Close: return Box(X2,Pick+332,340,37);
        default: return FBox2D(ForceInit);
        }
    }

    FVector2D FEditor::Spot(int32 Item,float Fraction) const
    {
        const FBox2D R=Area(Item);
        for (const FControl& C : Controls()) if (C.Id==Item) return ShadyportSettingsPlane::Spot(C.Kind,float(R.GetCenter().Y),Fraction);
        return FVector2D(FMath::Lerp(R.Min.X,R.Max.X,double(Fraction)),R.GetCenter().Y);
    }

    TArray<TArray<int32>> FEditor::Lines() const
    {
        TArray<TArray<int32>> Result;
        if (HasRows()) for (const int32 Row : Rows(Current())) Result.Add({Row});
        if (!HasSheet()) return Result;
        Result.Add({Backdrop,Zoom});
        auto& Ready=Result.AddDefaulted_GetRef();
        for (int32 I=0;I<Presets().Num();++I) Ready.Add(Preset+I);
        auto& Mine=Result.AddDefaulted_GetRef();
        for (int32 I=0;I<SlotCount;++I) Mine.Add(Stored+I);
        for (int32 I=Colour;I<ColourEnd;++I) Result.Add({I});
        Result.Add({Copy,Paste});
        Result.Add({Undo,Reset});
        return Result;
    }

    bool FEditor::AtEdge(int32 Along) const
    {
        const auto All=Lines();
        return !Picking() && !All.IsEmpty() && (Along>0 ? All.Last() : All[0]).Contains(Focus);
    }
    void FEditor::Enter(bool bTop)
    {
        const auto All=Lines();
        Focus=(bTop ? All[0] : All.Last())[0];
    }
    void FEditor::SetGroup(int32 InGroup)
    {
        Group=InGroup;
        Enter(true);
        if (HasRows()) return;
        Focus=Preset;
        for (int32 I=0;I<Presets().Num();++I) if (Presets()[I].Style==Current()) Focus=Preset+I;
    }
    bool FEditor::Animated() const { return FPlatformTime::Seconds()-FiredAt<1. && Current().Motion!=EMotion::Static; }

    void FEditor::Open(bool bInMatch)
    {
        const int32 LastScene=Scene;
        *this=FEditor();
        Scene=LastScene;
        bMatch=bInMatch;
    }

    bool FEditor::Dismiss()
    {
        Release();
        if (!Picking()) return false;
        Target=INDEX_NONE;
        Hex.Reset();
        return true;
    }

    bool FEditor::Release()
    {
        if (Drag==INDEX_NONE) return false;
        Drag=INDEX_NONE;
        ShadyportCrosshair::Save();
        return true;
    }

    void FEditor::Pick(int32 InTarget)
    {
        FStyle S=Current();
        Target=InTarget;
        Field=0;
        SetColour(TargetColour(S,Target));
    }

    void FEditor::SetColour(FColor Color)
    {
        const FLinearColor HSV=FLinearColor(Color.R/255.f,Color.G/255.f,Color.B/255.f).LinearRGBToHSV();
        // Greys have no hue of their own: keep the bar where it was.
        if (HSV.G>0.f && HSV.B>0.f) Hue=HSV.R;
        Saturation=HSV.G;
        Value=HSV.B;
        Opacity=Color.A/255.f;
        Hex.Reset();
    }

    void FEditor::ApplyColour(bool bSave)
    {
        FStyle S=Current();
        TargetColour(S,Target)=FromHSV(Hue,Saturation,Value,Opacity);
        Set(S,bSave);
        Hex.Reset();
    }

    void FEditor::Replace(const FStyle& Style,const FString& Message)
    {
        Before=Current();
        bUndo=true;
        Set(Style,true);
        Notice=Message;
        bWarning=false;
        if (Picking()) Pick(Target);
    }

    bool FEditor::Import(const FString& Text)
    {
        FStyle S;
        if (FStyle::Decode(Text,S))
        {
            Replace(S,TEXT("Crosshair imported. Undo restores the previous one."));
            return true;
        }
        FColor Color(0,0,0,Byte(Opacity));
        if (Picking() && ReadHex(Text,Color))
        {
            SetColour(Color);
            ApplyColour(true);
            return true;
        }
        Notice=TEXT("The copied text does not contain a valid crosshair code.");
        bWarning=true;
        return false;
    }

    EAnswer FEditor::Use(int32 Item,int32 Direction)
    {
        const int32 Step=Direction ? Direction : 1;
        Notice.Reset();
        bWarning=false;
        if (Item<RowEnd)
        {
            FStyle S=Current();
            if (bool* Flag=Toggle(Item,S)) *Flag=!*Flag;
            else if (const int32 Count=Choices(Item).Num())
            {
                const int32 Next=FMath::Clamp(Chosen(Item,S)+Step,0,Count-1);
                if (Next==Chosen(Item,S)) return EAnswer::None;
                Choose(Item,Next,S);
            }
            else
            {
                if (!Direction) return EAnswer::None;
                const FRange R=Range(Item,S);
                const int32 Next=FMath::Clamp(*R.Value+Step*R.Step,R.Low,R.High);
                if (Next==*R.Value) return EAnswer::None;
                *R.Value=Next;
            }
            Set(S,true);
            return EAnswer::Changed;
        }
        if (Item>=Colour && Item<ColourEnd)
        {
            Pick(Item-Colour);
            return EAnswer::Changed;
        }
        if (Item==Copy)
        {
            const FString Code=Current().Encode();
            FPlatformApplicationMisc::ClipboardCopy(*Code);
            Notice=TEXT("Code copied to share: ")+Code;
            return EAnswer::Changed;
        }
        if (Item==Paste)
        {
            FString Text;
            FPlatformApplicationMisc::ClipboardPaste(Text);
            return Import(Text) ? EAnswer::Changed : EAnswer::Moved;
        }
        if (Item==Undo)
        {
            if (!bUndo) return EAnswer::None;
            const FStyle Last=Before;
            Replace(Last,TEXT("Previous crosshair restored."));
            return EAnswer::Changed;
        }
        if (Item==Reset)
        {
            Replace(FStyle(),TEXT("Original crosshair restored."));
            return EAnswer::Changed;
        }
        if (Item>=Preset && Item<Stored)
        {
            const FPreset& Choice=Presets()[Item-Preset];
            Replace(Choice.Style,FString::Printf(TEXT("%s in use. Undo restores the previous one."),Choice.Name));
            return EAnswer::Changed;
        }
        if (Item>=Stored && Item<Backdrop)
        {
            FStyle Saved;
            if (ReadSlot(Item-Stored,Saved)) Replace(Saved,FString::Printf(TEXT("Saved crosshair %d in use."),Item-Stored+1));
            else
            {
                StoreSlot(Item-Stored,&Current());
                Notice=FString::Printf(TEXT("Crosshair saved to slot %d."),Item-Stored+1);
            }
            return EAnswer::Changed;
        }
        if (Item==Backdrop) Scene=(Scene+1)%SceneCount;
        if (Item==Zoom) bZoom=!bZoom;
        if (Item==Preview) FiredAt=FPlatformTime::Seconds();
        return EAnswer::Changed;
    }

    EAnswer FEditor::Input(const FKey& Key,bool bRepeat)
    {
        const int32 Across=Key==EKeys::Left ? -1 : Key==EKeys::Right ? 1 : 0;
        const int32 Along=Key==EKeys::Up ? -1 : Key==EKeys::Down ? 1 : 0;
        const bool bConfirm=Key==EKeys::Enter || Key==EKeys::SpaceBar;
        if (bRepeat && !Across && !Along) return EAnswer::None;
        if (Picking())
        {
            constexpr int32 First=4,Done=First+UE_ARRAY_COUNT(Palette);
            const bool bSwatch=Field>=First && Field<Done;
            if (bConfirm)
            {
                if (bSwatch) { TakeSwatch(Field-First); return EAnswer::Changed; }
                Dismiss();
                return EAnswer::Moved;
            }
            if (Along)
            {
                if (bSwatch) Field=Along>0 ? (Field<First+6 ? Field+6 : Done) : Field<First+6 ? First-1 : Field-6;
                else if (Field==Done) Field=Along>0 ? 0 : First+6;
                else Field=Field+Along<0 ? Done : Field+Along;
                return EAnswer::Moved;
            }
            if (Across)
            {
                if (bSwatch) { Field=First+(Field-First+Across+UE_ARRAY_COUNT(Palette))%UE_ARRAY_COUNT(Palette); return EAnswer::Moved; }
                if (Field==Done) return EAnswer::None;
                float& Channel=Field==0 ? Saturation : Field==1 ? Value : Field==2 ? Hue : Opacity;
                const float Next=FMath::Clamp(Channel+Across*(Field==2 ? 3.f : .02f),0.f,Field==2 ? 359.f : 1.f);
                if (Next==Channel) return EAnswer::None;
                Channel=Next;
                ApplyColour(true);
                return EAnswer::Slid;
            }
            if (Key==EKeys::BackSpace && !Hex.IsEmpty())
            {
                Hex.LeftChopInline(1);
                return EAnswer::Moved;
            }
            const int32 Digit=HexDigit(Key);
            if (Digit==INDEX_NONE) return EAnswer::None;
            Hex.AppendChar(TEXT("0123456789ABCDEF")[Digit]);
            FColor Color(0,0,0,Byte(Opacity));
            if (!ReadHex(Hex,Color)) return EAnswer::Moved;
            SetColour(Color);
            ApplyColour(true);
            return EAnswer::Changed;
        }
        const auto All=Lines();
        int32 Line=All.IndexOfByPredicate([this](const TArray<int32>& L) { return L.Contains(Focus); });
        if (Line==INDEX_NONE) { Enter(true); return EAnswer::Moved; }
        const int32 Place=All[Line].Find(Focus);
        if (Along)
        {
            const auto& Next=All[(Line+Along+All.Num())%All.Num()];
            // Between lines of buttons the choice stays on the same side.
            Focus=Next[Next.Num()>1 && All[Line].Num()>1 ? FMath::RoundToInt32(float(Place)*(Next.Num()-1)/(All[Line].Num()-1)) : 0];
            return EAnswer::Moved;
        }
        FStyle S=Current();
        if (Across && Focus<RowEnd) return bRepeat && Toggle(Focus,S) ? EAnswer::None : Use(Focus,Across);
        if (Across)
        {
            const auto& Now=All[Line];
            if (Now.Num()<2) return EAnswer::None;
            Focus=Now[(Place+Across+Now.Num())%Now.Num()];
            return EAnswer::Moved;
        }
        if (bConfirm) return Focus<RowEnd && !Toggle(Focus,S) ? EAnswer::None : Use(Focus,0);
        if ((Key==EKeys::Delete || Key==EKeys::BackSpace) && Focus>=Stored && Focus<Backdrop && ReadSlot(Focus-Stored,S))
        {
            StoreSlot(Focus-Stored,nullptr);
            Notice=FString::Printf(TEXT("Slot %d is free."),Focus-Stored+1);
            bWarning=false;
            return EAnswer::Changed;
        }
        return EAnswer::None;
    }

    void FEditor::TakeSwatch(int32 Index)
    {
        FColor Color=Palette[Index];
        Color.A=Byte(Opacity);
        SetColour(Color);
        ApplyColour(true);
        Field=4+Index;
    }

    bool FEditor::Slide(int32 Item,FVector2D P)
    {
        if (Item>=Plane)
        {
            const FBox2D R=Area(Item);
            const FVector2D T=(P-R.Min)/R.GetSize();
            const float X=FMath::Clamp(float(T.X),0.f,1.f),Y=FMath::Clamp(float(T.Y),0.f,1.f);
            if (Item==Plane)
            {
                Saturation=X;
                Value=1.f-Y;
            }
            else if (Item==HueBar) Hue=X*359.f;
            else Opacity=X;
            ApplyColour(false);
            return true;
        }
        FStyle S=Current();
        const FRange R=Range(Item,S);
        const float T=Along(P);
        const int32 Next=R.Low+FMath::RoundToInt(T*(R.High-R.Low)/R.Step)*R.Step;
        if (Next==*R.Value) return false;
        *R.Value=Next;
        Set(S,false);
        return true;
    }

    EAnswer FEditor::Point(FVector2D P,bool bClick)
    {
        if (Drag!=INDEX_NONE)
        {
            if (!bClick) return Slide(Drag,P) ? EAnswer::Slid : EAnswer::None;
            Release();
        }
        const auto In=[&](int32 Item,float Grow=0.f)
        {
            const FBox2D R=Area(Item);
            return R.bIsValid && R.ExpandBy(Grow).IsInside(P);
        };
        if (bClick && In(Preview))
        {
            FiredAt=FPlatformTime::Seconds();
            return EAnswer::None;
        }
        if (bClick && Picking())
        {
            for (const int32 Item : {int32(Plane),int32(HueBar),int32(AlphaBar)})
                if (In(Item,4.f))
                {
                    Drag=Item;
                    Field=Item==Plane ? 0 : Item==HueBar ? 2 : 3;
                    Slide(Item,P);
                    return EAnswer::Slid;
                }
            for (int32 I=0;I<UE_ARRAY_COUNT(Palette);++I)
                if (In(Swatch+I)) { TakeSwatch(I); return EAnswer::Changed; }
            if (In(Close))
            {
                Dismiss();
                return EAnswer::Moved;
            }
        }
        const auto List=Controls();
        for (const auto& Line : Lines())
            for (const int32 Item : Line)
            {
                if (!In(Item)) continue;
                // An open picker keeps the sheet until it is closed. The rows stay where they are.
                if (Picking() && !bClick) return EAnswer::None;
                const EAnswer Moved=Focus!=Item ? EAnswer::Moved : EAnswer::None;
                if (Picking()) Dismiss();
                Focus=Item;
                if (!bClick) return Moved;
                const FControl* C=List.FindByPredicate([Item](const FControl& One) { return One.Id==Item; });
                if (!C) return Use(Item,0);
                const float Y=float(Area(Item).GetCenter().Y);
                switch (Touch(*C,P,Y))
                {
                case ETouch::Toggle: return Use(Item,0);
                case ETouch::Less: return Use(Item,-1);
                case ETouch::More: return Use(Item,1);
                case ETouch::Turn:
                {
                    const int32 By=FMath::RoundToInt32(Turned(P,Y)*(C->Marks-1))-C->Index;
                    return By ? Use(Item,By) : Moved;
                }
                case ETouch::Drag:
                    Drag=Item;
                    Notice.Reset();
                    Slide(Item,P);
                    return EAnswer::Slid;
                default: return Moved;
                }
            }
        return EAnswer::None;
    }

    void Paint(const FEditor& E,FPen& Pen)
    {
        using namespace ShadyportSettingsBoard;
        FStyle Style=Current();
        const FBox2D Stage=E.Area(Preview);
        const FVector2D Turn=E.bMatch ? FVector2D(900,914) : FVector2D(1536,568);
        // The samples keep the crosshair on whole pixels, as in the match.
        const auto Cross=[&](const FStyle& Shown,FVector2D Centre,float Unit,float Open)
        {
            TArray<FVertex> Points;
            const float Pixel=Pen.Scale*Unit;
            Build(Shown,Pixel,Pixel*DotScale,Open,Points);
            for (FVertex& P : Points) P.At=P.At/Pen.Scale+FVector2f(Centre);
            Pen.Mesh(Points);
        };
        const auto Sample=[&]
        {
            const FColor* Sky=Scenes[E.Scene];
            Pen.Z(11);
            Pen.Gradient(Stage,FLinearColor::FromSRGBColor(Sky[0]),FLinearColor::FromSRGBColor(Sky[1]));
            const double Shot=FPlatformTime::Seconds()-E.FiredAt;
            Pen.Z(12);
            Pen.Clip(Stage);
            Cross(Style,Stage.GetCenter(),E.Magnify(),Shot<1. ? Opening(Style,0,Shot) : 0.f);
            Pen.EndClip();
            Pen.Z(13);
            Pen.Fill(Stage,FLinearColor::Transparent,0,Ink,2.5f);
        };
        Pen.Z(10);
        if (!E.HasSheet())
        {
            Pen.Part(Strip);
            Pen.Tilt(-.3f,FVector2D(900,914));
            Sample();
            Pen.Flat();
            return;
        }
        if (E.bMatch)
        {
            const FPart& Sheet=PartOf(WideSheet);
            const double High=Sheet.Place.GetSize().Y*.915;
            Pen.PartIn(WideSheet,Box(Sheet.Place.Min.X,981-(981-Sheet.Place.Min.Y)*.915,Sheet.Place.GetSize().X,High));
        }
        else Pen.Part(Sight);
        Pen.Tilt(E.bMatch ? -.4f : .35f,Turn);
        Sample();
        const auto Heading=[&](double X,double Y,const FString& Left,const FString& Right)
        {
            const FString Name=ShadyportType::Upper(ShadyportText::Show(Left));
            const float Wide=FPen::Width(EFace::Label,18,Right);
            Pen.Word(EFace::Label,X,Y,FPen::Fit(EFace::Label,18,Name,330-Wide),Name,Faded);
            Pen.Word(EFace::Label,X+340,Y,18,Right,Ink,1);
        };
        const auto Button=[&](const FBox2D& R,const FString& Text,bool bOn,bool bCan=true)
        {
            const FString Name=ShadyportText::Show(Text);
            Pen.Z(11);
            Pen.Fill(R,bOn ? Gold : FLinearColor::Transparent,4,bOn ? Gold : Ink.CopyWithNewOpacity(.53f),1.5f);
            Pen.Z(12);
            Pen.Word(EFace::Label,R.GetCenter().X,R.GetCenter().Y,FPen::Fit(EFace::Label,21,Name,float(R.GetSize().X)-16),Name,
                Ink.CopyWithNewOpacity(bCan ? 1.f : .4f),.5f);
        };
        const auto On=[&](int32 Item) { return E.Focus==Item && !E.Picking() && !Pen.bAway; };
        const auto Hash=[](FColor C) { return FString::Printf(TEXT("#%02X%02X%02X"),C.R,C.G,C.B); };
        if (!E.Picking() || E.bMatch)
        {
            for (const int32 Item : {int32(Backdrop),int32(Zoom)}) Button(E.Area(Item),Item==Zoom ? TEXT("Zoom 3×") : TEXT("Background"),On(Item));
            const auto Thumb=[&](int32 Item,const FStyle* Shown)
            {
                const FBox2D R=E.Area(Item);
                const bool bUsed=Shown && Item<Stored && *Shown==Style;
                Pen.Z(11);
                Pen.Fill(On(Item) ? R.ExpandBy(3.5) : bUsed ? R.ExpandBy(2) : R,On(Item) ? Gold : Ink);
                Pen.Z(12);
                Pen.Fill(R,RGB(0x131C28));
                Pen.Z(13);
                if (!Shown) { Pen.Word(EFace::Label,R.GetCenter().X,R.GetCenter().Y,22,TEXT("+"),RGB(0xCFC6B0),.5f); return; }
                const float Extent=Shown->Shape==EShape::Dot ? 6.f*Shown->DotSize*.01f :
                    float(Shown->Length+Shown->Thickness+(Shown->Shape==EShape::Cross ? FMath::Max(0,Shown->Gap) : 0));
                Pen.Clip(R);
                Cross(*Shown,R.GetCenter(),FMath::Min(Shown->Shape==EShape::Dot ? 1.6f : 1.1f,20.f/FMath::Max(1.f,Extent)),0);
                Pen.EndClip();
            };
            FString Used;
            for (int32 I=0;I<Presets().Num();++I)
            {
                Thumb(Preset+I,&Presets()[I].Style);
                if (Presets()[I].Style==Style) Used=ShadyportText::Show(Presets()[I].Name);
            }
            FStyle Saved;
            for (int32 I=0;I<SlotCount;++I) Thumb(Stored+I,ReadSlot(I,Saved) ? &Saved : nullptr);
            const FBox2D A=E.Area(Preset),B=E.Area(Stored);
            const bool bSlot=E.Focus>=Stored && E.Focus<Backdrop;
            Pen.Z(12);
            Heading(A.Min.X,A.Min.Y-17,TEXT("Presets"),Used);
            Heading(B.Min.X,B.Min.Y-17,!bSlot ? TEXT("Saved") : ReadSlot(E.Focus-Stored,Saved) ? TEXT("Saved · Delete frees the slot") :
                TEXT("Saved · Enter saves the current crosshair"),FString());
        }
        if (!E.Picking())
        {
            Pen.Z(12);
            Heading(E.Area(Colour).Min.X,E.Area(Colour).Min.Y-18,TEXT("Color"),FString());
            Heading(E.Area(Copy).Min.X,E.Area(Copy).Min.Y-18,TEXT("Code"),FString());
            for (int32 I=0;I<ColourEnd-Colour;++I)
            {
                const FBox2D R=E.Area(Colour+I);
                const FColor C=TargetColour(Style,I);
                Button(R,FString(),On(Colour+I));
                Pen.Fill(Box(R.Min.X+8,R.Min.Y+6.5,24,24),FLinearColor::FromSRGBColor(FColor(C.R,C.G,C.B)),0,Ink,1.5f);
                Pen.Word(EFace::Label,R.Min.X+41,R.GetCenter().Y,21,ShadyportText::Show(Targets[I]),Ink);
                Pen.Word(EFace::Label,R.Max.X-11,R.GetCenter().Y,21,Hash(C),Ink,1);
            }
            constexpr const TCHAR* Names[]={TEXT("Copy code"),TEXT("Paste code"),TEXT("Undo"),TEXT("Restore original")};
            for (int32 I=0;I<UE_ARRAY_COUNT(Names);++I) Button(E.Area(Copy+I),Names[I],On(Copy+I),Copy+I!=Undo || E.bUndo);
            const FBox2D Last=E.Area(Undo);
            Pen.Block(EFace::Label,Last.Min.X,Last.Max.Y+9,340,40,18,1.15f,ShadyportText::Show(E.Notice),E.bWarning ? RGB(0x8C2413) : Ink);
        }
        else
        {
            const FBox2D P=E.Area(Plane),H=E.Area(HueBar),A=E.Area(AlphaBar);
            const FColor Solid=FromHSV(E.Hue,E.Saturation,E.Value),Clear(Solid.R,Solid.G,Solid.B,0);
            Pen.Z(12);
            Heading(P.Min.X,P.Min.Y-17,Targets[E.Target],E.Hex.IsEmpty() ? Hash(Solid) : TEXT("#")+E.Hex+FString::ChrN(6-E.Hex.Len(),TCHAR('_')));
            TArray<FVertex> Points;
            const auto Quad=[&](const FBox2D& R,FColor TopLeft,FColor TopRight,FColor Right,FColor Left)
            {
                const auto Add=[&](double X,double Y,FColor C) { Points.Add({FVector2f(X,Y),FLinearColor::FromSRGBColor(C)}); };
                Add(R.Min.X,R.Min.Y,TopLeft); Add(R.Max.X,R.Min.Y,TopRight); Add(R.Max.X,R.Max.Y,Right);
                Add(R.Min.X,R.Min.Y,TopLeft); Add(R.Max.X,R.Max.Y,Right); Add(R.Min.X,R.Max.Y,Left);
            };
            constexpr int32 NX=34,NY=13,NH=60;
            const auto Shade=[&](int32 U,int32 V) { return FromHSV(E.Hue,float(U)/NX,1.f-float(V)/NY); };
            for (int32 Y=0;Y<NY;++Y) for (int32 X=0;X<NX;++X)
                Quad(Box(P.Min.X+X*10,P.Min.Y+Y*128./NY,10,128./NY),Shade(X,Y),Shade(X+1,Y),Shade(X+1,Y+1),Shade(X,Y+1));
            for (int32 I=0;I<NH;++I)
            {
                const FColor From=FromHSV(359.f*I/NH,1,1),To=FromHSV(359.f*(I+1)/NH,1,1);
                Quad(Box(H.Min.X+I*340./NH,H.Min.Y,340./NH,20),From,To,To,From);
            }
            for (int32 I=0;I<68;++I)
            {
                const FColor C=(I%34+I/34)%2 ? FColor(153,153,153) : FColor(221,221,221);
                Quad(Box(A.Min.X+I%34*10,A.Min.Y+I/34*10,10,10),C,C,C,C);
            }
            Quad(A,Clear,Solid,Solid,Clear);
            Pen.Mesh(Points);
            Pen.Z(13);
            const auto Frame=[&](const FBox2D& R,bool bOn) { Pen.Fill(R.ExpandBy(bOn ? 3.5 : 0),FLinearColor::Transparent,0,bOn ? Gold : Ink,bOn ? 3.5f : 1.5f); };
            const auto Grip=[&](const FBox2D& R,float Round)
            {
                Pen.Fill(R.ExpandBy(1.5),FLinearColor::Transparent,Round,FLinearColor::Black,1.5f);
                Pen.Fill(R,FLinearColor::Transparent,Round,FLinearColor::White,2.5f);
            };
            Frame(P,E.Field<2); Frame(H,E.Field==2); Frame(A,E.Field==3);
            Grip(Middle(P.Min.X+340*E.Saturation,P.Min.Y+128*(1-E.Value),14,14),7);
            Grip(Middle(H.Min.X+340*E.Hue/359,H.GetCenter().Y,8,24),0);
            Grip(Middle(A.Min.X+340*E.Opacity,A.GetCenter().Y,8,24),0);
            for (int32 I=0;I<UE_ARRAY_COUNT(Palette);++I)
            {
                const FBox2D R=E.Area(Swatch+I);
                Pen.Fill(R,FLinearColor::FromSRGBColor(Palette[I]));
                Frame(R,E.Field==4+I);
            }
            const FBox2D Done=E.Area(Close);
            Pen.Word(EFace::Label,Done.Min.X,Done.Min.Y-37,18,ShadyportText::Show(TEXT("Type the six characters of the code.")),Ink);
            Pen.Word(EFace::Label,Done.Min.X,Done.Min.Y-16,18,FString::Printf(TEXT("%s %d%%"),*ShadyportText::Show(TEXT("Opacity")),
                FMath::RoundToInt32(E.Opacity*100)),Ink);
            Button(Done,TEXT("Done"),E.Field==16);
        }
        Pen.Flat();
    }
}
