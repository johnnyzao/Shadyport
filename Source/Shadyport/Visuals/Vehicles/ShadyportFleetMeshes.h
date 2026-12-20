#pragma once

#include "CoreMinimal.h"

class UStaticMesh;
class UStaticMeshComponent;
class UMaterialInterface;

struct FShadyportPanelSource
{
    TArray<FVector3f> Points;
    TArray<FIntVector> Faces;
    TBitArray<> Glazing;
    TBitArray<> Upholstery; // lets a shot through once it has entered by an open pane
    struct FSection { FName Slot; int32 End; };
    TArray<FSection> Sections;
    TArray<uint8> PaneBits;
    uint8 Pane(int32 Face) const { return PaneBits.IsValidIndex(Face) ? PaneBits[Face] : 0; }
    FBox Bounds{ForceInit};
    static constexpr int32 BatchSize=64;
    TArray<FBox> Batches;
    TSharedPtr<struct FShadyportTyreShape> Tyre; // wheels only
};

namespace ShadyportFleetMeshes
{
    struct FGeometry : FShadyportPanelSource
    {

        TSharedPtr<FGeometry> Steering;
        TArray<TSharedPtr<FGeometry>> Brakes;
        TArray<TSharedPtr<FGeometry>> LowerLODs;
        FName Paint;
        FName BodyModel;
        TArray<FVector3f> Normals;
        TArray<FVector2f> UVs; // FVC2, one per corner including UV seams
    };

    struct FPart
    {
        FName Name;
        FVector Offset;
        TSharedPtr<FGeometry> Geometry;
    };

    inline FName PaneSlot(uint8 Bit) { return FName(TEXT("CabinGlass"),int32(Bit)); }
    UMaterialInterface* WindowMaterial(bool Open=false);
    void ShowPanes(UStaticMeshComponent& Part,uint8 Broken);
    // Original proportions. The GT and the Apex borrow cabin parts from these.
    bool Load(const TCHAR* Slug,const TCHAR* Paint,TArray<FPart>& Parts);
    // The drivable model, raised to the height of its class.
    bool PrepareGarageCar(int32 Variant);
    bool Prepare(int32 Variant,const TCHAR* Slug,const TCHAR* Paint);
    bool WheelFace(int32 Model,FName Slot,int32 Face);
    UStaticMesh* BuildSteering(int32 Variant,const TArray<FPart>& Parts);
    bool LoadRaised(int32 Variant,const TCHAR* Slug,const TCHAR* Paint,TArray<FPart>& Parts);
    UStaticMesh* BuildDentable(const FGeometry& Geometry);
    // Intact meshes are shared by every car of a model: never write to them.
    UStaticMesh* Build(const FGeometry& Geometry,const TArray<FVector3f>& Points);
    // A dented car's own mesh: the finished buffers of the shared one with new positions, in buffer order.
    UStaticMesh* Separate(const UStaticMesh& Shared,const TArray<FVector3f>& Positions);
}
