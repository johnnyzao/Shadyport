#pragma once
#include "ShadyportHUDClay.h"

namespace ShadyportHUDCanvas
{
    // Sal & Cobalto approved palette. The focus is the gold of the menu and cyan is left to the armour.
    inline const FLinearColor Paper=Paint(0xffffff), Sand=Paint(0xffc01a), Shield=Paint(0x4ad8e8), Steel=Paint(0x3a4a5e), Haze=Paint(0xa8bdd0),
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
                 int Align=0,int Spacing=0,ShadyportType::EFace Face=ShadyportType::EFace::Label) const
        {
            DrawLabel(Value,X,Y,Size,C,Limit,Align,Face,Spacing,
                C!=Night ? Paint(0x071323,.92f) : FLinearColor::Transparent);
        }
        void SayTitle(const FString& Value,float X,float Y,float Size,FLinearColor C,float Limit=0,int Align=0) const
        {
            Say(Value,X,Y,Size,C,Limit,Align,0,ShadyportType::EFace::Title);
        }
        void SayNote(const FString& Value,float X,float Y,float Size,FLinearColor C,float Limit=0,int Align=0) const
        {
            Say(Value,X,Y,Size,C,Limit,Align,0,ShadyportType::EFace::Text);
        }
        // AHUD runs after temporal AA. Fade each edge across one output pixel.
        void Line(float X1,float Y1,float X2,float Y2,FLinearColor Color,float Width=2.f) const
        {
            const FVector2D A(X1*Scale,Y1*Scale),B(X2*Scale,Y2*Scale);
            const FVector2D D=(B-A).GetSafeNormal();
            if (D.IsNearlyZero() || Width<=0.f) return;
            const FVector2D N(-D.Y,D.X);
            const float Pixels=Width*Scale;
            const float Inner=FMath::Max(0.f,(Pixels-1.f)*.5f);
            Color.A*=FMath::Min(1.f,Pixels);
            const auto Clear=Color.CopyWithNewOpacity(0);
            FCanvasTriangleItem Strip(A,B,A+N,GWhiteTexture);
            Strip.BlendMode=SE_BLEND_Translucent;
            Strip.TriangleList.Reset(6);
            const auto Band=[&](float From,float To,FLinearColor NearColor,FLinearColor FarColor)
            {
                const auto P=A+N*From,Q=B+N*From,R=B+N*To,S=A+N*To;
                FCanvasUVTri T;
                T.V0_UV=T.V1_UV=T.V2_UV=FVector2D::ZeroVector;
                T.V0_Pos=P; T.V1_Pos=Q; T.V2_Pos=R;
                T.V0_Color=T.V1_Color=NearColor; T.V2_Color=FarColor;
                Strip.TriangleList.Add(T);
                T.V1_Pos=R; T.V2_Pos=S; T.V1_Color=FarColor;
                Strip.TriangleList.Add(T);
            };
            Band(-Inner-1,-Inner,Clear,Color);
            if (Inner>0) Band(-Inner,Inner,Color,Color);
            Band(Inner,Inner+1,Color,Clear);
            Canvas.DrawItem(Strip);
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
