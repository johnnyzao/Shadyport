#include "ShadyportBunker.h"
#include "ShadyportFarmRules.h"
#include "ShadyportSfx.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"

namespace
{
    constexpr auto Concrete=TEXT("/Game/Shadyport/Environments/Studies/KnollPolyHaven/M_Knoll_Concrete_PH");
    constexpr auto Steel=TEXT("/Game/Shadyport/Environments/Studies/KnollPolyHaven/M_Knoll_Iron_PH");
    constexpr auto Dark=TEXT("/Game/Shadyport/Art/Clay/M_ink");
    constexpr auto Salt=TEXT("/Game/Shadyport/Art/Clay/M_ivory");
    constexpr auto Cobalt=TEXT("/Game/Shadyport/Art/Clay/M_petrol");
    constexpr auto Rubber=TEXT("/Game/Shadyport/Environments/Farm/Farm_Rubber");
    constexpr auto Zinc=TEXT("/Game/Shadyport/Environments/Farm/Farm_Zinc");
    constexpr auto Brass=TEXT("/Game/Shadyport/Environments/Farm/Farm_Brass");
    constexpr auto Cube=TEXT("/Engine/BasicShapes/Cube");
    constexpr auto Cylinder=TEXT("/Engine/BasicShapes/Cylinder");

    AActor* Group(UWorld& World,FVector Origin,const TCHAR* Tag)
    {
        auto* Actor=World.SpawnActor<AActor>();
        if (!Actor) return nullptr;
        Actor->Tags.Add(FName(Tag));
        auto* Root=NewObject<USceneComponent>(Actor);
        Actor->SetRootComponent(Root);
        Root->SetMobility(EComponentMobility::Static);
        Root->SetWorldLocation(Origin);
        Root->RegisterComponent();
        return Actor;
    }

    UStaticMesh* FarmMesh(const TCHAR* Name)
    {
        const FString Path=FString(TEXT("/Game/Shadyport/Environments/Farm/"))+Name;
        if (FPackageName::DoesPackageExist(Path)) return LoadObject<UStaticMesh>(nullptr,*Path);
        UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_BASEMENT missing %s"),*Path);
        return nullptr;
    }

    // Batch the repeated details by mesh/material. Collision belongs to simple
    // independent boxes, never to the slats, cables, foliage or imported LODs.
    struct FAssembly
    {
        AActor* Actor;
        TMap<FString,UInstancedStaticMeshComponent*> Batches;
        explicit FAssembly(AActor* Owner): Actor(Owner) {}

        UInstancedStaticMeshComponent* Batch(const FString& Key,UStaticMesh* Mesh,const TCHAR* Surface=nullptr)
        {
            if (auto* Found=Batches.FindRef(Key)) return Found;
            auto* Parts=NewObject<UInstancedStaticMeshComponent>(Actor);
            Parts->SetupAttachment(Actor->GetRootComponent());
            Parts->SetStaticMesh(Mesh);
            Parts->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Parts->SetGenerateOverlapEvents(false);
            Parts->SetCanEverAffectNavigation(false);
            if (Surface)
                if (auto* Material=LoadObject<UMaterialInterface>(nullptr,Surface)) Parts->SetMaterial(0,Material);
            Parts->RegisterComponent();
            Batches.Add(Key,Parts);
            return Parts;
        }

        void Block(FVector At,FVector Size)
        {
            auto* Box=NewObject<UBoxComponent>(Actor);
            Box->SetupAttachment(Actor->GetRootComponent());
            Box->SetMobility(EComponentMobility::Static);
            Box->SetRelativeLocation(At);
            Box->SetBoxExtent(Size*.5);
            Box->SetGenerateOverlapEvents(false);
            Box->SetCollisionProfileName(TEXT("BlockAll"));
            Box->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
            Box->SetCanEverAffectNavigation(false);
            Box->RegisterComponent();
        }

        void Box(FVector At,FVector Size,const TCHAR* Material,bool Solid=false,FRotator Angle=FRotator::ZeroRotator)
        {
            auto* Parts=Batches.FindRef(Material);
            if (!Parts) Parts=Batch(Material,LoadObject<UStaticMesh>(nullptr,Cube),Material);
            Parts->AddInstance(FTransform(Angle,At,Size/100.));
            if (Solid) Block(At,Size);
        }

        void Tube(FVector A,FVector B,double Diameter,const TCHAR* Material=Steel)
        {
            const FString Key=FString(TEXT("pipe"))+Material;
            auto* Parts=Batches.FindRef(Key);
            if (!Parts) Parts=Batch(Key,LoadObject<UStaticMesh>(nullptr,Cylinder),Material);
            const FVector Delta=B-A;
            const FQuat Angle=FQuat::FindBetweenNormals(FVector::UpVector,Delta.GetSafeNormal());
            Parts->AddInstance(FTransform(Angle,(A+B)*.5,FVector(Diameter,Diameter,Delta.Size()+.3)/100.));
        }

        // Development before import: keep every interaction physically locatable.
        void Furniture(const TCHAR* Name,FVector At,double Yaw,FVector Size)
        {
            const FString Key=FString(TEXT("SM_"))+Name;
            auto* Parts=Batches.FindRef(Key);
            if (!Parts) Parts=Batch(Key,FarmMesh(*Key));
            if (Parts->GetStaticMesh()) Parts->AddInstance(FTransform(FRotator(0,Yaw,0),At));
            else Box(At+FVector(0,0,Size.Z*.5),Size,Steel,false,FRotator(0,Yaw,0));
        }

        void Spot(FVector At,FVector Aim,FLinearColor Color,float Power,float Cone,bool Shadow=false)
        {
            auto* Light=NewObject<USpotLightComponent>(Actor);
            Light->SetupAttachment(Actor->GetRootComponent());
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetRelativeLocationAndRotation(At,(Aim-At).Rotation());
            Light->SetIntensityUnits(ELightUnits::Candelas);
            Light->SetIntensity(Power);
            Light->SetLightColor(Color);
            Light->SetAttenuationRadius(FVector::Distance(At,Aim)+240.f);
            Light->SetOuterConeAngle(Cone);
            Light->SetInnerConeAngle(Cone*.32f);
            Light->SetSourceRadius(9.f);
            Light->SetCastShadows(Shadow);
            Light->SetVolumetricScatteringIntensity(Shadow ? 1.2f : .16f);
            Light->RegisterComponent();
        }

        void Loop(const TCHAR* Name,FVector At,float Volume,float Pitch,float Cutoff)
        {
            if (!ShadyportSfx::CanPlay(Actor->GetWorld())) return;
            if (auto* Sound=ShadyportSfx::Load(Name))
            {
                auto* Audio=NewObject<UAudioComponent>(Actor);
                Audio->SetupAttachment(Actor->GetRootComponent());
                Audio->SetRelativeLocation(At);
                Audio->bAutoActivate=false;
                Audio->bStopWhenOwnerDestroyed=true;
                Audio->SetSound(Sound);
                Audio->bOverrideAttenuation=true;
                Audio->AttenuationOverrides.bAttenuate=true;
                Audio->AttenuationOverrides.bSpatialize=true;
                Audio->AttenuationOverrides.AttenuationShapeExtents=FVector(170,0,0);
                Audio->AttenuationOverrides.FalloffDistance=1250.f;
                Audio->SetPitchMultiplier(Pitch);
                Audio->SetVolumeMultiplier(Volume);
                Audio->SetLowPassFilterEnabled(true);
                Audio->SetLowPassFilterFrequency(Cutoff);
                Audio->RegisterComponent();
                Audio->Play();
            }
        }
    };

    // Place on a support even when the mesh pivot is a grip or an off-centre socket.
    void Display(FAssembly& Grouping,const FString& Path,FVector Support,double Yaw,double MaxSpan)
    {
        auto* Parts=Grouping.Batches.FindRef(Path);
        if (!Parts) Parts=Grouping.Batch(Path,LoadObject<UStaticMesh>(nullptr,*Path));
        if (!Parts->GetStaticMesh()) return;
        const FBox Bounds=Parts->GetStaticMesh()->GetBoundingBox();
        const double Scale=MaxSpan/FMath::Max(1.,Bounds.GetSize().GetMax());
        const FRotator Rotation(0,Yaw,0);
        FVector Foot=Bounds.GetCenter();
        Foot.Z=Bounds.Min.Z;
        Parts->AddInstance(FTransform(Rotation,Support-Rotation.RotateVector(Foot*Scale),FVector(Scale)));
    }

    FString PartPath(int Index)
    {
        static constexpr const TCHAR* Names[]={TEXT("Buoy"),TEXT("LighthouseKeeper"),TEXT("Astrolabe"),
            TEXT("DocksideWrap"),TEXT("DoubleStow"),TEXT("Sunset"),TEXT("Seashell"),TEXT("Backwash"),TEXT("LowMist")};
        static_assert(UE_ARRAY_COUNT(Names)==ShadyportFarm::PartCount);
        return FString(TEXT("/Game/Shadyport/Shipyard/Accessories/SM_"))+Names[Index];
    }
}

using namespace ShadyportFarm;

void FShadyportBunker::BuildEntrance(UWorld& World)
{
#if !UE_BUILD_SHIPPING
    FParse::Value(FCommandLine::Get(),TEXT("FarmLook="),Layout.Look);
    Layout.Look=FMath::Clamp(Layout.Look,1,5);
#endif
    Entrance=Group(World,Layout.Hatch(),TEXT("FarmHatch"));
    if (!Entrance.IsValid()) return;
    FAssembly Art(Entrance.Get());
    Art.Box({0,0,2},{176,148,4},Dark,true);
    Art.Box({0,0,4},{164,136,3},Steel);
    for (int Side : {-1,1})
    {
        Art.Box({0,Side*32.,6},{148,62,3},Cobalt);
        Art.Box({0,Side*16.,10},{35,4,4},Steel);
        for (int Hinge : {-1,1})
        {
            Art.Box({Hinge*16.,Side*16.,8},{4,4,5},Steel);
            Art.Tube({Hinge*40.-12,Side*65.,7},{Hinge*40.+12,Side*65.,7},6);
            Art.Box({Hinge*74.,Side*55.,8},{3,14,1},Salt);
        }
    }
}

void FShadyportBunker::BuildRoom(UWorld& World)
{
    Room=Group(World,Layout.Floor(),TEXT("FarmRoom"));
    if (!Room.IsValid()) return;
    FAssembly Art(Room.Get());
    Art.Box({0,0,-15},{1860,1260,30},Concrete,true);
    Art.Box({0,0,365},{1860,1260,30},Concrete,true);
    for (int Side : {-1,1})
    {
        Art.Box({Side*915.,0,175},{30,1200,350},Concrete,true);
        Art.Box({0,Side*615.,175},{1860,30,350},Concrete,true);
        Art.Box({0,Side*599.,18},{1800,2,36},Steel);
        Art.Box({Side*899.,0,18},{2,1200,36},Steel);
        Art.Box({0,Side*598.,128},{1800,3,9},Cobalt);
        // Expansion joints and bolted cable trays break up the long concrete pours.
        for (int Joint=-3;Joint<=3;++Joint)
        {
            const double X=Joint*240.;
            Art.Box({X,Side*599.,190},{1.4,1.8,305},Rubber);
            Art.Box({X,Side*593.,249},{12,10,38},Zinc);
            for (double Z : {239.,259.})
                Art.Tube({X,Side*588.,Z},{X,Side*585.,Z},4,Brass);
        }
        for (double Z : {239.,259.})
            Art.Tube({-898,Side*582.,Z},{898,Side*582.,Z},6,Zinc);
        for (int Bay : {-1,1})
        {
            const double X=Bay*560.;
            Art.Box({X,Side*573.,175},{54,54,350},Concrete,true);
            Art.Box({X,Side*545.,53},{54,3,106},Cobalt);
            Art.Box({X,Side*543.,106},{54,2,5},Salt);
            Art.Box({X,0,332},{52,1200,36},Concrete);
        }
        for (int Line=0;Line<3;++Line)
        {
            const double Y=Side*(470.+Line*23);
            Art.Tube({-900,Y,298},{900,Y,298},Line ? 10 : 18,Line==2 ? Cobalt : Steel);
            for (int Bay=-3;Bay<=3;++Bay)
                Art.Tube({Bay*220.-3,Y,298},{Bay*220.+3,Y,298},Line ? 14 : 22,Dark);
        }
        for (int Bay=-2;Bay<2;++Bay)
        {
            FVector Last(Bay*400.,Side*385.,335);
            for (int Segment=1;Segment<=8;++Segment)
            {
                const double T=Segment/8.;
                FVector Next(Bay*400.+400.*T,Side*385.,335.-190.*T*(1.-T));
                Art.Tube(Last,Next,2.4,Dark);
                Last=Next;
            }
        }
    }

    // Low landing with three traversable risers, aligned with the return hatch.
    Art.Box({-770,0,30},{260,205,60},Steel,true);
    for (int I=0;I<3;++I)
    {
        const double H=45.-15.*I;
        Art.Box({-625.+30.*I,0,H*.5},{30,205,H},Steel,true);
        Art.Box({-612.+30.*I,0,H+.3},{4,201,.6},Salt);
    }
    Art.Box({-896,0,185},{8,166,240},Dark);
    Art.Box({-891,0,178},{4,145,220},Cobalt);
    for (int I=0;I<7;++I) Art.Box({-886,0,94.+I*27},{6,75,4},Steel);
    Art.Box({-880,0,302},{20,112,8},Salt);
    // Fixed exposure in Menu. Keep the landing source out of the shoulder camera.
    const int Look=Layout.Look-1;
    constexpr float Back[]={24,14,32,18,28};
    constexpr float Workshop[]={30,19,24,38,21};
    const FLinearColor Ice(.49f,.73f,1.f),Amber(1.f,.56f,.27f);
    Art.Spot({-695,222,295},{-595,15,62},Ice,4,48);
    Art.Spot({-737,310,210},Layout.Panel()+FVector(0,0,65),Ice,6,36);
    for (const FVector& Rack : {Layout.Shelf(),Layout.Locker()})
    {
        Art.Box(Rack+FVector(-60,0,343),{20,122,14},Rubber);
        Art.Box(Rack+FVector(-60,0,335),{12,110,2},Salt);
        Art.Spot(Rack+FVector(-155,0,306),Rack+FVector(0,0,83),
            (Look==2 || Look==4) ? Ice : Amber,Back[Look],39);
    }
    Art.Spot(Layout.Guns()+FVector(0,165,274),Layout.Guns()+FVector(0,0,110),
        Ice,Workshop[Look],44,true);
    // The Menu level can already own a fog actor. Never replace its settings.
    bool HasFog=false;
    for (TActorIterator<AActor> It(&World);It;++It)
        if (It->FindComponentByClass<UExponentialHeightFogComponent>()) { HasFog=true; break; }
    if (!HasFog)
    {
        auto* Haze=NewObject<UExponentialHeightFogComponent>(Room.Get());
        Haze->SetupAttachment(Room->GetRootComponent());
        Haze->SetFogDensity(.018f);
        Haze->SetFogHeightFalloff(.12f);
        Haze->SetVolumetricFog(true);
        Haze->SetVolumetricFogDistance(2350.f);
        Haze->SetVolumetricFogExtinctionScale(2.f);
        Haze->RegisterComponent();
    }
    Art.Loop(TEXT("EngineLoop"),Layout.Panel()+FVector(0,0,90),.016f,.53f,145);
    Art.Loop(TEXT("SFX_Harbour"),{-845,0,230},.046f,.92f,480);
}

void FShadyportBunker::LeaveRoom()
{
    for (auto* Item : {&Stock,&Fixtures,&Room})
    {
        if (Item->IsValid()) Item->Get()->Destroy();
        Item->Reset();
    }
    Rotors.Reset();
}

void FShadyportBunker::Refresh(UWorld& World,const State& Farm)
{
    if (!Room.IsValid()) return;
    const bool Strong=Farm.Upgrades[1]!=0,Air=Farm.Upgrades[2]!=0,Water=Farm.Upgrades[3]!=0,Large=Farm.Upgrades[5]!=0;
    int32 Key=0;
    for (int Level : Farm.Upgrades) Key=Key*3+Level;
    if (Key!=Structure || !Fixtures.IsValid())
    {
        if (Fixtures.IsValid()) Fixtures->Destroy();
        Fixtures=Group(World,Layout.Floor(),TEXT("FarmFixtures"));
        if (!Fixtures.IsValid()) return;
        FAssembly Art(Fixtures.Get());
        Structure=Key;
        Stages=MAX_uint64;
        Rotors.Reset();
        for (auto& Batch : Plants) Batch.Reset();

        const float Intensity=Strong ? 1.65f : 1.f;
        constexpr float Balance[]={.46f,.72f,.24f,.6f,.37f};
        const float Pink=Balance[Layout.Look-1];
        const FLinearColor Warm(1,.75f,.52f),Cold(.74f,.85f,1);
        for (int Row=0;Row<3;++Row)
        {
            const FVector Base=Layout.Table(Row);
            if (Row*4>=PotCount(Farm))
            {
                for (int I=0;I<4;++I)
                {
                    const FVector Mark=Layout.Plant(Row*4+I)-FVector(0,0,79.7);
                    for (int Side : {-1,1})
                    {
                        Art.Box(Mark+FVector(0,Side*22.,0),{44,2,.4},Salt);
                        Art.Box(Mark+FVector(Side*22.,0,0),{2,46,.4},Salt);
                    }
                }
                continue;
            }
            Art.Furniture(TEXT("Table"),Base,90,{240,90,80});
            Art.Block(Base+FVector(0,0,40),{90,240,80});
            Art.Furniture(Strong ? TEXT("LightPlus") : TEXT("Light"),Base+FVector(0,0,230),90,
                Strong ? FVector(218,72,12) : FVector(170,40,12));
            Art.Box(Base+FVector(0,0,343),{46,230,14},Steel);
            const int Side=Row==1 ? -1 : 1;
            const FVector Stand=Base+FVector(0,Side*155.,0);
            Art.Furniture(TEXT("Tripod"),Stand,Side==1 ? 180 : 0,{34,34,218});
            Art.Block(Stand+FVector(0,0,107),{58,59,214});
            const FVector Lamp=Stand+FVector(0,-Side*12.,214);
            Art.Spot(Lamp,Base+FVector(0,Side*30.,105),{1,.12f,.44f},Intensity*Pink*22,39);
            Art.Spot(Base+FVector(0,-Side*46.,225),Base+FVector(0,-Side*20.,80),
                Layout.Look==3 || Layout.Look==5 ? Cold : Warm,Intensity*(1.f-Pink*.5f)*10,54,true);
            if (Water)
            {
                Art.Furniture(TEXT("Irrigation"),Base,-90,{230,4,4});
                const FVector Inlet=Base+FVector(-37,-112,85);
                Art.Tube(Inlet,Inlet+FVector(0,0,226),4,Cobalt);
                Art.Tube(Inlet+FVector(0,0,226),{Inlet.X,-345,311},4,Cobalt);
            }
        }
        if (Water)
        {
            const FVector Tank(-740,-510,0);
            Art.Furniture(TEXT("Tank"),Tank,0,{60,67,136});
            Art.Block(Tank+FVector(0,0,68),{60,67,136});
            Art.Tube(Tank+FVector(0,0,118),{-740,-510,311},6,Cobalt);
            Art.Tube({-740,-510,311},{-740,-345,311},6,Cobalt);
            Art.Tube({-740,-345,311},{Layout.Table(Farm.Upgrades[0]==2 ? 2 : 0).X-37,-345,311},6,Cobalt);
        }
        if (Air)
        {
            for (int Side : {-1,1})
            {
                const FVector Hub(Side*733.,548,215);
                Art.Furniture(TEXT("Vent"),Hub,180,{83,50,83});
                Art.Tube(Hub+FVector(0,24,30),Hub+FVector(0,24,135),31);
                if (auto* Mesh=FarmMesh(TEXT("SM_Rotor")))
                {
                    auto* Fan=NewObject<UStaticMeshComponent>(Fixtures.Get());
                    Fan->SetupAttachment(Fixtures->GetRootComponent());
                    Fan->SetMobility(EComponentMobility::Movable);
                    Fan->SetStaticMesh(Mesh);
                    Fan->SetRelativeLocationAndRotation(Hub,FRotator(0,180,0));
                    Fan->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                    Fan->SetCastShadow(false);
                    Fan->RegisterComponent();
                    Rotors.Add(Fan);
                }
            }
            Art.Loop(TEXT("EngineLoop"),{733,548,215},.027f,.74f,310);
        }

        for (int I=0;I<=Farm.Upgrades[4];++I)
        {
            const FVector Bench=Layout.Bench(I);
            Art.Furniture(TEXT("Process"),Bench,180,{200,80,90});
            Art.Block(Bench+FVector(0,0,46),{200,80,92});
            Art.Spot(Bench+FVector(0,-90,242),Bench+FVector(0,0,90),Layout.Look==3 ? Cold : Warm,Layout.Look==5 ? 15 : 10,48);
        }
        // Imported FBX fronts face +Y. The vise is at local (+40,+12,112).
        Art.Furniture(TEXT("Guns"),Layout.Guns(),0,{200,80,90});
        Art.Block(Layout.Guns()+FVector(0,0,46),{200,80,92});
        Art.Block(Layout.Guns()+FVector(0,-34,139),{200,12,94});
        const double Width=Large ? 220. : 140.;
        Art.Furniture(Large ? TEXT("ShelfPlus") : TEXT("Shelf"),Layout.Shelf(),90,{Width,50,180});
        Art.Block(Layout.Shelf()+FVector(0,0,90),{51,Width,180});
        Art.Furniture(TEXT("Locker"),Layout.Locker(),90,{120,50,180});
        Art.Block(Layout.Locker()+FVector(0,0,90),{51,120,180});
        Art.Furniture(TEXT("Panel"),Layout.Panel(),-90,{80,25,120});
        Art.Block(Layout.Panel()+FVector(0,0,60),{25,80,120});
        Art.Tube(Layout.Panel()+FVector(0,0,116),Layout.Panel()+FVector(0,0,350),8,Dark);
    }

    // Only the six plant meshes change during a growth cycle. Reuse their ISMs.
    uint64 Next=0;
    for (int I=0;I<PotCount(Farm);++I) Next|=uint64(PlantStage(Farm,I))<<(3*I);
    if (Next!=Stages)
    {
        Stages=Next;
        for (auto& Batch : Plants) if (Batch.IsValid()) Batch->ClearInstances();
        FAssembly Art(Fixtures.Get());
        constexpr const TCHAR* Names[]={TEXT("Empty"),TEXT("Cutting"),TEXT("Young"),TEXT("Ready"),TEXT("Harvested"),TEXT("Dry")};
        for (int I=0;I<PotCount(Farm);++I)
        {
            const int Stage=int(PlantStage(Farm,I));
            auto& Batch=Plants[Stage];
            if (!Batch.IsValid())
            {
                const FString Path=FString(TEXT("Coca/SM_Coca_"))+Names[Stage];
                auto* Mesh=FarmMesh(*Path);
                if (Mesh)
                {
                    Batch=Art.Batch(Path,Mesh);
                    if (Air)
                        for (int Slot=0;Slot<Batch->GetNumMaterials();++Slot)
                        {
                            auto* Material=Batch->GetMaterial(Slot);
                            if (Material && Material->GetName().Contains(TEXT("Leaf")))
                                if (auto* Dynamic=Batch->CreateDynamicMaterialInstance(Slot))
                                    Dynamic->SetScalarParameterValue(TEXT("Ventilation"),1.f);
                        }
                }
                else
                {
                    // Early development only, before F7's assets are imported.
                    Batch=Art.Batch(Path,LoadObject<UStaticMesh>(nullptr,Cylinder),Stage==0 ? Dark : Stage==5 ? Steel : Cobalt);
                }
            }
            const FVector At=Layout.Plant(I);
            if (Batch->GetStaticMesh() && Batch->GetStaticMesh()->GetName()==TEXT("Cylinder"))
            {
                constexpr double Height[]={25,42,66,90,33,50};
                Batch->AddInstance(FTransform(FRotator::ZeroRotator,At+FVector(0,0,Height[Stage]*.5),FVector(.32,.32,Height[Stage]/100.)));
            }
            else Batch->AddInstance(FTransform(FRotator(0,I*137.,0),At));
        }
    }

    // Five bays fill in order. Even a partially filled bay shows the exact stock.
    const int PerBay=ShelfCapacity(Farm)/5;
    const int Job=Farm.PartDue && Farm.Queued ? Farm.Queue[0] : -1;
    const int Inventory=Farm.Bags+(Large ? Rules.SmallShelf+1 : 0);
    if (Stock.IsValid() && Fill==Inventory && Job==OnBench && !FMemory::Memcmp(Stored,Farm.Locker,sizeof(Stored))) return;
    if (Stock.IsValid()) Stock->Destroy();
    Stock=Group(World,Layout.Floor(),TEXT("FarmStock"));
    if (!Stock.IsValid()) return;
    Fill=Inventory;
    OnBench=Job;
    FMemory::Memcpy(Stored,Farm.Locker,sizeof(Stored));
    FAssembly Goods(Stock.Get());
    for (int I=0;I<Farm.Bags;++I)
    {
        const int Bay=I/PerBay,Cell=I%PerBay;
        const double X=Large ? (Bay-2)*40.+(Cell%2 ? 10. : -10.) : (Bay-2)*25.;
        const double Z=20.+40.*((Cell/(Large ? 2 : 1))%4);
        const FVector At=Layout.Shelf()+FVector(Cell>=PerBay/2 ? -10. : 10.,-X,Z);
        Display(Goods,TEXT("/Game/Shadyport/Equipment/Cocaine/SM_Cocaine"),At,-90,18.);
    }
    int Slot=0;
    for (int I=0;I<PartCount;++I)
        for (int J=0;J<Stored[I];++J,++Slot)
            Display(Goods,PartPath(I),Layout.Locker()+FVector(-6,40.-40.*(Slot%3),20.+40.*(Slot/3)),-90,27);
    if (Job>=0) Display(Goods,PartPath(Job),Layout.Guns()+FVector(40,12,112),0,15);
}
