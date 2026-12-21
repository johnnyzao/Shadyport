#include "ShadyportCar.h"
#include "ShadyportBike.h"
#include "ShadyportFleetMeshes.h"
#include "ShadyportFleetHeight.h"
#include "ShadyportDrivingPose.h"
#include "ShadyportSideDoors.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"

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
    const FShadyportCarShape Bica[]={
        Section(-148,143,82,17,95), Section(138,193,75,17,81), Section(-186,-143,76,17,99),
        Section(-161,53,67,86,127), Section(-148,18,60,124,142)
    };
    const FShadyportCarShape WharfShape[]={
        Section(-235,184,94,12,105), Section(178,262,85,12,130), Section(-256,-229,89,13,195),
        Section(-244,102,90,100,182), Section(-240,83,78,176,204)
    };
    const FShadyportCarShape ThunderShape[]={
        Section(-348,349,149,36,154), Section(337,392,112,46,164), Section(-381,-338,115,46,167),
        Section(-351,325,139,145,204), Section(-159,143,108,197,269)
    };
    const FShadyportCarShape ApexShape[]={
        Section(-222,218,114,19,104), Section(213,261,106,20,94), Section(-260,-217,107,20,114),
        Section(-219,112,92,98,146), Section(-179,64,84,140,175)
    };
    const FShadyportCarShape RegentShape[]={
        Section(-221,219,104,17,100), Section(214,281,91,16,88), Section(-281,-216,94,17,104),
        Section(-183,105,87,98,134), Section(-140,47,75,129,156)
    };
    const FShadyportCarShape Tidal[]={
        Section(-189,190,110,14,87), Section(185,235,96,14,72), Section(-233,-186,100,14,86),
        Section(-137,80,74,85,119), Section(-81,29,60,117,143)
    };
    const FShadyportCarShape Urus[]={
        Section(-216,211,100.8,16,96), Section(205,255.6,92,17,82), Section(-255.6,-211,94,18,106),
        Section(-218,101,86,94,132), Section(-157,47,73,129,161)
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
        {}, // Retired ID
        {TEXT("bica"),TEXT("Bica"),TEXT("foam"),ShadyportDriving::VehicleClass::Compact,162.70,Bica},
        {TEXT("wharf"),TEXT("Wharf"),TEXT("foam"),ShadyportDriving::VehicleClass::Van,231.80,WharfShape},
        {TEXT("thunder"),TEXT("Thunder"),TEXT("slate"),ShadyportDriving::VehicleClass::OffRoad,357.35,ThunderShape},
        {TEXT("apex"),TEXT("Apex"),TEXT("amber"),ShadyportDriving::VehicleClass::SportSUV,236.312,ApexShape},
        {TEXT("regent"),TEXT("Regent"),TEXT("foam"),ShadyportDriving::VehicleClass::SportSedan,256.,RegentShape},
        {TEXT("tide"),TEXT("Tidal GT"),TEXT("sea"),ShadyportDriving::VehicleClass::Supercar,218.,Tidal},
        {TEXT("lambo"),TEXT("Lambo"),TEXT("foam"),ShadyportDriving::VehicleClass::Supercar,-235.,Lambo},
        {TEXT("wind"),TEXT("Wind RS"),TEXT("foam"),ShadyportDriving::VehicleClass::TouringBike,90.,WindShape},
        {TEXT("spark"),TEXT("Spark 600"),TEXT("slate"),ShadyportDriving::VehicleClass::StreetBike,86.,SparkShape},
        {TEXT("urus"),TEXT("Urus"),TEXT("foam"),ShadyportDriving::VehicleClass::SportSUV,235.,Urus},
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
static TAutoConsoleVariable<int32> BicaDriftMode(TEXT("Shadyport.BicaDrift"),0,
    TEXT("Standalone Bica drift comparison: 0 approved, 1 experimental."));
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
    if (Variant==1 && Mode==NM_Standalone && BicaDriftMode.GetValueOnGameThread()==1)
    {
        Tune.ProgressiveDrift=true;
        Tune.DriftCarry=.38f;
    }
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
    if (Variant && !ShadyportFleetMeshes::LoadRaised(Variant,Entry.Slug,Entry.Paint,Parts))
    {
        UE_LOG(LogTemp,Error,TEXT("SHADYPORT_FLEET missing or invalid model %s"),Entry.Slug);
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
    if (bRender && Variant && (Variant<=LastFourWheelVariant || Variant==UrusVariant) && (!ShadyportFleetMeshes::LoadRaised(Variant,*(FString(Entry.Slug)+TEXT("Bay")),Entry.Paint,Bay) || (Bay.Num()!=5 && Bay.Num()!=6 && Bay.Num()!=9))) return false;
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
    for (auto& Caliper:FleetBrakes) Caliper->DestroyComponent();
    FleetBrakes.Reset();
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
    if (bRender && ((Variant>LastFourWheelVariant && Variant!=UrusVariant) || !ShadyportDrivingPose::HasProfile(Variant))) SteeringWheel->SetStaticMesh(nullptr);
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
        if (Variant==UrusVariant) Component->ComponentTags.Add(Part.Name);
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
        if (Name=="Hood")
        {
            if (BootDistance<0.) FleetDoors.Add(Component);
            else Bonnet=Component;
        }
        if (Name.StartsWith(TEXT("Porta_"))) FleetDoors.Add(Component);
    }
    if (bRender && !Parts.IsEmpty())
    {
        const auto& Brakes=Parts[0].Geometry->Brakes;
        for (int32 I=0;I<Brakes.Num();++I)
        {
            auto* Caliper=NewObject<UStaticMeshComponent>(this);
            Caliper->SetupAttachment(Body);
            Caliper->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Caliper->SetCanEverAffectNavigation(false);
            Caliper->SetStaticMesh(ShadyportFleetMeshes::Build(*Brakes[I],Brakes[I]->Points));
            Caliper->SetRelativeLocation(FleetHubs[I]);
            Caliper->RegisterComponent();
            FleetBrakes.Add(Caliper);
        }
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
        if (Variant==UrusVariant) Piece->ComponentTags.Add(Part.Name);
        if (Part.Name=="Boot")
        {
            if (BootDistance<0.) Bonnet=Piece;
            else FleetDoors.Add(Piece);
        }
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
    PrepareFleetPanels(Sources);
    // Prepare the moving panels during TestZone delivery, before the first interaction.
    // City traffic builds them on demand so parked cars do not retain extra meshes.
    if (bRender && Variant >= 1 && Variant <= 6 && GetWorld()->GetMapName().EndsWith(TEXT("TestZone")))
    {
        SideDoorVisual = MakeShared<FShadyportSideDoors>();
        if (!SideDoorVisual->Build(Variant,*Body,FleetParts)) ResetSideDoors();
    }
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
        if (FleetBrakes.IsValidIndex(Index))
            FleetBrakes[Index]->SetRelativeLocationAndRotation(Centre,FRotator(0,Yaw,0));
    }
    if (FleetVariant==UrusVariant && FleetParts.Num()==11)
    {
        const bool Occupied[]={Occupant(0)!=nullptr,Occupant(1)!=nullptr,Occupant(2)!=nullptr};
        const int32 Riders=int32(Occupied[0])+int32(Occupied[1])+int32(Occupied[2]);
        // The rear passenger sits on the right, with a second hinge for left-side access.
        for (int32 I=0;I<3;++I)
        {
            if (Riders!=DoorRiders && Occupied[I]!=DoorOccupied[I]) DoorTime[I]=1.f;
            DoorOccupied[I]=Occupied[I];
            DoorTime[I]=FMath::Max(0.f,DoorTime[I]-Dt);
            const float Swing=FMath::Sin(PI*DoorTime[I]);
            const bool Left=I==0 || (I==2 && bRearAccessLeft);
            if (I==2) FleetParts[Left ? 9 : 8]->SetRelativeRotation(FRotator::ZeroRotator);
            FleetParts[I==2 ? (Left ? 8 : 9) : 6+I]->SetRelativeRotation(FRotator(0,(Left ? 60. : -60.)*Swing*Swing,0));
        }
        DoorRiders=Riders;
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
        const double Pitch=(IsMotorcycle() || FleetVariant==UrusVariant) ? -55. :
            FleetVariant==3 ? FMath::RadiansToDegrees(1.56) : FleetVariant==6 ? -35. : -40.;
        const FQuat Swing=FRotator(Pitch*Travel*EngineEnd(),0,0).Quaternion();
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
