#include "ShadyportWearPack.h"
#include "AnimationRuntime.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "ShadyportCashCadence.h"
#include "ShadyportCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ShadyportCar.h"
#include "ShadyportStreet.h"
#include "ShadyportTradeRules.h"
#include "Animation/MorphTarget.h"

void ShadyportWearPack::Apply(AShadyportCharacter* Runner,uint8 Id)
{
    if (!IsValid(Runner) || Runner->GetNetMode()==NM_DedicatedServer) return;
    auto* Body=Runner->GetMesh();
    const auto Children=Body->GetAttachChildren();
    for (USceneComponent* Child : Children)
        if (IsValid(Child) && Child->ComponentHasTag(TEXT("ShadyportWearPack"))) Child->DestroyComponent();
    // The five levels share the bag. Only the rarity of their card changes.
    if (!Id || Id>ShadyportTrade::Calafate || !Body->GetSkeletalMeshAsset()) return;
    auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipamento/Saco/SM_Duffel"));
    const FName Bone(UShadyportDuffelPart::Mount);
    if (!Mesh || Body->GetBoneIndex(Bone)==INDEX_NONE) return;
    auto* Part=NewObject<UShadyportDuffelPart>(Runner);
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
    Part->RegisterComponent();
    Part->Dress(*Body);
}

UShadyportDuffelPart::UShadyportDuffelPart()
{
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bStartWithTickEnabled=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

namespace
{
    // Duffel.json, written by Tools/Atelier/Duffel.py: distance to the back of each street body (cm).
    struct FDuffelBody { const TCHAR* Shape; float Back; };
    constexpr FDuffelBody Men[]={{TEXT("athletic"),19.858f},{TEXT("slim"),16.660f},{TEXT("lean"),18.514f},{TEXT("bulky"),21.668f},{TEXT("heavy"),22.545f}};
    constexpr FDuffelBody Women[]={{TEXT("athletic"),15.517f},{TEXT("slim"),13.533f},{TEXT("lean"),14.584f},{TEXT("strong"),16.867f},{TEXT("curvy"),16.155f}};
    constexpr float ManHeight=95.125f, WomanHeight=91.033f;
    // At full size the arms go through the corners while running and reloading.
    constexpr float ManSize=0.9f, WomanSize=0.795f;
}

void UShadyportDuffelPart::Dress(USkeletalMeshComponent& InBody)
{
    Body=&InBody;
    AddTickPrerequisiteComponent(&InBody);
    auto* Part=NewObject<USkeletalMeshComponent>(GetOwner());
    Part->ComponentTags.Add(TEXT("ShadyportWearPack"));
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetGenerateOverlapEvents(false);
    Part->SetCanEverAffectNavigation(false);
    Part->SetOwnerNoSee(InBody.bOwnerNoSee);
    Part->SetOnlyOwnerSee(InBody.bOnlyOwnerSee);
    Part->SetVisibility(InBody.IsVisible());
    Part->SetupAttachment(&InBody);
    Part->bUseBoundsFromLeaderPoseComponent=true;
    Part->RegisterComponent();
    Strap=Part;
    // The bag rides on its bone. The tick only looks for a change of body.
    SetComponentTickInterval(.5f);
    Fit(InBody);
}

void UShadyportDuffelPart::Fit(USkeletalMeshComponent& Driver)
{
    USkeletalMeshComponent* Street=nullptr;
    for (USceneComponent* Child : Driver.GetAttachChildren())
        if (IsValid(Child) && Child->ComponentHasTag(TEXT("ShadyportStreet"))) Street=Cast<USkeletalMeshComponent>(Child);
    const USkeletalMesh* Shown=Street ? Street->GetSkeletalMeshAsset() : nullptr;
    const bool bWoman=Shown && Shown->GetName().EndsWith(TEXT("_F"));
    // The active body shape. The base mesh, with every shape at zero, is the athletic one.
    const TArrayView<const FDuffelBody> Bodies=bWoman ? MakeArrayView(Women) : MakeArrayView(Men);
    const FDuffelBody* Shape=&Bodies[0];
    if (Shown)
        for (const UMorphTarget* Morph : Shown->GetMorphTargets())
        {
            const FString Name=Morph ? Morph->GetName() : FString();
            const int32 At=Name.Find(TEXT("Corpo_"));
            if (At==INDEX_NONE || Street->GetMorphTarget(Morph->GetFName())<.5f) continue;
            for (const FDuffelBody& Candidate : Bodies) if (Name.Mid(At+6)==Candidate.Shape) Shape=&Candidate;
        }
    // The body moves from its own joints with the driver's rest rotation (ShadyportStreet::Align). So does the bag.
    const auto& Lead=Driver.GetSkeletalMeshAsset()->GetRefSkeleton();
    const int32 LeadBone=Lead.FindBoneIndex(Mount);
    if (LeadBone==INDEX_NONE) return;
    FTransform Rest=FAnimationRuntime::GetComponentSpaceTransformRefPose(Lead,LeadBone);
    if (Shown)
    {
        const auto& Own=Shown->GetRefSkeleton();
        const int32 OwnBone=Own.FindRawBoneIndex(Mount);
        if (OwnBone!=INDEX_NONE) Rest.SetLocation(FAnimationRuntime::GetComponentSpaceTransformRefPose(Own,OwnBone).GetLocation());
    }
    const FTransform Worn(FQuat::Identity,FVector(0.,-Shape->Back,bWoman ? WomanHeight : ManHeight),FVector(bWoman ? WomanSize : ManSize));
    SetRelativeTransform(Worn*Rest.Inverse());

    auto* Band=Strap.Get();
    if (!Band) return;
    auto* Mesh=LoadObject<USkeletalMesh>(nullptr,bWoman ? TEXT("/Game/Shadyport/Equipamento/Saco/SK_Duffel_Strap_F") :
        TEXT("/Game/Shadyport/Equipamento/Saco/SK_Duffel_Strap_M"));
    if (!Mesh) return;
    if (Band->GetSkeletalMeshAsset()!=Mesh) Band->SetSkeletalMesh(Mesh);
    ShadyportStreet::Follow(*Band,Driver);
    for (const UMorphTarget* Morph : Mesh->GetMorphTargets())
        if (Morph) Band->SetMorphTarget(Morph->GetFName(),Morph->GetName().EndsWith(FString(TEXT("Corpo_"))+Shape->Shape) ? 1.f : 0.f);
}

void UShadyportDuffelPart::TickComponent(float DeltaTime,ELevelTick TickType,FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime,TickType,ThisTickFunction);
    auto* Driver=Body.Get();
    if (!Driver || !Driver->GetSkeletalMeshAsset()) return;
    // Stow the bag while seated so it cannot protrude through the seat or cab.
    const auto* Runner=Cast<AShadyportCharacter>(GetOwner());
    const bool bStowed=Runner && Runner->Ride;
    if (bHiddenInGame!=bStowed)
    {
        SetHiddenInGame(bStowed);
        if (auto* Band=Strap.Get()) Band->SetHiddenInGame(bStowed);
    }
    if (bStowed) return;
    const double T=Runner ? ShadyportCashCadence::Phase(*Runner) : -1.;
    if (T>=0.)
    {
        const double Weight=ShadyportCashCadence::Blend(T);
        FTransform Bag=ShadyportCashCadence::Duffel(T);
        Bag.AddToTranslation(FVector(0,0,-FMath::Clamp(double(Runner->GetCharacterMovement()->CurrentFloor.GetDistanceToFloor()),0.,4.)));
        const FTransform MountSpace=Driver->GetSocketTransform(Mount,RTS_Component);
        // Blend from the actual fitted body on entry and restore it on exit.
        if (Weight<1.) Fit(*Driver);
        FTransform Local=GetRelativeTransform();
        Local.BlendWith(Bag.GetRelativeTransform(MountSpace),Weight);
        SetRelativeTransform(Local);
        // The worn strap is skinned to the back. Do not leave it floating there.
        if (auto* Band=Strap.Get()) Band->SetHiddenInGame(Weight>.5);
        return;
    }
    if (GetComponentTickInterval()==0.f)
    {
        SetComponentTickInterval(.5f);
        if (auto* Band=Strap.Get()) Band->SetHiddenInGame(false);
    }
    Fit(*Driver);
}
