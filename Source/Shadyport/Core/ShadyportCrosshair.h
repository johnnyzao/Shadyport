#pragma once

#include "CoreMinimal.h"

// The player's crosshair: how it looks, how it opens and the code that shares it.
namespace ShadyportCrosshair
{
    enum class EShape : uint8 { Dot, Cross, Quadrant, Circle, Square, Count };
    // Shots opens only when firing. Dynamic also follows the real movement spread of the weapon.
    enum class EMotion : uint8 { Static, Shots, Dynamic, Count };
    // Half keeps only the top and left edges.
    enum class EOutline : uint8 { None, Full, Half, Count };

    inline constexpr int32 MaxLength=40,MaxThickness=12,MinGap=-12,MaxGap=32;
    inline constexpr int32 MinSize=25,MaxSize=300,SizeStep=5;

    // Lengths are whole pixels at 1920 × 1080 and scale with the window.
    // The defaults are the Shadyport identity (Docs/Identidade/Mira.md): the round dot
    // in normal play and the smaller square dot through the sight.
    struct FStyle
    {
        EShape Shape=EShape::Dot;
        EMotion Motion=EMotion::Static;
        EOutline Outline=EOutline::Full;
        bool bCentreDot=false;
        bool bTee=false;
        bool bAllyWarning=false;
        // Sight fields of the retired first-person view (Docs/Futuro/PrimeiraPessoa). Kept so shared codes still decode.
        bool bAimCross=false;
        int32 Length=8;            // arm length, or radius of the curved and square shapes
        int32 Thickness=2;
        int32 Gap=4;
        int32 DotSize=100;         // percent of the Shadyport dot
        int32 AimSize=100;         // percent of the Shadyport sight dot
        FColor Color=FColor(248,250,255);
        FColor OutlineColor=FColor(22,34,55,217);
        FColor AimColor=FColor(248,250,255);

        void Clamp();
        bool operator==(const FStyle& Other) const { return Encode()==Other.Encode(); }
        // Shadyport followed by 36 letters and digits, with a checksum.
        FString Encode() const;
        // Finds a code anywhere in the text, so a whole chat message can be pasted.
        static bool Decode(const FString& Text,FStyle& Out);
    };

    struct FPreset
    {
        const TCHAR* Name;
        FStyle Style;
    };
    const TArray<FPreset>& Presets();

    // Local choice, read from the settings file on first use.
    const FStyle& Current();
    void Set(const FStyle& Style,bool bSave);
    void Save();
    inline constexpr int32 SlotCount=6;
    bool ReadSlot(int32 Index,FStyle& Out);
    // A null style frees the slot.
    void StoreSlot(int32 Index,const FStyle* Style);

    // Opening in reference pixels, ShotAge in seconds since the last shot.
    float Opening(const FStyle& Style,float MovePixels,double ShotAge);

    struct FVertex
    {
        FVector2f At;
        FLinearColor Color;
    };
    // Triangles around (0,0), shared by the match HUD and the settings preview.
    // Pixel is the size of one reference pixel and Dot the scale of the original Shadyport dots.
    void Build(const FStyle& Style,float Pixel,float Dot,float Open,TArray<FVertex>& Out);
    void BuildWarning(float Pixel,TArray<FVertex>& Out);
    inline constexpr float DotScale=1080.f/684.f;
}
