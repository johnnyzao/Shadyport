#pragma once

#include "CoreMinimal.h"
#include "FugaFieldGrid.generated.h"

USTRUCT()
struct FFugaFieldItem
{
    GENERATED_BODY()

    UPROPERTY() int32 Id=0;
    UPROPERTY() uint8 Kind=0;
    UPROPERTY() uint8 Cell=0;
    UPROPERTY() bool bPersonal=false;
    // While equipped, the character owns the current protection.
    UPROPERTY() int32 StoredArmor=0;

    bool operator==(const FFugaFieldItem& Other) const
    {
        return Id==Other.Id && Kind==Other.Kind && Cell==Other.Cell && bPersonal==Other.bPersonal &&
            StoredArmor==Other.StoredArmor;
    }
};

namespace FugaFieldGrid
{
    inline constexpr uint8 WeaponBase=32, Silk=64, Watch=65, Case=66;
    inline constexpr int32 Columns=6, Rows=4, Capacity=Columns*Rows;

    struct FDefinition
    {
        FString Name;
        FString Detail;
        int32 Value=0;
        uint8 Rarity=0;
        uint8 Width=1;
        uint8 Height=1;
    };

    FDefinition Describe(uint8 Kind);
    bool Valid(uint8 Kind);
    bool IsWeapon(uint8 Kind);
    bool IsVest(uint8 Kind);
    // The item keeps its footprint. Internal moves can ignore only the departing item.
    bool CanPlace(const TArray<FFugaFieldItem>& Items,const FFugaFieldItem& Item,int32 Cell,int32 IgnoreId=0);
    int32 FirstFit(const TArray<FFugaFieldItem>& Items,const FFugaFieldItem& Item,int32 IgnoreId=0);
    bool Insert(TArray<FFugaFieldItem>& Items,FFugaFieldItem Item,int32 Cell=INDEX_NONE);
    int32 Used(const TArray<FFugaFieldItem>& Items);
}
