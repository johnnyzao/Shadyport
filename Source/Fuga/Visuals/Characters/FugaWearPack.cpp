#include "FugaWearPack.h"
#include "FugaWardrobe.h"
#include "Components/SkeletalMeshComponent.h"
#include "FugaGame.h"

void FugaWearPack::Apply(AFugaCharacter* Runner,uint8 Id)
{
    if (!IsValid(Runner) || Runner->GetNetMode()==NM_DedicatedServer) return;
    auto* Body=Runner->GetMesh();
    const auto Children=Body->GetAttachChildren();
    for (USceneComponent* Child : Children)
        if (IsValid(Child) && Child->ComponentHasTag(TEXT("FugaWearPack"))) Child->DestroyComponent();
    if (Id) FugaWardrobe::Attach(*Body,3,Id,true);
}
