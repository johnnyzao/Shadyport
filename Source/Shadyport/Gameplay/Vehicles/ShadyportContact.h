#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShadyportContact.generated.h"

namespace ShadyportContact
{
    // Same order as the four existing sounds in the Bay.
    enum ESurface : uint8 { Stone, Metal, Glass, Wood, Count };
    // Keep the four visual finishes stable. Only local impact audio needs finer detail.
    constexpr uint8 Brick=Count+1, Unmapped=Count+2;
    uint8 Surface(const FHitResult& Hit,bool AudioDetail=false);
    void Resolve(UWorld* World,const FVector& Start,const FVector& End,FCollisionQueryParams Params,
                 FHitResult& Hit,uint8& Kind,uint64& Address,bool AudioDetail=false,double SecondsAgo=0.);
    void ShowCar(UWorld* World,const FVector& Point,const FVector& Normal,uint8 Surface,float Strength);
    // A tyre bursts and throws its casing off the rim.
    void BurstTyre(UWorld* World,const FVector& Hub,const FVector& Side,const FVector& Velocity,float Radius);
    // Sparks that a bare rim leaves behind as it rolls.
    void DragTyre(UWorld* World,const FVector& Ground,const FVector& Side,const FVector& Velocity);
    void Prepare(UWorld* World);
    void Clear(UWorld* World);

    // Refine only the cosmetic endpoint of an existing solid hit. No change to game rules.
    void Dress(UWorld* World,FHitResult& Hit,uint8& Kind,bool AudioDetail=false);
    // Chips of a shot. Marks are drawn by ShadyportBulletMarks.
    void Show(UWorld* World,const FVector& Point,const FVector& Normal,uint8 Kind);
    // The four visual finishes only: brick and unknown surfaces look like stone.
    inline uint8 Look(uint8 Kind) { return Kind==Brick || Kind==Unmapped ? uint8(Stone) : Kind; }
    // Scenery that never moves and can keep a mark.
    bool Keeps(const AActor* Actor);
    // Splinters of glass that fly, fall and glint on the ground. Strength 0..1.
    void ShatterGlass(UWorld* World,const FVector& Point,const FVector& Normal,float Strength,const FVector& Carry=FVector::ZeroVector);
}

// One local pool per game world. No debris actors, replicated particles or physics bodies.
UCLASS(Transient,NotPlaceable)
class AShadyportContactFX : public AActor
{
    GENERATED_BODY()
public:
    AShadyportContactFX();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    void ResetPool();
    void PlayContact(FVector Point,FVector Normal,uint8 Kind,bool Fixed,float CarStrength=-1.f);
    void PlayBurst(const FVector& Hub,const FVector& Side,const FVector& Velocity,float Radius);
    void PlayDrag(const FVector& Ground,const FVector& Side,const FVector& Velocity);
    void PlayShatter(const FVector& Point,const FVector& Normal,float Strength,const FVector& Carry=FVector::ZeroVector);
#if !UE_BUILD_SHIPPING
    int32 MarkCount() const;
    int32 ChipCount() const;
    FVector LastPoint=FVector::ZeroVector;
    uint8 LastKind=ShadyportContact::Count;
#endif
private:
    struct FChip
    {
        FVector Origin,Velocity,Size;
        float Age=0,Life=0,Spin=0;
        bool Streak=false;
        float Floor=-UE_BIG_NUMBER;
    };
    struct FMark
    {
        FVector Outer,Inner;
        float Left=0;
    };
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Chips;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Marks;
    // Tyres keep their own pieces, so sparks never steal the chips of an impact.
    UPROPERTY() TArray<TObjectPtr<class UMaterialInterface>> TyrePaint;
    void PrepareTyres();
    // Glass keeps a third pool, so a shattered pane never steals tyre or impact pieces.
    bool PrepareGlass();
    void Fling(int32 Colour,const FChip& Piece);
    class UStaticMeshComponent* MakePiece(class UStaticMesh* Mesh);
    int32 NextTyre=0;
    UPROPERTY() TArray<TObjectPtr<class UMaterialInterface>> Paint;
    TArray<FChip> Flight;
    TArray<FMark> Prints;
    int32 NextChip=0,NextPrint=0;
};
