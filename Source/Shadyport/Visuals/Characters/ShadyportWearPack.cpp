#include "ShadyportWearPack.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "ShadyportCharacter.h"
#include "ShadyportCar.h"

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
    auto* Part=NewObject<UShadyportWearPackPart>(Runner);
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
    Part->Bind(Body);
    Part->RegisterComponent();
}

UShadyportWearPackPart::UShadyportWearPackPart()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

void UShadyportWearPackPart::Bind(USkeletalMeshComponent* InBody)
{
    Body=InBody;
    const auto& Skeleton=InBody->GetSkeletalMeshAsset()->GetRefSkeleton();
    Chest=Skeleton.FindBoneIndex(TEXT("spine_05"));
    Pelvis=Skeleton.FindBoneIndex(TEXT("pelvis"));
    if (Chest!=INDEX_NONE) ChestRef=FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton,Chest);
    if (Pelvis!=INDEX_NONE) PelvisRef=FAnimationRuntime::GetComponentSpaceTransformRefPose(Skeleton,Pelvis).GetLocation();
    AddTickPrerequisiteComponent(InBody);
}

float UShadyportWearPackPart::SwingFor(float PelvisBack)
{
    // Measured on every street body with the skin checker: about 3 deg standing, 8 deg aiming,
    // 22 deg in the crouch walk, where the hips sit 15 cm further back under the chest.
    const float Degrees=PelvisBack>3.f ? 1.6f*(9.5f-PelvisBack) : 10.4f+.9f*(3.f-PelvisBack);
    return FMath::Clamp(Degrees,0.f,30.f);
}

void UShadyportWearPackPart::TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime,TickType,ThisTickFunction);
    const USkeletalMeshComponent* Mesh=Body.Get();
    if (!Mesh || Chest==INDEX_NONE || Pelvis==INDEX_NONE) return;
    // Stow the pack while driving so it cannot protrude through the seat or cab.
    const auto* Runner=Cast<AShadyportCharacter>(GetOwner());
    const bool bStowed=Runner && Runner->Ride && Runner->RideSeat==0;
    if (bHiddenInGame!=bStowed) SetHiddenInGame(bStowed);
    if (bStowed) return;
    const TArray<FTransform>& Pose=Mesh->GetComponentSpaceTransforms();
    if (!Pose.IsValidIndex(Chest) || !Pose.IsValidIndex(Pelvis)) return;
    // Where the pelvis sits now in the chest's bind frame (+Y is the front of the body).
    const FTransform ChestSkin=ChestRef.Inverse()*Pose[Chest];
    const float PelvisBack=float((ChestSkin.InverseTransformPosition(Pose[Pelvis].GetLocation())-PelvisRef).Y);
    // Hinge across the top of the straps, plus 2 cm of clearance off the back.
    const FVector Pivot(0.,0.,140.), Clear(0.,2.,0.);
    const FQuat Swing(FVector::XAxisVector,-FMath::DegreesToRadians(SwingFor(PelvisBack)));
    const FTransform Hinge(Swing,Pivot-Swing.RotateVector(Pivot+Clear));
    SetRelativeTransform(Hinge*ChestRef.Inverse());
}
