#include "FugaCar.h"
#include "FugaFleetMeshes.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

namespace
{
    struct FVariant
    {
        const TCHAR* Slug;
        const TCHAR* Label;
        const TCHAR* Paint;
        FugaDriving::Tune Tune;
        double HalfLength,HalfWidth,Boot;
    };

    constexpr FVariant Variants[]={
        {TEXT("mare"),TEXT("Maré GT"),TEXT("sea"),{},222.,107.,183.},
        {TEXT("bica"),TEXT("Bica"),TEXT("foam"),{2080.f,.85f},193.15,90.30,162.70},
        {TEXT("cais"),TEXT("Cais"),TEXT("foam"),{1860.f,.68f},261.80,106.373,231.80},
        {TEXT("trovao"),TEXT("Trovão"),TEXT("slate"),{2310.f,.79f},392.,156.85,357.35},
        {TEXT("vertice"),TEXT("Vértice"),TEXT("amber"),{2870.f,1.04f},261.25,119.189,236.312}
    };
}

const TCHAR* AFugaCar::FleetName() const { return FleetName(FleetVariant); }
const TCHAR* AFugaCar::FleetName(int32 Variant)
{
    return Variant>=0 && Variant<UE_ARRAY_COUNT(Variants) ? Variants[Variant].Label : TEXT("");
}
FugaDriving::Tune AFugaCar::DriveTune() const { return Variants[FleetVariant].Tune; }

FVector AFugaCar::FleetExtent(int32 Variant)
{
    const auto& Entry=Variants[FMath::Clamp(Variant,0,LastGarageCar)];
    return FVector(Entry.HalfLength,Entry.HalfWidth,48);
}

void AFugaCar::OnRep_FleetVariant()
{
    if (FleetReady) ApplyFleetVariant(FleetVariant);
}

void AFugaCar::ReleaseGarageOwner()
{
    SetOwner(nullptr);
    bRemoveWhenVacant=true;
}

bool AFugaCar::SelectFleetCar(int32 Variant)
{
    if (!HasAuthority() || Driver || FMath::Abs(Speed)>25.f ||
        Variant<0 || Variant>=UE_ARRAY_COUNT(Variants)) return false;
    if (Variant==FleetVariant) return true;
    if (!ApplyFleetVariant(Variant)) return false;
    FleetVariant=Variant;
    ForceNetUpdate();
    return true;
}

bool AFugaCar::ApplyFleetVariant(int32 Variant)
{
    if (Variant<0 || Variant>=UE_ARRAY_COUNT(Variants)) return false;
    TArray<FugaFleetMeshes::FPart> Parts;
    const auto& Entry=Variants[Variant];
    // Dedicated and headless instances simulate the same footprint without creating render resources.
    const bool bRender=FleetReady && GetNetMode()!=NM_DedicatedServer && FApp::CanEverRender();
    if (Variant && bRender && !FugaFleetMeshes::Load(Entry.Slug,Entry.Paint,Parts))
    {
        UE_LOG(LogTemp,Error,TEXT("FUGA_FLEET missing or invalid model %s"),Entry.Slug);
        return false;
    }

    for (const auto& Part:FleetParts) Part->DestroyComponent();
    FleetParts.Reset();
    FleetWheels.Reset();
    FleetDoors.Reset();
    const FVector Extent=FleetExtent(Variant);
    BootDistance=Entry.Boot;
    Hull->SetBoxExtent(Extent);
    if (!bRender) return true;
    Body->SetVisibility(!Variant);
    if (Lenses) Lenses->SetVisibility(!Variant);
    if (Lid) Lid->SetVisibility(!Variant);
    for (const auto& Wheel:Wheels) Wheel->SetVisibility(!Variant);

    for (const auto& Part:Parts)
    {
        auto* Component=NewObject<UStaticMeshComponent>(this);
        Component->SetupAttachment(Body);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetStaticMesh(Part.Mesh);
        Component->SetRelativeLocation(Part.Offset+FVector(0,0,-14));
        Component->RegisterComponent();
        FleetParts.Add(Component);
        const FString Name=Part.Name.ToString();
        if (Name.StartsWith(TEXT("Roda_"))) FleetWheels.Add(Component);
        if (Name.StartsWith(TEXT("Porta_"))) FleetDoors.Add(Component);
    }
    UE_LOG(LogTemp,Display,TEXT("FUGA_FLEET selected=%s wheels=%d doors=%d length=%.0f width=%.0f speed=%.0f net=%d"),
        Entry.Slug,FleetWheels.Num(),FleetDoors.Num(),Extent.X*2,Extent.Y*2,Entry.Tune.ForwardSpeed,int32(GetNetMode()));
    return true;
}

void AFugaCar::MoveFleetParts(float Dt)
{
    FleetSpin=FMath::Fmod(FleetSpin-Speed*Dt,10000.f);
    for (const auto& Wheel:FleetWheels)
    {
        const double Radius=FMath::Max(20.,Wheel->GetRelativeLocation().Z+14.);
        const float WheelTurn=Wheel->GetRelativeLocation().X>0 ? Rack*24.f : 0.f;
        Wheel->SetRelativeRotation(FRotator(FMath::RadiansToDegrees(FleetSpin/Radius),WheelTurn,0));
    }
    for (const auto& Door:FleetDoors)
    {
        const float Side=Door->GetRelativeLocation().Y>0 ? 1.f : -1.f;
        Door->SetRelativeRotation(FRotator(0,-Side*OpenAngle*(112.f/68.f),0));
    }
}
