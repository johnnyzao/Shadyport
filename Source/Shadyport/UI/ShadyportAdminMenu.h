#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class AActor;
class AShadyportCharacter;
class AShadyportPlayerController;
namespace ShadyportHUDCanvas { struct FClay; }

struct FShadyportAdminMenu
{
    enum ECategory : int32 { Weapons, Utilities, Gear, Vehicles, Objects, CategoryCount };
    enum EKind : uint8
    {
        WeaponDesign,
        CaldeiraUtility,
        TradeItem,
        DrivableCar,
        BuiltInProp,
        AssetMesh
    };

    struct FEntry
    {
        FString Name;
        FString Detail;
        FString AssetPath;
        int32 Category = 0;
        EKind Kind = AssetMesh;
        int32 Index = 0;
    };

    bool bOpen = false;
    int32 Tab = 0;
    int32 Row = 0;
    FString Status;
    TArray<FEntry> Items;
    TArray<int32> Visible;
    TArray<TWeakObjectPtr<AActor>> Spawned;

    void RefreshCatalog();
    void Filter();
    void SetOpen(AShadyportPlayerController& PC, bool bEnable);
    bool Input(AShadyportPlayerController& PC, const FKey& Key);
    void Draw(const ShadyportHUDCanvas::FClay& Board, const AShadyportPlayerController& PC, float Width, float Height) const;
    void ClearSpawned();

private:
    void Execute(AShadyportPlayerController& PC, AShadyportCharacter& Runner, const FEntry& Entry, bool bForceWorldSpawn);
    AActor* SpawnMeshInFront(AShadyportPlayerController& PC, AShadyportCharacter& Runner, const FString& Path, const FString& Label);
};
