#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace ShadyportShapes
{
    UStaticMeshComponent* BagModel(AActor* Owner,FVector Position);
    UStaticMeshComponent* SafeModel(AActor* Owner,FVector Position);

    inline UStaticMeshComponent* Detail(UStaticMeshComponent* Parent, FVector Offset, FVector Size,
        const TCHAR* Color, bool bFirstPerson = false)
    {
        UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(Parent->GetOwner());
        Mesh->SetupAttachment(Parent);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetCastShadow(false);
        Mesh->SetOnlyOwnerSee(bFirstPerson);
        Mesh->SetStaticMesh(Parent->GetStaticMesh());
        Mesh->SetRelativeLocation(Offset / Parent->GetComponentScale());
        Mesh->SetRelativeScale3D(Size / 100.0 / Parent->GetComponentScale());
        const FString Path = FString::Printf(TEXT("/Game/Shadyport/Art/Palette/M_%s.M_%s"),Color,Color);
        Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,*Path));
        Mesh->RegisterComponent();
        return Mesh;
    }
}
