#pragma once

#include "CoreMinimal.h"
#include "ShadyportText.h"

// Tide is the shared presentation for confirmation dialogs. The caller owns the action and its input.
namespace ShadyportTide
{
    inline const FLinearColor Gold=FLinearColor::FromSRGBColor(FColor(255,192,26));
    inline const FLinearColor Alert=FLinearColor::FromSRGBColor(FColor(255,107,61));
    inline const FLinearColor Dim=FLinearColor(0,0,0,.62f);

    // Keep input rectangles stationary while the title and subject settle into place.
    struct FEntrance
    {
        double Started=0;
        int32 Last=0;
        float Update(int32 Id)
        {
            const double Now=FPlatformTime::Seconds();
            if (Id!=Last) { Last=Id; Started=Now; }
            return FMath::SmoothStep(0.f,.21f,float(Now-Started));
        }
    };

    struct FButton
    {
        float X,Y,W,H;

        bool Contains(FVector2D Position) const
        {
            return Position.X>=X && Position.X<X+W && Position.Y>=Y && Position.Y<Y+H;
        }
    };

    struct FLayout
    {
        float X,Y,Scale;
        float Extra=0.f;
        float Entry=1.f;

        FButton Button(bool bConfirm) const
        {
            return {X+(bConfirm ? -148.f : 7.f)*Scale,Y+(33.f+Extra)*Scale,141.f*Scale,34.f*Scale};
        }
    };

    inline FLayout Centered(float Width,float Height)
    {
        return {Width*.5f,Height*.5f,FMath::Min(Width/1280.f,Height/720.f)};
    }

    template<class TBox,class TText>
    void Heading(const FLayout& Layout,const FString& Title,const FString& Subject,bool bDestructive,
        const TBox& Box,const TText& Text)
    {
        const float X=Layout.X,S=Layout.Scale;
        const float Y=Layout.Y+17.f*S*(1.f-Layout.Entry);
        const auto Ink=FLinearColor::White.CopyWithNewOpacity(Layout.Entry);
        Text(X,Y-25*S,24*S,Title,FLinearColor::White,true);
        if (Subject.IsEmpty()) return;
        Text(X,Y+3*S,21*S,Subject,FLinearColor::White,false);
        const FLinearColor Accent=bDestructive ? Alert : Gold;
        constexpr int32 Steps=12;
        constexpr float StepWidth=5.f;
        for (int32 I=0;I<Steps;++I)
        {
            const float Distance=(160.f+I*StepWidth)*S;
            const auto Segment=Accent.CopyWithNewOpacity(Layout.Entry*(1.f-float(I)/Steps));
            Box(X-Distance-StepWidth*S,Y+3*S,StepWidth*S,2*S,Segment,0.f);
            Box(X+Distance,Y+3*S,StepWidth*S,2*S,Segment,0.f);
        }
    }

    template<class TBox,class TText>
    void Action(const FLayout& Layout,const FString& Label,bool bConfirm,bool bHot,const TBox& Box,const TText& Text)
    {
        FButton B=Layout.Button(bConfirm);
        if (bHot)
        {
            B.X-=.03f*B.W; B.Y-=.03f*B.H;
            B.W*=1.06f; B.H*=1.06f;
        }
        const auto Fill=bHot ? FLinearColor::White : bConfirm ? Gold : FLinearColor(.008f,.008f,.008f,.68f);
        Box(B.X,B.Y,B.W,B.H,Fill,3.f*Layout.Scale);
        const auto Ink=bConfirm || bHot ? FLinearColor::Black : FLinearColor::White;
        const float S=Layout.Scale,Mid=B.Y+B.H*.5f;
        FString Key,Verb;
        if (ShadyportText::Show(Label).Split(TEXT("  "),&Key,&Verb) && Key.Len()<=5)
        {
            Verb.TrimStartInline();
            const float KeyWidth=(Key.Len()==1 ? 21.f : Key.Len()*7.f+10.f)*S;
            const float L=B.X+9*S;
            Box(L,Mid-11*S,KeyWidth,22*S,Ink,3*S);
            Box(L+1.5f*S,Mid-9.5f*S,KeyWidth-3*S,19*S,bConfirm || bHot ? Fill : FLinearColor::Black,2*S);
            Text(L+KeyWidth*.5f,Mid,14*S,Key,Ink,false);
            Text(B.X+(B.W+KeyWidth+4*S)*.5f,Mid,16*S,Verb,Ink,false);
        }
        else Text(B.X+B.W*.5f,Mid,17*S,Label,Ink,false);
    }
}
