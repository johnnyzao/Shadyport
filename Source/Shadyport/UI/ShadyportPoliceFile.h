#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "ShadyportRecordRules.h"
#include "ShadyportWorldMap.h"

class FSlateWindowElementList;
class UTexture;
struct FGeometry;

// POLICE FILE: a folder on its own bench, approved on 2026-12-22. The photograph and the totals are on the left and the 24
// charges on three sheets on the right. A charge that is not proven keeps its words blacked out.
// The objects are the level MenuBasement; ShadyportMenuSceneFile.cpp moves the camera, the cover and the sheets.
// Here: the state of the page, what is printed on the paper and the words over the picture. The facts are Core/ShadyportRecord.h.
// Each paper is printed only when something on it changes, and all of them are let go on leaving.
namespace ShadyportPoliceFile
{
    // Under is the sheet below the one that is pulled away.
    enum EPicture : int32 { Left, Right, Under, Stamp, Photo, PictureCount };

    // What the scene needs. The shot keeps the times of the map.
    struct FView
    {
        float Fly=0;    // 0 in the menu, ShadyportWorldMap::Length over the folder
        float Open=0;   // cover: 0 shut, 1 open
        float Turn=0;   // top sheet: 0 in its place, 1 pulled out of the picture
        bool There() const { return Fly>=ShadyportWorldMap::Length; }
    };
    struct FCue { const TCHAR* Name; float Gain; };
    class FPad;

    struct FDossier
    {
        bool bOpen=false;
        FView View;
        int32 Sheet=0;
        int32 To=INDEX_NONE;    // sheet that is coming, INDEX_NONE while none moves
        bool bLeave=false;      // Esc during a turn waits for the paper
        bool bBurn=false;       // the player burns the file: the shelf opens to choose what stays
        float Rows=1;           // bar of the menu: 1 in place, 0 gone
        float Back=0;           // hints
        // What the file says now, and the charges proven since the player last read it.
        ShadyportRecord::FFile File;
        uint32 Fresh=0;
        float Proving=-1;       // seconds of the typewriter on this sheet, negative while it rests
        FString Name,Contact,Car,Portrait;
        TSharedPtr<FPad> Pad;
        // Middle of the lower edge of the right side on screen. The panel fills it before painting.
        mutable FVector2D Spot;
        mutable bool bSpot=false;
        // Sounds of this frame. Whoever owns the page plays them.
        TArray<FCue,TInlineAllocator<4>> Cues;

        UTexture* Paper(EPicture Which) const;
    };

    void Open(FDossier& Page);
    void Tick(FDossier& Page,float Dt);
    int32 Paint(const FDossier& Page,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer);
    void Key(FDossier& Page,const FKey& Key);
    void MouseDown(FDossier& Page,FVector2D At);
}
