#pragma once
#include "CoreMinimal.h"

class UStaticMeshComponent;

// Cosmetic layers. The authoritative timers never wait for the presentation.
struct FFugaReloadView
{
    static FVector Anchor(const UStaticMeshComponent& Model,int32 Design);
    void Update(UStaticMeshComponent& Model,int32 Design,float Phase,bool FirstPerson,bool Reduced);
    FVector SupportOffset(const FVector& Palm,int32 Design) const;
    bool Showing() const { return LastPhase>=0; }
private:
    TWeakObjectPtr<UStaticMeshComponent> Fixed,Piece,Loose,Insert,Style;
    FTransform StyleBind=FTransform::Identity;
    FTransform DropStart=FTransform::Identity;
    int32 Current=INDEX_NONE;
    float LastPhase=-1;
};
