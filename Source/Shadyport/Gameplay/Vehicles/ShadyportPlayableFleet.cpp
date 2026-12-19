#include "ShadyportCar.h"
#include "ShadyportFleetMeshes.h"
#include "ShadyportFleetHeight.h"
#include "ShadyportDrivingPose.h"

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
    const FShadyportCarShape Mare[]={{{0,0,0},{ShadyportDriving::HalfLength,ShadyportDriving::HalfWidth,48}}};
    const FShadyportCarShape Bica[]={
        Section(-148,143,82,17,95), Section(138,193,75,17,81), Section(-186,-143,76,17,99),
        Section(-161,53,67,86,127), Section(-148,18,60,124,142)
    };
    const FShadyportCarShape Cais[]={
        Section(-235,184,94,12,105), Section(178,262,85,12,130), Section(-256,-229,89,13,195),
        Section(-244,102,90,100,182), Section(-240,83,78,176,204)
    };
    const FShadyportCarShape Trovao[]={
        Section(-348,349,149,36,154), Section(337,392,112,46,164), Section(-381,-338,115,46,167),
        Section(-351,325,139,145,204), Section(-159,143,108,197,269)
    };
    const FShadyportCarShape Vertice[]={
        Section(-222,218,114,19,104), Section(213,261,106,20,94), Section(-260,-217,107,20,114),
        Section(-219,112,92,98,146), Section(-179,64,84,140,175)
    };
    const FShadyportCarShape Regente[]={
        Section(-221,219,104,17,100), Section(214,281,91,16,88), Section(-281,-216,94,17,104),
        Section(-183,105,87,98,134), Section(-140,47,75,129,156)
    };
    // The studio GT remains at index 0. Garage IDs are stable across travel.
    const FShadyportCarShape Tidal[]={
        Section(-189,190,110,14,87), Section(185,235,96,14,72), Section(-233,-186,100,14,86),
        Section(-137,80,74,85,119), Section(-81,29,60,117,143)
    };
    const FShadyportCarShape Lambo[]={
        Section(-234,-155,94,16,85), Section(-155,145,98,13,80),
        Section(145,235,91,14,61), Section(-110,75,74,79,119)
    };
    const FVariant Variants[]={
        {TEXT("mare"),TEXT("Tidal GT"),TEXT("sea"),ShadyportDriving::VehicleClass::Supercar,183.,Mare},
        {TEXT("bica"),TEXT("Bica"),TEXT("foam"),ShadyportDriving::VehicleClass::Compact,162.70,Bica},
        {TEXT("cais"),TEXT("Wharf"),TEXT("foam"),ShadyportDriving::VehicleClass::Van,231.80,Cais},
        {TEXT("trovao"),TEXT("Thunder"),TEXT("slate"),ShadyportDriving::VehicleClass::OffRoad,357.35,Trovao},
        {TEXT("vertice"),TEXT("Apex"),TEXT("amber"),ShadyportDriving::VehicleClass::SportSUV,236.312,Vertice},
        {TEXT("regente"),TEXT("Regent"),TEXT("foam"),ShadyportDriving::VehicleClass::SportSedan,256.,Regente},
        {TEXT("mare"),TEXT("Tidal GT"),TEXT("sea"),ShadyportDriving::VehicleClass::Supercar,218.,Tidal},
        {TEXT("lambo"),TEXT("Lambo"),TEXT("foam"),ShadyportDriving::VehicleClass::Supercar,235.,Lambo},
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
    return Variant>=0 && Variant<UE_ARRAY_COUNT(Variants) ? Variants[Variant].Label : TEXT("");
}
ShadyportDriving::Tune AShadyportCar::DriveTune() const
{
    const auto Model=Variants[FleetVariant].Class;
    bool Trial=false;
#if !UE_BUILD_SHIPPING
    static const bool Preview=FParse::Param(FCommandLine::Get(),TEXT("FleetBalance"));
    Trial=Preview && GetNetMode()==NM_Standalone;
#endif
    return ShadyportDriving::FleetProfile(Model,FleetVariant,Trial);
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
    return Raised.Shapes[Variant>=0 && Variant<=LastGarageCar ? Variant : 0];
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
    if (Variant<=0 || Variant>=UE_ARRAY_COUNT(Variants) || !FApp::CanEverRender()) return true;
    const auto& Entry=Variants[Variant];
    return ShadyportFleetMeshes::Prepare(Variant,Entry.Slug,Entry.Paint);
}

bool AShadyportCar::SelectFleetCar(int32 Variant)
{
    if (!HasAuthority() || Seats() || FMath::Abs(Speed)>25.f ||
        Variant<0 || Variant>=UE_ARRAY_COUNT(Variants)) return false;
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
    if (Variant<0 || Variant>=UE_ARRAY_COUNT(Variants)) return false;
    TArray<ShadyportFleetMeshes::FPart> Parts;
    const auto& Entry=Variants[Variant];
    // Dedicated and headless instances simulate the same footprint without creating render resources.
    const bool bRender=FleetReady && GetNetMode()!=NM_DedicatedServer && FApp::CanEverRender();
    if (Variant && !ShadyportFleetMeshes::LoadRaised(Variant,Entry.Slug,Entry.Paint,Parts))
    {
        UE_LOG(LogTemp,Error,TEXT("SHADYPORT_FLEET missing or invalid model %s"),Entry.Slug);
        return false;
    }

    TArray<UStaticMesh*> Meshes;
    TArray<TSharedPtr<FShadyportPanelSource>> Sources;
    for (const auto& Part:Parts)
    {
        auto* Mesh=bRender ? ShadyportFleetMeshes::Build(*Part.Geometry,Part.Geometry->Points) : nullptr;
        if (bRender && !Mesh) return false;
        Meshes.Add(Mesh);
        Sources.Add(Part.Geometry);
    }
    TArray<ShadyportFleetMeshes::FPart> Bay;
    if (bRender && Variant && (!ShadyportFleetMeshes::LoadRaised(Variant,*(FString(Entry.Slug)+TEXT("Bay")),Entry.Paint,Bay) || (Bay.Num()!=5 && Bay.Num()!=6 && Bay.Num()!=9))) return false;
    for (auto& Piece:MotorParts) Piece->DestroyComponent();
    MotorParts.Reset();
    ReleaseGTBonnet();
    Bonnet=nullptr;
    HoodPhase=0;
    HoodOpen=false;
    PrepareFleetPanels(Sources);
    FleetOriginal=Meshes.IsEmpty() ? nullptr : Meshes[0];
    for (const auto& Part:FleetParts) Part->DestroyComponent();
    FleetParts.Reset();
    FleetWheels.Reset();
    FleetHubs.Reset();
    TyreSink.Reset();
    DriveMotion={};
    WheelAngles.Reset();
    WheelLastYaw=GetActorRotation().Yaw;
    FleetDoors.Reset();
    DoorOccupied[0]=DoorOccupied[1]=false;
    DoorTime[0]=DoorTime[1]=0.f;
    DoorRiders=0;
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
    if (bRender && !ShadyportDrivingPose::HasProfile(Variant)) SteeringWheel->SetStaticMesh(nullptr);
    else if (bRender)
    {
        const auto Fit=ShadyportDrivingPose::Fit(Variant);
        SteeringWheel->SetStaticMesh(ShadyportFleetMeshes::BuildSteering(Variant,Parts));
        SteeringWheel->SetRelativeLocation(FVector(Fit.RimX,Fit.Y,Fit.RimZ+59.));
        SteeringWheel->SetRelativeRotation(ShadyportDrivingPose::WheelRotation(Variant,SteeringPose()));
    }
    if (!Variant) VisibleIntegrity=255;
    Body->SetVisibility(!Variant);
    if (Lenses) Lenses->SetVisibility(!Variant);
    if (Lid) Lid->SetVisibility(!Variant);
    for (const auto& Wheel:Wheels) Wheel->SetVisibility(!Variant);

    for (const auto& Part:Parts)
    {
        auto* Component=NewObject<UStaticMeshComponent>(this);
        Component->SetupAttachment(Body);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetStaticMesh(Meshes[FleetParts.Num()]);
        Component->SetRelativeLocation(Part.Offset+FVector(0,0,-14));
        Component->RegisterComponent();
        FleetParts.Add(Component);
        const FString Name=Part.Name.ToString();
        if (Name.StartsWith(TEXT("Roda_")))
        {
            FleetWheels.Add(Component);
            FleetHubs.Add(Component->GetRelativeLocation());
        }
        if (Name=="Boot") FleetDoors.Add(Component);
        if (Name=="Hood") Bonnet=Component;
        if (Name.StartsWith(TEXT("Porta_"))) FleetDoors.Add(Component);
    }
    for (const auto& Part:Bay)
    {
        auto* Piece=NewObject<UStaticMeshComponent>(this);
        Piece->SetupAttachment(Body);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetStaticMesh(ShadyportFleetMeshes::Build(*Part.Geometry,Part.Geometry->Points));
        const int32 Index=MotorParts.Num();
        const FVector Origin=Part.Offset+FVector(0,0,-14);
        if (Index<5) HoodAnchors[Index]=Origin;
        if (Part.Name=="Boot") FleetDoors.Add(Piece);
        // Keep the upper strut mount in the moving hatch frame, the lower one in body space.
        if (Index>=5 && Part.Name.ToString().StartsWith(TEXT("shaft")) && FleetDoors.Num()==1)
        {
            Piece->SetupAttachment(FleetDoors[0]);
            Piece->SetRelativeLocation(Origin-FleetDoors[0]->GetRelativeLocation());
        }
        else Piece->SetRelativeLocation(Origin);
        Piece->RegisterComponent();
        MotorParts.Add(Piece);
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("FleetBalance")))
    {
        const auto Balance=ShadyportDriving::PreviewProfile(Entry.Class);
        UE_LOG(LogTemp,Display,TEXT("FLEET_BALANCE %s front=%.2f height=%.2f inertia=%.2f"),Entry.Slug,Balance.FrontShare,Balance.CentreHeight,Balance.YawInertia);
    }
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FLEET selected=%s wheels=%d doors=%d length=%.0f width=%.0f speed=%.0f net=%d"),
        Entry.Slug,FleetWheels.Num(),FleetDoors.Num(),Extent.X*2,Extent.Y*2,ShadyportDriving::Profile(Entry.Class).ForwardSpeed,int32(GetNetMode()));
    return true;
}

void AShadyportCar::MoveFleetParts(float Dt)
{
    const double Heading=GetActorRotation().Yaw;
    const double DeltaYaw=FMath::DegreesToRadians(FRotator::NormalizeAxis(Heading-WheelLastYaw));
    WheelLastYaw=Heading;
    WheelAngles.SetNumZeroed(FleetWheels.Num());
    for (int32 Index=0;Index<FleetWheels.Num();++Index)
    {
        const auto& Wheel=FleetWheels[Index];
        const FVector Hub=WheelHub(Index);
        const bool bFront=Hub.X>0;
        const double Steer=bFront ? (Speed==0 ? Handwheel : Rack)*.54 : 0.;
        const double RadiusCm=FMath::Max(15.,Hub.Z+14.-TyreSink[Index]);
        // Project chassis translation and rotation onto this tyre's rolling direction.
        const double Travel=Speed*Dt*FMath::Cos(FMath::DegreesToRadians(double(Slip))-Steer)
            +DeltaYaw*(Hub.X*FMath::Sin(Steer)-Hub.Y*FMath::Cos(Steer));
        double& Pitch=WheelAngles[Index];
        if ((bFront || !bRearLocked) && Speed!=0)
            Pitch=FMath::Fmod(Pitch-FMath::RadiansToDegrees(Travel/RadiusCm),360.);
        Wheel->SetRelativeLocationAndRotation(Hub+FVector(0,0,TyreLift[Index]),FRotator(Pitch,FMath::RadiansToDegrees(Steer),0));
    }
    // The last two shell pieces pivot at the A pillars. Occupancy replicates
    // independently of the boot, so each client can play the entry/exit cycle.
    if (FleetVariant==7 && FleetParts.Num()==8)
    {
        const bool Occupied[]={Occupant(0)!=nullptr,Occupant(1)!=nullptr};
        // Changing seat inside the cabin opens no door.
        const int32 Riders=int32(Occupied[0])+int32(Occupied[1]);
        const bool bDoorUsed=Riders!=DoorRiders;
        DoorRiders=Riders;
        for (int32 I=0;I<2;++I)
        {
            if (bDoorUsed && Occupied[I]!=DoorOccupied[I]) DoorTime[I]=1.f;
            DoorOccupied[I]=Occupied[I];
            DoorTime[I]=FMath::Max(0.f,DoorTime[I]-Dt);
            const float Lift=FMath::Sin(PI*DoorTime[I]);
            FleetParts[6+I]->SetRelativeRotation(FRotator(-56.*Lift*Lift,(I ? -1. : 1.)*12.*Lift,0));
        }
    }
    for (const auto& Door:FleetDoors)
    {
        const double Travel=OpenAngle/68.;
        if (FleetVariant==2)
        {
            const double Side=Door->GetRelativeLocation().Y>0 ? 1. : -1.;
            Door->SetRelativeRotation(FRotator(0,-Side*112.*Travel,0));
            continue;
        }
        // OpenAngle stays in the replicated 0..68 range used for receiving bags.
        const double Pitch=FleetVariant==3 ? FMath::RadiansToDegrees(1.56) : FleetVariant==6 ? -35. : -40.;
        const FQuat Swing=FRotator(Pitch*Travel,0,0).Quaternion();
        Door->SetRelativeRotation(Swing);
        if (MotorParts.Num()!=9) continue;
        for (int32 I=5;I<9;I+=2)
        {
            auto* Sleeve=MotorParts[I].Get();
            auto* Rod=MotorParts[I+1].Get();
            const FVector Offset=Door->GetRelativeLocation()-Sleeve->GetRelativeLocation();
            const FVector Tip=Rod->GetRelativeLocation();
            const FQuat Align=FQuat::FindBetweenNormals((Offset+Tip).GetSafeNormal(),(Offset+Swing.RotateVector(Tip)).GetSafeNormal());
            Sleeve->SetRelativeRotation(Align);
            Rod->SetRelativeRotation(Swing.Inverse()*Align);
        }
    }
}
