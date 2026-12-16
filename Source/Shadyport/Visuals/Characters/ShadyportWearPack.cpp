#include "ShadyportWearPack.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "ShadyportGame.h"

void ShadyportWearPack::Apply(AShadyportCharacter* Runner,uint8 Id)
{
    if (!IsValid(Runner) || Runner->GetNetMode()==NM_DedicatedServer) return;
    auto* Body=Runner->GetMesh();
    const auto Children=Body->GetAttachChildren();
    for (USceneComponent* Child : Children)
        if (IsValid(Child) && Child->ComponentHasTag(TEXT("ShadyportWearPack"))) Child->DestroyComponent();
    constexpr uint8 Packs=5;
    if (!Id || Id>Packs || !Body->GetSkeletalMeshAsset()) return;
    const FName Bone(TEXT("spine_05"));
    const auto& Skeleton=Body->GetSkeletalMeshAsset()->GetRefSkeleton();
    const int32 Index=Skeleton.FindBoneIndex(Bone);
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Pessoas/Ladrao1024/Cais/SM_Mochila%02d"),Id));
    if (!Mesh || Index==INDEX_NONE) return;
    auto* Part=NewObject<UStaticMeshComponent>(Runner);
    Part->ComponentTags.Add(TEXT("ShadyportWearPack"));
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    Part->SetOwnerNoSee(Body->bOwnerNoSee);
    Part->SetOnlyOwnerSee(Body->bOnlyOwnerSee);
    Part->SetVisibility(Body->IsVisible());
    Part->SetStaticMesh(Mesh);
    Part->SetupAttachment(Body,Bone);
    // Every pack shares the bind-space origin of the character.
    Part->SetRelativeTransform(FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton,Index).Inverse());
    Part->RegisterComponent();
}
