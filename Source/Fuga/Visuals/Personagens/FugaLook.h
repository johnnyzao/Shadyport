#pragma once
#include "CoreMinimal.h"

class USkeletalMeshComponent;
namespace FugaLook
{
    inline constexpr int32 FaceSlotCount = 6;
    inline constexpr int32 FaceChoiceCount = 6;

    bool Supports(const FString& Name);
    FString Active();
    TArray<int32> Read(const FString& Name);
    bool Save(const FString& Name, const TArray<int32>& Values);
    TArray<int32> ReadFace(const FString& Name);
    bool SaveFace(const FString& Name, const TArray<int32>& Face);
    bool SaveProfile(const FString& Name, const TArray<int32>& Values, const TArray<int32>& Face);
    FString FaceChoice(int32 Slot, int32 Choice);
    FLinearColor FaceColor(int32 Slot, int32 Choice);
    void PreviewFace(USkeletalMeshComponent* Skin, const FString& Name, const TArray<int32>& Values,
        const TArray<int32>& Face);
    void Apply(USkeletalMeshComponent* Skin, const FString& Name, const TArray<int32>& Values,
        int32 ChangedSlot = INDEX_NONE);
    void Restore(USkeletalMeshComponent* Skin,const FString& Name);
    TArray<int32> EquipSolo(USkeletalMeshComponent* Skin, USkeletalMeshComponent* Arms, TArray<int32>& Face);
}
