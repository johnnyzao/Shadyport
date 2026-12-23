#include "ShadyportSettingsBoard.h"
#include "ShadyportGuildEmblem.h"
#include "ShadyportNametags.h"
#include "ShadyportSettingsPanel.h"
#include "ShadyportText.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"

namespace ShadyportSettingsBoard
{
    using namespace ShadyportSettingsPlane;
    using ShadyportSettingsPanel::EPage;
    using ShadyportSettingsPanel::FPanel;
    using ShadyportType::EFace;

    namespace
    {
        enum ESheet : uint8
        {
#define PANEL_SHEET(Name,...) Sheet##Name,
#include "ShadyportSettingsParts.inl"
#undef PANEL_SHEET
            SheetCount
        };
        struct FSheet { const TCHAR* Name; double Wide,High; };
        constexpr FSheet Sheets[]={
#define PANEL_SHEET(Name,Wide,High) {TEXT(#Name),Wide,High},
#include "ShadyportSettingsParts.inl"
#undef PANEL_SHEET
        };
        const FPart Parts[]={
#define PANEL_PART(Name,Picture,X,Y,W,H,PX,PY,PW,PH) {Sheet##Picture,Box(X,Y,W,H),Box(PX,PY,PW,PH)},
#include "ShadyportSettingsParts.inl"
#undef PANEL_PART
        };
        constexpr uint8 Lights[2][14][24]={
#define PANEL_LIGHT
#include "ShadyportSettingsParts.inl"
#undef PANEL_LIGHT
        };
        float LightAt(bool bMatch,double X,double Y)
        {
            const float U=FMath::Clamp(float(X/1920*23),0.f,22.999f),V=FMath::Clamp(float(Y/1080*13),0.f,12.999f);
            const int32 C=int32(U),R=int32(V);
            const auto& Map=Lights[bMatch];
            return FMath::BiLerp<float>(Map[R][C],Map[R][C+1],Map[R+1][C],Map[R+1][C+1],U-C,V-R)*.01f;
        }
        // Where each loose piece was photographed, under the light of the menu.
        FVector2D Studio(EPart Part)
        {
            switch (Part)
            {
            case Blank: return FVector2D(720,580);
            case Lever0: case Lever1: case Lever2: case Lever3: case Lever4: return FVector2D(300+130*(Part-Lever0),400);
            case Knob: return FVector2D(1000,400);
            case Slide: return FVector2D(1120,400);
            case Off: return FVector2D(300,220);
            case On: return FVector2D(420,220);
            case QuitOn: return FVector2D(550,220);
            case QuitOff: return FVector2D(690,220);
            case Window: return FVector2D(1040,220);
            case LampOff: return FVector2D(800,220);
            default: return FVector2D(870,220);
            }
        }
        // The light of the pictures is a share of the value on the screen. Slate multiplies light instead.
        FLinearColor Shade(float Light,float Alpha=1)
        {
            const float V=FMath::Pow(FMath::Clamp(Light,0.f,1.f),2.2f);
            return FLinearColor(V,V,V,Alpha);
        }
        FLinearColor Lit(FLinearColor Color,float Light) { return (Color*Shade(Light)).CopyWithNewOpacity(Color.A); }
        FString Say(const FString& Text) { return ShadyportText::Show(Text); }
        FSlateFontInfo Type(EFace Face,float Px) { return ShadyportType::Font(Face,Px*.75f/ShadyportType::Fit(Face)); }

        TArray<FString> Wrap(EFace Face,float Px,const FString& Text,float Wide)
        {
            TArray<FString> Words,Lines;
            Text.ParseIntoArrayWS(Words);
            FString Line;
            for (const FString& Word : Words)
            {
                const FString Longer=Line.IsEmpty() ? Word : Line+TEXT(" ")+Word;
                if (!Line.IsEmpty() && FPen::Width(Face,Px,Longer)>Wide)
                {
                    Lines.Add(Line);
                    Line=Word;
                }
                else Line=Longer;
            }
            if (!Line.IsEmpty()) Lines.Add(Line);
            return Lines;
        }
    }
    static_assert(UE_ARRAY_COUNT(Sheets)==SheetCount);
    static_assert(UE_ARRAY_COUNT(Parts)==PartCount);

    const FPart& PartOf(EPart Part) { return Parts[Part]; }

    // ---- Pictures

    FPictures::FPictures(bool bInMatch) :bMatch(bInMatch)
    {
        const TArray<uint8> Wanted=bMatch ? TArray<uint8>{SheetMatch,SheetLid,SheetParts,SheetSheets,SheetPaper} :
            TArray<uint8>{SheetPlate,SheetParts,SheetKeys,SheetNotes,SheetPaper};
        for (const uint8 One : Wanted)
        {
            const FString Name=FString(TEXT("T_Panel"))+Sheets[One].Name;
            auto* Texture=LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Art/Menu/Settings/%s.%s"),*Name,*Name),nullptr,LOAD_NoWarn);
            if (!Texture)
            {
                UE_LOG(LogTemp,Error,TEXT("SHADYPORT_SETTINGS missing picture %s"),*Name);
                continue;
            }
            Kept.Emplace(Texture);
            const FVector2D Size(Sheets[One].Wide,Sheets[One].High);
            for (int32 I=0;I<PartCount;++I)
            {
                if (Parts[I].Sheet!=One) continue;
                Brushes[I].SetResourceObject(Texture);
                Brushes[I].ImageSize=Parts[I].Pixels.GetSize();
                Brushes[I].SetUVRegion(FBox2f(FVector2f(Parts[I].Pixels.Min/Size),FVector2f(Parts[I].Pixels.Max/Size)));
            }
            if (One==SheetPaper) Sheet.SetResourceObject(Texture);
        }
    }

    FSlateBrush FPictures::Paper(const FBox2D& Place) const
    {
        // The two halves of the picture are the whole plane at a quarter of its size: the menu and the match.
        const auto Map=[this](FVector2D P) { return FVector2f(FMath::Clamp(P.X/1920,.002,.998)*.5+(bMatch ? .5 : 0.),FMath::Clamp(P.Y/1080,0.,1.)); };
        FSlateBrush Brush=Sheet;
        Brush.SetUVRegion(FBox2f(Map(Place.Min),Map(Place.Max)));
        return Brush;
    }

    // ---- Pen

    FPen::FPen(const FGeometry& InGeometry,float InScale,FVector2f InOrigin,FSlateWindowElementList& InOut,int32 InLayer,const FPictures& InPictures)
        :Geometry(InGeometry),Scale(InScale),Origin(InOrigin),Out(InOut),Pictures(InPictures),Base(InLayer),Layer(InLayer),Top(InLayer)
    {
        Flat();
    }

    void FPen::Tilt(float Degrees,FVector2D InPivot)
    {
        Turned=FMath::DegreesToRadians(Degrees);
        Pivot=InPivot;
        Plane=Geometry.MakeChild(FVector2f(1920,1080),FSlateLayoutTransform(Scale,Origin),FSlateRenderTransform(FQuat2D(Turned)),
            FVector2f(Pivot/FVector2D(1920,1080)));
    }
    void FPen::Flat()
    {
        Turned=0;
        Plane=Geometry.MakeChild(FVector2f(1920,1080),FSlateLayoutTransform(Scale,Origin));
    }

    void FPen::PartIn(EPart Piece,const FBox2D& R,float Light,float Alpha)
    {
        FSlateDrawElement::MakeBox(Out,Layer,Plane.ToPaintGeometry(FVector2f(R.GetSize()),FSlateLayoutTransform(FVector2f(R.Min))),
            Pictures.Brush(Piece),ESlateDrawEffect::None,Shade(Light,Alpha));
    }
    void FPen::Part(EPart Piece,float Light,float Alpha) { PartIn(Piece,Parts[Piece].Place,Light,Alpha); }
    void FPen::PartAt(EPart Piece,double X,double Y,float Light,float Alpha)
    {
        const FBox2D& R=Parts[Piece].Place;
        PartIn(Piece,FBox2D(R.Min+FVector2D(X,Y),R.Max+FVector2D(X,Y)),Light,Alpha);
    }

    void FPen::Fill(const FBox2D& R,FLinearColor Color,float Round,FLinearColor Edge,float EdgeWide,float Degrees)
    {
        const FSlateRoundedBoxBrush Brush(FLinearColor::White,Round,Edge,EdgeWide);
        FSlateDrawElement::MakeBox(Out,Layer,Plane.ToPaintGeometry(FVector2f(R.GetSize()),FSlateLayoutTransform(FVector2f(R.Min)),
            FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(Degrees)))),&Brush,ESlateDrawEffect::None,Color);
    }

    void FPen::Gradient(const FBox2D& R,FLinearColor Up,FLinearColor Down)
    {
        const FVector2f Size(R.GetSize());
        // Slate names the axis across the bands.
        FSlateDrawElement::MakeGradient(Out,Layer,Plane.ToPaintGeometry(Size,FSlateLayoutTransform(FVector2f(R.Min))),
            {FSlateGradientStop(FVector2f::ZeroVector,Up),FSlateGradientStop(Size,Down)},Orient_Horizontal);
    }

    void FPen::Mesh(const TArray<ShadyportCrosshair::FVertex>& Points)
    {
        if (Points.IsEmpty() || !FSlateApplication::IsInitialized()) return;
        TArray<FSlateVertex> Vertices;
        TArray<SlateIndex> Indices;
        Vertices.Reserve(Points.Num());
        Indices.Reserve(Points.Num());
        // Custom vertices reach the screen without the colour conversion of the other elements.
        for (const auto& P : Points)
        {
            Indices.Add(SlateIndex(Vertices.Num()));
            Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(Plane.GetAccumulatedRenderTransform(),P.At,
                FVector2f::ZeroVector,P.Color.ToFColor(true)));
        }
        const auto Handle=FSlateApplication::Get().GetRenderer()->GetResourceHandle(*FCoreStyle::Get().GetBrush("WhiteBrush"));
        FSlateDrawElement::MakeCustomVerts(Out,Layer,Handle,Vertices,Indices,nullptr,0,0);
    }

    void FPen::Clip(const FBox2D& R)
    {
        // Straight on the screen: a turned mask would need a stencil. Papers turn less than half a degree.
        const FVector2D Middle=Pivot+(R.GetCenter()-Pivot).GetRotated(FMath::RadiansToDegrees(Turned));
        const FVector2f Size(R.GetSize());
        Out.PushClip(FSlateClippingZone(Geometry.ToPaintGeometry(Size,FSlateLayoutTransform(Scale,Origin+(FVector2f(Middle)-Size*.5f)*Scale))));
    }
    void FPen::EndClip() { Out.PopClip(); }

    float FPen::Width(EFace Face,float Px,const FString& Text)
    {
        if (!FSlateApplication::IsInitialized()) return Text.Len()*Px*.45f;
        return FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text,Type(Face,Px)).X;
    }
    float FPen::Fit(EFace Face,float Px,const FString& Text,float Limit)
    {
        const float W=Width(Face,Px,Text);
        return W>Limit ? Px*Limit/W : Px;
    }

    void FPen::Word(EFace Face,double X,double Y,float Px,const FString& Text,FLinearColor Color,float Align,float Degrees)
    {
        if (Text.IsEmpty()) return;
        const FSlateFontInfo Shape=Type(Face,Px);
        const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        const float W=Measure->Measure(Text,Shape).X,H=Measure->GetMaxCharacterHeight(Shape),Rise=H+Measure->GetBaseline(Shape);
        const FVector2f Place(float(X)-W*Align,float(Y)+.35f*Px-Rise);
        const FVector2f Around(W ? Align : 0.f,H ? (Rise-.35f*Px)/H : .5f);
        FSlateDrawElement::MakeText(Out,Layer,Plane.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(Place),
            FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(Degrees))),Around),Text,Shape,ESlateDrawEffect::None,Color);
    }

    float FPen::Block(EFace Face,double X,double Y,float Wide,float High,float Px,float LineHigh,const FString& Text,FLinearColor Color,bool bMiddle)
    {
        const auto Lines=Wrap(Face,Px,Text,Wide);
        const float Step=Px*LineHigh,Used=Step*Lines.Num();
        if (bMiddle) Y+=(High-Used)*.5;
        for (int32 I=0;I<Lines.Num();++I) Word(Face,X,Y+Step*(I+.5),Px,Lines[I],Color);
        return Used;
    }

    void FPen::Tag(const FBox2D& R,const FString& Text,float Px,bool bOn,float Degrees,float Left)
    {
        const int32 Height=Layer-Base;
        // A soft shadow in three steps.
        for (const float Grow : {2.f,.8f,-.4f})
            Fill(Middle(R.GetCenter().X+2,R.GetCenter().Y+3,R.GetSize().X+2*Grow,R.GetSize().Y+2*Grow),FLinearColor(0,0,0,.26f),2,FLinearColor::Transparent,0,Degrees);
        Z(Height+1);
        if (bOn) Fill(R,Gold,0,FLinearColor::Transparent,0,Degrees);
        else
        {
            const FSlateBrush Paper=Pictures.Paper(R);
            FSlateDrawElement::MakeBox(Out,Layer,Plane.ToPaintGeometry(FVector2f(R.GetSize()),FSlateLayoutTransform(FVector2f(R.Min)),
                FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(Degrees)))),&Paper);
        }
        Z(Height+2);
        if (Left>=0) Word(EFace::Label,R.Min.X+Left,R.GetCenter().Y,Px,Text,Ink,0,Degrees);
        else Word(EFace::Label,R.GetCenter().X,R.GetCenter().Y,Px,Text,Ink,.5f,Degrees);
        Z(Height);
    }

    void FPen::KeyCap(double X,double Y,const FString& Text)
    {
        const int32 Height=Layer-Base;
        const FBox2D R=Middle(X,Y,20+13*Text.Len(),30);
        const float L=FMath::Min(1.1f,Light(X,Y)/.804f*1.25f);
        for (const float Grow : {2.f,0.f}) Fill(Middle(X+3,Y+5,R.GetSize().X+2*Grow,30+2*Grow),FLinearColor(0,0,0,.3f),5);
        Z(Height+1);
        Fill(R,Lit(RGB(0x141415),L),4,Lit(RGB(0x2A2A2B),L),1);
        Z(Height+2);
        Word(EFace::Label,X,Y,20,Text,Lit(RGB(0xE6DCC6),L),.5f);
        Z(Height);
    }

    float FPen::Light(double X,double Y) const { return LightAt(Pictures.bMatch,X,Y); }
    float FPen::LightOf(EPart Piece,double X,double Y) const
    {
        const FVector2D From=Studio(Piece);
        return Light(X,Y)/LightAt(false,From.X,From.Y);
    }

    // ---- Movement

    void FMotion::Tick(const FPanel& Panel,const ShadyportSettings::FValues& Prefs,float Dt)
    {
        const auto List=Panel.Controls(Prefs);
        const int32 Key=int32(Panel.Page)*64+Panel.VideoGroup*8+List.Num()*1024;
        const bool bJump=Key!=Held;
        Held=Key;
        Power+=Dt;
        bMoving=Power<.6;
        for (int32 I=0;I<FMath::Min(List.Num(),int32(UE_ARRAY_COUNT(At)));++I)
        {
            const FControl& C=List[I];
            const float Goal=C.At*4;
            if (bJump) { Lever[I]=Goal; At[I]=C.At; }
            // A lever crosses in 64 ms. Pointers settle in about 100 ms, and a dragged cursor stays under the pointer.
            Lever[I]=FMath::FInterpConstantTo(Lever[I],Goal,Dt,62.5f);
            At[I]=Panel.Dragging() || FMath::Abs(At[I]-C.At)<.003f ? C.At : FMath::Lerp(At[I],C.At,1-FMath::Exp(-Dt/.028f));
            bMoving|=Lever[I]!=Goal || At[I]!=C.At;
        }
    }

    // ---- Page

    namespace
    {
        // Lamps and windows come on line by line, with one flicker.
        float PowerAt(const FMotion& Motion,int32 Line)
        {
            const double T=(Motion.Power-.038*Line)/.24;
            return T<.25 ? 0.f : T<.45 ? 1.f : T<.7 ? .15f : 1.f;
        }

        void PaintControl(FPen& Pen,const FControl& C,const FMotion& Motion,int32 Line,float Y,bool bOn)
        {
            const float Light=Pen.Light(ControlX,Y)/.804f,Power=PowerAt(Motion,Line);
            const FLinearColor Words=Lit(Cream,Light);
            Pen.Z(1);
            Pen.PartAt(LampOff,522,Y,Pen.LightOf(LampOff,522,Y));
            Pen.PartAt(Window,WindowX,Y,Pen.LightOf(Window,WindowX,Y));
            Pen.Z(2);
            if (bOn && Power>0) Pen.PartAt(LampOn,522,Y,1,Power);
            static constexpr float Tilts[]={.12f,-.1f,.05f,-.14f,.09f};
            const FBox2D Label=Middle(706,Y,324,50);
            const float Px=FPen::Fit(EFace::Label,33,C.Name,296);
            if (Px>=22) Pen.Tag(Label,C.Name,Px,bOn,Tilts[Line%5],14);
            else
            {
                Pen.Tag(Label,FString(),21,bOn,Tilts[Line%5]);
                Pen.Z(4);
                Pen.Block(EFace::Label,Label.Min.X+14,Label.Min.Y,290,50,21,23.f/21,C.Name,Ink,true);
            }

            if (C.Kind==EControl::Switch)
            {
                Pen.Z(1);
                const EPart Lever=EPart(Lever0+FMath::Clamp(FMath::RoundToInt32(Motion.Lever[Line]),0,4));
                Pen.PartAt(Lever,ControlX,Y,Pen.LightOf(Lever,ControlX,Y));
                Pen.Z(2);
                Pen.Word(EFace::Label,ControlX-58,Y,20,TEXT("OFF"),Words.CopyWithNewOpacity(C.At<.5f ? 1.f : .42f),.5f);
                Pen.Word(EFace::Label,ControlX+58,Y,20,TEXT("ON"),Words.CopyWithNewOpacity(C.At>.5f ? 1.f : .42f),.5f);
            }
            else if (C.Kind==EControl::Fader)
            {
                Pen.Z(1);
                Pen.Fill(Middle(ControlX,Y+5,212,9),RGB(0x020202));
                for (int32 I=0;I<C.Marks;++I) Pen.Fill(Box(ControlX-97+192.*I/(C.Marks-1),Y-20,2,9),Words);
                const double X=TrackLeft+TrackWide*Motion.At[Line];
                Pen.Z(2);
                Pen.PartAt(Slide,X,Y+5,Pen.LightOf(Slide,ControlX,Y));
                Pen.Z(3);
                Pen.Fill(Box(X-2,Y-13,4,36),bOn ? Gold : Words);
            }
            else
            {
                Pen.Z(1);
                Pen.PartAt(Knob,ControlX,Y,Pen.LightOf(Knob,ControlX,Y));
                Pen.Z(2);
                for (int32 I=0;I<C.Marks;++I)
                {
                    const double Angle=FMath::DegreesToRadians(-120+240.*I/(C.Marks-1));
                    const bool bNow=I==C.Index;
                    const float Wide=bNow ? 9.4f : 6.4f;
                    Pen.Fill(Middle(ControlX+41*FMath::Sin(Angle),Y-41*FMath::Cos(Angle)*.86,Wide,Wide),Words.CopyWithNewOpacity(bNow ? 1.f : .42f),Wide*.5f);
                }
                const float Degrees=-120+240*Motion.At[Line];
                const double Angle=FMath::DegreesToRadians(Degrees);
                Pen.Fill(Middle(ControlX+13*FMath::Sin(Angle),Y-13*FMath::Cos(Angle),4,20),Words,0,FLinearColor::Transparent,0,Degrees);
            }

            if (Power<=0) return;
            Pen.Z(3);
            Pen.Word(EFace::Label,WindowX,Y,FPen::Fit(EFace::Label,32,C.Value,104),C.Value,Lit(Cream,Pen.Light(WindowX,Y)/.804f).CopyWithNewOpacity(Power),.5f);
            if (!bOn) return;
            Pen.Word(EFace::Label,WindowX-66,Y-3,38,TEXT("‹"),Gold.CopyWithNewOpacity(Power*(C.bFirst && C.Kind!=EControl::Switch ? .25f : 1.f)),.5f);
            Pen.Word(EFace::Label,WindowX+66,Y-3,38,TEXT("›"),Gold.CopyWithNewOpacity(Power*(C.bLast && C.Kind!=EControl::Switch ? .25f : 1.f)),.5f);
        }

        // How friends and enemies look in the match with the chosen colours.
        void PaintNames(FPen& Pen,const FBox2D& R)
        {
            const auto& Own=ShadyportNametags::Prefs();
            const FLinearColor White=FLinearColor::White,Friend(Own.Friend),Enemy(Own.Enemy);
            const FString Names[]={Say(TEXT("FRIEND")),Say(TEXT("ENEMY"))};
            const float Mark=Own.bNames && Own.bGuild ? 42+FPen::Width(EFace::Label,17,Own.Guild.Tag)+8 : 0;
            const float Wide[]={Own.bNames ? Mark+FPen::Width(EFace::Label,21,Names[0]) : 18,Own.bNames ? FPen::Width(EFace::Label,21,Names[1]) : 18};
            Pen.Z(12);
            Pen.Fill(R,RGB(0x10171F),3);
            Pen.Z(13);
            const double Y=R.GetCenter().Y;
            double X=R.GetCenter().X-(Wide[0]+26+Wide[1])*.5;
            if (!Own.bNames)
            {
                const bool bShapes=Own.Vision!=ShadyportNametags::Normal;
                if (bShapes) Pen.Fill(Middle(X+9,Y,15,15),FLinearColor::Transparent,7.5f,Friend,3.6f);
                else Pen.Fill(Middle(X+9,Y,14,14),Friend,7);
                X+=44;
                if (bShapes) Pen.Mesh({{FVector2f(X+9,Y-7.5),Enemy},{FVector2f(X+17,Y+7),Enemy},{FVector2f(X+1,Y+7),Enemy}});
                else Pen.Fill(Middle(X+9,Y,14,14),Enemy,7);
                return;
            }
            Pen.Word(EFace::Label,X+Mark,Y,21,Names[0],Friend);
            Pen.Word(EFace::Label,X+Wide[0]+26,Y,21,Names[1],Enemy);
            if (!Mark) return;
            Pen.Word(EFace::Label,X+42,Y,17,Own.Guild.Tag,White.CopyWithNewOpacity(.85f));
            Pen.Top=FMath::Max(Pen.Top,ShadyportGuildEmblem::Paint(Pen.Out,Pen.Layer,Pen.Geometry,Pen.Scale,Pen.Origin,Own.Guild,X+17,Y,34,White,
                ShadyportGuildEmblem::AccentColor(Own.Guild.Color)));
        }

        void PaintNote(FPen& Pen,const FPanel& Panel,const TArray<FControl>& List)
        {
            if (!List.IsValidIndex(Panel.Row)) return;
            const TCHAR* Source=Panel.Note();
            const FString Text=Source ? Say(Source) : FString(),Title=ShadyportType::Upper(List[Panel.Row].Name);
            const bool bSample=Panel.Page==EPage::General && Panel.VideoGroup>0;
            if (Text.IsEmpty() && !bSample) return;
            Pen.Z(10);
            if (Panel.InMatch())
            {
                Pen.Part(Strip);
                Pen.Tilt(-.3f,FVector2D(901,914));
                Pen.Z(11);
                double X=527;
                const float Px=FPen::Fit(EFace::Label,24,Title,190);
                Pen.Word(EFace::Label,X,914,Px,Title,Ink);
                X+=FPen::Width(EFace::Label,Px,Title)+22;
                if (bSample)
                {
                    const float Wide=Text.IsEmpty() ? 420 : 300;
                    PaintNames(Pen,Box(X,886,Wide,56));
                    X+=Wide+22;
                    Pen.Z(11);
                }
                Pen.Block(EFace::Text,X,862,1275-X,104,bSample ? 14.5f : Text.Len()>110 ? 16.5f : 18.f,1.25f,Text,Ink,true);
            }
            else
            {
                Pen.Part(Note);
                Pen.Tilt(.8f,FVector2D(1536,369));
                Pen.Z(11);
                double Y=bSample ? 272 : 278;
                Pen.Word(EFace::Label,1368,Y+13.5,FPen::Fit(EFace::Label,27,Title,330),Title,Ink);
                Pen.Fill(Box(1368,Y+35,336,2.5),Ink);
                Y+=37.5+(bSample ? 9 : 13);
                if (bSample)
                {
                    PaintNames(Pen,Box(1368,Y,336,46));
                    Y+=53;
                    Pen.Z(11);
                }
                const float Px=bSample ? (Text.Len()>95 ? 15.5f : 17.f) : Text.Len()>125 ? 17.4f : 19.5f;
                Pen.Block(EFace::Text,1368,Y,336,0,Px,bSample ? 1.14f : 1.32f,Text,Ink);
            }
            Pen.Flat();
        }

        void PaintKeys(FPen& Pen,const FPanel& Panel)
        {
            const auto& Keys=Panel.Keys;
            const bool bMatch=Panel.InMatch();
            const FBox2D Sheet=Panel.KeySheet();
            const int32 Columns=Panel.KeyColumns();
            const float Wide=Panel.KeyColumnWide();
            const FLinearColor Line=Ink.CopyWithNewOpacity(.2f);
            Pen.Z(10);
            Pen.Part(bMatch ? WideSheet : KeySheet);
            Pen.Tilt(bMatch ? -.4f : -.25f,Sheet.GetCenter());
            const auto Chip=[&](double X,double Y,float Px,const FString& Name)
            {
                const float W=FPen::Width(EFace::Label,Px,Name)+14*Px/19.5f;
                Pen.Z(12);
                Pen.Fill(Box(X,Y-14,W,28),Ink,4);
                Pen.Z(13);
                Pen.Word(EFace::Label,X+W*.5,Y,Px,Name,RGB(0xEEE4CC),.5f);
                return W;
            };
            // Head of the sheet: which page it is and how to turn it.
            {
                const FBox2D R=Panel.FlipArea();
                const double Y=R.GetCenter().Y;
                const double X=R.Min.X+Chip(R.Min.X,Y,20,Say(TEXT("Wheel")))+10;
                const FString Next=Say(bMatch ? TEXT("Change page") : Panel.KeyPage ? TEXT("Next page: on foot, weapons, bag, car and match") :
                    TEXT("Next page: hotbar, cipher, tuning and practice"));
                Pen.Word(EFace::Label,X,Y,20,FString::Printf(TEXT("%d / %d    %s"),Panel.KeyPage+1,Panel.KeyPages(),*Next),Ink);
            }
            for (int32 Column=0;Column<Columns;++Column)
            {
                const auto& Part=ShadyportSettingsPanel::KeyPart(Panel.KeyPage*Columns+Column);
                const FVector2D Head=Panel.KeyAt(Part.First)-FVector2D(0,40);
                Pen.Z(11);
                Pen.Fill(Box(Head.X,Head.Y+16,Wide,2.5),Ink);
                Pen.Word(EFace::Label,Head.X+7,Head.Y,17,Say(Part.Name),Faded);
                Pen.Word(EFace::Label,Head.X+Wide-191.5,Head.Y,17,Say(TEXT("PRIMARY")),Faded,.5f);
                Pen.Word(EFace::Label,Head.X+Wide-61.5,Head.Y,17,Say(TEXT("SECONDARY")),Faded,.5f);
                for (int32 I=Part.First;I<Part.Last;++I)
                {
                    const auto Action=EShadyportAction(I);
                    const FVector2D At=Panel.KeyAt(I);
                    const bool bRow=Keys.Row==I && !Panel.bQuit;
                    const FString Name=Say(ShadyportKeys::Label(Action));
                    const float Px=FPen::Fit(EFace::Label,22,Name,bMatch ? 450.f : 270.f);
                    Pen.Z(11);
                    Pen.Fill(Box(At.X,At.Y+22,Wide,1.5),Line);
                    Pen.Word(EFace::Label,At.X+7,At.Y,Px,Name,Ink);
                    if (bRow) Pen.Fill(Box(At.X+7,At.Y+12.5,FPen::Width(EFace::Label,Px,Name),4.5),RGB(0xE09A00));
                    for (const bool bAlt : {false,true})
                    {
                        const FBox2D R=Panel.KeyArea(I,bAlt);
                        const FKey Key=ShadyportKeys::Get(Action,bAlt);
                        const bool bFull=Key.IsValid(),bOn=bRow && Keys.bAlt==bAlt,bWaits=bOn && Keys.bCapture && !Keys.bConfirm;
                        const bool bChanged=bFull && (bAlt || Key!=ShadyportKeys::Default(Action));
                        FString Value=Say(bWaits ? FString(TEXT("Press…")) : bFull ? ShadyportKeys::Name(Key) : FString(TEXT("+")));
                        if (!bWaits && bFull && Action==EShadyportAction::FastMove && !Key.IsMouseButton() &&
                            Key!=EKeys::MouseScrollUp && Key!=EKeys::MouseScrollDown) Value=Say(Value+TEXT(" + click"));
                        const float Degrees=bChanged && !bOn ? -1.2f : 0.f;
                        Pen.Z(12);
                        if (bOn) Pen.Fill(R,bWaits && FMath::Fmod(FPlatformTime::Seconds(),.8)>.4 ? RGB(0xFFF3CF) : Gold,1);
                        else if (bChanged)
                        {
                            Pen.Fill(Middle(R.GetCenter().X,R.GetCenter().Y+2,125,35),FLinearColor(0,0,0,.25f),1,FLinearColor::Transparent,0,Degrees);
                            Pen.Z(13);
                            Pen.Fill(R,RGB(0xFFFDF6).CopyWithNewOpacity(.85f),0,FLinearColor::Transparent,0,Degrees);
                        }
                        else Pen.Fill(R,FLinearColor::Transparent,4,Ink.CopyWithNewOpacity(bFull ? .33f : .2f),1.5f);
                        Pen.Z(14);
                        Pen.Word(EFace::Label,R.GetCenter().X,R.GetCenter().Y,FPen::Fit(EFace::Label,22,Value,112),Value,
                            Ink.CopyWithNewOpacity(bFull || bOn ? 1.f : .47f),.5f,Degrees);
                    }
                }
            }
            const auto Foot=Panel.Footer();
            Pen.Z(13);
            Pen.Word(EFace::Label,Foot.At.X,Foot.At.Y,Foot.Px,Foot.Line,Keys.bWarning ? RGB(0x8C2413) : Ink);
            for (const auto& P : Foot.Prompts)
            {
                const float W=Chip(P.Area.Min.X,P.Area.GetCenter().Y,Foot.Px,Say(P.Key));
                Pen.Word(EFace::Label,P.Area.Min.X+W+6*Foot.Px/19.5f,P.Area.GetCenter().Y,Foot.Px,P.Text,Ink);
            }
            const FBox2D Restore=Panel.RestoreArea();
            const bool bRestore=!Keys.IsAction() && !Panel.bQuit;
            Pen.Z(12);
            Pen.Fill(Restore,bRestore ? Gold : FLinearColor::Transparent,4,bRestore ? Gold : Ink.CopyWithNewOpacity(.53f),1.5f);
            Pen.Z(13);
            Pen.Word(EFace::Label,Restore.GetCenter().X,Restore.GetCenter().Y,20,Say(TEXT("Restore defaults")),Ink,.5f);
            Pen.Flat();
        }
    }

    int32 Paint(const FView& View,const FGeometry& Geometry,float Scale,FVector2f Origin,FSlateWindowElementList& Out,int32 Layer)
    {
        const FPanel& Panel=View.Panel;
        const bool bMatch=Panel.InMatch();
        FPen Pen(Geometry,Scale,Origin,Out,Layer,View.Pictures);
        Pen.bAway=Panel.bQuit;
        Pen.Part(bMatch ? Body : Plate);

        Pen.Z(1);
        Pen.KeyCap(BreakerX,150,TEXT("Tab"));
        static constexpr float Tilts[]={.3f,-.2f,.15f,-.35f,.2f,-.1f};
        for (int32 I=0;I<int32(EPage::Count);++I)
        {
            const float Y=BreakerTop+BreakerStep*I;
            const bool bOn=int32(Panel.Page)==I;
            const FString Name=ShadyportType::Upper(Say(ShadyportSettingsPanel::SectionName(EPage(I))));
            Pen.Z(1);
            Pen.PartAt(bOn ? On : Off,BreakerX,Y,Pen.LightOf(bOn ? On : Off,BreakerX,Y));
            Pen.Tag(Middle(372,Y,182,48),Name,FPen::Fit(EFace::Label,28,Name,166),bOn,bOn ? 0.f : Tilts[I]);
        }
        if (bMatch)
        {
            const EPart Breaker=Panel.bLeaving ? QuitOff : QuitOn;
            const FString Name=ShadyportType::Upper(Say(TEXT("Quit to menu"))),Runs=Say(TEXT("The game keeps running"));
            Pen.Z(1);
            Pen.PartAt(Breaker,BreakerX,918,Pen.LightOf(Breaker,BreakerX,918));
            Pen.Tag(Middle(372,906,182,48),Name,FPen::Fit(EFace::Label,28,Name,166),Panel.bQuit);
            Pen.Word(EFace::Label,372,948,FPen::Fit(EFace::Label,19,Runs,182),Runs,Cream,.5f);
        }
        if (const int32 Groups=Panel.GroupCount();Groups>1)
        {
            Pen.Z(1);
            Pen.KeyCap(538,150,TEXT("PgUp"));
            for (int32 I=0;I<Groups;++I)
            {
                const FBox2D R=Panel.GroupArea(I);
                const FString Name=Panel.GroupName(I);
                Pen.Tag(R,Name,FPen::Fit(EFace::Label,27,Name,float(R.GetSize().X)-18),I==Panel.VideoGroup);
            }
            Pen.KeyCap(Panel.GroupArea(Groups-1).Max.X+44,150,TEXT("PgDn"));
        }
        if (Panel.OnKeys())
        {
            PaintKeys(Pen,Panel);
            return Pen.Top;
        }
        const auto List=Panel.Controls(View.Prefs);
        for (int32 I=0;I<List.Num();++I) PaintControl(Pen,List[I],View.Motion,I,Panel.RowY(I),Panel.Selected(I,List[I]));
        // A blank plate closes the first empty place.
        if (const float Y=Panel.RowY(List.Num());List.Num() && Y<(bMatch ? 800 : 930))
        {
            Pen.Z(1);
            Pen.PartAt(Blank,902,Y,Pen.LightOf(Blank,902,Y));
        }
        if (Panel.OnCrosshair()) ShadyportCrosshairPage::Paint(Panel.Crosshair,Pen);
        else PaintNote(Pen,Panel,List);
        return Pen.Top;
    }

    uint32 Stamp(const FView& View)
    {
        const FPanel& Panel=View.Panel;
        uint32 Hash=GetTypeHash(int32(Panel.Page)*4096+Panel.VideoGroup*256+Panel.Row*4+Panel.bQuit*2+Panel.bLeaving);
        const auto Add=[&Hash](const auto& Value) { Hash=HashCombineFast(Hash,GetTypeHash(Value)); };
        const double Now=FPlatformTime::Seconds();
        Add(int32(ShadyportText::Current()));
        for (const FControl& C : Panel.Controls(View.Prefs)) { Add(C.Value); Add(C.At); Add(C.Index); }
        for (const float V : View.Motion.Lever) Add(V);
        for (const float V : View.Motion.At) Add(V);
        for (int32 I=0;I<8;++I) Add(PowerAt(View.Motion,I));
        if (Panel.OnKeys())
        {
            const auto& K=Panel.Keys;
            Add(K.Row*64+K.bAlt+K.bCapture*2+K.bConfirm*4+K.bWarning*8+Panel.bResetPrompt*16);
            Add(Panel.KeyPage);
            Add(K.Notice);
            Add(ShadyportKeys::Revision());
            if (K.bCapture) Add(int64(Now/.4));
        }
        else if (Panel.OnCrosshair())
        {
            const auto& C=Panel.Crosshair;
            for (const int32 V : {C.Focus,C.Target,C.Field,C.Scene,int32(C.bZoom),int32(C.bWarning),int32(C.bUndo)}) Add(V);
            for (const float V : {C.Hue,C.Saturation,C.Value,C.Opacity}) Add(V);
            Add(C.Hex);
            Add(C.Notice);
            Add(ShadyportCrosshair::Current().Encode());
            if (C.Animated()) Add(Now);
        }
        else if (Panel.Page==EPage::General)
        {
            const auto& Names=ShadyportNametags::Prefs();
            Add(ShadyportGuildEmblem::Encode(Names.Guild));
            Add(Names.Friend.DWColor());
            Add(Names.Enemy.DWColor());
        }
        return Hash;
    }
}
