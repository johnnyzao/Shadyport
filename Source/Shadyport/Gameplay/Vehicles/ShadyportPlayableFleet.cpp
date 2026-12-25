#include "ShadyportCar.h"
#include "ShadyportBike.h"
#include "ShadyportFleetMeshes.h"
#include "ShadyportFleetHeight.h"
#include "ShadyportDrivingPose.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/Material.h"

namespace
{
    struct FVariant
    {
        const TCHAR* Slug;
        const TCHAR* Label;
        const TCHAR* Paint;
        ShadyportDriving::VehicleClass Class;
        double Boot;
        TConstArrayView<FShadyportCarShape> Shapes;
    };

    // Fit the bumper, shoulders and glasshouse separately in the centred FVC
    // coordinates. The actor pivot is 73 cm above the wheel contact plane.
    // These are the original heights. CollisionShapes raises them with the mesh.
    FShadyportCarShape Section(double Rear,double Front,double HalfWidth,double Bottom,double Top)
    {
        return {{(Front+Rear)*.5,0,(Bottom+Top)*.5-73}, {(Front-Rear)*.5,HalfWidth,(Top-Bottom)*.5}};
    }
    const FShadyportCarShape Auroch[]={
        Section(-216,211,100.8,16,96), Section(205,255.6,92,17,82), Section(-255.6,-211,94,18,106),
        Section(-218,101,86,94,132), Section(-157,47,73,129,161)
    };
    const FShadyportCarShape Tartan[]={
        Section(-172,170,88,16,95), Section(163,213,80,17,80), Section(-213,-165,82,18,104),
        Section(-178,72,76,93,118), Section(-160,32,64,115,142)
    };
    const FShadyportCarShape Stern[]={
        Section(-218,214,94,16,98), Section(208,264,84,17,84), Section(-259.5,-213,86,22,108),
        Section(-190,98,78,95,118), Section(-140,30,67,116,147)
    };
    const FShadyportCarShape Nightline[]={
        Section(-190,188,87,16,95), Section(182,231,80,14,80), Section(-230,-185,84,20,104),
        Section(-160,88,74,93,114), Section(-118,38,58,112,134)
    };
    const FShadyportCarShape Kouki[]={
        Section(-186,184,84,16,90), Section(178,227,78,16,74), Section(-226,-181,82,18,99),
        Section(-152,62,72,88,107), Section(-108,22,57,105,127.5)
    };
    const FShadyportCarShape Sopra[]={
        Section(-188,186,88,16,91), Section(180,226,78,14,73), Section(-228,-183,84,19,99),
        Section(-150,54,72,89,106), Section(-108,16,54,104,125.5)
    };
    const FShadyportCarShape Rennard[]={
        Section(-188,184,92,16,88), Section(178,226,78,15,64), Section(-226,-182,82,19,98),
        Section(-170,62,72,86,106), Section(-112,20,56,104,128)
    };
    const FShadyportCarShape Proxity[]={
        Section(-239,205,92,22,112), Section(200,238,78,22,96),
        Section(-226,75,82,110,184), Section(70,128,76,110,146)
    };
    // The bed is closed up to its rails: nobody rides there. Cargo still rests on its floor, at Boot().
    const FShadyportCarShape Ironhorn[]={
        Section(-82,250,103,30,122), Section(245,303,90,33,126), Section(150,262,88,120,146),
        Section(-90,150,92,118,158), Section(-88,95,78,155,199),
        Section(-291,-80,103,49,144), Section(-302,-280,98,45,84)
    };
    const FShadyportCarShape Lambo[]={
        Section(-234,-155,94,16,85), Section(-155,145,98,13,80),
        Section(145,235,91,14,61), Section(-110,75,74,79,119)
    };
    const FShadyportCarShape WindShape[]={
        Section(-123,-56,11.5,12,71), Section(-77,61,27.6,16,105),
        Section(34,92,34.5,67,136), Section(55,122,10.4,12,71)
    };
    const FShadyportCarShape SparkShape[]={
        Section(-118,-52,11.5,12,71), Section(-75,58,25.3,16,99),
        Section(32,90,33.4,63,124), Section(52,117,10.4,12,71)
    };
    const FVariant Variants[]={
        {},{},{},{},{},{},{}, // Retired IDs
        {TEXT("lambo"),TEXT("Auroch Sturm"),TEXT("foam"),ShadyportDriving::VehicleClass::Supercar,-235.,Lambo},
        {TEXT("wind"),TEXT("Wind RS"),TEXT("foam"),ShadyportDriving::VehicleClass::TouringBike,90.,WindShape},
        {TEXT("spark"),TEXT("Spark 600"),TEXT("slate"),ShadyportDriving::VehicleClass::StreetBike,86.,SparkShape},
        {TEXT("auroch"),TEXT("Auroch Koloss"),TEXT("foam"),ShadyportDriving::VehicleClass::SportSUV,235.,Auroch},
        {TEXT("tartan"),TEXT("Tartan Mulligan"),TEXT("foam"),ShadyportDriving::VehicleClass::Compact,198.,Tartan},
        {TEXT("stern"),TEXT("Stern Kanzler"),TEXT("foam"),ShadyportDriving::VehicleClass::SportSedan,239.,Stern},
        {TEXT("nightline"),TEXT("Nightline Kaiju"),TEXT("foam"),ShadyportDriving::VehicleClass::Supercar,211.,Nightline},
        {TEXT("kouki"),TEXT("Kouki Touge"),TEXT("foam"),ShadyportDriving::VehicleClass::Supercar,207.,Kouki},
        {TEXT("sopra"),TEXT("Sopra Kaido"),TEXT("foam"),ShadyportDriving::VehicleClass::Supercar,210.,Sopra},
        {TEXT("rennard"),TEXT("Rennard Blitz"),TEXT("foam"),ShadyportDriving::VehicleClass::Supercar,-205.,Rennard},
        {TEXT("proxity"),TEXT("Proxity Hauler"),TEXT("foam"),ShadyportDriving::VehicleClass::Van,228.,Proxity},
        {TEXT("ironhorn"),TEXT("Ironhorn Goliath"),TEXT("foam"),ShadyportDriving::VehicleClass::OffRoad,255.,Ironhorn},
    };
    static_assert(UE_ARRAY_COUNT(Variants)==AShadyportCar::LastGarageCar+1);
    static_assert(UE_ARRAY_COUNT(ShadyportFleetHeight::Profiles)==UE_ARRAY_COUNT(Variants));

    struct FRaisedShapes
    {
        TArray<FShadyportCarShape> Shapes[UE_ARRAY_COUNT(Variants)];
        FRaisedShapes()
        {
            for (int32 I=0;I<UE_ARRAY_COUNT(Variants);++I)
                for (auto Shape:Variants[I].Shapes)
                {
                    const double Bottom=ShadyportFleetHeight::Raise(I,73.+Shape.Centre.Z-Shape.Extent.Z);
                    const double Top=ShadyportFleetHeight::Raise(I,73.+Shape.Centre.Z+Shape.Extent.Z);
                    Shape.Centre.Z=(Bottom+Top)*.5-73.;
                    Shape.Extent.Z=(Top-Bottom)*.5;
                    Shapes[I].Add(Shape);
                }
        }
    };
}

const TCHAR* AShadyportCar::FleetName() const { return FleetName(FleetVariant); }
const TCHAR* AShadyportCar::FleetName(int32 Variant)
{
    return IsGarageCar(Variant) ? Variants[Variant].Label : TEXT("");
}
#if !UE_BUILD_SHIPPING
static TAutoConsoleVariable<int32> FleetHandlingMode(TEXT("Shadyport.FleetHandling"),2,
    TEXT("Standalone handling comparison: 0 previous, 1 fleet trial, 2 integrated."));
#endif
static ShadyportDriving::Tune GarageTune(int32 Variant,ENetMode Mode)
{
    const auto Model=Variants[Variant].Class;
    // Bikes use the same garage profile on the client and the authority.
    bool Trial=false;
#if !UE_BUILD_SHIPPING
    static const bool Preview=FParse::Param(FCommandLine::Get(),TEXT("FleetBalance"));
    Trial=Preview && Mode==NM_Standalone;
#endif
    auto Tune=ShadyportDriving::FleetProfile(Model,Variant,Trial);
#if !UE_BUILD_SHIPPING
    const int32 Handling=Mode==NM_Standalone ? FleetHandlingMode.GetValueOnGameThread() : 2;
    if (Handling==1)
        return ShadyportDriving::FleetHandlingTrial(Tune,Variant);
    if (Handling==0) return Tune;
#endif
    return ShadyportDriving::IntegratedHandling(Tune,Variant);
}

ShadyportDriving::Tune AShadyportCar::DriveTune() const
{
    return GarageTune(FleetVariant,GetNetMode());
}

FVector AShadyportCar::FleetExtent(int32 Variant)
{
    FVector Extent=FVector::ZeroVector;
    for (const auto& Shape:CollisionShapes(Variant))
        Extent=Extent.ComponentMax(Shape.Centre.GetAbs()+Shape.Extent);
    return Extent;
}

TConstArrayView<FShadyportCarShape> AShadyportCar::CollisionShapes(int32 Variant)
{
    static const FRaisedShapes Raised;
    return Raised.Shapes[GarageSelection(Variant)];
}

ShadyportDriving::Body AShadyportCar::CollisionBody() const
{
    const auto Extent=CollisionExtent();
    return {float(Extent.X),float(Extent.Y),DriveTune().Mass};
}

bool AShadyportCar::IsParkingBlocked(UWorld& World,int32 Variant,const FVector& Location,const FCollisionQueryParams& Query)
{
    for (const auto& Shape:CollisionShapes(Variant))
        if (World.OverlapBlockingTestByChannel(Location+Shape.Centre,FQuat::Identity,ECC_WorldDynamic,
                FCollisionShape::MakeBox(Shape.Extent),Query))
            return true;
    return false;
}

TConstArrayView<AShadyportCar::FCoat> AShadyportCar::Coats()
{
    // The instances are made by Assets/Vehicles/Surface/material.py with these colours.
    static const FCoat List[]={
        {TEXT("White"),nullptr,FColor(240,233,214)},
        {TEXT("Black"),TEXT("MI_Coat_Black"),FColor(18,18,20)},
        {TEXT("Grey"),TEXT("MI_Coat_Grey"),FColor(104,108,114)},
        {TEXT("Midnight blue"),TEXT("MI_Coat_Midnight"),FColor(15,25,56)},
        {TEXT("Red"),TEXT("MI_Coat_Red"),FColor(176,18,24)}};
    return List;
}

void AShadyportCar::SetCoat(int32 Index)
{
    if (!HasAuthority() || !Coats().IsValidIndex(Index) || Coat==Index) return;
    Coat=uint8(Index);
    ApplyCoat();
    ForceNetUpdate();
}

void AShadyportCar::PaintPiece(UStaticMeshComponent* Piece,int32 Index)
{
    const UStaticMesh* Mesh=Piece ? Piece->GetStaticMesh() : nullptr;
    const int32 Slot=Mesh ? Mesh->GetMaterialIndex(TEXT("paint")) : INDEX_NONE;
    // Only the car surfaces take a coat. The motorcycles keep their own paint.
    if (Slot==INDEX_NONE || !Coats().IsValidIndex(Index) || !Mesh->GetMaterial(Slot)) return;
    // A car with its own atlas is one material for every coat: the colour travels with the part. Zero alpha keeps the drawn white.
    if (const auto* Drawn=Mesh->GetMaterial(Slot)->GetBaseMaterial(); Drawn && Drawn->GetFName()==TEXT("M_CarBody"))
    {
        FLinearColor Colour=FLinearColor::FromSRGBColor(Coats()[Index].Swatch);
        Colour.A=Coats()[Index].Asset ? 1.f : 0.f;
        Piece->SetCustomPrimitiveDataVector4(0,FVector4(Colour));
        return;
    }
    if (Mesh->GetMaterial(Slot)->GetFName()!=TEXT("M_CarSurface")) return;
    const TCHAR* Asset=Coats()[Index].Asset;
    auto* Paint=Asset ? LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Art/Vehicles/%s.%s"),Asset,Asset)) : nullptr;
    Piece->SetMaterial(Slot,Paint ? Paint : Mesh->GetMaterial(Slot));
}

bool AShadyportCar::Display(int32 Variant,USceneComponent& Parent,TArray<TObjectPtr<UStaticMeshComponent>>& Pieces)
{
    if (!IsGarageCar(Variant) || !FApp::CanEverRender()) return false;
    const auto& Entry=Variants[Variant];
    const auto Add=[&](UStaticMesh* Mesh,const FVector& At,const FQuat& Turn=FQuat::Identity)
    {
        if (!Mesh) return;
        auto* Piece=NewObject<UStaticMeshComponent>(Parent.GetOwner());
        Piece->SetupAttachment(&Parent);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetStaticMesh(Mesh);
        Piece->SetRelativeLocationAndRotation(At,Turn);
        Piece->RegisterComponent();
        Pieces.Add(Piece);
    };
    TArray<ShadyportFleetMeshes::FPart> Parts,Bay;
    if (!ShadyportFleetMeshes::LoadRaised(Variant,Entry.Slug,Entry.Paint,Parts)) return false;
    for (const auto& Part:Parts) Add(ShadyportFleetMeshes::Build(*Part.Geometry,Part.Geometry->Points),Part.Offset);
    if (!IsFourWheeled(Variant)) return true;
    if (ShadyportFleetMeshes::LoadRaised(Variant,*(FString(Entry.Slug)+TEXT("Bay")),Entry.Paint,Bay))
        for (const auto& Part:Bay) Add(ShadyportFleetMeshes::Build(*Part.Geometry,Part.Geometry->Points),Part.Offset);
    // Same place as in ApplyFleetVariant, measured from the floor.
    if (ShadyportDrivingPose::HasProfile(Variant))
    {
        const auto Fit=ShadyportDrivingPose::Fit(Variant);
        Add(ShadyportFleetMeshes::BuildSteering(Variant,Parts),FVector(Fit.RimX,Fit.Y,Fit.RimZ+73.),ShadyportDrivingPose::WheelRotation(Variant,0));
    }
    return true;
}

void AShadyportCar::UpdateLamps()
{
    // Only cars with their own atlas have lamps that light. They sit on the body, the boot and the rear doors.
    if (FleetParts.IsEmpty() || GetNetMode()==NM_DedicatedServer) return;
    FVector4f Now(0,0,0,0); // front, tail, brake, reverse, as in M_CarBody
    if (Driver && Running())
    {
        const float Moving=DriverSpeed();
        const bool Held=Predicting ? PendingRoad.Last().Brake : bRearLocked;
        const bool Slowing=Held || (FMath::Abs(Moving)>15.f && Gas*Moving<0.f);
        Now=FVector4f(1.f,Slowing ? 1.f : .35f,Slowing ? 1.f : 0.f,Moving<-5.f || (Gas<0.f && Moving<15.f) ? 1.f : 0.f);
    }
    if (LampBody==FleetParts[0] && Now==Lamps) return;
    LampBody=FleetParts[0];
    Lamps=Now;
    for (const auto& Piece:FleetParts)
        if (!FleetWheels.Contains(Piece)) Piece->SetCustomPrimitiveDataVector4(4,FVector4(Now));
}

void AShadyportCar::ApplyCoat()
{
    if (GetNetMode()==NM_DedicatedServer || !FApp::CanEverRender() || !Coats().IsValidIndex(Coat)) return;
    for (const auto& Piece:FleetParts) PaintPiece(Piece,Coat);
    for (const auto& Piece:MotorParts) PaintPiece(Piece,Coat);
    UE_LOG(LogTemp,Verbose,TEXT("SHADYPORT_COAT car=%s coat=%d net=%d own=%d"),FleetName(),int32(Coat),int32(GetNetMode()),int32(GetOwner()!=nullptr));
}

void AShadyportCar::OnRep_FleetVariant()
{
    if (FleetReady) ApplyFleetVariant(FleetVariant);
}

void AShadyportCar::ReleaseGarageOwner()
{
    SetOwner(nullptr);
    bRemoveWhenVacant=true;
}

bool ShadyportFleetMeshes::PrepareGarageCar(int32 Variant)
{
    if (!AShadyportCar::IsGarageCar(Variant)) return false;
    if (!FApp::CanEverRender()) return true;
    const auto& Entry=Variants[Variant];
    return ShadyportFleetMeshes::Prepare(Variant,Entry.Slug,Entry.Paint);
}

bool AShadyportCar::SelectFleetCar(int32 Variant)
{
    if (!HasAuthority() || Seats() || FMath::Abs(Speed)>25.f ||
        !IsGarageCar(Variant)) return false;
    if (Variant==FleetVariant) return true;
    if (!ApplyFleetVariant(Variant)) return false;
    FleetVariant=Variant;
    bArmouredTyres=false;
    ResetDamage();
    ForceNetUpdate();
    return true;
}

bool AShadyportCar::ApplyFleetVariant(int32 Variant)
{
    if (!IsGarageCar(Variant)) return false;
    // FleetLineup selects the model before BeginPlay. Validate the constructor's
    // chassis before replacing any parts or changing collision on the actor.
    if (!IsValid(GetRootComponent()) || Hull.Get()!=GetRootComponent())
    {
        UE_LOG(LogTemp,Error,TEXT("SHADYPORT_FLEET invalid chassis actor=%s variant=%d"),*GetName(),Variant);
        return false;
    }
    TArray<ShadyportFleetMeshes::FPart> Parts;
    const auto& Entry=Variants[Variant];
    // Dedicated and headless instances simulate the same footprint without creating render resources.
    const bool bRender=FleetReady && GetNetMode()!=NM_DedicatedServer && FApp::CanEverRender();
    if (!ShadyportFleetMeshes::LoadRaised(Variant,Entry.Slug,Entry.Paint,Parts))
    {
        UE_LOG(LogTemp,Error,TEXT("SHADYPORT_FLEET missing or invalid model %s"),Entry.Slug);
        return false;
    }

    if (HasDoorParts(Variant) && Parts.Num()!=PartCount(Variant))
    {
        UE_LOG(LogTemp,Error,TEXT("SHADYPORT_FLEET %s has %d parts for %d doors"),Entry.Slug,Parts.Num(),DoorLeaves(Variant));
        return false;
    }

    TArray<UStaticMesh*> Meshes;
    TArray<TSharedPtr<FShadyportPanelSource>> Sources;
    for (const auto& Part:Parts)
    {
        UStaticMesh* Mesh=nullptr;
        if (bRender)
            Mesh=Part.Name.ToString().StartsWith(TEXT("Roda_"))
                ? ShadyportFleetMeshes::Build(*Part.Geometry,Part.Geometry->Points)
                : ShadyportFleetMeshes::BuildDentable(*Part.Geometry);
        if (bRender && !Mesh) return false;
        Meshes.Add(Mesh);
        Sources.Add(Part.Geometry);
    }
    TArray<ShadyportFleetMeshes::FPart> Bay;
    if (bRender && IsFourWheeled(Variant) && (!ShadyportFleetMeshes::LoadRaised(Variant,*(FString(Entry.Slug)+TEXT("Bay")),Entry.Paint,Bay) || (Bay.Num()!=5 && Bay.Num()!=6))) return false;
    ResetSideDoors();
    DoorOccupied[0]=DoorOccupied[1]=DoorOccupied[2]=false;
    DoorTime[0]=DoorTime[1]=DoorTime[2]=0.f;
    DoorRiders=0;
    for (auto& Piece:MotorParts) Piece->DestroyComponent();
    MotorParts.Reset();
    Bonnet=nullptr;
    HoodPhase=0;
    HoodOpen=false;
    FleetOriginal=Meshes.IsEmpty() ? nullptr : Meshes[0];
    for (const auto& Part:FleetParts) Part->DestroyComponent();
    FleetParts.Reset();
    FleetWheels.Reset();
    FleetHubs.Reset();
    TyreSink.Reset();
    DriveMotion={};
    if (HasAuthority())
    {
        bBurnout=false;
        PendingRoad.Reset();
        Predicting=Reconcile=false;
        bFullSupport=true;
    }
    RoadState={};
    LeanRoll=LeanPitch=LeanLastSpeed=0.f;
    WheelAngles.Reset();
    WheelLastYaw=GetActorRotation().Yaw;
    FleetDoors.Reset();
    const FVector Extent=FleetExtent(Variant);
    BootDistance=Entry.Boot;
    Hull->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    for (const auto& Component:FleetCollision) Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    {
        const auto Shapes=CollisionShapes(Variant);
        for (int32 I=0;I<Shapes.Num();++I)
        {
            if (!FleetCollision.IsValidIndex(I))
            {
                auto* Component=NewObject<UBoxComponent>(this);
                Component->SetupAttachment(Hull);
                Component->SetCollisionProfileName(TEXT("BlockAllDynamic"));
                Component->SetCollisionResponseToChannel(ECC_Camera,ECR_Ignore);
                Component->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Ignore);
                Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Component->SetGenerateOverlapEvents(false);
                Component->SetCanEverAffectNavigation(false);
                Component->RegisterComponent();
                FleetCollision.Add(Component);
            }
            auto* Component=FleetCollision[I].Get();
            Component->SetRelativeLocation(Shapes[I].Centre);
            Component->SetBoxExtent(Shapes[I].Extent);
            Component->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        }
    }
    if (!FleetReady) return true;
    if (bRender && (!IsFourWheeled(Variant) || !ShadyportDrivingPose::HasProfile(Variant))) SteeringWheel->SetStaticMesh(nullptr);
    else if (bRender)
    {
        const auto Fit=ShadyportDrivingPose::Fit(Variant);
        SteeringWheel->SetStaticMesh(ShadyportFleetMeshes::BuildSteering(Variant,Parts));
        SteeringWheel->SetRelativeLocation(FVector(Fit.RimX,Fit.Y,Fit.RimZ+59.));
        SteeringWheel->SetRelativeRotation(ShadyportDrivingPose::WheelRotation(Variant,SteeringPose()));
    }
    for (const auto& Part:Parts)
    {
        auto* Component=NewObject<UStaticMeshComponent>(this);
        Component->SetupAttachment(Body);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        if (HasDoorParts(Variant)) Component->ComponentTags.Add(Part.Name);
        Component->SetStaticMesh(Meshes[FleetParts.Num()]);
        Component->SetRelativeLocation(Part.Offset+FVector(0,0,-14));
        Component->RegisterComponent();
        if (const int32 Slide=FleetParts.Num()-FirstSlidingPart; HasCargoDoors(Variant) && (Slide==0 || Slide==1)) SlideAnchors[Slide]=Component->GetRelativeLocation();
        FleetParts.Add(Component);
        const FString Name=Part.Name.ToString();
        if (Name.StartsWith(TEXT("Roda_")))
        {
            FleetWheels.Add(Component);
            FleetHubs.Add(Component->GetRelativeLocation());
        }
        if (Name=="Boot")
        {
            // With the engine behind, the rear lid is its cover and the front one opens on the luggage.
            if (BootDistance<0.) Bonnet=Component;
            else FleetDoors.Add(Component);
        }
        if (Name=="Hood")
        {
            if (BootDistance<0.) FleetDoors.Add(Component);
            else Bonnet=Component;
        }
        if (Name.StartsWith(TEXT("Porta_"))) FleetDoors.Add(Component);
    }
    for (const auto& Part:Bay)
    {
        auto* Piece=NewObject<UStaticMeshComponent>(this);
        Piece->SetupAttachment(Body);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetStaticMesh(ShadyportFleetMeshes::BuildDentable(*Part.Geometry));
        const int32 Index=MotorParts.Num();
        const FVector Origin=Part.Offset+FVector(0,0,-14);
        if (Index<5) HoodAnchors[Index]=Origin;
        if (HasDoorParts(Variant)) Piece->ComponentTags.Add(Part.Name);
        if (Part.Name=="Boot") Bonnet=Piece;
        Piece->SetRelativeLocation(Origin);
        Piece->RegisterComponent();
        MotorParts.Add(Piece);
    }
    ApplyCoat();
    PrepareFleetPanels(Sources);
    // On authority, SelectFleetCar commits FleetVariant only after this succeeds.
    const auto Performance=GarageTune(Variant,GetNetMode());
    if (FParse::Param(FCommandLine::Get(),TEXT("FleetBalance")))
    {
        const auto& Balance=Performance;
        UE_LOG(LogTemp,Display,TEXT("FLEET_BALANCE %s front=%.2f height=%.2f inertia=%.2f"),Entry.Slug,Balance.FrontShare,Balance.CentreHeight,Balance.YawInertia);
    }
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FLEET selected=%s wheels=%d doors=%d length=%.0f width=%.0f speed=%.0f net=%d kmh=%.0f launch=%.2f falloff=%.3f brake=%.2f"),
        Entry.Slug,FleetWheels.Num(),FleetDoors.Num(),Extent.X*2,Extent.Y*2,Performance.ForwardSpeed,int32(GetNetMode()),
        Performance.ForwardSpeed*.036f,Performance.Launch,Performance.Falloff,Performance.ServiceBrake());
    return true;
}

const UStaticMeshComponent* AShadyportCar::RiderBar() const
{
    return IsMotorcycle() && FleetParts.IsValidIndex(4) ? FleetParts[4].Get() : nullptr;
}

void AShadyportCar::MoveFleetParts(float Dt)
{
    const float VisibleSpeed=DriverSpeed();
    const float VisibleRack=Predicting ? Forecast.Rack : Rack;
    const float VisibleSlip=Predicting ? Forecast.Slip : Slip;
    const bool Locked=Predicting ? PendingRoad.Last().Brake && !Forecast.Wheels.Burnout : bRearLocked;
    const bool Spinning=Predicting ? Forecast.Wheels.Burnout : bBurnout;
    const double Heading=Predicting ? SmoothYaw : GetActorRotation().Yaw;
    const double DeltaYaw=FMath::DegreesToRadians(FRotator::NormalizeAxis(Heading-WheelLastYaw));
    WheelLastYaw=Heading;
    WheelAngles.SetNumZeroed(FleetWheels.Num());
    const bool Free=!IsMotorcycle() && GetActorUpVector().Z<.5;
    const auto Tune=DriveTune();
    if (Free)
    {
        const float Pedal=Driver && Running() && !Locked ? Gas : 0.f;
        const double Target=Pedal*(Pedal<0 ? 850. : 1700.);
        FreeDriveSpeed=FMath::FInterpConstantTo(FreeDriveSpeed,Target,double(Dt),
            Locked ? 6000. : Pedal!=0 ? 2850. : 1250.);
    }
    else FreeDriveSpeed=VisibleSpeed;
    for (int32 Index=0;Index<FleetWheels.Num();++Index)
    {
        const auto& Wheel=FleetWheels[Index];
        const FVector Hub=WheelHub(Index);
        const bool bFront=Hub.X>0;
        const double Lock=Driver && !Free && !IsMotorcycle() ?
            (Predicting && Forecast.Wheels.Rolling ? Forecast.Wheels.Lock :
            HasAuthority() && RoadState.Rolling ? RoadState.Lock :
            (VisibleSpeed==0 ? Handwheel : VisibleRack)*ShadyportRoad::LockLimit(VisibleSpeed,
                FMath::Clamp(FMath::Abs(VisibleSpeed)/(VisibleSpeed<0 ? Tune.ReverseSpeed : Tune.ForwardSpeed),0.f,1.f),
                ShadyportRoad::Chassis(FleetVariant))) : 0.;
        const double Steer=!bFront ? 0. : IsMotorcycle()
            ? ShadyportBike::Curve(VisibleSpeed,VisibleSpeed==0 ? Handwheel : VisibleRack,DriveTune(),ShadyportBike::Grip(TyreFlats())).Fork
                +FMath::DegreesToRadians(.65f*FMath::Clamp(VisibleSlip,-18.f,18.f))*FMath::Clamp(-VisibleSlip*VisibleRack,0.f,1.f)
            : Driver && !Free ? FMath::Atan2(Tune.Wheelbase*FMath::Sin(Lock),Tune.Wheelbase*FMath::Cos(Lock)-Hub.Y*FMath::Sin(Lock))
            : (Free || VisibleSpeed==0 ? Handwheel : VisibleRack)*.54;
        const float Sink=TyreSink.IsValidIndex(Index) ? TyreSink[Index] : 0.f;
        const double RadiusCm=FMath::Max(15.,Hub.Z+14.-Sink);
        // Project chassis translation and rotation onto this tyre's rolling direction.
        const double Travel=VisibleSpeed*Dt*FMath::Cos(FMath::DegreesToRadians(double(VisibleSlip))-Steer)
            +DeltaYaw*(Hub.X*FMath::Sin(Steer)-Hub.Y*FMath::Cos(Steer));
        double& Pitch=WheelAngles[Index];
        const bool Driven=bFront ? Tune.FrontDrive>0.f : Tune.FrontDrive<1.f;
        if (Free && Driven)
            Pitch=FMath::Fmod(Pitch-FMath::RadiansToDegrees(FreeDriveSpeed*Dt/RadiusCm),360.);
        else if (Spinning && !bFront)
            Pitch=FMath::Fmod(Pitch-FMath::RadiansToDegrees(1350.*Dt/RadiusCm),360.);
        else if (!Free && (bFront || !Locked) && VisibleSpeed!=0)
            Pitch=FMath::Fmod(Pitch-FMath::RadiansToDegrees(Travel/RadiusCm),360.);
        const float Lift=TyreLift.IsValidIndex(Index) ? TyreLift[Index] : 0.f;
        const FVector Centre=Hub+FVector(0,0,Lift+WheelStroke(Index));
        double Yaw=FMath::RadiansToDegrees(Steer);
        if (bFront && RiderBar())
        {
            // Share the visible steering stop. Keep the simulation and tyre travel independent.
            const double Slow=1.-FMath::SmoothStep(950.,1800.,FMath::Abs(double(VisibleSpeed)));
            const double Road=Yaw/FMath::Sqrt(1.+FMath::Square(Yaw/10.5));
            const double Parking=Yaw/FMath::Sqrt(1.+FMath::Square(Yaw/23.));
            Yaw=FMath::Lerp(Road,Parking,Slow);
            FleetParts[4]->SetRelativeRotation(FRotator(0,Yaw,0));
        }
        Wheel->SetRelativeLocationAndRotation(Centre,FRotator(Pitch,Yaw,0));
    }
    if (const int32 Leaves=DoorLeaves(FleetVariant); Leaves && FleetParts.Num()==PartCount(FleetVariant))
    {
        const bool Occupied[]={Occupant(0)!=nullptr,Occupant(1)!=nullptr,Occupant(2)!=nullptr};
        const int32 Riders=int32(Occupied[0])+int32(Occupied[1])+int32(Occupied[2]);
        // The rear passenger sits on the right, with a second hinge for left-side access. In a coupe
        // they share the front doors, so each leaf takes the widest swing asked of it.
        double Open[4]={};
        for (int32 I=0;I<3;++I)
        {
            const bool Left=I==0 || (I==2 && bRearAccessLeft);
            if (Riders!=DoorRiders && Occupied[I]!=DoorOccupied[I])
            {
                DoorTime[I]=1.f;
                // Exit audio arrives with the server event, independently of seat replication.
                if (Occupied[I]) SoundSideDoor(!Left,true);
            }
            DoorOccupied[I]=Occupied[I];
            const bool Moving=DoorTime[I]>0.f;
            DoorTime[I]=FMath::Max(0.f,DoorTime[I]-Dt);
            if (Moving && DoorTime[I]==0.f && Occupied[I]) SoundSideDoor(!Left,false);
            const float Swing=FMath::Sin(PI*DoorTime[I]);
            double& Leaf=Open[I==2 ? (Leaves==4 ? 2 : 0)+(Left ? 0 : 1) : I];
            Leaf=FMath::Max(Leaf,60.*Swing*Swing);
        }
        for (int32 I=0;I<Leaves;++I) FleetParts[6+I]->SetRelativeRotation(FRotator(0,I%2 ? -Open[I] : Open[I],0));
        DoorRiders=Riders;
    }
    if (HasCargoDoors(FleetVariant) && FleetParts.Num()==PartCount(FleetVariant))
    {
        // The side doors slide with the rear leaves: out of the frame first, then back along the body.
        // Same numbers as Tools/Atelier/CarBody/cars/proxity/motion.py, which checks them against the mesh.
        const double Travel=OpenAngle/68.;
        const double Out=9.*FMath::SmoothStep(0.,.22,Travel), Back=84.*FMath::SmoothStep(.132,1.,Travel);
        for (int32 I=0;I<2;++I) FleetParts[FirstSlidingPart+I]->SetRelativeLocation(SlideAnchors[I]+FVector(-Back,I ? Out : -Out,0));
    }
    for (const auto& Door:FleetDoors)
    {
        const double Travel=OpenAngle/68.;
        if (HasCargoDoors(FleetVariant))
        {
            const double Side=Door->GetRelativeLocation().Y>0 ? 1. : -1.;
            Door->SetRelativeRotation(FRotator(0,-Side*112.*Travel,0));
            continue;
        }
        // OpenAngle stays in the replicated 0..68 range used for receiving bags.
        const double Pitch=HasTailgate(FleetVariant) ? FMath::RadiansToDegrees(1.56) :
            (IsMotorcycle() || HasDoorParts(FleetVariant)) ? -55. : -40.;
        Door->SetRelativeRotation(FRotator(Pitch*Travel*EngineEnd(),0,0));
    }
}
