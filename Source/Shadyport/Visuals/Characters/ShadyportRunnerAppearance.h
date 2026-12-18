#pragma once

#include "CoreMinimal.h"

class USkeletalMeshComponent;
class UCameraComponent;

namespace ShadyportRunnerAppearance
{
    int32 Atelier(UCameraComponent* Camera);
    void UpdateOwnerVisibility(USkeletalMeshComponent& Rig);
}
