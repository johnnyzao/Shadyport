#include "ShadyportGuildEmblem.h"
#include "ShadyportBrumaCanvas.h"
#include "Misc/Base64.h"
#include "ShadyportFonts.h"
#include "ShadyportText.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Layout/Geometry.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Dom/JsonValue.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace ShadyportGuildEmblem
{
namespace
{
    using FV=FVector2D;
    constexpr float Stroke=6.2f;

    struct FPen
    {
        TArray<FStroke>& Out;
        float S=1,DY=0;          // Symbol transform inside the frame.
        bool bAccent=false;
        FV T(FV P) const { return FV(48+(P.X-48)*S,48+DY+(P.Y-48)*S); }
        FStroke& Begin(bool bClosed=false,bool bFill=false)
        {
            FStroke& St=Out.AddDefaulted_GetRef();
            St.bClosed=bClosed; St.bFill=bFill; St.bAccent=bAccent;
            return St;
        }
        void Poly(std::initializer_list<FV> P,bool bClosed=false,bool bFill=false)
        {
            FStroke& St=Begin(bClosed,bFill);
            for (const FV& V:P) St.Points.Add(T(V));
        }
        static void Quad(TArray<FV>& Pts,FV A,FV C,FV B,int N=8)
        {
            for (int I=1;I<=N;++I)
            {
                const float U=float(I)/N;
                Pts.Add(A*(1-U)*(1-U)+C*2*U*(1-U)+B*U*U);
            }
        }
        void Circle(float CX,float CY,float R,bool bFill=false,int N=28)
        {
            FStroke& St=Begin(true,bFill);
            St.bDisc=bFill;
            for (int I=0;I<N;++I)
            {
                const float A=2*UE_PI*I/N;
                St.Points.Add(T(FV(CX+R*FMath::Cos(A),CY+R*FMath::Sin(A))));
            }
        }
        void RoundRect(float X,float Y,float W,float H,float R)
        {
            FStroke& St=Begin(true);
            const FV C[]={{X+W-R,Y+R},{X+W-R,Y+H-R},{X+R,Y+H-R},{X+R,Y+R}};
            for (int K=0;K<4;++K)
                for (int I=0;I<=4;++I)
                {
                    const float A=-UE_PI/2+K*UE_PI/2+I*(UE_PI/2)/4;
                    St.Points.Add(T(C[K]+FV(R*FMath::Cos(A),R*FMath::Sin(A))));
                }
        }
        // A wave of quadratic bumps, like "q6.5-7 13 0 t13 0 ..." in the study.
        void Wave(float X,float Y,float Amp,int Bumps)
        {
            TArray<FV> Pts{FV(X,Y)};
            for (int I=0;I<Bumps;++I)
            {
                const float A=X+13*I;
                Quad(Pts,FV(A,Y),FV(A+6.5f,Y+(I%2 ? Amp : -Amp)),FV(A+13,Y));
            }
            FStroke& St=Begin();
            for (const FV& V:Pts) St.Points.Add(T(V));
        }
        void Star(float CX,float CY,float R,float Ri,bool bFill)
        {
            FStroke& St=Begin(true,bFill);
            for (int I=0;I<10;++I)
            {
                const float A=-UE_PI/2+I*UE_PI/5,Q=I%2 ? Ri : R;
                St.Points.Add(T(FV(CX+Q*FMath::Cos(A),CY+Q*FMath::Sin(A))));
            }
        }
    };

    struct FFrame { float S,DY; };
    const FFrame Frames[ShapeCount]={{1.35f,0},{1,0},{.92f,-3},{.78f,0},{.9f,0},{.82f,-6},{1,0}};

    void Shape(FPen& P,int I)
    {
        switch (I)
        {
        case 1: P.Circle(48,48,38); break;
        case 2:
        {
            FStroke& St=P.Begin(true);
            St.Points={FV(48,8),FV(82,19),FV(82,46)};
            FPen::Quad(St.Points,FV(82,46),FV(82,74),FV(48,88));
            FPen::Quad(St.Points,FV(48,88),FV(14,74),FV(14,46));
            St.Points.Add(FV(14,19));
            break;
        }
        case 3: P.Poly({{48,6},{90,48},{48,90},{6,48}},true); break;
        case 4: P.Poly({{48,7},{84,28},{84,68},{48,89},{12,68},{12,28}},true); break;
        case 5: P.Poly({{16,10},{80,10},{80,62},{48,86},{16,62}},true); break;
        case 6: P.RoundRect(10,10,76,76,16); break;
        default: break;
        }
    }

    void Symbol(FPen& P,int I)
    {
        switch (I)
        {
        case 0:   // Anchor
            P.Circle(48,29,5); P.Poly({{48,34},{48,72}}); P.Poly({{39,42},{57,42}});
            { FStroke& St=P.Begin(); TArray<FV> Q{FV(30,58)}; FPen::Quad(Q,FV(30,58),FV(33,72),FV(48,72)); FPen::Quad(Q,FV(48,72),FV(63,72),FV(66,58)); for (const FV& V:Q) St.Points.Add(P.T(V)); }
            break;
        case 1:   // Lighthouse
            P.Poly({{40,70},{43,44},{53,44},{56,70}}); P.Poly({{37,44},{59,44}});
            P.Poly({{42,44},{42,35},{54,35},{54,44}}); P.Poly({{39,35},{48,27},{57,35}});
            break;
        case 2:   // Gull
        { FStroke& St=P.Begin(); TArray<FV> Q{FV(24,52)}; FPen::Quad(Q,FV(24,52),FV(36,38),FV(48,52)); FPen::Quad(Q,FV(48,52),FV(60,38),FV(72,52)); for (const FV& V:Q) St.Points.Add(P.T(V)); break; }
        case 3: P.Wave(22,44,7,4); P.Wave(22,58,7,4); break;   // Wave
        case 4: P.Star(48,49,23,10,false); break;              // Star
        case 5:   // Key
            P.Circle(36,48,9); P.Poly({{45,48},{72,48}}); P.Poly({{64,48},{64,57}}); P.Poly({{72,48},{72,54}});
            break;
        case 6: P.Poly({{27,63},{27,37},{37.5f,48},{48,32},{58.5f,48},{69,37},{69,63}},true); break;   // Crown
        case 7:   // Fish
        {
            FStroke& St=P.Begin(true); TArray<FV> Q{FV(24,48)};
            FPen::Quad(Q,FV(24,48),FV(39,31),FV(58,48)); FPen::Quad(Q,FV(58,48),FV(39,65),FV(24,48)); Q.Pop();
            for (const FV& V:Q) St.Points.Add(P.T(V));
            P.Poly({{58,48},{71,38},{71,58}},true); P.Circle(34,46,2.6f,true,10);
            break;
        }
        case 8: P.Poly({{54,24},{36,52},{50,52},{45,74},{66,44},{51,44}},true); break;   // Bolt
        case 9:   // Suitcase
            P.RoundRect(27,39,42,29,6);
            P.Poly({{40,39},{40,34},{40.6f,31.8f},{42.2f,30.6f},{44,30},{52,30},{53.8f,30.6f},{55.4f,31.8f},{56,34},{56,39}});
            break;
        case 10: P.Poly({{48,24},{56,48},{48,72},{40,48}},true); P.Circle(48,48,3,true,10); break;   // Needle
        default: break;   // Monogram is drawn as text.
        }
    }

    void Accent(FPen& P,int I)
    {
        P.bAccent=true; P.S=1; P.DY=0;
        switch (I)
        {
        case 1: P.Circle(36,79,3.6f,true,10); P.Circle(48,79,3.6f,true,10); P.Circle(60,79,3.6f,true,10); break;
        case 2: P.Poly({{6,30},{16,32}}); P.Poly({{80,32},{90,30}}); break;
        case 3: P.Wave(22,79,6,4); break;
        case 4: P.Star(48,17,8,3.5f,true); break;
        case 5: P.Poly({{24,72},{72,24}}); break;
        case 6: P.Poly({{48,1},{48,8}}); P.Poly({{19,11},{24,16}}); P.Poly({{77,11},{72,16}}); break;
        default: break;
        }
    }

    // Filled fan in screen pixels; every filled shape here is star-shaped around its centre.
    void Fan(const ShadyportHUDCanvas::FBruma& B,const TArray<FV>& Pts,FLinearColor C)
    {
        if (Pts.Num()<3) return;
        FV Mid=FV::ZeroVector;
        for (const FV& V:Pts) Mid+=V;
        Mid/=Pts.Num();
        FCanvasTriangleItem Item(Mid,Pts[0],Pts[1],GWhiteTexture);
        Item.BlendMode=SE_BLEND_Translucent;
        Item.TriangleList.Reset(Pts.Num());
        for (int I=0;I<Pts.Num();++I)
        {
            FCanvasUVTri T;
            T.V0_Pos=Mid; T.V1_Pos=Pts[I]; T.V2_Pos=Pts[(I+1)%Pts.Num()];
            T.V0_UV=T.V1_UV=T.V2_UV=FV::ZeroVector;
            T.V0_Color=T.V1_Color=T.V2_Color=C;
            Item.TriangleList.Add(T);
        }
        B.Canvas.DrawItem(Item);
    }
    void Dot(const ShadyportHUDCanvas::FBruma& B,FV At,float Radius,FLinearColor C)
    {
        TArray<FV> Pts;
        for (int I=0;I<10;++I) Pts.Add(At+FV(FMath::Cos(I*UE_PI/5),FMath::Sin(I*UE_PI/5))*Radius);
        Fan(B,Pts,C);
    }

    const TCHAR* const ShapeNames[]={TEXT("None"),TEXT("Circle"),TEXT("Shield"),TEXT("Diamond"),TEXT("Hexagon"),TEXT("Banner"),TEXT("Square")};
    const TCHAR* const SymbolNames[]={TEXT("Anchor"),TEXT("Lighthouse"),TEXT("Gull"),TEXT("Wave"),TEXT("Star"),TEXT("Key"),TEXT("Crown"),TEXT("Fish"),TEXT("Bolt"),TEXT("Suitcase"),TEXT("Needle"),TEXT("Monogram")};
    const TCHAR* const AccentNames[]={TEXT("None"),TEXT("Dots"),TEXT("Bars"),TEXT("Wave"),TEXT("Star"),TEXT("Slash"),TEXT("Rays")};
    const TCHAR* const ColorNames[]={TEXT("Signal Cyan"),TEXT("Gold"),TEXT("Coral"),TEXT("Sand"),TEXT("Violet")};
    const uint32 Colors[ColorCount]={0x4AD8E8,0xFFC01A,0xFF8FA3,0xE8D3A8,0xB9A2FF};
}

bool ValidTag(const FString& Tag)
{
    if (Tag.Len()!=3) return false;
    for (TCHAR C:Tag) if (C<'A' || C>'Z') return false;
    return true;
}
bool ValidName(const FString& Name)
{
    const FString T=Name.TrimStartAndEnd();
    if (T.Len()<3 || T.Len()>20 || T!=Name) return false;
    for (TCHAR C:Name) if (!(FChar::IsAlnum(C) || C==' ' || C=='\'' || C=='.' || C=='-')) return false;
    return true;
}
bool Valid(const FDesign& D)
{
    return D.Shape<ShapeCount && D.Symbol<SymbolCount && D.Accent<AccentCount && D.Color<ColorCount && ValidTag(D.Tag) && ValidName(D.Name);
}
FString CleanTag(const FString& Raw)
{
    FString Out;
    for (TCHAR C:Raw.ToUpper()) if (C>='A' && C<='Z' && Out.Len()<3) Out.AppendChar(C);
    return Out;
}

const TArray<FDesign>& Defaults()
{
    static const TArray<FDesign> List={
        {2,1,2,0,TEXT("Faroleiros"),TEXT("FAR")},{1,7,3,2,TEXT("Lota"),TEXT("LOT")},{3,2,1,3,TEXT("Gaivotas"),TEXT("GVT")},
        {4,0,0,0,TEXT("\u00C2ncora"),TEXT("ANC")},{5,6,4,1,TEXT("Foz"),TEXT("FOZ")},{6,8,5,4,TEXT("Raio"),TEXT("RAI")}};
    return List;
}
FLinearColor AccentColor(uint8 Color)
{
    return FLinearColor(FColor::FromHex(FString::Printf(TEXT("%06X"),Colors[FMath::Min<int32>(Color,ColorCount-1)])));
}
const TCHAR* ShapeName(int32 I) { return ShapeNames[FMath::Clamp(I,0,ShapeCount-1)]; }
const TCHAR* SymbolName(int32 I) { return SymbolNames[FMath::Clamp(I,0,SymbolCount-1)]; }
const TCHAR* AccentName(int32 I) { return AccentNames[FMath::Clamp(I,0,AccentCount-1)]; }
const TCHAR* ColorName(int32 I) { return ColorNames[FMath::Clamp(I,0,ColorCount-1)]; }

FString Encode(const FDesign& D)
{
    const auto Quote=[](const FString& S){ return TEXT("\"")+S.Replace(TEXT("\\"),TEXT("\\\\")).Replace(TEXT("\""),TEXT("\\\""))+TEXT("\""); };
    const FString Json=FString::Printf(TEXT("[%d,%d,%d,%d,%s,%s]"),D.Shape,D.Symbol,D.Accent,D.Color,*Quote(D.Name),*Quote(D.Tag));
    const FTCHARToUTF8 Utf8(*Json);
    FString B64=FBase64::Encode(reinterpret_cast<const uint8*>(Utf8.Get()),Utf8.Length());
    B64.ReplaceInline(TEXT("+"),TEXT("-")); B64.ReplaceInline(TEXT("/"),TEXT("_"));
    while (B64.EndsWith(TEXT("="))) B64.LeftChopInline(1);
    return TEXT("CLA1.")+B64;
}
bool Decode(const FString& Code,FDesign& Out)
{
    FString B64=Code.TrimStartAndEnd();
    if (!B64.RemoveFromStart(TEXT("CLA1."))) return false;
    while (B64.EndsWith(TEXT("="))) B64.LeftChopInline(1);
    B64.ReplaceInline(TEXT("-"),TEXT("+")); B64.ReplaceInline(TEXT("_"),TEXT("/"));
    while (B64.Len()%4) B64.AppendChar('=');
    TArray<uint8> Bytes;
    if (!FBase64::Decode(B64,Bytes)) return false;
    Bytes.Add(0);
    const FString Json=UTF8_TO_TCHAR(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()));
    TArray<TSharedPtr<FJsonValue>> Items;
    if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Items) || Items.Num()!=6) return false;
    FDesign D;
    double N[4];
    for (int I=0;I<4;++I) if (!Items[I].IsValid() || !Items[I]->TryGetNumber(N[I]) || N[I]<0 || N[I]>255) return false;
    D.Shape=uint8(N[0]); D.Symbol=uint8(N[1]); D.Accent=uint8(N[2]); D.Color=uint8(N[3]);
    if (!Items[4]->TryGetString(D.Name) || !Items[5]->TryGetString(D.Tag) || !Valid(D)) return false;
    Out=D;
    return true;
}
uint32 PackLook(const FDesign& D) { return D.Shape|(D.Symbol<<4)|(D.Accent<<8)|(D.Color<<12); }
void UnpackLook(uint32 Look,FDesign& D)
{
    D.Shape=FMath::Min<uint8>(Look&15,ShapeCount-1); D.Symbol=FMath::Min<uint8>((Look>>4)&15,SymbolCount-1);
    D.Accent=FMath::Min<uint8>((Look>>8)&15,AccentCount-1); D.Color=FMath::Min<uint8>((Look>>12)&15,ColorCount-1);
}

void Build(const FDesign& D,TArray<FStroke>& Out)
{
    Out.Reset();
    FPen P{Out};
    const int32 S=FMath::Min<int32>(D.Shape,ShapeCount-1);
    Shape(P,S);
    P.S=Frames[S].S; P.DY=Frames[S].DY;
    Symbol(P,FMath::Min<int32>(D.Symbol,SymbolCount-1));
    Accent(P,FMath::Min<int32>(D.Accent,AccentCount-1));
}

void Draw(const ShadyportHUDCanvas::FBruma& B,const FDesign& D,float CX,float CY,float Size,
          FLinearColor Line,FLinearColor AccentC,bool bMono)
{
    if (Size<=0) return;
    TArray<FStroke> Strokes;
    Build(D,Strokes);
    const float K=Size/96.f,Width=Stroke*K;
    const auto At=[&](const FV& P){ return FV(CX+(P.X-48)*K,CY+(P.Y-48)*K); };
    for (const FStroke& St:Strokes)
    {
        const FLinearColor C=St.bAccent && !bMono ? AccentC : Line;
        if (St.bFill)
        {
            TArray<FV> Px;
            for (const FV& P:St.Points) Px.Add(At(P)*B.Scale);
            Fan(B,Px,C);
            continue;
        }
        const int32 N=St.Points.Num();
        for (int I=0;I+1<N || (St.bClosed && I<N);++I)
        {
            const FV A=At(St.Points[I]),Z=At(St.Points[(I+1)%N]);
            B.Line(A.X,A.Y,Z.X,Z.Y,C,Width);
        }
        // Round joints, as stroke-linejoin round in the SVG.
        if (Width*B.Scale>2.5f)
            for (const FV& P:St.Points) Dot(B,At(P)*B.Scale,Width*B.Scale*.5f,C);
    }
    if (FMath::Min<int32>(D.Symbol,SymbolCount-1)==Monogram)
    {
        const FFrame& F=Frames[FMath::Min<int32>(D.Shape,ShapeCount-1)];
        B.DrawLabel(D.Tag,CX,CY+F.DY*K,27*F.S*K,Line,0,1,ShadyportType::EFace::Title,0);
    }
}

int32 Paint(FSlateWindowElementList& Out,int32 Layer,const FGeometry& G,float S,FVector2f Origin,
            const FDesign& D,float CX,float CY,float Size,FLinearColor Line,FLinearColor AccentC)
{
    if (Size<=0) return Layer;
    const auto Geo=[&](float X,float Y,float W,float H)
    {
        return G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(S,Origin+FVector2f(X,Y)*S));
    };
    TArray<FStroke> Strokes;
    Build(D,Strokes);
    const float K=Size/96.f;
    const auto At=[&](const FV& P){ return FVector2f(CX+(P.X-48)*K,CY+(P.Y-48)*K); };
    for (const FStroke& St:Strokes)
    {
        const FLinearColor Tint=St.bAccent ? AccentC : Line;
        if (St.bDisc)
        {
            FVector2f Lo(1e6f),Hi(-1e6f);
            for (const FV& P:St.Points) { Lo=FVector2f::Min(Lo,At(P)); Hi=FVector2f::Max(Hi,At(P)); }
            const float W=FMath::Max(1.f,Hi.X-Lo.X);
            const FSlateRoundedBoxBrush Brush(FLinearColor::White,W*.5f);
            FSlateDrawElement::MakeBox(Out,++Layer,Geo(Lo.X,Lo.Y,W,W),&Brush,ESlateDrawEffect::None,Tint);
            continue;
        }
        TArray<FVector2f> Points;
        for (const FV& P:St.Points) Points.Add(At(P));
        if (St.bClosed && Points.Num()) { const FVector2f First=Points[0]; Points.Add(First); }
        // Slate takes the thickness in screen pixels.
        FSlateDrawElement::MakeLines(Out,++Layer,Geo(0,0,1280,720),MoveTemp(Points),ESlateDrawEffect::None,Tint,true,
            FMath::Max(1.f,(St.bFill ? 3.f : Stroke)*K)*S);
    }
    if (FMath::Min<int32>(D.Symbol,SymbolCount-1)==Monogram)
    {
        const float Points=FMath::Max(6.f,Size*.22f);
        const auto Face=ShadyportType::EFace::Title;
        const auto Font=ShadyportType::Font(Face,Points);
        const float Wide=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(D.Tag,Font).X;
        FSlateDrawElement::MakeText(Out,++Layer,Geo(CX-Wide*.5f,CY-Size*.19f-ShadyportType::Lift(Face,Points),Size*2,Size),
            D.Tag,Font,ESlateDrawEffect::None,Line);
    }
    return Layer;
}
}
