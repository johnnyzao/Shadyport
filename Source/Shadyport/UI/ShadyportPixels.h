#pragma once

#include "CoreMinimal.h"
#include "Engine/Texture2D.h"
#include "Rendering/Texture2DResource.h"
#include "RHI.h"

// Textures painted on the CPU for the Slate panels.
namespace ShadyportPixels
{
    inline void UploadTexture(UTexture2D* Tex, int32 W, int32 H, TArray<uint8>&& Bytes)
    {
        if (!Tex || !Tex->GetResource() || Bytes.Num() != W * H * 4) return;
        uint8* HeapData = new uint8[Bytes.Num()];
        FMemory::Memcpy(HeapData, Bytes.GetData(), Bytes.Num());
        auto* Region = new FUpdateTextureRegion2D(0, 0, 0, 0, W, H);
        Tex->UpdateTextureRegions(0, 1, Region, uint32(W * 4), 4u, HeapData,
            [](uint8* SrcData, const FUpdateTextureRegion2D* Regions)
            {
                delete[] SrcData;
                delete Regions;
            });
    }

    inline UTexture2D* CreateDynamicRGBA(int32 W, int32 H)
    {
        UTexture2D* Tex = UTexture2D::CreateTransient(W, H, PF_B8G8R8A8);
        if (!Tex) return nullptr;
        Tex->SRGB = true;
        Tex->Filter = TF_Bilinear;
        Tex->AddressX = TA_Clamp;
        Tex->AddressY = TA_Clamp;
        Tex->LODGroup = TEXTUREGROUP_UI;
        Tex->UpdateResource();
        return Tex;
    }
}
