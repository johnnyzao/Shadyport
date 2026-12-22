#include "ShadyportBlockScene.h"
#include "Components/BoxComponent.h"
#include "ShadyportBlockShop.h"
#include "ShadyportBlock.h"
#include "ShadyportScenery.h"
#include "ShadyportTurntable.h"
#include "ShadyportTestTown.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "ShadyportText.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"

void ShadyportBlockScene::Build(UWorld* World, FVector Origin,bool bLab)
{
    if (!World) return;
    static const FName SceneTag(TEXT("ShadyportBlockScene"));
    for (TActorIterator<AActor> It(World); It; ++It)
        if (It->ActorHasTag(SceneTag)) return;

    // The harbour's non-colliding horizon intersects this isolated training area.
    // Hide its decoration in this standalone world only. Keep the sky and lighting.
    for (TActorIterator<AShadyportScenery> It(World); It; ++It)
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
    Root->SetMobility(EComponentMobility::Static);
    Owner->SetRootComponent(Root);
    Root->SetWorldLocation(Origin);
    Root->RegisterComponent();

    TMap<FName,UMaterialInterface*> Materials;
    const auto Material=[&](const TCHAR* Name)
    {
        const FName Key(Name);
        if (auto* Cached=Materials.Find(Key)) return *Cached;
        const FString Path=FString::Printf(TEXT("/Game/Shadyport/Art/Clay/M_%s.M_%s"),Name,Name);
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
    const auto Solid=[&](FVector Position,FVector Size,const TCHAR* Color,FRotator Angle=FRotator::ZeroRotator)
    {
        auto* Mesh=NewObject<UStaticMeshComponent>(Owner);
        // Static, so a character standing here moves in world space. Runtime pieces
        // have no network name: a Movable base makes clients send positions relative
        // to a floor the server cannot resolve, and every move gets corrected.
        Mesh->SetMobility(EComponentMobility::Static);
        Mesh->SetupAttachment(Root);
        Mesh->SetRelativeLocationAndRotation(Position,Angle);
        Mesh->SetRelativeScale3D(Size/100.);
        Mesh->SetStaticMesh(Cube);
        Mesh->SetMaterial(0,Material(Color));
        Mesh->SetCollisionProfileName(TEXT("BlockAll"));
        Mesh->SetCollisionObjectType(ECC_WorldStatic);
        Mesh->SetGenerateOverlapEvents(false);
        // The car samples the road on WorldStatic and sweeps its body on WorldDynamic.
        if (bLab && !Angle.IsZero()) Mesh->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Ignore);
        Mesh->RegisterComponent();
    };
    const auto Sign=[&](FVector Position,double Yaw,const TCHAR* Label,float Size,bool bDarkBoard=false)
    {
        auto* Text=NewObject<UTextRenderComponent>(Owner);
        Text->SetupAttachment(Root);
        Text->SetRelativeLocation(Position);
        Text->SetRelativeRotation(FRotator(0,Yaw,0));
        Text->SetHorizontalAlignment(EHTA_Center);
        Text->SetVerticalAlignment(EVRTA_TextCenter);
        Text->SetTextRenderColor(bLab && Position.X<0 && !bDarkBoard ? FColor(9,24,46) : FColor(255,244,226));
        Text->SetWorldSize(Size);
        Text->RegisterComponent();
        ShadyportText::Sign(*Text,Label);
    };

    if (bLab)
    {
        Solid({0,0,-80},{30000,19600,160},TEXT("shale"));
        Paint({0,0,.2},{23800,13400,.4},TEXT("oat"));
        for (double S : {-1.,1.})
        {
            Solid({0,S*9750,60},{30000,100,120},TEXT("ivory"));
            Solid({S*14950,0,60},{100,19600,120},TEXT("ivory"));
            for (double D : {0.,1450.})
            {
                Paint({0,S*(7450+D),1},{22400,16,1},TEXT("ivory"));
                Paint({S*(12650+D),0,1},{16,12000,1},TEXT("ivory"));
                for (double End : {-1.,1.})
                    for (int I=0;I<18;++I)
                    {
                        const double A=(I+.5)*5, R=1450+D;
                        const FVector V=FRotator(0,A,0).Vector();
                        Paint({End*(11200+R*V.X),S*(6000+R*V.Y),1},{18,R*.089,1},TEXT("ivory"),FRotator(0,S*End*A,0));
                    }
            }
            for (int I=-15;I<=15;++I)
                Paint({I*700.,S*8175,1},{290,15,1},TEXT("ivory"));
            for (int I=-8;I<=8;++I)
                Paint({S*13375,I*700.,1},{15,290,1},TEXT("ivory"));
            // Twin approach and departure slopes, with a clear bypass.
            const double Y=S<0 ? -4600 : -2600, Rise=S<0 ? 240 : 130;
            for (double Dir : {-1.,1.})
            {
                const double Angle=FMath::Atan2(Rise,2200.);
                Solid({3000+Dir*(1100-20*FMath::Sin(Angle)),Y,Rise*.5-20*FMath::Cos(Angle)},
                    {FMath::Sqrt(2200.*2200.+Rise*Rise)+2,1100,40},TEXT("azure"),
                    FRotator(-Dir*FMath::RadiansToDegrees(Angle),0,0));
                // Wheel traces use the original deck. Give chassis sweeps the
                // entire solid wedge, including the space below the thin slab.
                const FRotator Grade(-Dir*FMath::RadiansToDegrees(Angle),0,0);
                const double Depth=Rise+5.;
                auto* Fill=NewObject<UBoxComponent>(Owner);
                Fill->SetMobility(EComponentMobility::Static);
                Fill->SetupAttachment(Root);
                Fill->SetRelativeLocationAndRotation(FVector(3000+Dir*1100,Y,Rise*.5)-
                    Grade.RotateVector(FVector(0,0,Depth*.5+1.)),Grade);
                Fill->InitBoxExtent(FVector(FMath::Sqrt(2200.*2200.+Rise*Rise)*.5+1.,550.,Depth*.5));
                Fill->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
                Fill->SetCollisionObjectType(ECC_WorldStatic);
                Fill->SetCollisionResponseToAllChannels(ECR_Ignore);
                Fill->SetCollisionResponseToChannel(ECC_WorldDynamic,ECR_Block);
                Fill->ComponentTags.Add(TEXT("RampSide"));
                Fill->SetGenerateOverlapEvents(false);
                Fill->RegisterComponent();
                for (double Edge : {-1.,1.})
                    Paint({3000+Dir*1100,Y+Edge*505,Rise*.5+2},{2200,20,2},TEXT("ivory"),
                          FRotator(-Dir*FMath::RadiansToDegrees(Angle),0,0));
            }
            for (int I=0;I<5;++I)
                Paint({-1150.+I*330,Y,1},{100,850,1},TEXT("azure"));
            // Sign on the wall behind the turntable and behind the table of weapons.
            const bool Cars=S<0;
            Paint({-3586,S*825,Cars ? 290. : 367.},{4,Cars ? 300. : 220.,Cars ? 58. : 43.},TEXT("petrol"));
            Sign({-3589,S*825,Cars ? 290. : 367.},180,Cars ? TEXT("CARS") : TEXT("EQUIPMENT"),Cars ? 42.f : 30.f,true);
        }
        for (double S : {-1.,1.})
        {
            Paint({-4010,S*370,1},{2090,14,1},TEXT("ivory"));
        }
        // Five marked delivery bays, facing the open apron.
        for (int I=0;I<5;++I)
        {
            const double Y=-1320.+660*I;
            Paint({-2300,Y,.8},{980,600,1},TEXT("shale"));
            for (double S : {-1.,1.}) Paint({-2300,Y+S*291,2},{980,12,1},TEXT("ivory"));
            Paint({-2780,Y,2},{15,590,1},TEXT("mint"));
        }
        Solid({10000,0,265},{140,4600,530},TEXT("petrol"));
        Sign({9920,0,431},180,TEXT("03    /    TARGETS"),78);
        // The final target when it has been imported, blocks until then.
        UInstancedStaticMeshComponent* Boards=nullptr;
        if (FPackageName::DoesPackageExist(TEXT("/Game/Shadyport/Environments/Interiors/SM_RangeTarget")))
            if (auto* Board=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Environments/Interiors/SM_RangeTarget.SM_RangeTarget")))
            {
                Boards=NewObject<UInstancedStaticMeshComponent>(Owner);
                Boards->SetMobility(EComponentMobility::Static);
                Boards->SetupAttachment(Root);
                Boards->SetStaticMesh(Board);
                Boards->SetCollisionProfileName(TEXT("BlockAll"));
                Boards->SetGenerateOverlapEvents(false);
                Boards->SetCanEverAffectNavigation(false);
                Boards->RegisterComponent();
            }
        for (int I=-3;I<=3;++I)
        {
            const double Y=I*590.;
            if (Boards) { Boards->AddInstance(FTransform(FRotator(0,180,0),FVector(9460,Y,0))); continue; }
            Solid({9460,Y,63},{65,74,126},TEXT("azure"));
            Solid({9460,Y,175},{46,168,168},TEXT("ivory"));
            for (int N=0;N<3;++N)
                Paint({9435.-N*3,Y,175},{4,126.-N*44,126.-N*44},N==1 ? TEXT("ivory") : TEXT("terracotta"));
            Sign({9420,Y,56},180,*FString::Printf(TEXT("0%d"),I+4),39);
        }
        for (int I=0;I<3;++I)
        {
            const double X=2200.+I*3200;
            Solid({X,5000,163},{165,1630,326},TEXT("terracotta"));
            for (double S : {-1.,1.})
            {
                for (int J=-3;J<=3;++J)
                    Paint({X+S*84,5000.+J*207,108},{6,85,200},TEXT("ivory"),FRotator(0,0,24));
                Sign({X+S*91,5000,261},S<0 ? 180 : 0,TEXT("IMPACT"),61);
            }
        }
        for (int I=0;I<7;++I)
            Solid({-9600.+I*940,3600.+(I%2)*890,55},{110,110,110},TEXT("azure"));
        // Run-over rig: shunt lane and open lane, start line, parked bay and the two marks.
        for (const double Lane : {FShadyportBlock::RigStart.Y,FShadyportBlock::RigOpen.Y})
        {
            for (const double Edge : {-1.,1.})
                Paint({(FShadyportBlock::RigStart.X+FShadyportBlock::RigPost(FShadyportBlock::RigFirst).X+600.)*.5,Lane+Edge*450,1},
                      {FShadyportBlock::RigPost(FShadyportBlock::RigFirst).X+600.-FShadyportBlock::RigStart.X,14,1},TEXT("ivory"));
            Paint({FShadyportBlock::RigStart.X+320,Lane,1},{18,900,1},TEXT("ivory"));
        }
        Paint({FShadyportBlock::RigParked.X,FShadyportBlock::RigParked.Y,.8},{560,260,1},TEXT("azure"));
        for (int32 Id=FShadyportBlock::RigFirst;Id<=FShadyportBlock::RigLast;++Id)
            Paint(FShadyportBlock::RigPost(Id)+FVector(0,0,1.2),{150,150,1},TEXT("terracotta"));
        ShadyportTestTown::Build(*Owner);
        if (World->GetNetMode()!=NM_DedicatedServer)
            World->SpawnActor<AShadyportTurntable>(Origin+AShadyportTurntable::Place,FRotator::ZeroRotator);
        return;
    }

    // A continuous flat collider keeps the car's floor trace and the capsule on the same plane.
    Solid({0,-3400,-85},{22000,14400,170},TEXT("shale"));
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
    for (double Side : {-1.,1.})
    {
        Solid({Side*2000,-2040,196},{2000,380,392},TEXT("petrol"));
        Solid({Side*10950,-3400,65},{100,14400,130},TEXT("petrol"));
        Solid({0,-3400+Side*7150,65},{22000,100,130},TEXT("petrol"));
        for (int32 I=-16;I<=16;++I)
            Paint({I*600.,-3400+Side*6350,1},{300,13,1},TEXT("ivory"));
        for (int32 I=-10;I<=10;++I)
            Paint({Side*10100,-3400+I*600.,1},{13,300,1},TEXT("ivory"));
        Paint({Side*9200,-3400,1},{16,10300,1},TEXT("mint"));
        if (Side>0) Paint({0,-8900,1},{18400,16,1},TEXT("mint"));
    }
    for (int32 I=0;I<16;++I)
        Paint({I%2 ? 50. : -50.,-10450.+100*I,2},{100,100,2},TEXT("ivory"));
    for (int32 I=0;I<7;++I)
    {
        const double X=I%2 ? 5650. : 6900.;
        Solid({X,-7600.+1100*I,40},{110,110,80},TEXT("terracotta"));
        Paint({X,-7600.+1100*I,84},{115,115,10},TEXT("ivory"));
    }
    Paint({0,-2040,395},{2020,50,88},TEXT("azure"));
    Sign({0,-2010,395},90,TEXT("TARGETS   /   CIRCUIT   /   SLALOM"),49);
    Sign({0,-2070,395},-90,TEXT("DOCK 09     /     SIMULATION"),49);
    Solid({-900,-5500,155},{3300,80,310},TEXT("petrol"));
    Sign({-900,-5450,264},90,TEXT("FIXED TARGETS"),62);
    for (int32 I=0;I<3;++I)
    {
        const double X=-1900.+1000*I;
        Paint({X,-5000,1},{360,360,1},TEXT("oat"));
        Paint({X,-5000,2},{300,300,1},TEXT("shale"));
        Solid({X,-6800,68},{80,80,136},TEXT("azure"));
        Solid({X,-6800,160},{46,46,46},TEXT("oat"));
    }
    for (int32 I=0;I<5;++I)
        Solid({-5400.+(I%2)*650,-7100.+I*840,45.+I*12},{400,205,90.+I*24},TEXT("oat"));
    for (double Y : {-1490.,-810.,-130.,550.,1230.})
    {
        Paint({-2995,Y,180},{12,450,330},TEXT("ink"));
        Paint({2995,Y,97},{12,610,180},TEXT("shale"));
        Paint({2993,Y,192},{15,610,11},TEXT("azure"));
    }

    const TCHAR* Plaster[]={TEXT("ivory"),TEXT("oat"),TEXT("ivory"),TEXT("pink"),TEXT("ivory"),TEXT("lime")};
    const TCHAR* Shop[]={TEXT("WORKSHOP"),TEXT("PACKAGES"),TEXT("KEYCARDS"),TEXT("BANK"),TEXT("DELIVERIES"),TEXT("HARBOR OFFICE")};
    const TCHAR* ShopPaint[]={TEXT("petrol"),TEXT("petrol"),TEXT("azure"),TEXT("petrol"),TEXT("azure"),TEXT("petrol")};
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
        Paint({X,1843,124},{DoorWidth,15,248},TEXT("azure"));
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
            Paint({X+DX*Width,1845,Top-83},{Window,12,101},TEXT("azure"));
            Paint({X+DX*Width,1836,Top-83},{Window-19,7,82},TEXT("glass"));
            Paint({X+DX*Width,1831,Top-83},{6,5,80},TEXT("ivory"));
            Paint({X+DX*Width,1830,Top-133},{Window+20,34,11},TEXT("ivory"));
        }
    }
    for (double X : {-2560.,-1560.,1440.,2440.})
    {
        Paint({X,-1844,225},{720,10,208},TEXT("azure"));
        Paint({X,-1838,224},{665,7,164},TEXT("ink"));
        for (double DX : {-220.,0.,220.})
            Paint({X+DX,-1833,228},{8,4,162},TEXT("petrol"));
        Paint({X,-1829,110},{745,27,13},TEXT("ivory"));
    }
    Paint({0,-1848,382},{6000,15,46},TEXT("shale"));

    // On the right as the player arrives, past the parked car and outside the bots' paths.
    const FVector ShopAt=FShadyportBlockShop::Counter;
    Solid(ShopAt+FVector(65,0,118),{130,208,236},TEXT("petrol"));
    Paint(ShopAt+FVector(-2,0,144),{5,192,103},TEXT("glass"));
    Paint(ShopAt+FVector(-3,0,44),{8,205,85},TEXT("azure"));
    Paint(ShopAt+FVector(-13,0,93),{35,219,8},TEXT("oat"));
    Paint(ShopAt+FVector(-9,0,218),{22,214,44},TEXT("petrol"));
    Sign(ShopAt+FVector(-22,0,219),180,TEXT("SHOP"),34);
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
    Paint({-115.1,0,23},{.2,820,46},TEXT("azure"));
    Paint({115.1,0,23},{.2,820,46},TEXT("azure"));
    for (int32 I=0;I<14;++I)
    {
        const double Y=-364.+56.*I;
        const auto* Tile=I%2 ? TEXT("azure") : TEXT("ivory");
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
    Sign({2986,650,295},180,TEXT("DOCK 09"),34);
    Paint({2992,-1150,307},{14,694,66},TEXT("petrol"));
    Sign({2983,-1150,307},180,TEXT("IMPACT"),36);
    for (double Y : {-1320.,-1150.,-980.})
        Paint({2992,Y,162},{12,150,29},TEXT("salmon"),FRotator(21,0,0));
}
