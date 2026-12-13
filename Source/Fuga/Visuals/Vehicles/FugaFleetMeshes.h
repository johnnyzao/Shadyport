#pragma once

#include "CoreMinimal.h"

class UStaticMesh;

struct FFugaPanelSource
{
    TArray<FVector3f> Points;
    TArray<FIntVector> Faces;
    TBitArray<> Glazing;
    FBox Bounds{ForceInit};
    static constexpr int32 BatchSize=64;
    TArray<FBox> Batches;
};

namespace FugaFleetMeshes
{
    struct FGeometry : FFugaPanelSource
    {
        struct FSection { FName Slot; int32 End; };
        TArray<FSection> Sections;
        FName Paint;
        TArray<FVector3f> Normals;
    };

    struct FPart
    {
        FName Name;
        FVector Offset;
        TSharedPtr<FGeometry> Geometry;
    };

    bool Load(const TCHAR* Slug,const TCHAR* Paint,TArray<FPart>& Parts);
    UStaticMesh* Build(const FGeometry& Geometry,const TArray<FVector3f>& Points);
}
