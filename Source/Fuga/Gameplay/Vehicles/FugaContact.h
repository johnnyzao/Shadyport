#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FugaContact.generated.h"

namespace FugaContact
{
    // Same order as the four existing sounds in the Baía.
    enum ESurface : uint8 { Stone, Metal, Glass, Wood, Count };
    uint8 Surface(const FHitResult& Hit);
    void Resolve(UWorld* World,const FVector& Start,const FVector& End,FCollisionQueryParams Params,
                 FHitResult& Hit,uint8& Kind,uint64& Address);
    void ShowCar(UWorld* World,const FVector& Point,const FVector& Normal,uint8 Surface,float Strength,bool Reduced);
    void Prepare(UWorld* World);
    void Clear(UWorld* World);

    // Refine only the cosmetic endpoint of an existing solid hit. No change to game rules.
    void Dress(UWorld* World,FHitResult& Hit,uint8& Kind);
    void Show(UWorld* World,const FVector& Point,const FVector& Normal,uint8 Kind,bool Reduced,bool Fixed);
}

// One local pool per game world. No debris actors, replicated particles or physics bodies.
UCLASS(Transient,NotPlaceable)
class AFugaContactFX : public AActor
{
    GENERATED_BODY()
public:
    AFugaContactFX();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    void ResetPool();
    void PlayContact(FVector Point,FVector Normal,uint8 Kind,bool Reduced,bool Fixed,float CarStrength=-1.f);
#if !UE_BUILD_SHIPPING
    int32 MarkCount() const;
    int32 ChipCount() const;
    FVector LastPoint=FVector::ZeroVector;
    uint8 LastKind=FugaContact::Count;
#endif
private:
    struct FChip
    {
        FVector Origin,Velocity,Size;
        float Age=0,Life=0,Spin=0;
        bool Streak=false;
    };
    struct FMark
    {
        FVector Outer,Inner;
        float Left=0;
    };
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Chips;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Marks;
    UPROPERTY() TArray<TObjectPtr<class UMaterialInterface>> Paint;
    TArray<FChip> Flight;
    TArray<FMark> Prints;
    int32 NextChip=0,NextPrint=0;
};
