#pragma once
#include "ShadyportGameState.h"
#include "UnrealClient.h"
#include "ShadyportCity.h"
#include "ShadyportDrumCanvas.h"
#include "ShadyportKillIcons.h"
#include "ShadyportCaldera.h"
#include "ShadyportShipyard.h"
#include "ShadyportGuildEmblem.h"

namespace ShadyportHUDCanvas
{
    inline void DrawKillFeed(const FHaze& B,const TArray<FShadyportKill>& Rows,double NowSeconds)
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
        // The top right corner belongs to the feed: the place name and the pockets sit under the minimap.
        float Y=32;
        for (const auto& K:Rows)
        {
            const float Age=float(NowSeconds-K.At);
            if (Age<0 || Age>=3.89f) continue;
            const float Step=39*(1-FMath::SmoothStep(3.58f,3.89f,Age));
            if (Age>=3.74f) { Y+=Step; continue; }
            const float Slide=FMath::Pow(1-FMath::Min(Age/.3f,1.f),3.f);
            const float Out=FMath::SmoothStep(3.44f,3.74f,Age);
            const float Alpha=(1-Slide)*(1-Out);
            const float Right=B.Canvas.SizeX/B.Scale-32+55*Slide+31*Out;
            const auto Role=[Alpha](int32 Job)
            {
                return Paint(Job==ShadyportCity::Thief ? 0xff5252 : Job==ShadyportCity::Police ? 0x9ccbfd : 0xffffff,Alpha);
            };
            // The guild emblem and sigla lead each name, as on the nametag stamp.
            constexpr float Mark=20, MarkGap=4;
            const auto MarkW=[&](int32 Look){ return Look>=0 ? Mark+MarkGap : 0.f; };
            const FString HelperName=(K.AssistTag.IsEmpty()?FString():K.AssistTag+TEXT(" "))+K.Assist;
            const float KT=K.KillerTag.IsEmpty()?0:WidthOf(K.KillerTag,16)+5, VT=K.VictimTag.IsEmpty()?0:WidthOf(K.VictimTag,16)+5;
            const float KN=WidthOf(K.Killer,20), VN=WidthOf(K.Victim,20);
            const float KE=MarkW(K.KillerLook), VE=MarkW(K.VictimLook), AE=K.Assist.IsEmpty()?0:MarkW(K.AssistLook);
            const float Plus=K.Assist.IsEmpty()?0:WidthOf(TEXT("+"),18)+5;
            const float A=KE+KT+KN, H=K.Assist.IsEmpty()?0:Plus+AE+WidthOf(HelperName,18)+5;
            const float V=FMath::Max(47.f,VE+VT+VN);
            const int32 Count=int32(K.Head)+K.Smoke+K.Blind+K.FlashAssist;
            const float W=46+A+H+27+55+FMath::Max(0,23*Count-5)+V+16;
            const float Left=Right-W;
            B.Fade(Left,Y,W*.2f,35,0,Alpha*.91f,true);
            B.Box(Left+W*.2f,Y,W*.8f,35,Paint(0x08111e,Alpha*.91f));
            B.Box(Right-3,Y,3,35,Role(K.VictimJob));
            const auto Shadow=Paint(0x000000,Alpha*.85f);
            float X=Left+46;
            const auto TagInk=[&](int32 Job){ return Role(Job).CopyWithNewOpacity(.75f*Alpha); };
            // One colour with a dark offset, the same mono stamp the nametag draws.
            const auto Emblem=[&](int32 Look,const FString& Tag,int32 Job,float CX)
            {
                if (Look<0) return;
                ShadyportGuildEmblem::FDesign D;
                ShadyportGuildEmblem::UnpackLook(uint32(Look),D);
                D.Tag=Tag;
                ShadyportGuildEmblem::Draw(B,D,CX+1,Y+18.5f,Mark,Shadow,Shadow,true);
                ShadyportGuildEmblem::Draw(B,D,CX,Y+17.5f,Mark,Role(Job),Role(Job),true);
            };
            Emblem(K.KillerLook,K.KillerTag,K.KillerJob,X+Mark*.5f);
            if (KT>0) B.DrawLabel(K.KillerTag,X+KE,Y+17.5f,16,TagInk(K.KillerJob),132,0,Face,0,Shadow);
            B.DrawLabel(K.Killer,X+KE+KT,Y+17.5f,20,Role(K.KillerJob),132,0,Face,0,Shadow);
            if (H>0)
            {
                const float HX=X+A+5;
                B.DrawLabel(TEXT("+"),HX,Y+17.5f,18,Role(K.AssistJob),132,0,Face,0,Shadow);
                Emblem(K.AssistLook,K.AssistTag,K.AssistJob,HX+Plus+Mark*.5f);
                B.DrawLabel(HelperName,HX+Plus+AE,Y+17.5f,18,Role(K.AssistJob),132,0,Face,0,Shadow);
            }
            B.DrawLabel(K.Victim,Right-16,Y+17.5f,20,Role(K.VictimJob),132,2,Face,0,Shadow);
            if (VT>0) B.DrawLabel(K.VictimTag,Right-16-VN-5,Y+17.5f,16,TagInk(K.VictimJob),132,2,Face,0,Shadow);
            Emblem(K.VictimLook,K.VictimTag,K.VictimJob,Right-16-VN-VT-MarkGap-Mark*.5f);
            X+=A+H+9;
            const auto White=Paint(0xffffff,Alpha);
            static_assert(Shipyard::Count==9,"Add a kill icon for each new weapon");
            for (const auto& R:ShadyportKillIcons::Weapon(K.WeaponId))
                B.Box(X+R.X,Y+6.5f+R.Y,R.W,R.H,White);
            // Utility damage can arrive long after the thrower changed weapons.
            if (K.WeaponId>=0x80)
            {
                // Approved 22 px silhouettes: segmented grenade, flame and respirator.
                using FSpan=ShadyportKillIcons::FSpan;
                TConstArrayView<FSpan> Glyph;
                static constexpr FSpan Grenade[]={
                    {4,0,1,1},{2,1,4,1},{1,2,2,3},{5,2,10,1},{5,3,11,1},{5,4,12,1},
                    {1,5,12,1},{15,5,3,1},{3,6,3,1},{16,6,3,1},{6,7,3,2},{11,7,3,1},
                    {17,7,3,1},{11,8,4,2},{18,8,2,7},{5,9,4,1},{4,10,5,1},{11,10,5,1},
                    {3,12,6,4},{11,12,6,4},{4,17,5,2},{11,17,5,2},{5,19,4,1},{11,19,4,1},
                    {6,20,3,1},{11,20,3,1}
                };
                static constexpr FSpan Flame[]={
                    {10,1,1,1},{10,2,2,1},{10,3,3,1},{10,4,4,1},{9,5,5,1},{8,6,7,1},
                    {16,6,1,2},{7,7,8,2},{16,8,2,2},{6,9,9,1},{5,10,14,1},{4,11,15,2},
                    {4,13,6,1},{11,13,8,1},{4,14,5,2},{12,14,7,1},{13,15,5,1},{4,16,4,1},
                    {14,16,4,2},{5,17,3,2},{14,18,3,1},{6,19,3,1},{14,19,2,1},{8,20,1,1},
                    {13,20,1,1}
                };
                static constexpr FSpan Respirator[]={
                    {7,1,8,1},{6,2,10,1},{5,3,12,1},{4,4,14,2},{4,6,1,4},{16,6,2,5},
                    {4,10,2,1},{4,11,4,1},{14,11,4,1},{1,12,2,1},{4,12,14,1},{19,12,2,1},
                    {1,13,3,1},{5,13,12,1},{18,13,3,1},{1,14,4,3},{7,14,8,1},{17,14,4,2},
                    {7,15,2,2},{13,15,2,2},{16,16,5,1},{2,17,3,2},{7,17,8,1},{16,17,4,2},
                    {8,18,6,1},{9,19,4,1},{10,20,2,1}
                };
                switch (K.WeaponId & 0x7f)
                {
                case Caldera::Shock: Glyph=MakeArrayView(Grenade); break;
                case Caldera::Fire: Glyph=MakeArrayView(Flame); break;
                case Caldera::Gas: Glyph=MakeArrayView(Respirator); break;
                default: B.Box(X+21,Y+17,12,2,White); break;
                }
                for (const auto& R:Glyph)
                    B.Box(X+16+R.X,Y+6.5f+R.Y,R.W,R.H,White);
            }
            X+=64;
            const auto Stroke=[&](std::initializer_list<FVector2D> Points)
            {
                FVector2D Prev=FVector2D::ZeroVector;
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
            if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportKillNet")) && Age>=.3f && Age<.8f)
            {
                static double LastCapture=-1;
                if (LastCapture!=K.At)
                {
                    LastCapture=K.At;
                    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_KILLFEED drawn roles=%d/%d head=%d smoke=%d blind=%d rows=%d weapon=%d"),K.KillerJob,K.VictimJob,int32(K.Head),int32(K.Smoke),int32(K.Blind),Rows.Num(),int32(K.WeaponId));
                    FScreenshotRequest::RequestScreenshot(false);
                }
            }
#endif
            Y+=Step;
        }
    }
}
