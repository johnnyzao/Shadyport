#pragma once

#include "ShadyportConnection.h"
#include "ShadyportDownRules.h"
#include "ShadyportDrumCanvas.h"
#include "ShadyportKeys.h"
#include "ShadyportSettings.h"
#include "ShadyportText.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

// Approved proposal 03 "At the object" (2026-12-21): the key and what it does sit on the object, without a band.
// Drawn on the 1600x900 scale of the HUD.
namespace ShadyportPrompt
{
    using namespace ShadyportHUDCanvas;

    inline FDrum Pen(const FClay& B)
    {
        FDrum Result{{B}};
        Result.Scale=FMath::Min(B.Canvas.SizeX/1600.f,B.Canvas.SizeY/900.f);
        return Result;
    }

    // Kept clear of the minimap, the health and the hotbar. An object outside the view uses the space under the crosshair.
    inline FVector2D Place(const FDrum& B,const AShadyportPlayerController& PC,const FVector& Where,float Half)
    {
        const float W=B.Canvas.SizeX/B.Scale,H=B.Canvas.SizeY/B.Scale;
        FVector2D Pixel;
        if (!PC.ProjectWorldLocationToScreen(Where,Pixel)) return {W*.5f,H*.5f+70};
        const FVector2D At=Pixel/B.Scale;
        if (At.X<0 || At.Y<0 || At.X>W || At.Y>H) return {W*.5f,H*.5f+70};
        return {FMath::Clamp(At.X,Half+40.,W-Half-40.),FMath::Clamp(At.Y,240.,H-190.)};
    }

    // Same width as DrawLabel, which enlarges the condensed face.
    inline float Wide(const FDrum& B,const FString& Value,float Pixels,ShadyportType::EFace Face=ShadyportType::EFace::Label)
    {
        return B.Wide(Value,Pixels*ShadyportType::Fit(Face),Face);
    }

    // Without a band the text needs a dark edge to stay readable over pale walls.
    inline void Ink(const FDrum& B,const FString& Value,float X,float Y,float Size,FLinearColor Color,float Limit=0,int32 Align=0,
        ShadyportType::EFace Face=ShadyportType::EFace::Label)
    {
        const FLinearColor Edge=Night.CopyWithNewOpacity(.6f*Color.A);
        for (const FVector2D Offset : {FVector2D(-1.5,0),FVector2D(1.5,0),FVector2D(0,-1.5),FVector2D(0,1.5)})
            B.DrawLabel(Value,X+Offset.X,Y+Offset.Y,Size,Edge,Limit,Align,Face,0);
        B.Say(Value,X,Y,Size,Color,Limit,Align,0,Face);
    }

    // Middle of what is visible. The origin of the furniture is on the floor.
    inline FVector Middle(const AActor& Object)
    {
        FBox Bounds(ForceInit);
        Object.ForEachComponent<UStaticMeshComponent>(false,[&](const UStaticMeshComponent* Part)
        {
            if (Part->IsRegistered() && Part->IsVisible()) Bounds+=Part->Bounds.GetBox();
        });
        return Bounds.IsValid ? Bounds.GetCenter() : Object.GetActorLocation();
    }

    inline bool Refused(const AShadyportPlayerController& PC)
    {
        return PC.bMessageRefused && PC.GetWorld()->GetTimeSeconds()<PC.MessageUntil;
    }

    // Seconds above zero mean that the key is held, and from three on the wait is written. Line stacks a second key under the first.
    inline void Action(const FClay& Base,const AShadyportPlayerController& PC,const FVector& Where,const FString& Key,
        const FString& What,float Seconds=0,int32 Line=0)
    {
        const double Now=PC.GetWorld()->GetTimeSeconds();
        // The caption rises into place when the object changes or comes back into reach.
        const double Gap=FMath::Max(.25,2.*PC.GetWorld()->GetDeltaSeconds());
        if (Now-PC.PromptSeen>Gap || (!Line && FVector::DistSquared(PC.PromptAt,Where)>2500)) PC.PromptStart=Now;
        PC.PromptAt=Where;
        PC.PromptSeen=Now;
        if (Refused(PC)) return;
        const FDrum B=Pen(Base);
        constexpr float Px=20;
        const float Shown=FMath::Clamp(float(Now-PC.PromptStart)/.16f,0.f,1.f);
        const FString Text=ShadyportText::Show(What);
        const bool bLong=Seconds>=3;
        const FString Time=bLong ? FString::Printf(TEXT("·  %d s"),FMath::RoundToInt32(Seconds)) : FString();
        const float Cap=FMath::Max(Px*1.6f,Wide(B,Key,Px)+Px*.7f),High=Px*1.6f,Words=Wide(B,Text,Px);
        const float Total=Cap+10+Words+(bLong ? 10+Wide(B,Time,Px) : 0);
        FVector2D At=Place(B,PC,Where,Total*.5f);
        At.Y+=Line*42+6*(1-Shown);
        const float X=At.X-Total*.5f;
        B.Panel(X-1.2f,At.Y-High*.5f-1.2f,Cap+2.4f,High+2.4f,Paper.CopyWithNewOpacity(.4f*Shown),5);
        B.Panel(X,At.Y-High*.5f,Cap,High,Paint(0x060D18,.92f*Shown),4);
        B.Say(Key,X+Cap*.5f,At.Y,Px,Paper.CopyWithNewOpacity(Shown),0,1);
        Ink(B,Text,X+Cap+10,At.Y,Px,Paper.CopyWithNewOpacity(Shown));
        if (Seconds>0)
        {
            B.Box(X+5,At.Y+High*.5f+4,Cap-10,3,Sand.CopyWithNewOpacity(Shown));
            if (bLong) Ink(B,Time,X+Cap+20+Words,At.Y,Px,Haze.CopyWithNewOpacity(Shown));
        }
    }

    inline void Action(const FClay& Base,const AShadyportPlayerController& PC,const FVector& Where,const FString& What,float Seconds=0)
    {
        Action(Base,PC,Where,ShadyportKeys::Name(EShadyportAction::Use),What,Seconds);
    }

    // Key held for an action, with its gold line. Draws from X and returns the width; without bDraw it only measures.
    inline float Held(const FDrum& B,float X,float Y,const FString& Key,const FString& What,bool bDraw)
    {
        constexpr float Px=20,High=Px*1.6f;
        const float Cap=FMath::Max(High,Wide(B,Key,Px)+Px*.7f);
        if (bDraw)
        {
            B.Panel(X-1.2f,Y-High*.5f-1.2f,Cap+2.4f,High+2.4f,Paper.CopyWithNewOpacity(.4f),5);
            B.Panel(X,Y-High*.5f,Cap,High,Paint(0x060D18,.92f),4);
            B.Say(Key,X+Cap*.5f,Y,Px,Paper,0,1);
            B.Box(X+5,Y+High*.5f+4,Cap-10,3,Sand);
            Ink(B,What,X+Cap+10,Y,Px,Paper);
        }
        return Cap+10+Wide(B,What,Px);
    }

    // Approved proposal 01 "Linha" (2026-12-23): name, seconds left and a thin bar under the crosshair, then the keys.
    // UseKey is empty without a syringe. Bleeding pauses during a revive or an injection, so the bar goes pale.
    inline void Knocked(const FClay& Base,int32 Health,const FString& UseKey,bool bPaused,bool bGivingUp,double Now)
    {
        constexpr float Width=340,Gap=30;
        const FDrum B=Pen(Base);
        const float X=B.Canvas.SizeX/B.Scale*.5f,Y=B.Canvas.SizeY/B.Scale*.5f,Left=X-Width*.5f;
        const float Share=FMath::Clamp(float(Health)/ShadyportDown::Health,0.f,1.f);
        const int32 Seconds=FMath::CeilToInt32(FMath::Max(0,Health)/ShadyportDown::BleedRate);
        const FLinearColor Tint=bPaused ? Paint(0xD3A698) : Alarm;
        const float Blink=!bPaused && Seconds<=8 ? .72f+.28f*FMath::Cos(float(FMath::Fmod(Now,.8)/.8)*UE_TWO_PI) : 1.f;
        Ink(B,ShadyportType::Upper(ShadyportText::Show(TEXT("Knocked"))),Left,Y+77,24,Paper,250,0,ShadyportType::EFace::Title);
        Ink(B,FString::Printf(TEXT("%d s"),Seconds),Left+Width,Y+77,26,Tint.CopyWithNewOpacity(Blink),80,2);
        B.Panel(Left-1.5f,Y+95.5f,Width+3,11,Paint(0x081324,.8f),6);
        B.Panel(Left,Y+97,Width,8,Paint(0x102031),4);
        B.Panel(Left,Y+97,Width*Share,8,Tint,4);
        // The timed action has its own indicator.
        if (bPaused || bGivingUp) return;
        const FString Use=ShadyportText::Show(UseKey.IsEmpty() ? TEXT("Wait for your squad") : TEXT("Use syringe"));
        const FString Quit=ShadyportText::Show(TEXT("Give up")),Space=ShadyportText::Show(TEXT("Space"));
        const float First=UseKey.IsEmpty() ? Wide(B,Use,20) : Held(B,0,0,UseKey,Use,false);
        const float From=X-(First+Gap+Held(B,0,0,Space,Quit,false))*.5f;
        if (UseKey.IsEmpty()) Ink(B,Use,From,Y+141,20,Paper);
        else Held(B,From,Y+141,UseKey,Use,true);
        Held(B,From+First+Gap,Y+141,Space,Quit,true);
    }

    // What happened goes under the compass, with the next step on a second line.
    inline void Event(const FClay& Base,const FString& Message)
    {
        const FDrum B=Pen(Base);
        const float X=B.Canvas.SizeX/B.Scale*.5f;
        FString Head,Next;
        // The table holds whole messages, so translate before splitting.
        if (ShadyportText::Show(Message).Split(TEXT(" / "),&Head,&Next))
        {
            Head=ShadyportType::Upper(Head.TrimStartAndEnd());
            Next.TrimStartAndEndInline();
            // Long lines go below the objective, which reaches x=626.
            // The visual sounds take the row under the compass when that style is on.
            const bool bFree=ShadyportSettings::SoundStyle()!=ShadyportSettings::ESoundStyle::Compass;
            const float Y=bFree && FMath::Max(Wide(B,Head,26,ShadyportType::EFace::Title),Wide(B,Next,24))<=340 ? 132 : 225;
            Ink(B,Head,X,Y,26,Paper,760,1,ShadyportType::EFace::Title);
            Ink(B,Next,X,Y+32,24,Paper,760,1);
        }
        else Ink(B,Message,X,225,24,Paper,900,1);
    }

    // A refusal takes the place of the caption that was just used, or sits under the crosshair.
    inline void Notice(const FClay& Base,const AShadyportPlayerController& PC)
    {
        const double Now=PC.GetWorld()->GetTimeSeconds();
        if (Now>=PC.MessageUntil) return;
        if (!Refused(PC)) { Event(Base,PC.CityMessage); return; }
        const FDrum B=Pen(Base);
        FVector2D At(B.Canvas.SizeX/B.Scale*.5f,B.Canvas.SizeY/B.Scale*.5f+70);
        if (Now-PC.PromptSeen<.5) At=Place(B,PC,PC.PromptAt,240);
        const float Half=FMath::Min(Wide(B,PC.CityMessage,20),480.f)*.5f;
        const float X=At.X-Half-9;
        B.Line(X-5,At.Y-5,X+5,At.Y+5,Alarm,3);
        B.Line(X-5,At.Y+5,X+5,At.Y-5,Alarm,3);
        Ink(B,PC.CityMessage,At.X+9,At.Y,20,Alarm,480,1);
    }
}
