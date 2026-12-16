#pragma once
#include "CoreMinimal.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/Texture2D.h"
#include "ShadyportFonts.h"
#include "ShadyportText.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"

// Shared Bruma typography and navigation marks. Reference frame is 1280 by 720.
namespace ShadyportBruma
{
    inline FLinearColor RGB(uint32 Value,float Alpha=1)
    {
        auto C=FLinearColor::FromSRGBColor(FColor(Value>>16,(Value>>8)&255,Value&255));
        C.A=Alpha;
        return C;
    }
    // Sal & Cobalto approved palette (Branco Sal, Ciano Sinal, Névoa, Laranja Alerta, Cobalto Noite, Lima Tático)
    inline const FLinearColor Ivory=RGB(0xFFFFFF), Gold=RGB(0x4AD8E8), Fog=RGB(0xA8BDD0), Coral=RGB(0xFF6B3D), Night=RGB(0x0C1726), Lime=RGB(0xB8F25A);
    struct FPaper
    {
        const FGeometry& G;
        FSlateWindowElementList& Out;
        int32& L;
        float S;
        FVector2f Origin;
        UTexture2D* Atlas;
        FPaper(const FGeometry& Geometry,FSlateWindowElementList& Elements,int32& Layer,float Scale,UTexture2D* Tiles)
            :G(Geometry),Out(Elements),L(Layer),S(Scale),Origin((FVector2f(G.GetLocalSize())-FVector2f(1280,720)*S)*.5f),Atlas(Tiles){}
        FPaintGeometry At(float X,float Y,float W,float H) const
        {
            return G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(S,Origin+FVector2f(X,Y)*S));
        }
        void Box(float X,float Y,float W,float H,FLinearColor C,float R=0) const
        {
            const FSlateRoundedBoxBrush Brush(FLinearColor::White,R);
            FSlateDrawElement::MakeBox(Out,++L,At(X,Y,W,H),&Brush,ESlateDrawEffect::None,C);
        }
        void Shade(float X,float Y,float W,float H,FLinearColor A,FLinearColor B,bool Across=false) const
        {
            TArray<FSlateGradientStop> Stops;
            Stops.Emplace(FVector2f(0,0),A);
            Stops.Emplace(FVector2f(W,H),B);
            FSlateDrawElement::MakeGradient(Out,++L,At(X,Y,W,H),MoveTemp(Stops),Across?Orient_Vertical:Orient_Horizontal);
        }
        void Label(float X,float Mid,float Px,const FString& Name,FLinearColor C,float Limit=0,bool Center=false,bool Shadow=false) const
        {
            Write(ShadyportType::EFace::Label,X,Mid,Px,Name,C,Limit,Center,Shadow);
        }
        void Title(float X,float Mid,float Px,const FString& Name,FLinearColor C,float Limit=0,bool Center=false,bool Shadow=false) const
        {
            Write(ShadyportType::EFace::Title,X,Mid,Px,Name,C,Limit,Center,Shadow);
        }
        void Note(float X,float Mid,float Px,const FString& Name,FLinearColor C,float Limit=0,bool Center=false,bool Shadow=false) const
        {
            Write(ShadyportType::EFace::Text,X,Mid,Px,Name,C,Limit,Center,Shadow);
        }
        void Write(ShadyportType::EFace Face,float X,float Mid,float Px,const FString& Source,FLinearColor C,float Limit,bool Center,bool Shadow) const
        {
            if (Source.IsEmpty()) return;
            const FString Name=ShadyportText::Show(Source);
            const FSlateFontInfo Font=ShadyportType::Font(Face,Px*.75f);
            const auto Ext=FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Name,Font);
            const float K=Limit>0 && Ext.X>Limit ? float(Limit/Ext.X) : 1.f;
            const FVector2f Pos=Origin+S*FVector2f(X-(Center?float(Ext.X)*K*.5f:0),Mid-float(Ext.Y)*K*.5f);
            auto Text=[&](FVector2f Offset,FLinearColor Color)
            {
                auto Geo=G.ToPaintGeometry(FVector2f(1280,100),FSlateLayoutTransform(S*K,Pos+Offset*S));
                FSlateDrawElement::MakeText(Out,++L,Geo,Name,Font,ESlateDrawEffect::None,Color);
            };
            if (Shadow) Text(FVector2f(1,2),RGB(0x03121C,.55f*C.A));
            Text(FVector2f(0,0),C);
        }
        void Line(TArray<FVector2f> Points,FLinearColor C,float W=1.5f) const
        {
            FSlateDrawElement::MakeLines(Out,++L,At(0,0,1280,720),MoveTemp(Points),ESlateDrawEffect::None,C,true,W);
        }
        void Chevron(float X,float Y,float Sign,FLinearColor C) const
        {
            Line({{X-3*Sign,Y-7},{X+4*Sign,Y},{X-3*Sign,Y+7}},C,2);
        }
        void Tick(float X,float Y) const
        {
            Box(X-10,Y-10,20,20,Gold,10);
            Line({{X-4,Y},{X-1,Y+3},{X+5,Y-4}},Night,2);
        }
        void Sprite(UTexture2D* Sheet,int32 Id,int32 Rows,float X,float Y,float W,float H,FLinearColor Tint=FLinearColor::White) const
        {
            if (!Sheet || Id<0) return;
            FSlateBrush Brush;
            Brush.SetResourceObject(Sheet);
            const FVector2f Start(float(Id%8)/8,float(Id/8)/Rows);
            const FVector2f Bleed(.5f/Sheet->GetSizeX(),.5f/Sheet->GetSizeY());
            Brush.SetUVRegion(FBox2f(Start+Bleed,Start+FVector2f(.125f,1.f/Rows)-Bleed));
            FSlateDrawElement::MakeBox(Out,++L,At(X,Y,W,H),&Brush,ESlateDrawEffect::None,Tint);
        }
        void Tile(int32 Id,float X,float Y,float Side,float Alpha=1) const
        {
            if (!Atlas || Id<0) return;
            FSlateBrush Brush;
            Brush.SetResourceObject(Atlas);
            const FVector2f UV(float(Id%8)/8,float(Id/8)/8);
            Brush.SetUVRegion(FBox2f(UV,UV+FVector2f(.125f,.125f)));
            FSlateDrawElement::MakeBox(Out,++L,At(X-Side/2,Y-Side/2,Side,Side),&Brush,ESlateDrawEffect::None,FLinearColor(1,1,1,Alpha));
        }
    };
    inline bool In(FVector2D Pt,float X,float Y,float W,float H)
    {
        return Pt.X>=X && Pt.X<X+W && Pt.Y>=Y && Pt.Y<Y+H;
    }
}
