#pragma once

#include "ShadyportHUDClay.h"

// Orbit. Times are seconds relative to the action's own clock, never wall time.
namespace ShadyportOrbit
{
    inline void Draw(const ShadyportHUDCanvas::FClay& B,float X,float Y,const FString& Name,
        double Age,double Duration,FLinearColor Accent,UTexture2D* Icon=nullptr,bool ShowTime=true,float Size=1.f,bool bDecaying=false)
    {
        if (Duration<=0 || Age<0 || Age>=Duration+.25) return;
        const float Finish=bDecaying ? -1.f : float(Age-Duration);
        const float Exit=FMath::SmoothStep(.105f,.25f,Finish);
        const float Alpha=FMath::Min(1.f,float(Age)/.16f)*(1-Exit);
        const float Pulse=Finish>0 && Finish<.19f ? FMath::Sin(UE_PI*Finish/.19f) : 0.f;
        const float Fraction=FMath::Clamp(float(Age/Duration),0.f,1.f);
        const float S=Size*(1-.14f*Exit);
        Y+=Size*10*FMath::Square(1-FMath::Min(1.f,float(Age)/.18f));
        const auto Color=[Alpha](FLinearColor C){ return C.CopyWithNewOpacity(C.A*Alpha); };
        const auto White=Color(FLinearColor::White);
        // Same neutral grey and opacity as an available hotbar slot.
        const auto Neutral=Color(ShadyportHUDCanvas::Paint(0x3a3438,.65f));
        const auto Focus=Color(FMath::Lerp(Accent,FLinearColor::White,.48f*Pulse));
        const float Width=(Name.Len()>19 ? 258.f : 195.f)*S;
        const float Left=X-Width*.5f+(Icon ? 25.f*S : 0.f);
        if (Icon)
        {
            const float Mid=Left-30*S;
            const FVector2D Centre(Mid*B.Scale,Y*B.Scale);
            const float Outer=25*S*B.Scale,Inner=22*S*B.Scale;
            FCanvasTriangleItem Item(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,GWhiteTexture);
            Item.BlendMode=SE_BLEND_Translucent;
            Item.TriangleList.Reset(300);
            const auto Add=[&](FVector2D A,FVector2D D,FVector2D C,FLinearColor Tint)
            {
                auto& Tri=Item.TriangleList.AddDefaulted_GetRef();
                Tri.V0_Pos=A; Tri.V1_Pos=D; Tri.V2_Pos=C;
                Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
                Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=Tint;
            };
            const auto Dir=[](float Turn){ const float A=UE_TWO_PI*Turn-UE_HALF_PI; return FVector2D(FMath::Cos(A),FMath::Sin(A)); };
            const auto Arc=[&](float From,float To,FLinearColor Tint,float Pad=0.f)
            {
                const int32 Steps=FMath::CeilToInt((To-From)*64.f);
                FVector2D A=Dir(From);
                for (int32 I=1;I<=Steps;++I)
                {
                    const FVector2D D=Dir(FMath::Lerp(From,To,float(I)/Steps));
                    Add(Centre+A*(Inner-Pad),Centre+D*(Inner-Pad),Centre+D*(Outer+Pad),Tint);
                    Add(Centre+A*(Inner-Pad),Centre+D*(Outer+Pad),Centre+A*(Outer+Pad),Tint);
                    A=D;
                }
            };
            Arc(0,1,Neutral,S*B.Scale);
            Arc(0,Fraction,Focus);
            if (Pulse>0)
            {
                const float Head=FMath::Min(1.f,Finish/.17f);
                Arc(Head-.11f,Head,White.CopyWithNewOpacity(Alpha*Pulse),S*B.Scale);
            }
            B.Canvas.DrawItem(Item);
            B.HUD.DrawTexture(Icon,(Mid-18*S)*B.Scale,(Y-18*S)*B.Scale,36*S*B.Scale,36*S*B.Scale,0,0,1,1,White,BLEND_Translucent);
        }
        B.DrawLabel(Name,Left,Y-5*S,20*S,White,Width-(ShowTime ? 54*S : 0),0,ShadyportType::EFace::Label,0,Neutral);
        if (ShowTime)
        {
            // Rounding up a value just past the end gives negative zero, which prints as "-0.0".
            const float Seconds=Finish<0 ? FMath::CeilToFloat(-Finish*10)/10 : 0.f;
            B.DrawLabel(FString::Printf(TEXT("%.1f s"),Seconds),Left+Width,Y-5*S,21*S,Color(Accent),52*S,2,ShadyportType::EFace::Label,0,Neutral);
        }
        B.Panel(Left-S,Y+11*S,Width+2*S,7*S,Neutral,4*S);
        B.Panel(Left,Y+12*S,Width*Fraction,5*S,Focus,3*S);
    }

    // Crosshair radial ring (approved 2026-12-26 · Proposal 01 without text): 360° ring around the crosshair.
    inline void DrawRing(const ShadyportHUDCanvas::FClay& B,float X,float Y,
        double Age,double Duration,FLinearColor Accent,float Size=1.f,bool bDecaying=false)
    {
        if (Duration<=0 || Age<0 || Age>=Duration+.25) return;
        const float Finish=bDecaying ? -1.f : float(Age-Duration);
        const float Exit=FMath::SmoothStep(.105f,.25f,Finish);
        const float Alpha=FMath::Min(1.f,float(Age)/.14f)*(1-Exit);
        const float Pulse=Finish>0 && Finish<.19f ? FMath::Sin(UE_PI*Finish/.19f) : 0.f;
        const float Fraction=FMath::Clamp(float(Age/Duration),0.f,1.f);
        const float Pop=.92f+.08f*FMath::SmoothStep(0.f,.14f,float(Age));
        const float S=Size*Pop*(1-.12f*Exit);
        const auto Color=[Alpha](FLinearColor C){ return C.CopyWithNewOpacity(C.A*Alpha); };
        const auto White=Color(FLinearColor::White);
        // Dark casing for high contrast over bright sand/sky, plus neutral track and active fill.
        const auto Casing=Color(ShadyportHUDCanvas::Paint(0x060D18,.78f));
        const auto Neutral=Color(ShadyportHUDCanvas::Paint(0x3a3438,.72f));
        const auto Focus=Color(FMath::Lerp(Accent,FLinearColor::White,.48f*Pulse));
        const FVector2D Centre(X*B.Scale,Y*B.Scale);
        const float Radius=13.5f*S*B.Scale;
        const float HalfStroke=1.15f*S*B.Scale;
        const float Inner=Radius-HalfStroke,Outer=Radius+HalfStroke;
        FCanvasTriangleItem Item(FVector2D::ZeroVector,FVector2D::ZeroVector,FVector2D::ZeroVector,GWhiteTexture);
        Item.BlendMode=SE_BLEND_Translucent;
        Item.TriangleList.Reset(420);
        const auto Add=[&](FVector2D A,FVector2D D,FVector2D C,FLinearColor Tint)
        {
            auto& Tri=Item.TriangleList.AddDefaulted_GetRef();
            Tri.V0_Pos=A; Tri.V1_Pos=D; Tri.V2_Pos=C;
            Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
            Tri.V0_Color=Tri.V1_Color=Tri.V2_Color=Tint;
        };
        const auto Dir=[](float Turn){ const float A=UE_TWO_PI*Turn-UE_HALF_PI; return FVector2D(FMath::Cos(A),FMath::Sin(A)); };
        const auto Arc=[&](float From,float To,FLinearColor Tint,float Pad=0.f)
        {
            if (To<=From) return;
            const int32 Steps=FMath::Max(1,FMath::CeilToInt((To-From)*72.f));
            FVector2D A=Dir(From);
            for (int32 I=1;I<=Steps;++I)
            {
                const FVector2D D=Dir(FMath::Lerp(From,To,float(I)/Steps));
                Add(Centre+A*(Inner-Pad),Centre+D*(Inner-Pad),Centre+D*(Outer+Pad),Tint);
                Add(Centre+A*(Inner-Pad),Centre+D*(Outer+Pad),Centre+A*(Outer+Pad),Tint);
                A=D;
            }
        };
        Arc(0,1,Casing,.75f*S*B.Scale);
        Arc(0,1,Neutral);
        if (Fraction>0.001f) Arc(0,Fraction,Focus);
        if (Pulse>0)
        {
            const float Head=FMath::Min(1.f,Finish/.17f);
            Arc(Head-.14f,Head,White.CopyWithNewOpacity(Alpha*Pulse),.7f*S*B.Scale);
        }
        B.Canvas.DrawItem(Item);
    }
}
