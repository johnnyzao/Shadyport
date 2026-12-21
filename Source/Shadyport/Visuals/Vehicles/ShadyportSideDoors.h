#pragma once

#include "CoreMinimal.h"

class UStaticMeshComponent;
class UDynamicMeshComponent;
class UStaticMesh;

// The contact model remains on the original components. Only their render
// proxies are replaced during travel, including simultaneous entry and exit.
struct FShadyportSideDoors
{
    void Update(int32 Variant,const float* Degrees,UStaticMeshComponent* Body,UStaticMeshComponent* Lenses,
                const TArray<TObjectPtr<UStaticMeshComponent>>& FleetParts);
    void Reset();
    int32 VisibleMask() const { return Mask; }
    bool Build(int32 Variant,UStaticMeshComponent& Body,const TArray<TObjectPtr<UStaticMeshComponent>>& FleetParts);

private:
    struct FSource
    {
        TWeakObjectPtr<UStaticMeshComponent> Component;
        TWeakObjectPtr<UStaticMesh> Mesh;
        int32 MaterialBase=0;
        bool WasVisible=false;
    };
    TArray<FSource> Originals;
    TWeakObjectPtr<UDynamicMeshComponent> Shell;
    TWeakObjectPtr<UDynamicMeshComponent> Leaves[4];
    int32 Mask=0;
    int32 Model=INDEX_NONE;
};
