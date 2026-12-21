#pragma once
#include "ShadyportHazeCanvas.h"
#include "ShadyportDrumMenu.h"

// The cylinder, the round and the dark strips of the menu, for the match HUD. Same units as FBruma.
namespace ShadyportHUDCanvas
{
    struct FDrum : FHaze
    {
        // Centred strip that fades at both ends. Keeps text readable over sand and sky without a box.
        void Band(float CX,float Y,float Width,float H,float Alpha=.72f) const
        {
            const float Wing=Width*.28f;
            Fade(CX-Width*.5f,Y,Wing,H,0,Alpha,true);
            Box(CX-Width*.5f+Wing,Y,Width-2*Wing,H,Night.CopyWithNewOpacity(Alpha));
            Fade(CX+Width*.5f-Wing,Y,Wing,H,Alpha,0,true);
        }

        void Fan(const TArray<FVector2D>& Edge,FLinearColor Top,FLinearColor Bottom) const
        {
            float Low=MAX_flt,High=-MAX_flt;
            FVector2D Mid=FVector2D::ZeroVector;
            for (const auto& P:Edge) { Low=FMath::Min(Low,float(P.Y)); High=FMath::Max(High,float(P.Y)); Mid+=P/Edge.Num(); }
            const auto Tint=[&](const FVector2D& P) { return FMath::Lerp(Top,Bottom,float(P.Y-Low)/FMath::Max(.01f,High-Low)); };
            FCanvasTriangleItem Item(Mid,Mid,Mid,GWhiteTexture);
            Item.BlendMode=SE_BLEND_Translucent;
            Item.TriangleList.Reset(Edge.Num());
            for (int32 I=0;I<Edge.Num();++I)
            {
                const auto &A=Edge[I],&D=Edge[(I+1)%Edge.Num()];
                auto& Tri=Item.TriangleList.AddDefaulted_GetRef();
                Tri.V0_Pos=Mid*Scale; Tri.V1_Pos=A*Scale; Tri.V2_Pos=D*Scale;
                Tri.V0_UV=Tri.V1_UV=Tri.V2_UV=FVector2D::ZeroVector;
                Tri.V0_Color=Tint(Mid); Tri.V1_Color=Tint(A); Tri.V2_Color=Tint(D);
            }
            Canvas.DrawItem(Item);
        }

        // Same proportions as FPen::Round.
        void Round(float X,float Y,float W,float H,float Alpha=1) const
        {
            if (W<=8 || Alpha<=.005f) return;
            const float Tip=FMath::Min(H*1.05f,W*.45f),Neck=X+W-Tip,Mid=Y+H*.5f;
            TArray<FVector2D> Nose={{Neck,Y}};
            for (int32 I=0;I<=10;++I) Nose.Add({Neck+Tip*I/10.f,Mid-H*.5f*(1-FMath::Pow(I/10.f,2.2f))});
            for (int32 I=9;I>=0;--I) Nose.Add({Neck+Tip*I/10.f,Mid+H*.5f*(1-FMath::Pow(I/10.f,2.2f))});
            Nose.Add({Neck,Y+H});
            Fan(Nose,Paint(0xE98A4C,Alpha),Paint(0xB4532A,Alpha));
            Fan({{X,Y},{Neck,Y},{Neck,Y+H},{X,Y+H}},Paint(0xFFD24A,Alpha),Paint(0xF2A60C,Alpha));
            Box(X,Y+H*.09f,Neck-X,FMath::Max(1.f,H*.05f),FLinearColor(1,1,1,.45f*Alpha));
            Box(Neck-1.5f,Y,1.5f,H,Paint(0x0A1019,.35f*Alpha));
            Box(X+H*.13f,Y,FMath::Max(1.5f,H*.06f),H,Paint(0x0A1019,.42f*Alpha));
        }

        // Geometry of FPen::Wheel. Spin in radians, chamber 0 at the top.
        void Wheel(float X,float Y,float R,float Spin,uint32 Loaded,float Alpha=1) const
        {
            using namespace ShadyportDrumMenu;
            UTexture2D* Tex=Art(EArt::Cylinder);
            if (!Tex) return;
            const auto Tint=FLinearColor(1,1,1,Alpha);
            const float Phase=FMath::Fmod(FMath::Fmod(Spin,Notch)+Notch,Notch),One=Notch/8;
            const int32 Near=FMath::RoundToInt(Phase/One),Id=Near%8;
            const float Side=R*4.f/1.9f*Scale;
            HUD.DrawTexture(Tex,X*Scale-Side*.5f,Y*Scale-Side*.5f,Side,Side,(Id%4)*.25f,(Id/4)*.5f,.25f,.5f,Tint,
                BLEND_Translucent,1,false,FMath::RadiansToDegrees(Phase-Near*One),FVector2D(.5,.5));
            UTexture2D* Case=Art(EArt::Brass);
            const float Shell=R*.22f*1.2f/1.9f*.6f/.22f*Scale;
            for (int32 I=0;I<Chambers && Case;++I)
            {
                if (!(Loaded & (1u<<I))) continue;
                const float Angle=Spin+I*Notch,Far=R*1.28f/1.9f;
                HUD.DrawTexture(Case,(X+Far*FMath::Sin(Angle))*Scale-Shell*.5f,(Y-Far*FMath::Cos(Angle))*Scale-Shell*.5f,
                    Shell,Shell,0,0,1,1,Tint);
            }
            if (UTexture2D* Face=Art(EArt::Coin))
            {
                const float Coin=R*.8f/1.9f*2.2f/1.06f*Scale;
                HUD.DrawTexture(Face,X*Scale-Coin*.5f,Y*Scale-Coin*.5f,Coin,Coin,0,0,1,1,Tint);
            }
        }

        float Wide(const FString& Value,float Pixels,ShadyportType::EFace Face=ShadyportType::EFace::Label) const
        {
            return ShadyportDrumMenu::FPen::Width(Value,Pixels,Face);
        }

        // Keycap and what it does. Returns where the next one starts.
        float Key(float X,float Mid,const FString& Name,const FString& Action,float Px=16) const
        {
            const float W=FMath::Max(Px*1.6f,Wide(Name,Px)+Px*.9f),H=Px*1.6f;
            Panel(X-1.2f,Mid-H*.5f-1.2f,W+2.4f,H+2.4f,Paper.CopyWithNewOpacity(.4f),5);
            Panel(X,Mid-H*.5f,W,H,Paint(0x060D18,.92f),4);
            Say(Name,X+W*.5f,Mid,Px,Paper,0,1);
            X+=W+8;
            Say(Action,X,Mid,Px,Paper);
            return X+Wide(Action,Px)+20;
        }
    };
}
