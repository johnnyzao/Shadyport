#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "ShadyportWearPack.generated.h"

class AShadyportCharacter;

namespace ShadyportWearPack
{
    void Apply(AShadyportCharacter* Runner, uint8 Id);
    // Point just inside the open bag, in world space. False without a worn bag.
    bool Mouth(const AShadyportCharacter& Runner, FVector& Point);
}

// The duffel bag: worn across the body, with its strap over the left shoulder and under the right arm.
// The bag is fixed to one bone, like the ends of the strap, so the clips never leave it.
// The strap is a skinned part with one shape per street body. Assets/Equipamento/Mochilas/Duffel.
UCLASS()
class UShadyportDuffelPart : public UStaticMeshComponent
{
    GENERATED_BODY()
public:
    static constexpr const TCHAR* Mount=TEXT("spine_04");
    UShadyportDuffelPart();
    void Dress(USkeletalMeshComponent& InBody);
    FVector Mouth() const;
    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
    void Fit(USkeletalMeshComponent& Driver);
    // Swaps in the bag with a separate lid while it is open. Closed, both look the same.
    void Unzip(USkeletalMeshComponent& Driver, float DeltaTime, bool bWanted);

    TWeakObjectPtr<USkeletalMeshComponent> Body;
    TWeakObjectPtr<USkeletalMeshComponent> Strap;
    TWeakObjectPtr<UStaticMeshComponent> Lid;
    float Open=0.f;
};
