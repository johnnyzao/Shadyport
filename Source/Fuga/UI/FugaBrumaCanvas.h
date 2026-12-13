#pragma once
#include "FugaHUDClay.h"

namespace FugaHUDCanvas
{
    // Sal & Cobalto approved palette
    inline const FLinearColor Paper=Paint(0xffffff), Sand=Paint(0x4ad8e8), Haze=Paint(0xa8bdd0),
        Alarm=Paint(0xff6b3d), Night=Paint(0x0c1726), Sea=Paint(0xb8f25a);

    struct FBruma : FClay
    {
        void Box(float X,float Y,float W,float H,FLinearColor C) const
        {
            if (W>0 && H>0) HUD.DrawRect(C,X*Scale,Y*Scale,W*Scale,H*Scale);
        }
        void Fade(float X,float Y,float W,float H,float A,float Z,bool Across=false) const
        {
            const FVector2D V[]={{X*Scale,Y*Scale},{(X+W)*Scale,Y*Scale},
                {(X+W)*Scale,(Y+H)*Scale},{X*Scale,(Y+H)*Scale}};
            const auto C=Night.CopyWithNewOpacity(A),D=Night.CopyWithNewOpacity(Z);
            FCanvasTriangleItem Ramp(V[0],V[1],V[2],GWhiteTexture);
            Ramp.BlendMode=SE_BLEND_Translucent;
            Ramp.TriangleList.SetNum(2);
            for (int I=0;I<2;++I)
            {
                auto& Tri=Ramp.TriangleList[I];
                Tri.V0_Pos=V[0]; Tri.V1_Pos=V[I+1]; Tri.V2_Pos=V[I+2];
                Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
                Tri.V0_Color=C;
                Tri.V1_Color=I || Across ? D : C;
                Tri.V2_Color=I && Across ? C : D;
            }
            Canvas.DrawItem(Ramp);
        }
        void Say(const FString& Value,float X,float Y,float Size,FLinearColor C,float Limit=0,
                 int Align=0,int Spacing=0) const
        {
            if (Value.IsEmpty()) return;
            static const auto Face=MakeShared<FCompositeFont>(NAME_None,
                FPaths::ProjectContentDir()/TEXT("Slate/Fonts/Bricolage-SemiBold.ttf"),
                EFontHinting::Auto,EFontLoadingPolicy::LazyLoad);
            FSlateFontInfo Font(Face,FMath::Max(7.f,Size*.75f*Scale));
            Font.LetterSpacing=Spacing;
            const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
            const auto Extent=Measure->Measure(Value,Font);
            const float FitWidth=Limit>0 && Extent.X>Limit*Scale ? Limit*Scale/Extent.X : 1.f;
            const FVector2D Pos(FMath::RoundToFloat(X*Scale-Align*.5f*Extent.X*FitWidth),
                FMath::RoundToFloat(Y*Scale-Extent.Y*.5f*FitWidth));
            FCanvasTextStringViewItem Item(Pos,FStringView(Value),UEngine::GetMediumFont(),C);
            Item.SlateFontInfo=Font;
            Item.Scale=FVector2D(FitWidth,FitWidth);
            if (C!=Night) Item.EnableShadow(Paint(0x071323,.92f),FVector2D(0,FMath::Max(1.f,1.8f*Scale)));
            Canvas.DrawItem(Item);
        }
        void Ring(float X,float Y,float Radius,FLinearColor C,float Stroke=2,int Sides=20) const
        {
            float PX=X,PY=Y-Radius;
            for (int I=1;I<=Sides;++I)
            {
                const float R=I*(2*UE_PI/Sides);
                const float U=X+Radius*FMath::Sin(R),V=Y-Radius*FMath::Cos(R);
                Line(PX,PY,U,V,C,Stroke); PX=U; PY=V;
            }
        }
        void Frame(float X,float Y,float W,float H,FLinearColor C,float Weight=1.5f) const
        {
            Box(X,Y,W,Weight,C); Box(X,Y+H-Weight,W,Weight,C);
            Box(X,Y,Weight,H,C); Box(X+W-Weight,Y,Weight,H,C);
        }
        void Veil(float CX,float Top,float Height,float Width) const
        {
            Box(0,0,Canvas.SizeX/Scale,Canvas.SizeY/Scale,Paint(0x081629,.50f));
            const float Wing=Width*.13f;
            Fade(CX-Width*.5f,Top,Wing,Height,0,.81f,true);
            Box(CX-Width*.5f+Wing,Top,Width-2*Wing,Height,Night.CopyWithNewOpacity(.81f));
            Fade(CX+Width*.5f-Wing,Top,Wing,Height,.81f,0,true);
        }
    };
}
