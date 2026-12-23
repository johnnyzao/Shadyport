#pragma once

#include "CoreMinimal.h"
#include "ShadyportGuildPage.h"
#include "ShadyportWorldMap.h"

class FSlateWindowElementList;
class UTexture;
struct FGeometry;

// GUILD: the key cabinet on the wall of the basement, approved on 2026-12-23. One key for each member.
// The objects are the level MenuBasement; AShadyportMenuScene moves the camera, the door, the keys and the lamps.
// Here: how the state of the service hangs on it, everything written on tapes and papers, and the words over the picture.
// All the writing is one picture, made again only when something on it changes and let go on leaving.
namespace ShadyportGuildCabinet
{
    enum ESpot : int32
    {
#define GUILD_SPOT(Name,...) Name,
#include "ShadyportGuildSpots.inl"
#undef GUILD_SPOT
        SpotCount
    };
    enum EHook : int32
    {
#define GUILD_HOOK(Name,...) Name,
#include "ShadyportGuildSpots.inl"
#undef GUILD_HOOK
        HookCount
    };
    enum class EFrame : uint8 { Cabinet, Door, Hand };
    struct FSpot { EFrame Frame; FVector Place; FVector2D Size; FIntRect Area; };
    struct FHook { EFrame Frame; FVector Place; };
    extern const FSpot Spots[SpotCount];
    extern const FHook Hooks[HookCount];
    constexpr int32 SheetWide=2048, SheetHigh=1536;

    enum class EKey : uint8 { Key0, Key1, Key2, Key3, Officer, Leader, Blank, Fob, Count };
    // Printed pieces that take turns on the door.
    enum EPart : uint8 { PartHub=1, PartFree=2, PartEdit=4, PartShut=8, PartCard=16, PartPanel=32 };
    enum class ECue : uint8 { Key, Bunch, Latch, Door, Brush, Card };

    constexpr float Length=ShadyportWorldMap::Length;
    // Part of the shot after which the door may open, and seconds it takes.
    constexpr float DoorAt=.4f, DoorLength=.96f;

    struct FHang
    {
        EKey Key=EKey::Key0;
        int32 Hook=0, From=INDEX_NONE;
        float Way=1;        // from the other hook to this one
        float Turn=0;       // degrees
        float Size=1;
    };
    // What the scene needs. The shot keeps the times of the map.
    struct FView
    {
        float Fly=0;    // 0 in the menu, Length in front of the cabinet
        float Door=0;   // 0 shut, 1 open
        float Near=0;   // 1 close to the door, to paint it
        float Hand=0;   // 1 with a key or a letter in the hand
        float Fall=0;   // the cardboard coming off
        uint8 Parts=0;
        bool bString=false;
        TArray<FHang,TInlineAllocator<32>> Keys;
        bool There() const { return Fly>=Length; }
    };
    struct FCue { const TCHAR* Name; int32 Take; float Gain; };
    class FPad;

    struct FCabinet
    {
        FView View;
        float Rows=1;       // bar of the menu: 1 in place, 0 gone
        float Back=0;       // Esc hint
        TSharedPtr<FPad> Pad;
        // Where the scene shows each printed piece. The panel fills it before painting.
        mutable FBox2D Box[SpotCount];
        mutable bool bBoxes=false;
        // Lines of the paper in the hand, in its own units.
        mutable TArray<FVector2f> Lines;
        int32 FirstLine=0;
        TArray<FCue,TInlineAllocator<4>> Cues;
        void Cue(ECue Sound);
        UTexture* Paper() const;

        uint32 Written=0;
        ShadyportGuildPage::EStep Held=ShadyportGuildPage::EStep::Hub;
        int32 Take=0, Swung=INDEX_NONE;
        float Swing=10;
        FString Squad, Flying;
        TArray<FString> Mates;
        float Flight=1;
        int32 FlightFrom=INDEX_NONE;
    };

    struct FTold { FString Text; bool bError=false; };
    // What the page has to say now: an answer on its way, a refusal or a piece of news.
    FTold Told(const UShadyportGuild& Guild,const ShadyportGuildPage::FPage& Page,const FString& Status);

    void Open(FCabinet& Cabinet);
    // Runs with the menu too, to finish the way back.
    void Tick(FCabinet& Cabinet,const UShadyportGuild& Guild,const ShadyportGuildPage::FPage& Page,const FString& Status,float Dt);
    int32 Draw(const FCabinet& Cabinet,const UShadyportGuild& Guild,const ShadyportGuildPage::FPage& Page,const FGeometry& G,FSlateWindowElementList& Out,int32 Layer);
    // Row chosen by an arrow of the keyboard, by where the pieces are on the cabinet.
    int32 Beside(const UShadyportGuild& Guild,const ShadyportGuildPage::FPage& Page,const TArray<ShadyportGuildPage::FRow>& List,int32 X,int32 Y);
    // Row under the pointer. Side: -1 or 1 over the arrows of a tape.
    int32 Under(const FCabinet& Cabinet,const UShadyportGuild& Guild,const ShadyportGuildPage::FPage& Page,FVector2D At,int32& Side);
    bool OnBack(FVector2D At);
}
