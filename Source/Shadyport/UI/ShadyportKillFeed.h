#pragma once
#include "ShadyportGame.h"
#include "UnrealClient.h"
#include "ShadyportCity.h"
#include "ShadyportTamborCanvas.h"

namespace ShadyportHUDCanvas
{
    inline void DrawKillFeed(const FBruma& B,const TArray<FShadyportKill>& Rows,double NowSeconds)
    {
        if (Rows.IsEmpty() || !B.Canvas.Canvas) return;
        const float DPI=B.Canvas.Canvas->GetDPIScale();
        const auto Measure=FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
        const auto Face=ShadyportType::EFace::Label;
        auto WidthOf=[&](const FString& S,float Size)
        {
            FSlateFontInfo Font=ShadyportType::Font(Face,1.f);
            Font.Size=FMath::Max(10,FMath::RoundToInt(Size*B.Scale*ShadyportType::Fit(Face)))*.75f/DPI;
            return FMath::Min(132.f,float(Measure->Measure(S,Font,DPI).X)/B.Scale);
        };
        float Y=202;
        for (const auto& K:Rows)
        {
            const float Age=float(NowSeconds-K.At);
            if (Age<0 || Age>=3.89f) continue;
            const float Step=39*(1-FMath::SmoothStep(3.58f,3.89f,Age));
            if (Age>=3.74f) { Y+=Step; continue; }
            const float Slide=FMath::Pow(1-FMath::Min(Age/.3f,1.f),3.f);
            const float Out=FMath::SmoothStep(3.44f,3.74f,Age);
            const float Alpha=(1-Slide)*(1-Out);
            const float Right=B.Canvas.SizeX/B.Scale-73+55*Slide+31*Out;
            const auto Role=[Alpha](int32 Job)
            {
                return Paint(Job==ShadyportCity::Thief ? 0xff5252 : Job==ShadyportCity::Police ? 0x9ccbfd : 0xffffff,Alpha);
            };
            const FString Helper=K.Assist.IsEmpty()?FString():FString(TEXT("+ "))+K.Assist;
            const float A=WidthOf(K.Killer,20), H=Helper.IsEmpty()?0:WidthOf(Helper,18)+5;
            const float V=FMath::Max(47.f,WidthOf(K.Victim,20));
            const int32 Count=int32(K.Head)+K.Smoke+K.Blind+K.FlashAssist;
            const float W=46+A+H+27+55+FMath::Max(0,23*Count-5)+V+16;
            const float Left=Right-W;
            B.Fade(Left,Y,W*.2f,35,0,Alpha*.91f,true);
            B.Box(Left+W*.2f,Y,W*.8f,35,Paint(0x08111e,Alpha*.91f));
            B.Box(Right-3,Y,3,35,Role(K.VictimJob));
            const auto Shadow=Paint(0x000000,Alpha*.85f);
            float X=Left+46;
            B.DrawLabel(K.Killer,X,Y+17.5f,20,Role(K.KillerJob),132,0,Face,0,Shadow);
            if (H>0) B.DrawLabel(Helper,X+A+5,Y+17.5f,18,Role(K.AssistJob),132,0,Face,0,Shadow);
            B.DrawLabel(K.Victim,Right-16,Y+17.5f,20,Role(K.VictimJob),132,2,Face,0,Shadow);
            X+=A+H+9;
            const auto White=Paint(0xffffff,Alpha);
            const auto Part=[&](std::initializer_list<FVector2D> Points)
            {
                TArray<FVector2D> Edge;
                for (auto P:Points) Edge.Add(FVector2D(X,Y+7)+P*(55./58.));
                FTambor{B}.Fan(Edge,White,White);
            };
            Part({{1,7},{12,7},{10,12},{1,16}});
            Part({{10,12},{12,7},{14,5},{43,5},{43,10},{41,10},{40,12}});
            Part({{20,2},{29,2},{29,5},{20,5}});
            Part({{43,7},{53,7},{58,8},{58,10},{43,10}});
            Part({{51,4},{53,4},{53,7},{51,7}});
            Part({{15,12},{21,12},{18,19},{13,19}});
            Part({{26,12},{32,12},{36,19},{30,21}});
            X+=64;
            const auto Stroke=[&](std::initializer_list<FVector2D> Points)
            {
                FVector2D Prev;
                bool First=true;
                for (auto P:Points)
                {
                    const FVector2D Q=FVector2D(X,Y+8.5)+P*.75;
                    if (!First) B.Line(Prev.X,Prev.Y,Q.X,Q.Y,Paint(0xedf4ff,Alpha),1.45f);
                    Prev=Q; First=false;
                }
            };
            if (K.FlashAssist)
            {
                Stroke({{12,1},{14,9},{22,12},{14,14},{12,23},{10,15},{2,12},{10,10},{12,1}});
                Stroke({{4,3},{6,5}}); Stroke({{18,18},{20,20}}); Stroke({{4,20},{6,18}}); Stroke({{18,6},{20,4}});
                X+=23;
            }
            if (K.Blind)
            {
                Stroke({{2,12},{7,7},{12,5},{17,7},{22,12},{17,17},{12,19},{7,17},{2,12}});
                Stroke({{3,21},{21,3}});
                B.Ring(X+9,Y+17.5f,2.25f,Paint(0xedf4ff,Alpha),1.4f,10);
                X+=23;
            }
            if (K.Smoke)
            {
                Stroke({{6,18},{2,16},{1,12},{2,9},{5,8},{8,4},{12,3},{16,5},{18,9},{22,11},{23,15},{21,18},{18,19},{9,19}});
                Stroke({{2,14},{20,14},{16,11}}); Stroke({{20,14},{16,17}});
                X+=23;
            }
            if (K.Head)
            {
                Stroke({{6,17},{4,12},{4,8},{7,4},{12,3},{17,4},{20,8},{20,12},{18,17},{16,18},{16,21},{8,21},{8,18},{6,17}});
                Stroke({{12,1},{12,7}}); Stroke({{1,11},{7,11}}); Stroke({{17,11},{23,11}}); Stroke({{12,10},{12,12}});
            }
#if !UE_BUILD_SHIPPING
            if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportDamageNet")) && Age>=.3f && Age<.8f)
            {
                static double LastCapture=-1;
                if (LastCapture!=K.At)
                {
                    LastCapture=K.At;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_KILLFEED drawn roles=%d/%d head=%d rows=%d"),K.KillerJob,K.VictimJob,int32(K.Head),Rows.Num());
                    FScreenshotRequest::RequestScreenshot(false);
                }
            }
#endif
            Y+=Step;
        }
    }
}
