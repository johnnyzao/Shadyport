#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class AActor;
class AShadyportCharacter;
class AShadyportPlayerController;
namespace ShadyportStore { struct FPage; }

struct FShadyportAdminMenu
{
    enum ECategory : int32 { Weapons, Utilities, Gear, Vehicles, Objects, Testing, Economy, CategoryCount };
    enum EKind : uint8
    {
        WeaponDesign,
        CaldeiraUtility,
        TradeItem,
        DrivableCar,
        CarOption,
        BuiltInProp,
        AssetMesh,
        CashStack,
        AmmoStack,
        PouchItem,
        TestAction,
        LocalEconomy // Beyond the accepted ServerAdminItem range.
    };

    static FString SquadBot(class AShadyportCharacter& Runner);
    static FString TakeHit(class AShadyportCharacter& Runner);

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
    bool bHeists = false;
    int32 Row = 0;
    FString Status;
    FString Query;
    bool bTyping = false;
    double ConfirmResetUntil = 0;
    TArray<FEntry> Items;
    TArray<int32> Visible;
    TArray<TWeakObjectPtr<AActor>> Spawned;
    // Items a client spawned through the server, as the server reports them.
    int32 RemoteSpawned = 0;

    bool bObjectsReady = false;
    void LoadObjects();
    void RefreshCatalog();
    void Filter();
    void SetOpen(AShadyportPlayerController& PC, bool bEnable);
    bool Input(AShadyportPlayerController& PC, const FKey& Key);
    void Page(ShadyportStore::FPage& Out) const;
    void ClearSpawned(AShadyportPlayerController& PC);
    int32 SpawnedCount() const;
    // Runs on the authority: the listen host directly, a client through ServerAdminItem.
    void Apply(AShadyportPlayerController& PC, AShadyportCharacter& Runner, const FEntry& Entry, bool bForceWorldSpawn);

    // Key of the photograph of an item, for the tests.
    static FString PhotoKey(const FEntry& Entry);

private:
    void SwitchCatalog(const AShadyportPlayerController& PC, bool bEnter);
    bool Type(const AShadyportPlayerController& PC, const FKey& Key);
    void Choose(const AShadyportPlayerController& PC, int32 NextTab);
    void Execute(AShadyportPlayerController& PC, AShadyportCharacter& Runner, const FEntry& Entry, bool bForceWorldSpawn);
    AActor* SpawnMeshInFront(AShadyportPlayerController& PC, AShadyportCharacter& Runner, const FString& Path, const FString& Label);
};
