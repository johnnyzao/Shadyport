#include "ShadyportCrosshairPage.h"
#include "ShadyportFonts.h"
#include "ShadyportTambor.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "ShadyportText.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Layout/Clipping.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"

namespace ShadyportCrosshairPage
{
    using namespace ShadyportCrosshair;

    namespace
    {
        constexpr float Left=80,Right=470,Width=730,Top=184,RowStep=33;
        constexpr float SlideLeft=Right+330,SlideWidth=300;
        constexpr float PlaneTop=216,PlaneWidth=340,PlaneHeight=226;
        const FColor Palette[]={
            {248,250,255},{74,216,232},{184,242,90},{255,107,61},{255,210,50},{22,34,55},
            {0,255,0},{255,255,0},{0,255,255},{255,0,255},{255,0,0},{0,0,0}
        };
        // Night, sky, sand and vegetation.
        const FColor Scenes[][2]={
            {{20,36,56},{8,17,30}},{{168,208,230},{112,166,200}},{{226,206,168},{186,158,118}},{{86,112,74},{42,62,44}}
        };
        constexpr int32 SceneCount=UE_ARRAY_COUNT(Scenes);
        constexpr const TCHAR* Targets[]={TEXT("Crosshair"),TEXT("Outline"),TEXT("When aiming")};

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
            R.Append({Outline,AimMode});
            if (!S.bAimCross) R.Add(AimSize);
            R.Add(Ally);
            return R;
        }

        TArray<int32> Order(const FStyle& S,bool bMatch)
        {
            TArray<int32> Result=Rows(S);
            for (int32 I=Colour;I<ColourEnd;++I) Result.Add(I);
            for (int32 I=Copy;I<ActionEnd;++I) Result.Add(I);
            for (int32 I=Backdrop;I<ToggleEnd;++I) Result.Add(I);
            for (int32 I=0;I<Presets().Num();++I) Result.Add(Preset+I);
            for (int32 I=0;I<SlotCount;++I) Result.Add(Stored+I);
            if (bMatch) Result.Add(ExitMenu);
            return Result;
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
            case AimMode: return TEXT("When aiming down sights");
            case AimSize: return TEXT("Dot size when aiming");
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
            case AimMode: return {TEXT("Dot"),TEXT("My crosshair")};
            default: return {};
            }
        }
        int32 Chosen(int32 Row,const FStyle& S)
        {
            return Row==Shape ? int32(S.Shape) : Row==Motion ? int32(S.Motion) : Row==Outline ? int32(S.Outline) : int32(S.bAimCross);
        }
        void Choose(int32 Row,int32 Choice,FStyle& S)
        {
            if (Row==Shape) S.Shape=EShape(Choice);
            else if (Row==Motion) S.Motion=EMotion(Choice);
            else if (Row==Outline) S.Outline=EOutline(Choice);
            else S.bAimCross=Choice!=0;
        }
        float ChoiceStep(int32 Count) { return Count==5 ? 88.f : 112.f; }
        float ChoiceLeft(int32 Count) { return Right+Width-ChoiceStep(Count)*Count; }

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
            case AimSize: return {&S.AimSize,MinSize,MaxSize,SizeStep};
            case Length: return {&S.Length,S.Shape==EShape::Cross ? 0 : 2,MaxLength,1};
            case Thickness: return {&S.Thickness,1,MaxThickness,1};
            case Gap: return {&S.Gap,S.Shape==EShape::Cross ? MinGap : 0,MaxGap,1};
            default: return {};
            }
        }

        FColor& TargetColour(FStyle& S,int32 Target) { return Target==0 ? S.Color : Target==1 ? S.OutlineColor : S.AimColor; }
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

        FBox2D Box(double X,double Y,double W,double H) { return FBox2D(FVector2D(X,Y),FVector2D(X+W,Y+H)); }
    }

    FBox2D Area(int32 Item,const FStyle& S)
    {
        if (Item>=Shape && Item<RowEnd)
        {
            const int32 At=Rows(S).Find(Item);
            return At==INDEX_NONE ? FBox2D(ForceInit) : Box(Right,Top+At*RowStep,Width,RowStep-1);
        }
        if (Item>=Colour && Item<ColourEnd) return Box(Right+(Item-Colour)*246,556,238,36);
        if (Item>=Copy && Item<ActionEnd) return Box(Right+(Item-Copy)*184.5,602,176.5,34);
        if (Item>=Preset && Item<Stored) return Box(Left+(Item-Preset)*61,458,55,44);
        if (Item>=Stored && Item<Backdrop) return Box(Left+(Item-Stored)*61,530,55,44);
        if (Item>=Backdrop && Item<ToggleEnd) return Box(Left+(Item-Backdrop)*122,400,116,28);
        if (Item>=Swatch && Item<Close) return Box(Right+370+(Item-Swatch)%6*60,PlaneTop+116+(Item-Swatch)/6*50,50,40);
        switch (Item)
        {
        case ExitMenu: return Box(Left,609,360,44);
        case Preview: return Box(Left,Top,360,208);
        case Plane: return Box(Right,PlaneTop,PlaneWidth,PlaneHeight);
        case HueBar: return Box(Right,PlaneTop+PlaneHeight+16,PlaneWidth,20);
        case AlphaBar: return Box(Right,PlaneTop+PlaneHeight+52,PlaneWidth,20);
        case Close: return Box(Right+370,PlaneTop+PlaneHeight+36,350,36);
        default: return FBox2D(ForceInit);
        }
    }

    void FEditor::Open()
    {
        const int32 LastScene=Scene;
        *this=FEditor();
        Scene=LastScene;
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

    EAnswer FEditor::Use(int32 Item,int32 Direction,bool bMatch)
    {
        const int32 Step=Direction ? Direction : 1;
        Notice.Reset();
        bWarning=false;
        if (Item<RowEnd)
        {
            FStyle S=Current();
            if (bool* Flag=Toggle(Item,S)) *Flag=!*Flag;
            else if (const int32 Count=Choices(Item).Num()) Choose(Item,(Chosen(Item,S)+Step+Count)%Count,S);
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
            return EAnswer::Moved;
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
        if (Item==Sight) bSight=!bSight;
        if (Item==Preview) FiredAt=FPlatformTime::Seconds();
        if (Item==ExitMenu) return bMatch ? EAnswer::Exit : EAnswer::None;
        return EAnswer::Moved;
    }

    EAnswer FEditor::Input(const FKey& Key,bool bRepeat,bool bMatch)
    {
        const int32 Across=Key==EKeys::Left ? -1 : Key==EKeys::Right ? 1 : 0;
        const int32 Along=Key==EKeys::Up ? -1 : Key==EKeys::Down ? 1 : 0;
        const bool bConfirm=Key==EKeys::Enter || Key==EKeys::SpaceBar;
        if (bRepeat && !Across && !Along) return EAnswer::None;
        if (Picking())
        {
            if (bConfirm)
            {
                Dismiss();
                return EAnswer::Moved;
            }
            if (Along)
            {
                Field=(Field+Along+4)%4;
                return EAnswer::Moved;
            }
            if (Across)
            {
                float& Channel=Field==0 ? Saturation : Field==1 ? Value : Field==2 ? Hue : Opacity;
                const float Next=FMath::Clamp(Channel+Across*(Field==2 ? 3.f : .02f),0.f,Field==2 ? 359.f : 1.f);
                if (Next==Channel) return EAnswer::None;
                Channel=Next;
                ApplyColour(true);
                return EAnswer::Changed;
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
        FStyle S=Current();
        const TArray<int32> Items=Order(S,bMatch);
        const int32 At=FMath::Max(0,Items.Find(Focus));
        Focus=Items[At];
        if (Across && Focus<RowEnd)
        {
            // Only sliders repeat while the arrow is held.
            return bRepeat && !Range(Focus,S).Value ? EAnswer::None : Use(Focus,Across,bMatch);
        }
        if (Along || Across)
        {
            Focus=Items[(At+Along+Across+Items.Num())%Items.Num()];
            return EAnswer::Moved;
        }
        if (bConfirm) return Use(Focus,0,bMatch);
        if ((Key==EKeys::Delete || Key==EKeys::BackSpace) && Focus>=Stored && Focus<Backdrop && ReadSlot(Focus-Stored,S))
        {
            StoreSlot(Focus-Stored,nullptr);
            Notice=FString::Printf(TEXT("Slot %d is free."),Focus-Stored+1);
            bWarning=false;
            return EAnswer::Changed;
        }
        return EAnswer::None;
    }

    bool FEditor::Slide(int32 Item,FVector2D P)
    {
        if (Item>=Plane)
        {
            const FBox2D R=Area(Item,Current());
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
        const float T=FMath::Clamp(float(P.X-SlideLeft)/SlideWidth,0.f,1.f);
        const int32 Next=R.Low+FMath::RoundToInt(T*(R.High-R.Low)/R.Step)*R.Step;
        if (Next==*R.Value) return false;
        *R.Value=Next;
        Set(S,false);
        return true;
    }

    EAnswer FEditor::Point(FVector2D P,bool bClick,bool bMatch)
    {
        if (Drag!=INDEX_NONE)
        {
            if (!bClick) return Slide(Drag,P) ? EAnswer::Slid : EAnswer::None;
            Release();
        }
        FStyle S=Current();
        const auto In=[&](int32 Item,float Grow=0.f)
        {
            const FBox2D R=Area(Item,S);
            return R.bIsValid && R.ExpandBy(Grow).IsInside(P);
        };
        if (bClick && In(Preview)) return Use(Preview,0,bMatch);
        if (bClick && Picking())
        {
            for (const int32 Item : {int32(Plane),int32(HueBar),int32(AlphaBar)})
                if (In(Item,4.f))
                {
                    Drag=Item;
                    Slide(Item,P);
                    return EAnswer::Slid;
                }
            for (int32 I=0;I<UE_ARRAY_COUNT(Palette);++I)
                if (In(Swatch+I))
                {
                    FColor Color=Palette[I];
                    Color.A=Byte(Opacity);
                    SetColour(Color);
                    ApplyColour(true);
                    return EAnswer::Changed;
                }
            if (In(Close))
            {
                Dismiss();
                return EAnswer::Moved;
            }
        }
        for (const int32 Item : Order(S,bMatch))
        {
            if ((Picking() && Item<RowEnd) || !In(Item)) continue;
            const bool bMoved=Focus!=Item;
            Focus=Item;
            if (!bClick) return bMoved ? EAnswer::Moved : EAnswer::None;
            if (const int32 Count=Choices(Item).Num())
            {
                const int32 Choice=FMath::FloorToInt(float(P.X-ChoiceLeft(Count))/ChoiceStep(Count));
                if (Choice<0 || Choice>=Count || Choice==Chosen(Item,S)) return EAnswer::Moved;
                return Use(Item,Choice-Chosen(Item,S),bMatch);
            }
            if (Item>=RowEnd || !Range(Item,S).Value) return Use(Item,0,bMatch);
            if (P.X<SlideLeft-14 || P.X>SlideLeft+SlideWidth+14) return EAnswer::Moved;
            Drag=Item;
            Notice.Reset();
            Slide(Item,P);
            return EAnswer::Slid;
        }
        return EAnswer::None;
    }

    int32 Paint(const FEditor& E,bool bMatch,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer)
    {
        const FVector2f View(G.GetLocalSize());
        const float S=FMath::Max(.01f,FMath::Min(View.X/1280.f,View.Y/720.f));
        const FVector2f Origin=(View-FVector2f(1280,720)*S)*.5f;
        FStyle Style=Current();
        const auto Tint=[](uint8 R,uint8 Green,uint8 B,float Alpha=1.f)
        {
            return FLinearColor::FromSRGBColor(FColor(R,Green,B)).CopyWithNewOpacity(Alpha);
        };
        // Sal & Cobalto, as in ShadyportSettingsPanel.
        const auto Cobalt=Tint(12,23,38),Gold=ShadyportTambor::Gold,Alert=Tint(255,107,61),Lime=Tint(184,242,90);
        const auto White=FLinearColor::White,Fog=Tint(168,189,208),Dark=Tint(12,23,38,.92f),Line=FLinearColor(1,1,1,.12f);
        const FName Bold("Bold"),Regular("Regular");

        const auto Geo=[&](double X,double Y,double W,double H)
        {
            return G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(S,Origin+FVector2f(X,Y)*S));
        };
        const auto GeoOf=[&](const FBox2D& R) { return Geo(R.Min.X,R.Min.Y,R.GetSize().X,R.GetSize().Y); };
        const auto Round=[&](const FBox2D& R,float Radius,FLinearColor Fill,FLinearColor Edge=FLinearColor::Transparent,float Border=0.f)
        {
            const FSlateRoundedBoxBrush Brush(FLinearColor::White,Radius,Edge,Border);
            FSlateDrawElement::MakeBox(Out,++Layer,GeoOf(R),&Brush,ESlateDrawEffect::None,Fill);
        };
        const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        const auto Text=[&](double X,double Y,float Size,const FString& Source,FLinearColor Ink,FName Face,float Align=0.f)
        {
            const FString Value=ShadyportText::Show(Source);
            const auto Type=ShadyportType::Face(Face);
            const auto Font=ShadyportType::Font(Type,Size);
            Y-=ShadyportType::Lift(Type,Size);
            if (Align>0.f) X-=Measure->Measure(Value,Font).X*Align;
            FSlateDrawElement::MakeText(Out,++Layer,Geo(X,Y,760,40),Value,Font,ESlateDrawEffect::None,Ink);
        };
        // Text centred in a button.
        const auto Caption=[&](const FBox2D& R,float Size,const FString& Value,FLinearColor Ink)
        {
            const double Height=Measure->GetMaxCharacterHeight(ShadyportType::Font(ShadyportType::EFace::Label,Size));
            Text(R.GetCenter().X,R.GetCenter().Y-Height*.5+ShadyportType::Lift(ShadyportType::EFace::Label,Size),Size,Value,Ink,Bold,.5f);
        };
        // Triangles given in menu units. Custom vertices reach the screen without the colour conversion of the other elements.
        const auto Mesh=[&](const TArray<FVertex>& Points)
        {
            if (Points.IsEmpty()) return;
            TArray<FSlateVertex> Vertices;
            TArray<SlateIndex> Indices;
            Vertices.Reserve(Points.Num());
            Indices.Reserve(Points.Num());
            for (const FVertex& P : Points)
            {
                Indices.Add(SlateIndex(Vertices.Num()));
                Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(G.GetAccumulatedRenderTransform(),Origin+P.At*S,
                    FVector2f::ZeroVector,P.Color.ToFColor(true)));
            }
            const auto Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush("WhiteBrush"));
            FSlateDrawElement::MakeCustomVerts(Out,++Layer,Handle,Vertices,Indices,nullptr,0,0);
        };
        // Screen pixels in one menu unit. Crosshairs stay on the pixel grid like in the match HUD.
        const float Screen=FMath::Max(.01f,S*float(G.GetAccumulatedLayoutTransform().GetScale()));
        const auto Cross=[&](const FStyle& Shown,FVector2D Centre,float Magnify,bool bThroughSight,float Open)
        {
            TArray<FVertex> Points;
            const float Pixel=Screen*720.f/1080.f*Magnify;
            Build(Shown,bThroughSight,Pixel,Pixel*DotScale,Open,Points);
            const FVector2f Snap(FMath::RoundToFloat(float(Centre.X)*Screen),FMath::RoundToFloat(float(Centre.Y)*Screen));
            for (FVertex& P : Points) P.At=(P.At+Snap)/Screen;
            Mesh(Points);
        };

        const ShadyportTambor::FPen Pen(G,Out,Layer,S,nullptr);
        // Live preview, at the size the crosshair has in the match.
        const FBox2D Stage=Area(Preview,Style);
        FSlateDrawElement::MakeGradient(Out,++Layer,GeoOf(Stage),{
            {FVector2f::ZeroVector,FLinearColor::FromSRGBColor(Scenes[E.Scene][0])},
            {FVector2f(0,float(Stage.GetSize().Y)),FLinearColor::FromSRGBColor(Scenes[E.Scene][1])}
        },Orient_Horizontal);
        const double Now=FPlatformTime::Seconds(),Cycle=FMath::Fmod(Now,4.2);
        // Walk for two seconds, stop, then a burst of three.
        const float Walk=float(FMath::SmoothStep(0.,.35,Cycle)*(1.-FMath::SmoothStep(1.7,2.05,Cycle)))*16.f;
        const double Burst=Cycle-2.7,LoopShot=Burst<0 ? 10. : Burst-FMath::Min(2.,FMath::FloorToDouble(Burst/.15))*.15;
        const float Open=Opening(Style,Walk,FMath::Min(LoopShot,Now-E.FiredAt));
        const bool bSight=E.bSight || E.Target==2 || (!E.Picking() && (E.Focus==AimMode || E.Focus==AimSize || E.Focus==Colour+2));
        Out.PushClip(FSlateClippingZone(GeoOf(Stage)));
        Cross(Style,Stage.GetCenter(),E.bZoom ? 3.f : 1.f,bSight,Open);
        Out.PopClip();
        Round(Stage,0,FLinearColor::Transparent,Line,1.f);
        Text(Stage.Min.X+10,Stage.Max.Y-22,10,bSight ? TEXT("Aiming down sights") : TEXT("Not aiming"),
            E.Scene==1 || E.Scene==2 ? Cobalt : Fog,Bold);

        const auto Button=[&](int32 Item,const FString& Value,bool bOn=false,bool bEnabled=true)
        {
            const FBox2D R=Area(Item,Style);
            const bool bFocus=E.Focus==Item && bEnabled;
            Round(R,4,bFocus ? Gold : Dark,bOn ? Gold : Line,1.f);
            Caption(R,11,Value,bFocus ? Cobalt : bOn ? Gold : bEnabled ? White : Fog.CopyWithNewOpacity(.45f));
        };
        Button(Backdrop,TEXT("Background"));
        Button(Zoom,TEXT("Zoom 3×"),E.bZoom);
        Button(Sight,TEXT("Preview aiming"),E.bSight);

        const auto Thumb=[&](int32 Item,const FStyle* Shown)
        {
            const FBox2D R=Area(Item,Style);
            const bool bFocus=E.Focus==Item,bUsed=Shown && *Shown==Style;
            Round(R,4,Dark,bFocus ? Gold : bUsed ? Lime : Line,bFocus || bUsed ? 2.f : 1.f);
            if (!Shown)
            {
                Caption(R,16,TEXT("+"),bFocus ? Gold : Fog);
                return;
            }
            const float Extent=Shown->Shape==EShape::Dot ? 7.f*Shown->DotSize*.01f :
                float(Shown->Length+Shown->Thickness+(Shown->Shape==EShape::Cross ? FMath::Max(0,Shown->Gap) : 0));
            Out.PushClip(FSlateClippingZone(GeoOf(R.ExpandBy(-2.))));
            Cross(*Shown,R.GetCenter(),FMath::Min(1.5f,27.f/FMath::Max(1.f,Extent)),false,0.f);
            Out.PopClip();
        };
        const bool bPreset=E.Focus>=Preset && E.Focus<Preset+Presets().Num();
        Text(Left,437,11,bPreset ? FString(TEXT("Presets · "))+Presets()[E.Focus-Preset].Name : FString(TEXT("Presets")),Fog,Bold);
        for (int32 I=0;I<Presets().Num();++I) Thumb(Preset+I,&Presets()[I].Style);
        FStyle Saved;
        const bool bSlot=E.Focus>=Stored && E.Focus<Backdrop;
        const bool bTaken=bSlot && ReadSlot(E.Focus-Stored,Saved);
        Text(Left,509,11,bTaken ? TEXT("Saved · Delete frees the slot") :
            bSlot ? TEXT("Saved · Enter saves the current crosshair") : TEXT("Saved"),Fog,Bold);
        for (int32 I=0;I<SlotCount;++I) Thumb(Stored+I,ReadSlot(I,Saved) ? &Saved : nullptr);

        if (!E.Picking())
        {
            for (const int32 Row : Rows(Style))
            {
                const FBox2D R=Area(Row,Style);
                const bool bFocus=E.Focus==Row;
                const double Y=R.Min.Y;
                Round(Box(Right,R.Max.Y,Width,1),0,Line);
                if (bFocus)
                {
                    Round(R,0,Gold.CopyWithNewOpacity(.09f));
                    Round(Box(Right,Y+4,3,RowStep-9),0,Gold);
                }
                Text(Right+14,Y+7,13,Label(Row,Style),bFocus ? Gold : White,Bold);
                const auto Names=Choices(Row);
                if (Names.Num())
                {
                    const float Step=ChoiceStep(Names.Num());
                    for (int32 I=0;I<Names.Num();++I)
                    {
                        const bool bOn=I==Chosen(Row,Style);
                        const FBox2D B=Box(ChoiceLeft(Names.Num())+I*Step+3,Y+4,Step-5,24);
                        Round(B,4,bOn ? Gold : FLinearColor::Transparent,Gold.CopyWithNewOpacity(bOn ? 1.f : .5f),1.f);
                        Caption(B,11,Names[I],bOn ? Cobalt : White);
                    }
                    continue;
                }
                if (const bool* Flag=Toggle(Row,Style))
                {
                    const float X=Right+Width-52;
                    Text(X-14,Y+7,12,*Flag ? TEXT("On") : TEXT("Off"),*Flag ? Gold : Fog,Bold,1.f);
                    Round(Box(X,Y+4,48,24),12,*Flag ? Gold.CopyWithNewOpacity(.28f) : Dark,*Flag ? Gold : Fog.CopyWithNewOpacity(.5f),1.5f);
                    if (*Flag) Pen.Brass({X+36,float(Y)+16},9);
                    else Round(Box(X+4,Y+8,16,16),8,ShadyportTambor::Steel,Fog,1.5f);
                    continue;
                }
                const FRange Slider=Range(Row,Style);
                const float T=FMath::Clamp(float(*Slider.Value-Slider.Low)/(Slider.High-Slider.Low),0.f,1.f);
                const float Knob=E.Drag==Row ? 18.f : 14.f;
                Round(Box(SlideLeft,Y+14,SlideWidth,5),2.5f,FLinearColor(1,1,1,.2f));
                if (T>0.f) Round(Box(SlideLeft,Y+14,FMath::Max(5.f,SlideWidth*T),5),2.5f,Gold);
                const float Grip=Knob*.5f+(bFocus ? 4.f : 2.f);
                Round(Box(SlideLeft+SlideWidth*T-Grip,Y+16.5-Grip,Grip*2,Grip*2),Grip,Cobalt);
                Pen.Brass({SlideLeft+SlideWidth*T,float(Y)+16.5f},Grip-2);
                const bool bPercent=Row==Size || Row==AimSize;
                Text(Right+Width-4,Y+7,12,FString::FromInt(*Slider.Value)+(bPercent ? TEXT("%") : TEXT(" px")),Gold,Bold,1.f);
            }
        }
        else
        {
            Text(Right,Top+1,14,FString(TEXT("Color · "))+Targets[E.Target],White,Bold);
            TArray<FVertex> Points;
            const auto Quad=[&](double X,double Y,double W,double H,FColor A,FColor B,FColor C,FColor D)
            {
                const auto Add=[&](double PX,double PY,FColor Color)
                {
                    Points.Add({FVector2f(PX,PY),FLinearColor::FromSRGBColor(Color)});
                };
                Add(X,Y,A);
                Add(X+W,Y,B);
                Add(X+W,Y+H,C);
                Add(X,Y,A);
                Add(X+W,Y+H,C);
                Add(X,Y+H,D);
            };
            const FBox2D P=Area(Plane,Style),H=Area(HueBar,Style),A=Area(AlphaBar,Style);
            constexpr int32 NX=34,NY=24,NH=60;
            constexpr float CW=PlaneWidth/NX,CH=PlaneHeight/NY,HW=PlaneWidth/NH;
            const auto Shade=[&](int32 U,int32 V) { return FromHSV(E.Hue,float(U)/NX,1.f-float(V)/NY); };
            for (int32 Y=0;Y<NY;++Y)
                for (int32 X=0;X<NX;++X)
                    Quad(P.Min.X+X*CW,P.Min.Y+Y*CH,CW,CH,Shade(X,Y),Shade(X+1,Y),Shade(X+1,Y+1),Shade(X,Y+1));
            for (int32 I=0;I<NH;++I)
            {
                const FColor From=FromHSV(359.f*I/NH,1,1),To=FromHSV(359.f*(I+1)/NH,1,1);
                Quad(H.Min.X+I*HW,H.Min.Y,HW,20,From,To,To,From);
            }
            // Checkerboard under the opacity bar.
            for (int32 I=0;I<68;++I)
            {
                const FColor C=(I%34+I/34)%2 ? FColor(120,130,142) : FColor(74,84,98);
                Quad(A.Min.X+I%34*10,A.Min.Y+I/34*10,10,10,C,C,C,C);
            }
            const FColor Solid=FromHSV(E.Hue,E.Saturation,E.Value),Clear(Solid.R,Solid.G,Solid.B,0);
            Quad(A.Min.X,A.Min.Y,PlaneWidth,20,Clear,Solid,Solid,Clear);
            Mesh(Points);
            const auto Grip=[&](const FBox2D& R,float T,bool bOn)
            {
                const double X=R.Min.X+PlaneWidth*T;
                Round(Box(X-6,R.Min.Y-5,12,30),5,FLinearColor::Transparent,Cobalt,4.f);
                Round(Box(X-5,R.Min.Y-4,10,28),4,FLinearColor::Transparent,bOn ? Gold : White,2.f);
            };
            const FVector2D Dot(P.Min.X+PlaneWidth*E.Saturation,P.Min.Y+PlaneHeight*(1.f-E.Value));
            Round(Box(Dot.X-9,Dot.Y-9,18,18),9,FLinearColor::Transparent,Cobalt,4.f);
            Round(Box(Dot.X-8,Dot.Y-8,16,16),8,FLinearColor::Transparent,E.Field<2 ? Gold : White,2.f);
            Grip(H,E.Hue/359.f,E.Field==2);
            Grip(A,E.Opacity,E.Field==3);

            const double X=Right+370;
            const FBox2D Chip=Box(X,PlaneTop,110,48),Code=Box(X+122,PlaneTop,228,48);
            Round(Chip,4,FLinearColor::FromSRGBColor(Solid),Line,1.f);
            Round(Code,4,Dark,E.Hex.IsEmpty() ? Line : Gold,1.f);
            Text(Code.Min.X+16,Code.Min.Y+12,17,E.Hex.IsEmpty() ? FString::Printf(TEXT("#%02X%02X%02X"),Solid.R,Solid.G,Solid.B) :
                TEXT("#")+E.Hex+TEXT("_"),E.Hex.IsEmpty() ? White : Gold,Bold);
            Text(X,PlaneTop+58,11,FString::Printf(TEXT("R %d    G %d    B %d    Opacity %d%%"),Solid.R,Solid.G,Solid.B,
                FMath::RoundToInt(E.Opacity*100)),Fog,Bold);
            Text(X,PlaneTop+80,11,TEXT("Type the six characters of the code."),Fog,Regular);
            for (int32 I=0;I<UE_ARRAY_COUNT(Palette);++I)
            {
                const bool bOn=Palette[I].R==Solid.R && Palette[I].G==Solid.G && Palette[I].B==Solid.B;
                Round(Area(Swatch+I,Style),4,FLinearColor::FromSRGBColor(Palette[I]),bOn ? White : Line,bOn ? 3.f : 1.f);
            }
            const FBox2D Done=Area(Close,Style);
            Round(Done,4,Gold);
            Caption(Done,12,TEXT("Done"),Cobalt);
        }

        for (int32 I=0;I<3;++I)
        {
            const FBox2D R=Area(Colour+I,Style);
            const bool bOn=E.Target==I || E.Focus==Colour+I;
            const FColor C=TargetColour(Style,I);
            Round(R,4,Dark,bOn ? Gold : Line,bOn ? 2.f : 1.f);
            Round(Box(R.Min.X+6,R.Min.Y+6,36,24),3,FLinearColor::FromSRGBColor(FColor(C.R,C.G,C.B)),Line,1.f);
            Text(R.Min.X+52,R.Min.Y+10,11,Targets[I],bOn ? Gold : White,Bold);
            Text(R.Max.X-12,R.Min.Y+10,11,FString::Printf(TEXT("#%02X%02X%02X"),C.R,C.G,C.B),Fog,Bold,1.f);
        }
        Button(Copy,TEXT("Copy code"));
        Button(Paste,TEXT("Paste code"));
        Button(Undo,TEXT("Undo"),false,E.bUndo);
        Button(Reset,TEXT("Restore original"));
        if (!E.Notice.IsEmpty()) Text(Right,645,11,E.Notice,E.bWarning ? Alert : Lime,Bold);

        if (bMatch)
        {
            const FBox2D R=Area(ExitMenu,Style);
            const bool bFocus=E.Focus==ExitMenu;
            Round(R,6,bFocus ? Alert : Dark,Alert,1.f);
            Text(R.Min.X+20,R.Min.Y+10,14,TEXT("Quit to menu"),bFocus ? Cobalt : Alert,Bold);
            Text(R.Min.X+200,R.Min.Y+12,11,TEXT("The game keeps running"),bFocus ? Cobalt : Fog,Regular);
        }
        return Layer;
    }
}
