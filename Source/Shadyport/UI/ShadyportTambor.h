#pragma once

#include "CoreMinimal.h"
#include "ShadyportBruma.h"

// Tambor: the menu language of the opening. The cylinder turns one chamber for each choice, the choice is a
// round and confirming fires it. Shared by the main menu, Settings and the world map. Units are 1280 by 720.
namespace ShadyportTambor
{
    inline const FLinearColor Gold=ShadyportBruma::RGB(0xFFC01A), Copper=ShadyportBruma::RGB(0xD9733A), Ink=ShadyportBruma::RGB(0x0A1019),
        Steel=ShadyportBruma::RGB(0x3A4A5E), Deep=ShadyportBruma::RGB(0x060D18);
    constexpr int32 Chambers=8;
    constexpr float Notch=UE_TWO_PI/Chambers;

    // Loads the textures ahead of the first frame that draws them.
    void Warm();
    // The same drawings for the HUD, which paints on Canvas.
    enum class EArt : int32 { Cylinder, Coin, Brass, Bill };
    UTexture2D* Art(EArt Id);

    struct FSpring
    {
        float X=0,V=0;
        void Set(float Value) { X=Value; V=0; }
        void To(float Goal,float Dt,float Stiffness=520.f,float Damping=30.f);
    };

    // Seconds since the previous painted frame. A second paint in the same frame gets zero.
    struct FClock
    {
        double Time=0;
        uint64 Frame=0;
        bool bFresh=false;  // true on the first frame after the page was away
        float Tick();
    };

    inline float Part(float T,float A,float B) { return FMath::Clamp((T-A)/FMath::Max(.0001f,B-A),0.f,1.f); }
    inline float Smooth(float T,float A,float B) { const float U=Part(T,A,B); return U*U*(3-2*U); }
    inline float Out(float T,float A,float B) { return 1-FMath::Pow(1-Part(T,A,B),3.f); }

    struct FHint { const TCHAR* Key; const TCHAR* Action; };

    struct FPen : ShadyportBruma::FPaper
    {
        using ShadyportBruma::FPaper::FPaper;
        // Fan around the centre of the outline, with soft edges.
        void Shape(const TArray<FVector2f>& Outline,FLinearColor Top,FLinearColor Bottom) const;
        // The round: brass body, copper tip. W includes the tip.
        void Round(float X,float Y,float W,float H,float Alpha=1) const;
        // Spin in radians, clockwise. Chamber 0 starts at the top. Each bit of Loaded shows a round.
        void Wheel(FVector2f Centre,float R,float Spin,uint32 Loaded=255,float Alpha=1,float Flip=0,bool bCoin=true) const;
        void Brass(FVector2f Centre,float R,float Alpha=1) const;
        void Flash(FVector2f Centre,float R,float Alpha=1) const;
        void Bills(FVector2f From,float T,int32 Count,int32 Seed) const;
        // Covers everything outside a circle: the view through the barrel.
        void Barrel(FVector2f Centre,float R) const;
        // Page heading with the small cylinder.
        void Heading(const TCHAR* Title,float Spin,float Alpha=1,float Mid=58) const;
        // Keycaps and what they do, from X to the right or ending at X.
        void Hints(float X,float Mid,TConstArrayView<FHint> List,bool bRight=false,float Alpha=1) const;
        static float Width(const FString& Source,float Px,ShadyportType::EFace Face=ShadyportType::EFace::Label);
    private:
        void Mesh(const TArray<FVector2f>& Points,const TArray<FLinearColor>& Colors,const TArray<uint32>& Order,
            const FSlateBrush* Brush=nullptr,const TArray<FVector2f>* UV=nullptr) const;
    };

    // The round leaving the cylinder, over whichever page opens behind it.
    struct FShot
    {
        float T=10;
        float X=0,Y=0,W=0,H=0;
        void Fire(float InX,float InY,float InW,float InH) { T=0; X=InX; Y=InY; W=InW; H=InH; }
        void Paint(const FPen& Pen) const;
    };

    // Where the cylinder of the main menu sits and the edge its rows follow.
    constexpr float HubX=100,HubY=430,HubR=226;
    float RowLeft(float Middle);
    float RowSpin(int32 Row,float Middle);

    struct FMenu
    {
        FClock Clock;
        FSpring Spin,PlateY,PlateW;
        FShot Shot;
        float Entered=10;   // seconds since the menu page came into view
        float Moved=10;     // seconds since the last change of row
        int32 Row=INDEX_NONE,Page=INDEX_NONE,Fired=INDEX_NONE;
    };
}
