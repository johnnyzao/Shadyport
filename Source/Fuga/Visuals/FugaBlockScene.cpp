#include "FugaBlockScene.h"
#include "FugaBlockShop.h"
#include "FugaScenery.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"

void FugaBlockScene::Build(UWorld* World, FVector Origin)
{
    if (!World) return;
    static const FName SceneTag(TEXT("FugaBlockScene"));
    for (TActorIterator<AActor> It(World); It; ++It)
        if (It->ActorHasTag(SceneTag)) return;

    // The harbour's non-colliding horizon intersects this isolated training area.
    // Hide its decoration in this standalone world only. Keep the sky and lighting.
    for (TActorIterator<AFugaScenery> It(World); It; ++It)
    {
        It->SetActorHiddenInGame(true);
        // Some authored batches override the CDO with visibility-only
        // collision. Hidden harbour pieces must not intercept Doca contacts.
        It->SetActorEnableCollision(false);
        if (It->Pieces) It->Pieces->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }

    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Cube) return;
    auto* Owner=World->SpawnActor<AActor>();
    if (!Owner) return;
    Owner->Tags.Add(SceneTag);
    auto* Root=NewObject<USceneComponent>(Owner);
    Owner->SetRootComponent(Root);
    Root->SetWorldLocation(Origin);
    Root->RegisterComponent();

    TMap<FName,UMaterialInterface*> Materials;
    const auto Material=[&](const TCHAR* Name)
    {
        const FName Key(Name);
        if (auto* Cached=Materials.Find(Key)) return *Cached;
        const FString Path=FString::Printf(TEXT("/Game/Fuga/Art/Barro/M_%s.M_%s"),Name,Name);
        auto* Loaded=LoadObject<UMaterialInterface>(nullptr,*Path);
        Materials.Add(Key,Loaded);
        return Loaded;
    };
    TMap<FName,UInstancedStaticMeshComponent*> Decoration;
    const auto Paint=[&](FVector Position,FVector Size,const TCHAR* Color,FRotator Angle=FRotator::ZeroRotator)
    {
        const FName Key(Color);
        auto*& Batch=Decoration.FindOrAdd(Key);
        if (!Batch)
        {
            Batch=NewObject<UInstancedStaticMeshComponent>(Owner);
            Batch->SetupAttachment(Root);
            Batch->SetStaticMesh(Cube);
            Batch->SetMaterial(0,Material(Color));
            Batch->SetCollisionProfileName(TEXT("NoCollision"));
            Batch->SetCanEverAffectNavigation(false);
            Batch->SetCastShadow(false);
            Batch->RegisterComponent();
        }
        Batch->AddInstance(FTransform(Angle,Position,Size/100.));
    };
    const auto Solid=[&](FVector Position,FVector Size,const TCHAR* Color)
    {
        auto* Mesh=NewObject<UStaticMeshComponent>(Owner);
        Mesh->SetupAttachment(Root);
        Mesh->SetRelativeLocation(Position);
        Mesh->SetRelativeScale3D(Size/100.);
        Mesh->SetStaticMesh(Cube);
        Mesh->SetMaterial(0,Material(Color));
        Mesh->SetCollisionProfileName(TEXT("BlockAll"));
        Mesh->SetCollisionObjectType(ECC_WorldStatic);
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->RegisterComponent();
    };
    const auto Sign=[&](FVector Position,double Yaw,const TCHAR* Label,float Size)
    {
        auto* Text=NewObject<UTextRenderComponent>(Owner);
        Text->SetupAttachment(Root);
        Text->SetRelativeLocation(Position);
        Text->SetRelativeRotation(FRotator(0,Yaw,0));
        Text->SetHorizontalAlignment(EHTA_Center);
        Text->SetVerticalAlignment(EVRTA_TextCenter);
        Text->SetText(FText::FromString(Label));
        Text->SetTextRenderColor(FColor(255,244,226));
        Text->SetWorldSize(Size);
        Text->RegisterComponent();
    };

    // A continuous flat collider keeps the car's floor trace and the capsule on the same plane.
    Solid({0,0,-85},{6620,4270,170},TEXT("shale"));
    Paint({0,1370,.6},{6040,1020,1.2},TEXT("sand"));
    Paint({0,-1720,.6},{6040,260,1.2},TEXT("oat"));
    for (double Lane : {-1510.,-790.})
        Paint({0,Lane,1},{5900,9,1},TEXT("ivory"));
    for (int32 I=0;I<10;++I)
        Paint({-2610.+580.*I,-1150,1},{240,9,1},TEXT("oat"));
    for (double X : {-2220.,1860.})
        for (int32 I=0;I<6;++I)
            Paint({X,-1500.+140.*I,1.5},{190,61,1},TEXT("ivory"));
    for (int32 I=0;I<15;++I)
        Paint({-2870.+410.*I,1370,1.5},{3,1000,1},TEXT("oat"));

    // The façades outside the pedestrian lanes form the exterior boundary.
    Solid({-3150,0,190},{300,4450,380},TEXT("petrol"));
    Solid({3150,0,235},{300,4450,470},TEXT("ivory"));
    Solid({0,-2040,196},{6000,380,392},TEXT("petrol"));
    for (double Y : {-1490.,-810.,-130.,550.,1230.})
    {
        Paint({-2995,Y,180},{12,450,330},TEXT("ink"));
        Paint({2995,Y,97},{12,610,180},TEXT("shale"));
        Paint({2993,Y,192},{15,610,11},TEXT("azul"));
    }

    const TCHAR* Plaster[]={TEXT("ivory"),TEXT("oat"),TEXT("ivory"),TEXT("pink"),TEXT("ivory"),TEXT("lime")};
    const TCHAR* Shop[]={TEXT("OFICINA"),TEXT("ENCOMENDAS"),TEXT("CARTÕES"),TEXT("BANCO"),TEXT("ENTREGAS"),TEXT("CAPITANIA")};
    const TCHAR* ShopPaint[]={TEXT("petrol"),TEXT("petrol"),TEXT("azul"),TEXT("petrol"),TEXT("azul"),TEXT("petrol")};
    const double FacadeX[]={-2500.,-1650.,-716.,710.,1730.,2656.};
    const double FacadeWidth[]={996.,698.,1168.,1672.,360.,1488.};
    for (int32 I=0;I<UE_ARRAY_COUNT(FacadeX);++I)
    {
        const double X=FacadeX[I],Width=FacadeWidth[I];
        const double Top=460.+(I%3)*49.;
        Solid({X,2080,Top*.5},{Width,460,Top},Plaster[I]);
        Paint({X,1872,Top+10},{Width+12,115,38},TEXT("terracotta"));
        Paint({X,1846,70},{Width,12,136},TEXT("oat"));
        const double DoorWidth=FMath::Min(Width-42.,450.);
        Paint({X,1842,115},{14,14,14},TEXT("oat"));
        Paint({X,1843,124},{DoorWidth,15,248},TEXT("azul"));
        Paint({X,1832,130},{DoorWidth-29,9,216},TEXT("glass"));
        Paint({X,1826,158},{DoorWidth-25,5,7},TEXT("oat"));
        Paint({X,1826,141},{6,5,209},TEXT("oat"));
        Paint({X,1834,284},{DoorWidth+25,32,55},ShopPaint[I]);
        Sign({X,1817,285},-90,Shop[I],31);
        if (I==0 || I==1 || I==4)
        {
            Paint({X,1811,240},{DoorWidth+25,88,14},TEXT("salmon"),FRotator(0,0,-13));
            for (double DX : {-.31,0.,.31})
                Paint({X+DX*DoorWidth,1811,247},{DoorWidth*.15,88,3},TEXT("ivory"),FRotator(0,0,-13));
        }
        for (double DX : {-.28,.28})
        {
            const double Window=FMath::Min(165.,Width*.30);
            Paint({X+DX*Width,1845,Top-83},{Window,12,101},TEXT("azul"));
            Paint({X+DX*Width,1836,Top-83},{Window-19,7,82},TEXT("glass"));
            Paint({X+DX*Width,1831,Top-83},{6,5,80},TEXT("ivory"));
            Paint({X+DX*Width,1830,Top-133},{Window+20,34,11},TEXT("ivory"));
        }
    }
    for (double X : {-2560.,-1560.,-560.,440.,1440.,2440.})
    {
        Paint({X,-1844,225},{720,10,208},TEXT("azul"));
        Paint({X,-1838,224},{665,7,164},TEXT("ink"));
        for (double DX : {-220.,0.,220.})
            Paint({X+DX,-1833,228},{8,4,162},TEXT("petrol"));
        Paint({X,-1829,110},{745,27,13},TEXT("ivory"));
    }
    Paint({0,-1848,382},{6000,15,46},TEXT("shale"));

    // On the right as the player arrives, past the parked car and outside the bots' paths.
    const FVector ShopAt=FFugaBlockShop::Counter;
    Solid(ShopAt+FVector(65,0,118),{130,208,236},TEXT("petrol"));
    Paint(ShopAt+FVector(-2,0,144),{5,192,103},TEXT("glass"));
    Paint(ShopAt+FVector(-3,0,44),{8,205,85},TEXT("azul"));
    Paint(ShopAt+FVector(-13,0,93),{35,219,8},TEXT("oat"));
    Paint(ShopAt+FVector(-9,0,218),{22,214,44},TEXT("petrol"));
    Sign(ShopAt+FVector(-22,0,219),180,TEXT("LOJA"),34);
    Paint(ShopAt+FVector(38,0,245),{194,238,12},TEXT("salmon"));
    for (double Y : {-92.,-46.,0.,46.,92.})
        Paint(ShopAt+FVector(-30,Y,246),{61,20,13},TEXT("ivory"));
    for (double Y : {-98.,98.})
        Paint(ShopAt+FVector(-7,Y,147),{12,11,101},TEXT("mint"));
    Paint(ShopAt+FVector(-15,36,113),{9,9,33},TEXT("shale"));
    Paint(ShopAt+FVector(-19,36,130),{8,61,41},TEXT("ink"));
    Paint(ShopAt+FVector(-24,36,130),{2,51,31},TEXT("mint"));
    Paint(ShopAt+FVector(-17,-44,108),{24,54,23},TEXT("ink"));
    Paint(ShopAt+FVector(-17,-44,120),{26,55,5},TEXT("salmon"));
    Paint(ShopAt+FVector(-130,0,1.6),{212,193,2},TEXT("petrol"));
    for (double Y : {-98.,98.})
        Paint(ShopAt+FVector(-132,Y,3),{220,6,2},TEXT("mint"));
    Paint(ShopAt+FVector(-240,0,3),{5,202,2},TEXT("mint"));

    // The central wall's darker plinth and trim share the exact collision footprint.
    Solid({0,0,105},{230,820,210},TEXT("oat"));
    Paint({0,0,206},{230,820,8},TEXT("terracotta"));
    Paint({-115.1,0,23},{.2,820,46},TEXT("azul"));
    Paint({115.1,0,23},{.2,820,46},TEXT("azul"));
    for (int32 I=0;I<14;++I)
    {
        const double Y=-364.+56.*I;
        const auto* Tile=I%2 ? TEXT("azul") : TEXT("ivory");
        Paint({-115.2,Y,62},{.2,25,25},Tile,FRotator(45,0,0));
        Paint({115.2,Y,62},{.2,25,25},Tile,FRotator(45,0,0));
    }

    const auto Mark=[&](double X,double Y,const TCHAR* Color)
    {
        for (double Side : {-1.,1.})
        {
            Paint({X+Side*132,Y,2},{10,255,1},Color);
            Paint({X,Y+Side*124,2},{268,10,1},Color);
        }
    };
    Mark(-1000,800,TEXT("oat"));
    Mark(1000,800,TEXT("oat"));
    Mark(-1650,1250,TEXT("mint"));
    Mark(1850,1250,TEXT("mint"));

    // The boarding rectangle stays open at both sides and has no collision seam at deck level.
    Paint({2550,650,2},{600,620,1.5},TEXT("petrol"));
    for (double Side : {-1.,1.})
    {
        Paint({2550,650+Side*309,3},{600,13,1.5},TEXT("mint"));
        Paint({2550+Side*299,650,3},{13,620,1.5},TEXT("mint"));
        Paint({2770,650+Side*343,342},{400,24,46},TEXT("ivory"));
    }
    Paint({2650,650,376},{734,718,46},TEXT("ivory"));
    Paint({2279,650,345},{23,718,74},TEXT("petrol"));
    Sign({2266,650,345},180,TEXT("FERRY"),49);
    Paint({2994,650,295},{12,650,52},TEXT("petrol"));
    Sign({2986,650,295},180,TEXT("DOCA 09"),34);
    Paint({2992,-1150,307},{14,694,66},TEXT("petrol"));
    Sign({2983,-1150,307},180,TEXT("IMPACTO"),36);
    for (double Y : {-1320.,-1150.,-980.})
        Paint({2992,Y,162},{12,150,29},TEXT("salmon"),FRotator(21,0,0));
}
