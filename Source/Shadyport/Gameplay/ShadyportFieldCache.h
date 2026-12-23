#pragma once

#include "CoreMinimal.h"
#include "ShadyportFieldGrid.h"
#include "ShadyportLootReveal.h"
#include "GameFramework/Actor.h"
#include "ShadyportFieldCache.generated.h"

class AShadyportCharacter;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

// One place on a shelf. Id 0 is a place somebody has emptied.
USTRUCT()
struct FShadyportShownItem
{
    GENERATED_BODY()
    UPROPERTY() int32 Id=0;
    UPROPERTY() uint8 Kind=0;
    // Picture of the stack, for cash.
    UPROPERTY() bool bFull=false;
};

UCLASS()
class AShadyportFieldCache : public AActor
{
    GENERATED_BODY()
public:
    enum EKind : uint8 { House, Locker, Crate, Safe, Person };

    AShadyportFieldCache();
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    virtual void BeginPlay() override;
    virtual void Tick(float Delta) override;
    static AShadyportFieldCache* Nearby(const AShadyportCharacter& Runner);
    static AShadyportFieldCache* Create(UWorld& World, EKind Kind, const FVector& Position,
        const FString& Name, TArray<FShadyportFieldItem> Contents, FRotator Rotation=FRotator::ZeroRotator);
    // Point the reach is measured to. Standalone pieces stand on the ground, so theirs is raised to mid height.
    FVector Handle() const;
    // Where an item lies inside its open drawer. False for furniture without drawn drawers. Server only.
    bool LootPoint(FVector& Point,int32 Item) const;
    // Where items leave the piece at this moment: the drawer or door opened last, or the top.
    FVector SpillPoint() const;
    bool CanReach(const AShadyportCharacter& Runner) const;
    static const TCHAR* Label(EKind Kind);

    UPROPERTY(Replicated)
    FString Title;
    UPROPERTY(ReplicatedUsing=OnRep_Furniture)
    int32 FurnitureIndex=INDEX_NONE;
    UPROPERTY(ReplicatedUsing=OnRep_Furniture)
    int32 HeistSite=INDEX_NONE;
    UPROPERTY(ReplicatedUsing=OnRep_Furniture)
    uint8 FurnitureState=0;
    UPROPERTY(ReplicatedUsing=OnRep_Furniture)
    double OpeningUntil=0;
    void SetOpening(double Until);
    // Who is opening a piece that stands on its own. Server only: a building keeps its own list.
    TWeakObjectPtr<AController> OpeningBy;
    // Seconds the use key is held to open this piece. Zero opens with one press.
    double OpenSeconds() const;
    // False for panels and switches.
    bool HoldsLoot() const;
    // Server: moves the reveal on. Called for every player looking inside; it stops when nobody is.
    void Search();
    bool IsHidden(int32 Item) const { return Hidden.Contains(Item); }
    void Reveal(int32 Item) { Hidden.Remove(Item); }
    void RevealAll();
    // Items still to appear. Which ones and how many stays on the server.
    UPROPERTY(Replicated)
    bool bSearching=false;
    UPROPERTY(ReplicatedUsing=OnRep_Furniture)
    bool bAlertLight=false;
    void SetAlertLight(bool Enabled);
    bool bDrilling=false;
    void SetFurnitureState(uint8 State);
    // Left out of the draw on this visit: plain scenery until the next refill.
    UPROPERTY(Replicated)
    bool bBare=false;
    void SetBare(bool Bare);
    UPROPERTY(ReplicatedUsing=OnRep_Kind)
    uint8 Kind=House;
    TArray<FShadyportFieldItem> Stock;

    // Shelves never open: what they hold stands on the boards and one press takes it all, without the window.
    bool IsShelf() const;
    // Server: puts on the boards what the stock holds now. Whatever stays keeps its place.
    void Expose();
    const FShadyportShownItem* FindShown(int32 Item) const;
    // Items still on the boards, board by board.
    TArray<int32> Shown() const;
    // The same items in the order a hand empties the shelf: from the bottom board up, to and fro, ending beside the free arm.
    // A row of decoration is one more object, with a number below zero.
    TArray<int32> Sweep(bool bRightArm) const;
    int32 PlaceOf(int32 Item) const;
    static int32 BoardOf(int32 Row) { return -1-Row; }
    // Places a loot gesture moves on this machine. They follow the boards again when it returns them, or after Seconds.
    void Lend(const TArray<uint8>& Places,double Seconds);
    void Return();
    UStaticMeshComponent* ShownPart(int32 Place) const;
    // Distance from the middle to the left of whoever faces the shelf, and the foot of the place in the world.
    double ShelfSide(int32 Place) const;
    FVector ShelfFoot(int32 Place) const;
    // Server: rows of books or goods on the boards without loot. They are scenery, but they leave with the loot.
    void Dress();
    // Server: the sack has taken the row of this board.
    void Undress(int32 Board);

    // What this machine already knows of the search, for the sound of each stage.
    uint8 StagesOpen() const { return Drawn; }
    uint8 RarityLit() const { return Glow; }

private:
    UPROPERTY(ReplicatedUsing=OnRep_Shown)
    TArray<FShadyportShownItem> OnBoards;
    UFUNCTION()
    void OnRep_Shown();
    UPROPERTY()
    TArray<TObjectPtr<UStaticMeshComponent>> ShownParts;
    TArray<uint8> Lent;
    FTimerHandle LentTimer;
    static constexpr int32 Boards=5;
    // Boards from the floor up, and the place that stands for the row of the first one.
    static constexpr int32 Upwards[Boards]={4,2,1,0,3};
    static constexpr int32 RowPlace=100;
    // One bit for each board that still has its row.
    UPROPERTY(ReplicatedUsing=OnRep_Dressed)
    uint8 Dressed=0;
    UFUNCTION()
    void OnRep_Dressed();
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Rows[Boards];
    FTimerHandle RowTimer;
    // Top of a board, in actor space.
    double BoardTop(int32 Board) const;
    // Foot of a place on the boards, in actor space.
    FVector ShelfPlace(int32 Place) const;
    FVector ShownCentre(int32 Place) const;
    UFUNCTION()
    void OnRep_Furniture();
    // Drawers opened so far, from the bottom up. One for anything else that is open.
    UPROPERTY(ReplicatedUsing=OnRep_Furniture)
    uint8 Drawn=0;
    // Rarity plus one of the item about to leave, from Rare up. Zero is dark.
    UPROPERTY(ReplicatedUsing=OnRep_Furniture)
    uint8 Glow=0;

    // Server side of the search.
    TArray<int32> Hidden;
    TMap<int32,uint8> Shelf;
    ShadyportLootReveal::FClock Clock;
    double SearchedAt=-1;
    bool bSearched=false;
    void BeginSearch();
    void Publish(int32 Opened,uint8 Lit);

    // Each machine draws the travel. Slid goes from 0 to 1 and ends at Goal.
    static constexpr int32 Groups=ShadyportLootReveal::MostStages;
    double Slid[Groups]={}, SlidFrom[Groups]={}, Goal[Groups]={}, PulledAt[Groups]={};
    uint8 Heard=0;
    int32 ModelId() const;
    ShadyportLootReveal::EShape Shape() const;
    // Dial, wheel and bolts of a safe: 0 locked, 1 free. They run while somebody holds the key and spin back if it is let go.
    double Turned=0;
    bool HasLock() const;
    // True while the lock still has something to do.
    bool TendLock(float Delta);
    bool Settled(int32 Group) const { return Slid[Group]==Goal[Group]; }
    void LayOut();
    void SoundDrawer() const;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> FurnitureParts;
    TWeakObjectPtr<UStaticMeshComponent> Trays[Groups];
    // The closed piece is in place, in one mesh, instead of its body.
    bool bWhole=true;

    // Largest moving panel of each group, closed, in actor space.
    struct FFace { FVector Centre=FVector::ZeroVector, Size=FVector::ZeroVector, Slide=FVector::ZeroVector; bool bSwings=false; };
    FFace Faces[Groups];
    int32 FaceNow() const;

    // Two soft planes in the open drawer. No light and no particles.
    TWeakObjectPtr<UStaticMeshComponent> GlowPlanes[2];
    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> GlowPaint;
    float Shine=0;
    void TendGlow(float Delta);
    UPROPERTY()
    TObjectPtr<UStaticMeshComponent> Mesh;
    UFUNCTION()
    void OnRep_Kind();
};
