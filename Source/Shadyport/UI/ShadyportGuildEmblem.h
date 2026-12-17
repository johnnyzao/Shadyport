#pragma once
#include "CoreMinimal.h"

namespace ShadyportHUDCanvas { struct FBruma; }
class FSlateWindowElementList;
struct FGeometry;

// Guild emblems drawn in code with the Bruma icon structure: a 96 grid, a 6.2 rounded stroke,
// Sal lines and one accent. The approved study is .runtime/previews/shadyport-nametags-02.
namespace ShadyportGuildEmblem
{
    enum : uint8 { ShapeCount=7, SymbolCount=12, AccentCount=7, ColorCount=5, Monogram=11 };

    struct FDesign
    {
        uint8 Shape=2, Symbol=1, Accent=2, Color=0;
        FString Name=TEXT("Faroleiros");
        FString Tag=TEXT("FAR");   // Exactly three letters A to Z.

        bool operator==(const FDesign& O) const
        {
            return Shape==O.Shape && Symbol==O.Symbol && Accent==O.Accent && Color==O.Color && Name==O.Name && Tag==O.Tag;
        }
    };

    struct FStroke
    {
        TArray<FVector2D> Points;
        bool bClosed=false, bAccent=false, bFill=false, bDisc=false;
    };

    bool ValidTag(const FString& Tag);
    bool ValidName(const FString& Name);
    bool Valid(const FDesign& D);
    // Uppercases and keeps only A to Z, at most three.
    FString CleanTag(const FString& Raw);

    const TArray<FDesign>& Defaults();
    FLinearColor AccentColor(uint8 Color);
    // English names for the pickers; Portuguese goes through ShadyportText::Show.
    const TCHAR* ShapeName(int32 I);
    const TCHAR* SymbolName(int32 I);
    const TCHAR* AccentName(int32 I);
    const TCHAR* ColorName(int32 I);

    // "CLA1." + base64url of [shape,symbol,accent,color,"name","TAG"], the same code as the study.
    FString Encode(const FDesign& D);
    bool Decode(const FString& Code,FDesign& Out);
    // Compact form for replication and the settings file.
    uint32 PackLook(const FDesign& D);
    void UnpackLook(uint32 Look,FDesign& D);

    void Build(const FDesign& D,TArray<FStroke>& Out);
    // Size in HUD units. Accent is ignored when bMono: the whole emblem takes Line, as in the nametag.
    void Draw(const ShadyportHUDCanvas::FBruma& B,const FDesign& D,float CX,float CY,float Size,
              FLinearColor Line,FLinearColor Accent,bool bMono=false);
    // The same emblem in Slate, for menus drawn in the 1280 × 720 space: Scale and Origin map that space
    // into Geometry, as ShadyportSettingsPanel and the Tambor pages do. Returns the last layer used.
    int32 Paint(FSlateWindowElementList& Out,int32 Layer,const FGeometry& Geometry,float Scale,FVector2f Origin,
                const FDesign& D,float CX,float CY,float Size,FLinearColor Line,FLinearColor Accent);
}
