#pragma once

#include "CoreMinimal.h"
#include "Containers/ArrayView.h"

class USkeletalMeshComponent;
class UCameraComponent;

namespace ShadyportRunnerAppearance
{
    int32 Atelier(UCameraComponent* Camera);
    bool Apply(USkeletalMeshComponent& Rig, bool bEast, bool bView, bool bPonytail, int32 Variant,
        TConstArrayView<int32> Outfit = {}, TConstArrayView<int32> Face = {});
    void UpdateOwnerVisibility(USkeletalMeshComponent& Rig);
}
