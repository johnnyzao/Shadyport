#pragma once

#include "CoreMinimal.h"

class USkeletalMeshComponent;
class UCameraComponent;

namespace ShadyportRunnerAppearance
{
    int32 Atelier(UCameraComponent* Camera);
    // Simple first-person arms for a checkout without the street characters, which stay out of Git.
    bool PlainArms(USkeletalMeshComponent& Rig);
    void UpdateOwnerVisibility(USkeletalMeshComponent& Rig);
}
