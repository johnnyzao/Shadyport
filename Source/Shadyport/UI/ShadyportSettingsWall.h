#pragma once

#include "CoreMinimal.h"
#include "ShadyportSettingsBoard.h"
#include "ShadyportWorldMap.h"

class UTexture;

// SETTINGS: a green electrical panel. In the menu it hangs on the wall of the basement and the camera travels to it; in the match
// the same panel opens over the game. Approved on 2026-12-23, see Docs/Identity/Menu.md. ShadyportSettingsPanel holds what is chosen,
// ShadyportSettingsBoard draws the face and ShadyportMenuSceneSettings.cpp moves the camera, the door and the lamps.
namespace ShadyportSettingsWall
{
    using ShadyportSettingsPanel::FPanel;
    using ShadyportSettings::FValues;

    // Moments of the way to the panel, from 0 to 1.
    constexpr float LatchAt=.35f,DoorAt=33.f/72,LampAt=.6f,StopAt=.76f,HintAt=.72f;
    // How far the door turns, in degrees. S is its own way, from 0 to 1: it leaves fast, brakes and rests against its stop.
    constexpr double DoorOpen=164;
    double DoorAngle(double S);
    // Share of the area of t^A (1-t)^B, the curve of every movement of this page.
    double Bell(double A,double B,double T);

    // What the scene needs.
    struct FView
    {
        float At=0;         // 0 in the menu, 1 in front of the panel
        float Fly=0;        // the same in the seconds of the other pages
        double Power=-1;    // seconds since the lamp. Negative while it is off
        bool There() const { return At>=1; }
    };
    struct FCue { const TCHAR* Name; float Gain; };
    class FPad;

    struct FWall
    {
        bool bOpen=false;
        FView View;
        float Rows=1;       // bar of the menu: 1 in place, 0 gone
        float Back=0;       // Esc hint
        ShadyportSettingsBoard::FMotion Motion;
        TSharedPtr<FPad> Pad;
        TArray<FCue> Cues;
        // The face of the panel. Null while the page is not in use.
        UTexture* Paper() const;
        float From=0,Leaving=0;
    };
    void Open(FWall& Wall);
    void Tick(FWall& Wall,const FPanel& Panel,const FValues& Prefs,float Dt);
    // The hint of the corner. The rest is on the wall.
    int32 Draw(const FWall& Wall,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer);
    // In the 1280 by 720 units of the menu.
    bool OnBack(FVector2D At);

    // The panel over the match. Closing gives the game back at once and the door shuts by itself.
    struct FScreen
    {
        float Fade=0,Slide=1,Door=0,Veil=0;
        ShadyportSettingsBoard::FMotion Motion;
        TSharedPtr<ShadyportSettingsBoard::FPictures> Pictures;
        // False when there is nothing left to draw.
        bool Tick(bool bOpen,const FPanel& Panel,const FValues& Prefs,float Dt);
    };
    int32 Draw(const FScreen& Screen,const FPanel& Panel,const FValues& Prefs,const FString& City,const TCHAR* Back,
        const FGeometry& G,FSlateWindowElementList& Out,int32 Layer);
    bool OnMatchBack(FVector2D At);
}
