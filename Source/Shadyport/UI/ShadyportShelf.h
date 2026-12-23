#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "ShadyportRecordRules.h"
#include "ShadyportWorldMap.h"

class FSlateWindowElementList;
class UTexture;
struct FGeometry;

// SHELF: the rare objects the player got away with, on two boards of the right wall. Approved on 2026-12-22.
// What is missing leaves its clean shape in the dust and a hint. The player picks an object up, turns it and reads its story.
// Burning the police file happens here too: one object stays and everything else is lost. The facts are Core/ShadyportRecord.h.
// The objects are the level MenuBasement; ShadyportMenuSceneShelf.cpp moves the camera, the lamps and what is in the hand.
namespace ShadyportShelf
{
    using ShadyportRecord::TrophyCount;

    // What the scene needs. The shot keeps the times of the map.
    struct FView
    {
        float Fly=0;            // 0 in the menu, ShadyportWorldMap::Length in front of the shelf
        uint32 On=0;            // objects the player has, one bit each
        int32 Focus=ShadyportRecord::Ingot;
        int32 Held=INDEX_NONE;
        float Hold=0;           // 1 with the object in the hand
        bool bGift=false;       // a new one: it comes from the player and not from the shelf
        float Yaw=0;            // degrees
        float Lit=1;            // lamp of the shelf, 0 while the file burns
        bool There() const { return Fly>=ShadyportWorldMap::Length; }
    };
    struct FCue { const TCHAR* Name; float Gain; };
    class FPad;

    enum class EMode : uint8 { Look, Hand, Keep, Burn };

    struct FShelf
    {
        bool bOpen=false;
        EMode Mode=EMode::Look;
        FView View;
        float Rows=1;           // bar of the menu: 1 in place, 0 gone
        float Back=0;           // hints and names
        ShadyportRecord::FFile File;
        uint32 Fresh=0;         // won since the player last looked
        bool bPut=false;        // the object is on its way back
        float From=0;           // its turn when it started back
        float Turn=0,Spin=0;    // key held, and speed in degrees a second
        float Drag=-1;          // where the mouse holds the object, negative while it does not
        float Pressed=-1;       // seconds of F held down
        float Clock=0;          // seconds of the fire
        bool bFailed=false;     // the vault was busy and nothing burned
        bool bMoved=false;      // another object was chosen in this frame
        TSharedPtr<FPad> Pad;
        TArray<FCue,TInlineAllocator<4>> Cues;

        UTexture* Paper() const;
    };

    // bKeep = the player is burning the file and chooses what stays.
    void Open(FShelf& Page,bool bKeep=false);
    void Tick(FShelf& Page,float Dt);
    int32 Paint(const FShelf& Page,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer);
    void Key(FShelf& Page,const FKey& Key);
    void KeyUp(FShelf& Page,const FKey& Key);
    void MouseMove(FShelf& Page,FVector2D At);
    void MouseDown(FShelf& Page,FVector2D At);
    void MouseUp(FShelf& Page);
    // The window lost the keys or the mouse.
    void Release(FShelf& Page);
}
