#include "FugaScenery.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"

AFugaScenery::AFugaScenery()
{
    Pieces=CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("Pieces"));
    SetRootComponent(Pieces);
    Pieces->SetMobility(EComponentMobility::Static);
    Pieces->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Pieces->SetGenerateOverlapEvents(false);
    Pieces->SetCanEverAffectNavigation(false);
    SetActorEnableCollision(false);
}
