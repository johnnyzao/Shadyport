#include "FugaWearPack.h"

#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "FugaGame.h"

namespace
{
    const FName PackTag(TEXT("FugaWearPack"));
    const FName BodyAppearanceTag(TEXT("FugaRunnerAppearance"));
    const FName PackSpine(TEXT("spine_05"));

    struct FPackFit
    {
        const TCHAR* Asset;
        double Back;
        double Height;
    };

    const FPackFit Packs[] =
    {
        {TEXT("SM_Bica"), 17.0, -6.0},
        {TEXT("SM_Vazante"), 20.0, -2.0},
        {TEXT("SM_Giro"), 21.0, -3.0},
        {TEXT("SM_Mareta"), 21.0, 0.0},
        {TEXT("SM_Calafate"), 20.0, -1.0},
    };
}

void FugaWearPack::Apply(AFugaCharacter* Runner, uint8 Id)
{
    if (!IsValid(Runner) || Runner->GetNetMode() == NM_DedicatedServer) return;

    USkeletalMeshComponent* Body = Runner->GetMesh();
    const USkeletalMesh* Skeleton = Body->GetSkeletalMeshAsset();
    UStaticMeshComponent* Component = nullptr;
    for (USceneComponent* Child : Body->GetAttachChildren())
    {
        if (Child->ComponentHasTag(PackTag))
        {
            Component = Cast<UStaticMeshComponent>(Child);
            break;
        }
    }

    if (Id == 0 || Id > UE_ARRAY_COUNT(Packs))
    {
        if (Component) Component->DestroyComponent();
        return;
    }
    if (!Skeleton) return;

    const FReferenceSkeleton& Ref = Skeleton->GetRefSkeleton();
    const int32 SpineIndex = Ref.FindBoneIndex(PackSpine);
    if (SpineIndex == INDEX_NONE) return;
    const FPackFit& Fit = Packs[Id - 1];
    const FString Path = FString::Printf(TEXT("/Game/Fuga/Equipamento/%s.%s"), Fit.Asset, Fit.Asset);
    UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, *Path);
    if (!Mesh) return;

    const FTransform Bind = FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref, SpineIndex);
    const double Scale = FMath::Clamp(Skeleton->GetImportedBounds().BoxExtent.Z / 91., .86, 1.15);
    const bool Sculpted = Skeleton->GetFName() == TEXT("SK_Duarte") || Skeleton->GetFName() == TEXT("SK_Leonor");
    const double Depth = Fit.Back + (Sculpted ? 2.0 : 0.0);
    const FVector Origin = Bind.GetLocation() + FVector(0, -Depth, Fit.Height) * Scale;
    // The Blender FBX shows its outer face toward positive Y after UE import.
    // The mannequin's back is negative Y in skeletal mesh space.
    const FQuat Orientation = FRotator(0, 180, 0).Quaternion();

    if (!Component)
    {
        Component = NewObject<UStaticMeshComponent>(Runner);
        Component->ComponentTags.Add(PackTag);
        Component->ComponentTags.Add(BodyAppearanceTag);
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetGenerateOverlapEvents(false);
        Component->SetCanEverAffectNavigation(false);
        Component->SetupAttachment(Body, PackSpine);
    }
    Component->SetStaticMesh(Mesh);
    Component->SetOwnerNoSee(Body->bOwnerNoSee);
    Component->SetOnlyOwnerSee(Body->bOnlyOwnerSee);
    Component->SetVisibility(Body->IsVisible());
    Component->SetRelativeTransform(FTransform(
        Bind.GetRotation().Inverse() * Orientation, Bind.InverseTransformPosition(Origin),
        FVector(Scale) / Bind.GetScale3D()));
    if (!Component->IsRegistered()) Component->RegisterComponent();
}
