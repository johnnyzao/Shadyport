#pragma once

#include "CoreMinimal.h"

class USkeletalMeshComponent;

namespace FugaWardrobe
{
    inline constexpr int32 GloveSlot = 4;
    inline constexpr int32 SlotCount = 5;
    inline constexpr int32 FullHelmet = 6;
    inline bool HidesAccessory(int32 Headwear, int32 Accessory)
    {
        return Headwear == FullHelmet && (Accessory == 2 || Accessory == 4);
    }
    inline bool ChangesBody(int32 Slot)
    {
        return Slot == INDEX_NONE || Slot == 0 || Slot == 1 || Slot == GloveSlot;
    }
    int32 Count(int32 Slot);
    FString SlotName(int32 Slot);
    FString Choice(int32 Slot, int32 Value);
    FLinearColor Swatch(int32 Slot, int32 Value);
    int32 PresetCount();
    FString PresetName(int32 Preset);
    TArray<int32> Preset(int32 Index);
    const TCHAR* ClothingColor(int32 Style, int32 Channel);
    void Apply(USkeletalMeshComponent* Skin, const TArray<int32>& Values, int32 ChangedSlot = INDEX_NONE);
}
