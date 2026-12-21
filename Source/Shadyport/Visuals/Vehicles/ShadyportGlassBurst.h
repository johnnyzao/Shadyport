#pragma once
#include "CoreMinimal.h"
#include "Components/DynamicMeshComponent.h"
#include "ShadyportGlassBurst.generated.h"

UCLASS(Transient)
class UShadyportGlassBurst final : public UDynamicMeshComponent
{
    GENERATED_BODY()
public:
    UShadyportGlassBurst();
    void Start(USceneComponent& Parent,const TArray<uint8>& Bits,const TArray<FIntVector>& Faces,
               const TArray<FVector3f>& Points,uint8 Bit,FVector Origin);
    virtual void TickComponent(float Dt,ELevelTick TickType,FActorComponentTickFunction* TickFunction) override;
private:
    struct FChip
    {
        FVector A,B,C,Velocity,Axis;
        double Delay,Life,Spin;
    };
    TArray<FChip> Chips;
    double Age=0;
};
