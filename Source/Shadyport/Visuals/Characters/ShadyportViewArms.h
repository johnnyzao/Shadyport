#pragma once

#include "Components/SkeletalMeshComponent.h"
#include "ShadyportViewArms.generated.h"

class UStaticMeshComponent;

// The camera arms. After the clip, the support hand closes round the weapon it sees: the palm under the
// handguard, the fingers round its far side and the thumb along the near side.
UCLASS()
class UShadyportViewArms final : public USkeletalMeshComponent
{
    GENERATED_BODY()

public:
    // The model in the right hand, its design and how much of the support grip to apply (0..1).
    TWeakObjectPtr<UStaticMeshComponent> Held;
    int32 Design=INDEX_NONE;
    float Support=0.f;

protected:
    virtual void FinalizeBoneTransform() override;
};
