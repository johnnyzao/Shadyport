#include "ShadyportAdminProp.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

AShadyportAdminProp::AShadyportAdminProp()
{
    bReplicates=true;
    PrimaryActorTick.bCanEverTick=false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Anchor")));
}

AShadyportAdminProp* AShadyportAdminProp::Create(UWorld& World,const FVector& At,const FRotator& Facing,const FString& Path)
{
    FActorSpawnParameters Spawn;
    Spawn.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    Spawn.bDeferConstruction=true;
    auto* Prop=World.SpawnActor<AShadyportAdminProp>(At,Facing,Spawn);
    if (!Prop) return nullptr;
    Prop->Path=Path;
    Prop->FinishSpawning(FTransform(Facing,At));
    return Prop;
}

void AShadyportAdminProp::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(AShadyportAdminProp,Path,COND_InitialOnly);
}

void AShadyportAdminProp::BeginPlay()
{
    Super::BeginPlay();
    Build();
}

void AShadyportAdminProp::OnRep_Look()
{
    Build();
}

void AShadyportAdminProp::Build()
{
    if (bBuilt || Path.IsEmpty()) return;
    bBuilt=true;
    const FVector At=GetActorLocation();
    UObject* Loaded=LoadObject<UObject>(nullptr,*Path);
    UMeshComponent* Mesh=nullptr;
    if (auto* Static=Cast<UStaticMesh>(Loaded))
    {
        auto* Comp=NewObject<UStaticMeshComponent>(this);
        Comp->SetupAttachment(GetRootComponent());
        Comp->SetStaticMesh(Static);
        Comp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        Comp->SetCollisionResponseToAllChannels(ECR_Block);
        Comp->RegisterComponent();
        Mesh=Comp;
    }
    else if (auto* Skel=Cast<USkeletalMesh>(Loaded))
    {
        auto* Comp=NewObject<USkeletalMeshComponent>(this);
        Comp->SetupAttachment(GetRootComponent());
        Comp->SetSkeletalMesh(Skel);
        Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Comp->RegisterComponent();
        Mesh=Comp;
    }
    // Rest the lowest point of the mesh on the ground under the anchor.
    if (Mesh)
    {
        const FBox Box=Mesh->Bounds.GetBox();
        if (Box.IsValid) Mesh->AddWorldOffset(FVector(0.f,0.f,At.Z-Box.Min.Z));
    }
}
