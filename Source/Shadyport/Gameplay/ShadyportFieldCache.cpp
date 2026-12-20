#include "ShadyportFieldCache.h"
#include "Heists/HeistCatalog.h"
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
    OnRep_Furniture();
}

void AShadyportFieldCache::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AShadyportFieldCache,Kind);
    DOREPLIFETIME(AShadyportFieldCache,Title);
    DOREPLIFETIME(AShadyportFieldCache,FurnitureIndex);
    DOREPLIFETIME(AShadyportFieldCache,HeistSite);
    DOREPLIFETIME(AShadyportFieldCache,FurnitureState);
    DOREPLIFETIME(AShadyportFieldCache,OpeningUntil);
    DOREPLIFETIME(AShadyportFieldCache,bAlertLight);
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
    Mesh->SetVisibility(Kind!=Safe && FurnitureIndex==INDEX_NONE && HeistSite>=INDEX_NONE);
}

void AShadyportFieldCache::SetAlertLight(bool Enabled)
{
    if (!HasAuthority() || bAlertLight==Enabled) return;
    FlushNetDormancy();
    bAlertLight=Enabled;
    OnRep_Furniture();
    ForceNetUpdate();
}

void AShadyportFieldCache::SetFurnitureState(uint8 State)
{
    FurnitureState=State;
    OpeningUntil=0;
    bDrilling=false;
    OnRep_Furniture();
    ForceNetUpdate();
}

void AShadyportFieldCache::OnRep_Furniture()
{
    const bool StandalonePiece=FurnitureIndex==INDEX_NONE && HeistSite<=-2 && HeistSite>=-43;
    if (!StandalonePiece && (FurnitureIndex<0 || HeistSite<0)) return;
    const int32 Model=StandalonePiece ? -2-HeistSite : BahiaHeists::ModelAt(HeistSite,FurnitureIndex);
    Mesh->SetVisibility(false);
    Mesh->SetWorldScale3D(FVector::OneVector);
    const FRotator Facing(0,FurnitureIndex==1 || (HeistSite==36 && Model==23) ? 180 : 0,0);
    const double FloorOffset=StandalonePiece ? 0 : (HeistSite==36 && (Model==31 || FurnitureIndex==0)) ? 0 : HeistSite>=15 && HeistSite<25 ? 22 : HeistSite>=6 ? 50 : FurnitureIndex==1 ? 54 : 22;
    int32 N=0;
    const auto Part=[&](FVector Center,FVector Size,FVector Pivot,FVector Slide,double Yaw,double Pitch,bool bStock,const TCHAR* Finish)
    {
        UStaticMeshComponent* Piece=FurnitureParts.IsValidIndex(N) ? FurnitureParts[N].Get() : nullptr;
        if (!Piece)
        {
            Piece=NewObject<UStaticMeshComponent>(this);
            Piece->SetupAttachment(Mesh);
            Piece->SetStaticMesh(Mesh->GetStaticMesh());
            Piece->SetCanEverAffectNavigation(false);
            Piece->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Piece->SetCollisionResponseToAllChannels(ECR_Ignore);
            Piece->SetCollisionResponseToChannel(ECC_Pawn,ECR_Block);
            if (GetNetMode()!=NM_DedicatedServer)
            {
                const FString Path=FString::Printf(TEXT("/Game/Shadyport/Art/Palette/M_%s.M_%s"),Finish,Finish);
                Piece->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,*Path));
            }
            Piece->RegisterComponent();
            if (FurnitureParts.IsValidIndex(N)) FurnitureParts[N]=Piece;
            else FurnitureParts.Add(Piece);
        }
        ++N;
        const double Open=FurnitureState==2 ? 1. : FurnitureState==1 ? .75 : 0.;
        const FRotator Swing(Pitch*Open,Yaw*Open,0);
        Piece->SetVisibility(!bStock || FurnitureState!=2);
        if (bStock) Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        const FVector Local=Pivot+Swing.RotateVector(Center-Pivot)+Slide*Open-FVector(0,0,FloorOffset);
        Piece->SetRelativeTransform(FTransform(Facing.Quaternion()*Swing.Quaternion(),Facing.RotateVector(Local),Size/100.));
    };
    if (HeistSite==36 && Model==23)
    {
        const FVector None=FVector::ZeroVector, Pull(30,0,0);
        Part(FVector(0,0,45),FVector(55,48,90),None,None,0,0,false,TEXT("road"));
        Part(FVector(29,0,67),FVector(3,43,42),None,Pull,0,0,false,TEXT("floor"));
        Part(FVector(32,0,67),FVector(3,15,4),None,Pull,0,0,false,TEXT("amber"));
        Part(FVector(31,0,39),FVector(18,28,8),None,Pull,0,0,true,TEXT("timber"));
        return;
    }
    if (BahiaHeists::HasSidePanel(HeistSite,FurnitureIndex))
    {
        const FVector Origin(0,-53,0);
        const FVector Fixed=FVector::ZeroVector;
        Part(Origin+FVector(0,0,40),FVector(5,5,80),Fixed,Fixed,0,0,false,TEXT("road"));
        Part(Origin+FVector(0,0,87),FVector(8,24,26),Fixed,Fixed,0,0,false,TEXT("floor"));
        Part(Origin+FVector(5,0,91),FVector(2,16,5),Fixed,Fixed,0,0,false,TEXT("amber"));
        if (FurnitureParts.Last().IsValid()) FurnitureParts.Last()->SetVisibility(bAlertLight);
    }
#include "Heists/HouseBlocks.inl"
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
    if (HeistSite==-26 || (HeistSite>=-43 && HeistSite<=-28)) return false;
    if (!Runner.OnFootNow() ||
        FVector::DistSquared(Runner.GetActorLocation(),GetActorLocation())>FMath::Square(252.)) return false;
    if (Kind==Safe)
    {
        const auto* State=GetWorld()->GetGameState<AShadyportGameState>();
        if (!State || State->bLocked) return false;
    }
    FCollisionQueryParams Trace(SCENE_QUERY_STAT(FieldCacheUse),false,&Runner);
    // Trace to the face of the control, above the solid pedestal supporting it.
    const bool OnStand=HeistSite==36 && (FurnitureIndex==0 || FurnitureIndex==13 ||
        FurnitureIndex==14 || FurnitureIndex>=16);
    const FVector Target=Kind==Person ? Mesh->Bounds.Origin :
        GetActorLocation()+FVector(0,0,OnStand ? 20. : 0.);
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
