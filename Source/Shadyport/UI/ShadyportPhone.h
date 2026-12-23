#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "ShadyportTrustRules.h"
#include "ShadyportWorldMap.h"

class FSlateWindowElementList;
class UTexture;
struct FGeometry;

// PHONE: the desk phone on the middle bench and Ksum's page, approved on 2026-12-22.
// The objects are the level MenuBasement; AShadyportMenuScene moves the camera, the handset and the lamps.
// Here: the state of the call, the page he writes and the words over the picture. Trust is Core/ShadyportTrust.h.
// The page is a small picture written only when something on it changes, and it is let go on leaving.
namespace ShadyportPhone
{
    enum class EStep : uint8 { Idle, Lifting, Talk, Offer, End, Hanging };
    // Points of the scene that the words follow.
    enum EPoint : int32 { FirstLine, LastLine, Caption, PointCount };

    // Seconds from the key to the page, and lines of the phone. Only the first has a number.
    constexpr float CallLength=1.6f;
    constexpr int32 Lines=5;

    // What the scene needs. The shot to the phone keeps the times of the map.
    struct FView
    {
        float Fly=0;    // 0 in the menu, ShadyportWorldMap::Length over the phone
        float Call=0;   // 0 on the hook, CallLength over the page
        float Glow=0;   // lamp of Ksum's line
        bool There() const { return Fly>=ShadyportWorldMap::Length; }
    };
    struct FCue { const TCHAR* Name; float Gain; };
    class FPad;

    struct FPhone
    {
        bool bOpen=false;
        FView View;
        EStep Step=EStep::Idle;
        int32 Focus=0;
        float Rows=1;       // bar of the menu: 1 in place, 0 gone
        float Back=0;       // Esc hint
        float Quiet=0;      // seconds until he can ring again
        float RingIn=3.6f;
        float ToBar=-1;     // seconds to the next bar line of the music, negative without it
        bool bOnBar=false;
        float Blink=0;
        // What he is saying.
        TConstArrayView<const TCHAR*> Speech;
        int32 Line=0;
        float LineTime=0;
        enum class EThen : uint8 { Next, Offer, End } Then=EThen::End;
        // What the page shows: the contact, the marks before the last change and the job being written.
        ShadyportTrust::FContact Page;
        int32 Marks=0,Fresh=0;
        float Writing=100;
        bool bPortuguese=false;
        TSharedPtr<FPad> Pad;
        // Where the scene shows each point. The panel fills it before painting.
        mutable FVector2D Spot[PointCount];
        mutable bool bSpots=false;
        // Sounds of this frame. Whoever owns the phone plays them.
        TArray<FCue,TInlineAllocator<4>> Cues;

        bool Ringing() const;
        UTexture* Paper() const;
    };

    void Open(FPhone& Phone);
    // Runs with the menu too, to ring and to finish the way back. bNear = the menu itself is in view.
    void Tick(FPhone& Phone,bool bNear,float Dt);
    int32 Paint(const FPhone& Phone,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer);
    void Key(FPhone& Phone,const FKey& Key);
    void MouseMove(FPhone& Phone,FVector2D At);
    void MouseDown(FPhone& Phone,FVector2D At);
}
