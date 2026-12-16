#pragma once

#include "ShadyportFleetMeshes.h"
#include "ShadyportTyres.h"

// Worn versions of one wheel, with the same face order as the sound one. Bullet marks and
// hits address faces by index, so they stay valid when the tyre changes shape.
struct FShadyportTyreShape
{
    float Radius=0;             // Tread, cm.
    float Rim=0;                // Outer edge of the metal, cm.
    float Inner=0,Outer=0;      // Width of the tyre along the axle.
    TBitArray<> Gone;           // Faces that leave with the tyre.
};

namespace ShadyportTyreMeshes
{
    // Rubber marks the faces of the tyre, and Trim the lettering and seals glued to it.
    TSharedPtr<FShadyportTyreShape> Shape(const FShadyportPanelSource& Source,const TBitArray<>& Rubber,const TBitArray<>& Trim);
    // The wheel without its tyre. Built once per model, then shared.
    UStaticMesh* Fleet(const ShadyportFleetMeshes::FGeometry& Source);
    UStaticMesh* GT(UStaticMesh& Wheel,const FShadyportPanelSource& Source);
}
