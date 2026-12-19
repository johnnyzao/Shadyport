#include "ShadyportFieldCache.h"
#include "ShadyportGameState.h"
#include "ShadyportCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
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
    if (Kind==Person)
    {
        if (UStaticMesh* DropMesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipamento/Saco/SM_Duffel_Drop.SM_Duffel_Drop")))
        {
            Mesh->EmptyOverrideMaterials();
            Mesh->SetStaticMesh(DropMesh);
            Mesh->SetWorldScale3D(FVector(1.f));
            // BeginPlay and RepNotify can both run on the receiving client.
            if (GetNetMode()!=NM_DedicatedServer && !FindComponentByClass<UInstancedStaticMeshComponent>())
            {
                if (auto* Stack=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipamento/Dinheiro/SM_CashStack.SM_CashStack")))
                {
                    auto* Notes=NewObject<UInstancedStaticMeshComponent>(this);
                    Notes->SetupAttachment(Mesh);
                    Notes->SetStaticMesh(Stack);
                    Notes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Notes->SetCanEverAffectNavigation(false);
                    // Same arrangement as Duffel/Drop/drop.py, in cm with Blender Y reflected.
                    for (int32 Layer=0; Layer<4; ++Layer)
                        for (double X : {-6.5,6.5})
                            for (double Y : {-3.03,3.03})
                                Notes->AddInstance(FTransform(FRotator::ZeroRotator,FVector(X,Y,13.2+1.8*Layer),FVector(.86,.86,1)));
                    Notes->AddInstance(FTransform(FRotator(0,-12,0),FVector(-8.1,-.2,20.4)));
                    Notes->AddInstance(FTransform(FRotator(0,8,0),FVector(8.1,.7,20.4)));
                    Notes->RegisterComponent();
                }
            }
        }
        else
            Mesh->SetWorldScale3D(FVector(.41,.34,.26));
    }
    else
        Mesh->SetWorldScale3D(Kind==Locker ? FVector(.40,.58,1.08) : FVector(.59,.51,.43));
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
    const FVector Target=Kind==Person ? Mesh->Bounds.Origin : GetActorLocation();
    return !GetWorld()->LineTraceTestByChannel(Runner.GetPawnViewLocation(),Target,ECC_Visibility,Trace);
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
    const FString& Name,TArray<FShadyportFieldItem> Contents,FRotator Rotation)
{
    const FTransform Transform(Rotation,Position);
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
