#pragma once

#include "CoreMinimal.h"

// The flat face of the electrical panel of Settings, in units of 1920 by 1080. The menu lays it on the wall of the basement
// and the match draws it straight on the screen. Everything on the panel is placed and touched in these units.
namespace ShadyportSettingsPlane
{
    inline FBox2D Box(double X,double Y,double W,double H) { return FBox2D(FVector2D(X,Y),FVector2D(X+W,Y+H)); }
    // The same from its middle.
    inline FBox2D Middle(double X,double Y,double W,double H) { return Box(X-W*.5,Y-H*.5,W,H); }

    inline constexpr float BreakerX=232,BreakerTop=226,BreakerStep=108;
    inline constexpr float RowLeft=500,RowWide=806,RowHigh=74;
    inline constexpr float ControlX=998,TrackLeft=902,TrackWide=192,WindowX=1206;
    inline FBox2D RowArea(float Y) { return Box(RowLeft,Y-RowHigh*.5,RowWide,RowHigh); }
    inline FBox2D QuitArea() { return Box(186,862,290,112); }

    // The match: size of one unit and place of the plane, in pixels of a 1920 by 1080 screen.
    inline constexpr double MatchUnit=.858,MatchLeft=720,MatchTop=66.6;
    // From and to the 1280 by 720 space of the menus.
    inline FVector2D FromMatch(FVector2D P) { return (P*1.5-FVector2D(MatchLeft,MatchTop))/MatchUnit; }
    inline FVector2D ToMatch(FVector2D Unit) { return (Unit*MatchUnit+FVector2D(MatchLeft,MatchTop))/1.5; }

    enum class EControl : uint8 { Switch, Knob, Fader };
    // One line of the panel, ready to draw and to touch.
    struct FControl
    {
        int32 Id=INDEX_NONE;
        EControl Kind=EControl::Switch;
        FString Name,Value;
        float At=0;                 // place of the pointer or of the cursor, or 1 for a switch that is on
        int32 Index=INDEX_NONE;     // mark in use
        int32 Marks=2;
        bool bFirst=false,bLast=false;
    };

    enum class ETouch : uint8 { None, Toggle, Less, More, Turn, Drag };
    // What a click does on a line whose middle is at Y. None only selects it.
    inline ETouch Touch(const FControl& C,FVector2D P,float Y)
    {
        if (C.Kind==EControl::Switch) return ETouch::Toggle;
        if (P.X<880) return ETouch::None;
        if (P.X>1114) return P.X<WindowX ? ETouch::Less : ETouch::More;
        if (C.Kind==EControl::Fader) return ETouch::Drag;
        if (FVector2D::Distance(P,FVector2D(ControlX,Y))<30) return C.bLast ? ETouch::Less : ETouch::More;
        return ETouch::Turn;
    }
    inline float Along(FVector2D P) { return FMath::Clamp(float(P.X-TrackLeft)/TrackWide,0.f,1.f); }
    // Knobs turn from -120 to 120 degrees.
    inline float Turned(FVector2D P,float Y)
    {
        return FMath::Clamp(float(FMath::RadiansToDegrees(FMath::Atan2(P.X-ControlX,Y-P.Y))+120)/240,0.f,1.f);
    }
    // Where a click leaves the control at a fraction of its course.
    inline FVector2D Spot(EControl Kind,float Y,float Fraction)
    {
        const double Angle=FMath::DegreesToRadians(-120+240*Fraction);
        return Kind==EControl::Knob ? FVector2D(ControlX+44*FMath::Sin(Angle),Y-44*FMath::Cos(Angle)) :
            FVector2D(Kind==EControl::Fader ? TrackLeft+TrackWide*Fraction : ControlX,Y);
    }
}
