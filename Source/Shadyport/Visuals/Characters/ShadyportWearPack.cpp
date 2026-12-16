#include "ShadyportWearPack.h"
#include "ShadyportWardrobe.h"
#include "Components/SkeletalMeshComponent.h"
#include "ShadyportGame.h"

void ShadyportWearPack::Apply(AShadyportCharacter* Runner,uint8 Id)
{
    if (!IsValid(Runner) || Runner->GetNetMode()==NM_DedicatedServer) return;
    auto* Body=Runner->GetMesh();
    const auto Children=Body->GetAttachChildren();
    for (USceneComponent* Child : Children)
        if (IsValid(Child) && Child->ComponentHasTag(TEXT("ShadyportWearPack"))) Child->DestroyComponent();
    if (Id) ShadyportWardrobe::Attach(*Body,3,Id,true);
}
