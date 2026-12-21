#include "HeistParkedVan.h"
#include "ShadyportFleetMeshes.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Misc/App.h"
#include "Net/UnrealNetwork.h"

AHeistParkedVan::AHeistParkedVan()
{
    bReplicates=true;
    SetNetUpdateFrequency(1.f);
    SetNetCullDistanceSquared(FMath::Square(20000.f));
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
    auto* Hull=CreateDefaultSubobject<UBoxComponent>(TEXT("Hull"));
    Hull->SetupAttachment(GetRootComponent());
    Hull->SetRelativeLocation(FVector(-30,0,112));
    Hull->SetBoxExtent(FVector(222,94,111));
    Hull->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Hull->SetGenerateOverlapEvents(false);
    auto* Bonnet=CreateDefaultSubobject<UBoxComponent>(TEXT("Bonnet"));
    Bonnet->SetupAttachment(GetRootComponent());
    Bonnet->SetRelativeLocation(FVector(226,0,68));
    Bonnet->SetBoxExtent(FVector(34,85,67));
    Bonnet->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Bonnet->SetGenerateOverlapEvents(false);
}

void AHeistParkedVan::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(AHeistParkedVan,bUnlocked);
}

void AHeistParkedVan::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode()==NM_DedicatedServer || !FApp::CanEverRender()) return;
    // Same shared meshes and hinge convention as ShadyportPlayableFleet.
    // The parked actor origin is already at ground level.
    for (const TCHAR* Slug : {TEXT("wharf"),TEXT("wharfBay")})
    {
        TArray<ShadyportFleetMeshes::FPart> Parts;
        if (!ShadyportFleetMeshes::LoadRaised(2,Slug,TEXT("foam"),Parts)) continue;
        for (const auto& Part : Parts)
        {
            auto* Piece=NewObject<UStaticMeshComponent>(this);
            Piece->SetupAttachment(GetRootComponent());
            Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Piece->SetStaticMesh(ShadyportFleetMeshes::Build(*Part.Geometry,Part.Geometry->Points));
            Piece->SetRelativeLocation(Part.Offset);
            Piece->RegisterComponent();
            if (Part.Name==TEXT("Boot") || Part.Name.ToString().StartsWith(TEXT("Porta_"))) Doors.Add(Piece);
        }
    }
    ApplyDoors();
}

void AHeistParkedVan::Unlock()
{
    if (!HasAuthority() || bUnlocked) return;
    bUnlocked=true;
    ApplyDoors();
    ForceNetUpdate();
}

void AHeistParkedVan::ApplyDoors()
{
    for (const auto& Door : Doors)
    {
        const double Side=Door->GetRelativeLocation().Y>0 ? 1. : -1.;
        Door->SetRelativeRotation(FRotator(0,bUnlocked ? -112.*Side : 0.,0));
    }
}
