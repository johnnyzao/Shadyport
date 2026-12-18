#include "ShadyportFieldCache.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"

AShadyportFieldCache::AShadyportFieldCache()
{
    bReplicates=true;
    SetNetCullDistanceSquared(FMath::Square(6000.f));
    Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Recipiente"));
    SetRootComponent(Mesh);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube")));
    Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_timber.M_timber")));
}

void AShadyportFieldCache::BeginPlay()
{
    Super::BeginPlay();
    OnRep_Kind();
}

void AShadyportFieldCache::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AShadyportFieldCache,Kind);
    DOREPLIFETIME(AShadyportFieldCache,Title);
}

void AShadyportFieldCache::OnRep_Kind()
{
    Mesh->SetWorldScale3D(Kind==Locker ? FVector(.40,.58,1.08) :
        Kind==Person ? FVector(.41,.34,.26) : FVector(.59,.51,.43));
    Mesh->SetVisibility(Kind!=Safe);
}

const TCHAR* AShadyportFieldCache::Label(EKind Type)
{
    switch (Type)
    {
    case House: return TEXT("House");
    case Locker: return TEXT("Locker");
    case Crate: return TEXT("Crate");
    case Safe: return TEXT("Safe");
    case Person: return TEXT("Personal loot");
    }
    return TEXT("Loot");
}

bool AShadyportFieldCache::CanReach(const AShadyportCharacter& Runner) const
{
    if (!Runner.OnFootNow() ||
        FVector::DistSquared(Runner.GetActorLocation(),GetActorLocation())>FMath::Square(252.)) return false;
    if (Kind==Safe)
    {
        const auto* State=GetWorld()->GetGameState<AShadyportGameState>();
        if (!State || State->bLocked) return false;
    }
    FCollisionQueryParams Trace(SCENE_QUERY_STAT(FieldCacheUse),false,&Runner);
    return !GetWorld()->LineTraceTestByChannel(Runner.GetPawnViewLocation(),GetActorLocation(),ECC_Visibility,Trace);
}

AShadyportFieldCache* AShadyportFieldCache::Nearby(const AShadyportCharacter& Runner)
{
    AShadyportFieldCache* Result=nullptr;
    double Best=FMath::Square(252.);
    for (TActorIterator<AShadyportFieldCache> It(Runner.GetWorld());It;++It)
    {
        const double Distance=FVector::DistSquared(Runner.GetActorLocation(),It->GetActorLocation());
        if (Distance>=Best || !It->CanReach(Runner)) continue;
        Result=*It;
        Best=Distance;
    }
    return Result;
}

AShadyportFieldCache* AShadyportFieldCache::Create(UWorld& World,EKind Type,const FVector& Position,
    const FString& Name,TArray<FShadyportFieldItem> Contents)
{
    const FTransform Transform(FRotator::ZeroRotator,Position);
    auto* Box=World.SpawnActorDeferred<AShadyportFieldCache>(StaticClass(),Transform,nullptr,nullptr,
        ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Box) return nullptr;
    Box->Kind=Type;
    Box->Title=Name;
    Box->Stock=MoveTemp(Contents);
    Box->FinishSpawning(Transform);
    if (Type==Person) Box->SetLifeSpan(120.f);
    return Box;
}
