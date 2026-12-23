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
        // Outline 01 uses the actual Barlow pixel size, without the menu label multiplier.
        const auto FeedFont=[&](float Size)
        {
            FSlateFontInfo Font=ShadyportType::Font(Face,1.f);
            Font.Size=FMath::Max(9.f,Size*B.Scale)*.75f/DPI;
            Font.LetterSpacing=Size==15.f ? 20 : 0;
            return Font;
        };
        const auto WidthOf=[&](const FString& S,float Size)
        {
            return float(Measure->Measure(S,FeedFont(Size),DPI).X)/B.Scale;
        };
        // The server appends events. Keep the latest ones below the performance line.
        constexpr int32 MaxRows=4;
        constexpr float Pitch=34.f, NameSize=19.f, TagSize=15.f;
        float Y=26.f;
        for (int32 Index=Rows.Num()-1;Index>=FMath::Max(0,Rows.Num()-MaxRows);--Index)
        {
            const auto& K=Rows[Index];
            const float Age=float(NowSeconds-K.At);
            if (Age<0 || Age>=3.89f) continue;
            const float Progress=FMath::Min(1.f,Age/.12f);
            const float Enter=1-FMath::Cube(1-Progress);
            const float Alpha=Enter*(1-FMath::SmoothStep(3.59f,3.89f,Age));
            const float Right=B.Canvas.SizeX/B.Scale-32+12*(1-Enter);
            const auto Role=[Alpha](int32 Job)
            {
                return Paint(Job==ShadyportCity::Thief ? 0xff7973 : Job==ShadyportCity::Police ? 0xa5d2ff : 0xffffff,Alpha);
            };
            const float Mid=Y+15;
            constexpr float Mark=22, Gap=4, Padding=9;
            const auto Shadow=Paint(0,Alpha*.85f);
            struct FParticipant
            {
                FString Name;
                const FString& Tag;
                int32 Look,Job;
                float Size,Width;
            };
            const auto Participant=[&](FString Name,const FString& Tag,int32 Look,int32 Job,float Size)
            {
                constexpr float Limit=145.f;
                if (WidthOf(Name,Size)>Limit)
                {
                    do
                    {
                        Name.LeftChopInline(1);
                        if (!Name.IsEmpty() && StringConv::IsHighSurrogate(Name[Name.Len()-1])) Name.LeftChopInline(1);
                    } while (!Name.IsEmpty() && WidthOf(Name+TEXT("..."),Size)>Limit);
                    Name+=TEXT("...");
                }
                const float Width=(Look>=0 ? Mark+Gap : 0)+(Tag.IsEmpty()?0:WidthOf(Tag,TagSize)+Gap)+WidthOf(Name,Size);
                return FParticipant{MoveTemp(Name),Tag,Look,Job,Size,Width};
            };
            const auto Killer=Participant(K.Killer,K.KillerTag,K.KillerLook,K.KillerJob,NameSize);
            const auto Victim=Participant(K.Victim,K.VictimTag,K.VictimLook,K.VictimJob,NameSize);
            const auto Helper=Participant(K.Assist,K.AssistTag,K.AssistLook,K.AssistJob,17);
            const float Plus=K.Assist.IsEmpty()?0:WidthOf(TEXT("+"),18)+12;
            const int32 Count=int32(K.Head)+K.Smoke+K.Blind+K.FlashAssist;
            const float Effects=Count>0 ? Count*23-4+6 : 0;
            const float WeaponWidth=K.WeaponId>=0x80 ? 22.f : 55.f;
            const float W=Killer.Width+(Plus>0 ? Plus+Helper.Width : 0)+2*Padding+WeaponWidth+Effects+Victim.Width;
            const float Left=Right-W;
            // Keep player names literal. Contrast follows the glyphs, never the row.
            const auto Label=[&](const FString& Value,float Start,float Size,FLinearColor Color)
            {
                auto Font=FeedFont(Size);
                const auto Extent=Measure->Measure(Value,Font,DPI);
                const FVector2D Pos(FMath::RoundToFloat(Start*B.Scale)/DPI,
                    FMath::RoundToFloat(Mid*B.Scale-Extent.Y*.5f)/DPI);
                FCanvasTextStringViewItem Item(Pos,FStringView(Value),UEngine::GetMediumFont(),Color);
                Item.SlateFontInfo=Font;
                Item.bOutlined=true;
                Item.OutlineColor=Shadow;
                Item.EnableShadow(Shadow,FVector2D(0,FMath::Max(1.f,2.f*B.Scale)/DPI));
                B.Canvas.DrawItem(Item);
            };
            const auto DrawParticipant=[&](const FParticipant& P,float Start)
            {
                const auto Tint=Role(P.Job);
                if (P.Look>=0)
                {
                    ShadyportGuildEmblem::FDesign D;
                    ShadyportGuildEmblem::UnpackLook(uint32(P.Look),D);
                    D.Tag=P.Tag;
                    for (const FVector2D Offset : {FVector2D(-1,1),FVector2D(1,1),FVector2D(0,-1)})
                        ShadyportGuildEmblem::Draw(B,D,Start+Mark*.5f+Offset.X,Mid+Offset.Y,Mark,Shadow,Shadow,true);
                    ShadyportGuildEmblem::Draw(B,D,Start+Mark*.5f,Mid,Mark,Tint,Tint,true);
                    Start+=Mark+Gap;
                }
                if (!P.Tag.IsEmpty())
                {
                    Label(P.Tag,Start,TagSize,Tint.CopyWithNewOpacity(.88f*Alpha));
                    Start+=WidthOf(P.Tag,TagSize)+Gap;
                }
                Label(P.Name,Start,P.Size,Tint);
            };
            float X=Left;
            DrawParticipant(Killer,X);
            X+=Killer.Width;
            if (Plus>0)
            {
                Label(TEXT("+"),X+6,18,Paint(0xeeeeee,Alpha));
                X+=Plus;
                DrawParticipant(Helper,X);
                X+=Helper.Width;
            }
            DrawParticipant(Victim,Right-Victim.Width);
            X+=Padding;
            const auto White=Paint(0xffffff,Alpha);
            static_assert(Shipyard::Count==9,"Add a kill icon for each new weapon");
            auto Silhouette=ShadyportKillIcons::Weapon(K.WeaponId);
            // Utility damage can arrive long after the thrower changed weapons.
            if (K.WeaponId>=0x80)
            {
                // Approved 22 px silhouettes: segmented grenade, flame and respirator.
                using FSpan=ShadyportKillIcons::FSpan;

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
                case Caldera::Shock: Silhouette=MakeArrayView(Grenade); break;
                case Caldera::Fire: Silhouette=MakeArrayView(Flame); break;
                case Caldera::Gas: Silhouette=MakeArrayView(Respirator); break;
                default: B.Box(X+4,Mid-2,14,5,Shadow); B.Box(X+5,Mid-1,12,2,White); break;
                }
            }
            for (const auto& R:Silhouette)
                B.Box(X+R.X-1,Mid-12+R.Y,R.W+2,R.H+3,Shadow);
            for (const auto& R:Silhouette)
                B.Box(X+R.X,Mid-11+R.Y,R.W,R.H,White);
            if (Count>0)
            {
                const float FirstEffect=X+WeaponWidth+6;
                for (const bool Outline : {true,false})
                {
                    X=FirstEffect;
                    auto EffectInk=Outline ? Shadow : Paint(0xf3f2ea,Alpha);
                    const float Weight=Outline ? 3.6f : 1.6f;
                    const auto Stroke=[&](std::initializer_list<FVector2D> Points)
                    {
                        FVector2D Prev=FVector2D::ZeroVector;
                        bool First=true;
                        for (auto P:Points)
                        {
                            const FVector2D Q=FVector2D(X,Mid-9.5f)+P*(19./24.);
                            if (!First) B.Line(Prev.X,Prev.Y,Q.X,Q.Y,EffectInk,Weight);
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
                        B.Ring(X+9.5f,Mid,2.375f,EffectInk,Weight,10);
                        X+=23;
                    }
                    if (K.Smoke)
                    {
                        Stroke({{6,19},{3,18},{1,14},{2,11},{6,9},{8,4},{12,3},{16,5},{18,9},{22,11},{23,14},{21,18},{18,19},{10,19}});
                        Stroke({{2,14},{18,14},{15,11}}); Stroke({{18,14},{15,17}});
                        X+=23;
                    }
                    if (K.Head)
                    {
                        if (!Outline) EffectInk=Sand.CopyWithNewOpacity(Alpha);
                        Stroke({{8,21},{8,18},{5,15},{4,11},{5,7},{8,4},{12,3},{16,4},{19,7},{20,11},{19,15},{16,18},{16,21},{8,21}});
                        Stroke({{12,1},{12,7}}); Stroke({{1,11},{7,11}}); Stroke({{17,11},{23,11}}); Stroke({{12,10},{12,12}});
                    }
                }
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
            Y+=Pitch*Progress;
        }
    }
}
