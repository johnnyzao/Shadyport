#pragma once

#include "CanvasItem.h"
#include "ShadyportText.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/HUD.h"
#include "GlobalRenderResources.h"

namespace ShadyportHUDCanvas
{
    inline FLinearColor Paint(uint32 RGB, float Opacity=1.f)
    {
        return FLinearColor::FromSRGBColor(FColor(uint8(RGB>>16),uint8(RGB>>8),uint8(RGB)))
            .CopyWithNewOpacity(Opacity);
    }

    inline const FLinearColor Ink=Paint(0x173143,.98f);
    inline const FLinearColor Ivory=Paint(0xF5EBDD);
    inline const FLinearColor Slate=Paint(0x2A4A59);
    inline const FLinearColor Muted=Paint(0xAFCDCC);
    inline const FLinearColor Mint=Paint(0x91E1C0);
    inline const FLinearColor Coral=Paint(0xFF9B86);
    inline const FLinearColor Yellow=Paint(0xFFD232);
    inline const FLinearColor Blue=Paint(0x9CCBFD);

    struct FBoard
    {
        AHUD& HUD;
        UCanvas& Canvas;
        float Scale;

        void Panel(float X,float Y,float W,float H,FLinearColor Color=Ink,float Radius=12.f) const
        {
            if (W<=0.f || H<=0.f) return;
            const float R=FMath::Min3(Radius,W*.5f,H*.5f);
            const FVector2D Centers[]={{X+W-R,Y+R},{X+W-R,Y+H-R},{X+R,Y+H-R},{X+R,Y+R}};
            constexpr int32 Steps=4;
            constexpr int32 Sides=4*(Steps+1);
            FVector2D Points[Sides];
            for (int32 Corner=0;Corner<4;++Corner)
            {
                for (int32 Step=0;Step<=Steps;++Step)
                {
                    const float Angle=(Corner-1+float(Step)/Steps)*(UE_PI*.5f);
                    Points[Corner*(Steps+1)+Step]=(Centers[Corner]+
                        FVector2D(FMath::Cos(Angle),FMath::Sin(Angle))*R)*Scale;
                }
            }
            FCanvasTriangleItem Rounded(Points[0],Points[1],Points[2],GWhiteTexture);
            Rounded.TriangleList.SetNum(Sides);
            Rounded.BlendMode=SE_BLEND_Translucent;
            for (int32 I=0;I<Sides;++I)
            {
                FCanvasUVTri& Tri=Rounded.TriangleList[I];
                Tri.V0_Pos=FVector2D(X+W*.5f,Y+H*.5f)*Scale;
                Tri.V1_Pos=Points[I];
                Tri.V2_Pos=Points[(I+1)%Sides];
                Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
                Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=Color;
            }
            Canvas.DrawItem(Rounded);
        }

        void Line(float X1,float Y1,float X2,float Y2,FLinearColor Color,float Width=2.f) const
        {
            HUD.DrawLine(X1*Scale,Y1*Scale,X2*Scale,Y2*Scale,Color,Width*Scale);
        }

        void Shape(float X,float Y,float Radius,bool bDiamond,FLinearColor Color) const
        {
            const FVector2D HalfSize(Radius*Scale,Radius*Scale);
            FCanvasNGonItem Mark(FVector2D(X,Y)*Scale,HalfSize,bDiamond ? 4 : 12,Color);
            Mark.BlendMode=SE_BLEND_Translucent;
            Canvas.DrawItem(Mark);
        }

        void CaseIcon(float X,float Y,FLinearColor Color=Yellow) const
        {
            Line(X+4,Y+2,X+4,Y-2,Color);
            Line(X+4,Y-2,X+12,Y-2,Color);
            Line(X+12,Y-2,X+12,Y+2,Color);
            Panel(X,Y+1,16,11,Color,2.f);
        }

        void Text(const FString& Source,float X,float Y,FLinearColor Color=Ivory,float Size=1.f,
                  float MaxWidth=0.f,bool bCentered=false) const
        {
            const FString Value=ShadyportText::Show(Source);
            auto* Font=UEngine::GetMediumFont();
            float Width=0.f,Height=0.f;
            if (MaxWidth>0.f || bCentered)
            {
                HUD.GetTextSize(Value,Width,Height,Font,Scale*Size);
                if (MaxWidth>0.f && Width>MaxWidth*Scale)
                {
                    Size*=MaxWidth*Scale/Width;
                    Width=MaxWidth*Scale;
                }
            }
            HUD.DrawText(Value,Color,X*Scale-(bCentered ? Width*.5f : 0.f),Y*Scale,Font,Scale*Size);
        }

        FString Fit(const FString& Source,float Size,float MaxWidth) const
        {
            const FString Value=ShadyportText::Show(Source);
            auto* Font=UEngine::GetMediumFont();
            float Width=0.f,Height=0.f;
            HUD.GetTextSize(Value,Width,Height,Font,Scale*Size);
            if (Width<=MaxWidth*Scale) return Value;
            for (int32 Count=Value.Len()-1;Count>0;--Count)
            {
                const FString Candidate=Value.Left(Count)+TEXT("…");
                HUD.GetTextSize(Candidate,Width,Height,Font,Scale*Size);
                if (Width<=MaxWidth*Scale) return Candidate;
            }
            return TEXT("…");
        }

        void Bar(float X,float Y,float W,float H,float Fraction,FLinearColor Color) const
        {
            Panel(X,Y,W,H,Slate,H*.5f);
            Panel(X,Y,W*FMath::Clamp(Fraction,0.f,1.f),H,Color,H*.5f);
        }
    };
}
