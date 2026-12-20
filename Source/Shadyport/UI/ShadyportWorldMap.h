#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "ShadyportSfx.h"

class UTexture2D;
class FSlateWindowElementList;
struct FGeometry;

// Mapa do mundo, proposta 03 · Tático (output/mapa-mundo-1214/#tatico).
// Relevo procedimental igual ao da preview, com grelha hexagonal e nevoeiro de guerra
// fora dos locais conhecidos: a Marina, Porto/Gaia e a minha base (terreno vazio).
namespace ShadyportWorldMap
{
    enum EPlace : int32 { Marina, Home, Twin, PlaceCount };
    enum class EResult { None, Close, EnterMarina, EnterHome, EnterTwin };

    constexpr int32 Width = 1280, Height = 640;

    struct FMap
    {
        int32 Focus = INDEX_NONE, Hover = INDEX_NONE, Entering = INDEX_NONE;
        double Zoom = 1, CX = Width * .5, CY = Height * .46;
        double Time = 0;
        // Animação de foco e de entrada
        double TweenT = 1, TweenLength = .7;
        double FromZoom = 1, FromX = 0, FromY = 0, ToZoom = 1, ToX = 0, ToY = 0;
        // Arrasto com o rato, em píxeis do widget
        bool bDrag = false, bMoved = false;
        FVector2D DragFrom = FVector2D::ZeroVector;
        double DragX = 0, DragY = 0;
        mutable FVector2D View = FVector2D(1280, 720);
        // Som pedido por este quadro. Quem tem o mapa toca-o.
        ShadyportSfx::EMenu Cue = ShadyportSfx::EMenu::None;
        ShadyportSfx::EMenu TakeCue() { const auto Result = Cue; Cue = ShadyportSfx::EMenu::None; return Result; }
    };

    // Cria as texturas do relevo e do nevoeiro. O dono guarda-as num UPROPERTY.
    void Build(UTexture2D*& Terrain, UTexture2D*& Fog);
    void Open(FMap& Map);
    EResult Tick(FMap& Map, float Dt);
    int32 Paint(const FMap& Map, UTexture2D* Terrain, UTexture2D* Mist,
        const FGeometry& G, FSlateWindowElementList& Out, int32 Layer);

    // Posições em píxeis locais do widget.
    EResult Key(FMap& Map, const FKey& Key);
    void MouseMove(FMap& Map, FVector2D Local);
    EResult MouseDown(FMap& Map, FVector2D Local);
    EResult MouseUp(FMap& Map, FVector2D Local);
    void Wheel(FMap& Map, float Delta);

    const TCHAR* Name(int32 Place);
}
