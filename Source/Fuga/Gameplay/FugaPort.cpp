#include "FugaPort.h"

#include "FugaCity.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"

namespace
{
    const FName PortDressingTag(TEXT("FugaPortDressing"));
    const FBox BoardingZone(FVector(16500, -175, 65), FVector(17000, 175, 250));

    void AddSign(AActor* Owner, const FVector& Position, const TCHAR* Label, float Size)
    {
        auto* Text = NewObject<UTextRenderComponent>(Owner);
        Text->SetupAttachment(Owner->GetRootComponent());
        Text->SetRelativeLocation(Position);
        Text->SetRelativeRotation(FRotator(0, 180, 0));
        Text->SetHorizontalAlignment(EHTA_Center);
        Text->SetVerticalAlignment(EVRTA_TextCenter);
        Text->SetText(FText::FromString(Label));
        Text->SetTextRenderColor(FColor(255, 241, 220));
        Text->SetWorldSize(Size);
        Text->RegisterComponent();
    }
}

FVector FugaPort::Destination()
{
    return FVector(16800, 0, 105);
}

bool FugaPort::Aboard(const FVector& Position)
{
    return BoardingZone.IsInsideOrOn(Position);
}

void FugaPort::Build(UWorld* World)
{
    if (!World) return;
    for (TActorIterator<AActor> It(World); It; ++It)
        if (It->ActorHasTag(PortDressingTag)) return;

    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Cube) return;

    auto* Owner = World->SpawnActor<AActor>();
    if (!Owner) return;
    Owner->Tags.Add(PortDressingTag);
    auto* Root = NewObject<USceneComponent>(Owner);
    Owner->SetRootComponent(Root);
    Root->RegisterComponent();

    TMap<FName, UMaterialInterface*> Materials;
    auto Block = [&](const FVector& Center, const FVector& Size, const TCHAR* Color, bool bSolid = false)
    {
        auto* Mesh = NewObject<UStaticMeshComponent>(Owner);
        Mesh->SetupAttachment(Root);
        Mesh->SetRelativeLocation(Center);
        Mesh->SetRelativeScale3D(Size / 100.0);
        Mesh->SetStaticMesh(Cube);
        Mesh->SetCollisionProfileName(bSolid ? FName(TEXT("BlockAll")) : FName(TEXT("NoCollision")));
        Mesh->SetGenerateOverlapEvents(false);
        Mesh->SetCanEverAffectNavigation(false);
        Mesh->SetCastShadow(bSolid);
        UMaterialInterface*& Material = Materials.FindOrAdd(FName(Color));
        if (!Material)
        {
            const FString Path = FString::Printf(TEXT("/Game/Fuga/Art/Barro/M_%s.M_%s"), Color, Color);
            Material = LoadObject<UMaterialInterface>(nullptr, *Path);
        }
        if (Material) Mesh->SetMaterial(0, Material);
        Mesh->RegisterComponent();
    };

    // Each stall stands against a street frontage. Nothing on its shelves is a pickup.
    auto Counter=[&](FVector Point,const TCHAR* Caption,const TCHAR* Tint)
    {
        const FVector Floor(Point.X,Point.Y,Point.Z>106 ? 14 : 0);
        auto Part=[&](double X,double Y,double Z,double W,double D,double H,const TCHAR* Color,bool Solid=false)
        {
            Block(Floor+FVector(X,Y,Z),{W,D,H},Color,Solid);
        };
        Part(65,0,144,74,540,288,TEXT("petrol"),true);
        Part(21,0,154,15,486,140,TEXT("glass"));
        Part(2,0,48,72,525,96,Tint,true);
        Part(0,0,100,86,540,10,TEXT("ivory"),true);
        for (int I=-3;I<=3;++I)
        {
            Part(-17,I*78,292,184,78,15,I%2 ? TEXT("ivory") : Tint);
            Part(-108,I*78,279,9,78,24,I%2 ? TEXT("ivory") : Tint);
            Part(1,I*62,146,23,47,63,TEXT("bark"));
            Part(-13,I*62,148,6,40,52,I%2 ? TEXT("sand") : Tint);
            Part(-16,I*62,154,3,28,5,TEXT("ivory"));
        }
        Part(-7,0,232,25,535,64,TEXT("petrol"));
        Part(-21,0,203,3,535,6,Tint);
        AddSign(Owner,Floor+FVector(-22,0,234),Caption,34);
        Part(-13,0,119,30,58,27,TEXT("ink"));
        Part(-29,0,121,3,46,16,TEXT("mint"));
    };
    Counter(FugaCity::Market,TEXT("CASA DA MARÉ"),TEXT("mint"));
    Counter(FugaCity::Raids[0],TEXT("RETROSARIA"),TEXT("terracotta"));
    Counter(FugaCity::Raids[1],TEXT("OURIVESARIA"),TEXT("salmon"));
    Block({16988,420,58},{86,210,100},TEXT("petrol"),true);
    Block({16988,420,112},{96,222,10},TEXT("mint"));
    Block({17080,420,210},{22,265,80},TEXT("petrol"));
    AddSign(Owner,{17065,420,210},TEXT("VENDA"),36);
    Block({16800,420,8.7},{245,235,1},TEXT("mint"));

    // The existing loading ramp is 4 m wide, then the deck rises by 8 cm.
    // The canopy starts past the ramp and meets the existing cabin at X=17150.
    Block({16750, 0, 427}, {800, 1320, 42}, TEXT("ivory"), true);
    Block({16750, 0, 454}, {820, 1350, 16}, TEXT("petrol"));
    Block({16362, 0, 356}, {24, 1320, 102}, TEXT("petrol"), true);

    for (const double Side : {-1.0, 1.0})
    {
        // Leave 420 cm clear in front of the ferry and a wide interior for both sides.
        Block({16358, Side * 436, 182.5}, {30, 452, 349}, TEXT("ivory"), true);
        Block({16750, Side * 650, 207}, {800, 30, 398}, TEXT("ivory"), true);
        Block({16340, Side * 436, 75}, {4, 452, 38}, TEXT("petrol"));
        Block({16750, Side * 633, 70}, {800, 4, 62}, TEXT("petrol"));

        for (const double X : {16550.0, 16950.0})
        {
            Block({X, Side * 632, 235}, {224, 8, 102}, TEXT("petrol"));
            Block({X, Side * 626, 235}, {202, 5, 80}, TEXT("glass"));
            Block({X, Side * 622, 235}, {8, 5, 80}, TEXT("ivory"));
        }

        // Guide paint is cosmetic so the same approach works at a run.
        for (int32 Index = 0; Index < 4; ++Index)
        {
            Block({15943.0 + 92.0 * Index, Side * 168, 0.6}, {58, 12, 1}, TEXT("mint"));
        }
        Block({16750, Side * 175, 8.6}, {512, 10, 1}, TEXT("mint"));
        Block({16500, Side * 222, 8.6}, {12, 49, 1}, TEXT("ivory"));
        Block({17000, Side * 222, 8.6}, {12, 49, 1}, TEXT("ivory"));
    }

    Block({16500, 0, 8.6}, {10, 350, 1}, TEXT("mint"));
    Block({17000, 0, 8.6}, {10, 350, 1}, TEXT("mint"));
    Block({17146, 0, 244}, {6, 480, 78}, TEXT("petrol"));
    AddSign(Owner, {17140, 0, 244}, TEXT("CONVÉS DE CARGA"), 36);

    for (const double X : {16505.0, 16995.0})
    {
        Block({X, 0, 400}, {156, 42, 12}, TEXT("cloud"));
        auto* Light = NewObject<UPointLightComponent>(Owner);
        Light->SetupAttachment(Root);
        Light->SetRelativeLocation({X, 0, 372});
        Light->SetAttenuationRadius(650);
        Light->SetIntensity(1300);
        Light->SetLightColor(FColor(255, 222, 181));
        Light->SetCastShadows(false);
        Light->RegisterComponent();
    }

    // Mark the approach from the quay without placing a barrier across the walkway.
    for (const double Side : {-1.0, 1.0})
    {
        Block({15640, Side * 388, 181}, {34, 34, 362}, TEXT("petrol"));
        Block({15620, Side * 388, 312}, {12, 274, 90}, TEXT("petrol"));
        Block({15612, Side * 388, 274}, {6, 274, 16}, TEXT("salmon"));
        AddSign(Owner, {15612, Side * 388, 315}, TEXT("CAIS DE CARGA"), 31);
    }

    // Bollard study (Assets/Ambientes/Foz/Modelos/Estudos/CabecoPolyHaven): Poly Haven
    // finish to the west, Barro mate to the east, outside the walkway to the ferry.
    for (const auto& [Side, Variant] : {TPair<double, const TCHAR*>(-1.0, TEXT("PolyHaven")),
                                        TPair<double, const TCHAR*>(1.0, TEXT("BarroMate"))})
    {
        for (const TCHAR* Part : {TEXT(""), TEXT("_Base")})
        {
            const FString Path = FString::Printf(
                TEXT("/Game/Fuga/Ambientes/Estudos/CabecoPolyHaven/SM_Cabeco_%s_SM_Cabeco_%s%s.SM_Cabeco_%s_SM_Cabeco_%s%s"),
                Variant, Variant, Part, Variant, Variant, Part);
            auto* Study = LoadObject<UStaticMesh>(nullptr, *Path);
            if (!Study) continue;
            auto* Mesh = NewObject<UStaticMeshComponent>(Owner);
            Mesh->SetupAttachment(Root);
            Mesh->SetRelativeLocation({15500, Side * 620, 16});
            Mesh->SetStaticMesh(Study);
            Mesh->SetCollisionProfileName(TEXT("BlockAll"));
            Mesh->SetGenerateOverlapEvents(false);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->RegisterComponent();
        }
    }
}
