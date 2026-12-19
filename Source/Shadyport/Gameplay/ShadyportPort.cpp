#include "ShadyportPort.h"

#include "ShadyportCity.h"
#include "ShadyportRoads.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "ShadyportText.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"

namespace
{
    const FName PortDressingTag(TEXT("ShadyportPortDressing"));
    const FBox QuayZone(FVector(15000, -175, 45), FVector(15500, 175, 180));

    void AddSign(AActor* Owner, const FVector& Position, const TCHAR* Label, float Size)
    {
        auto* Text = NewObject<UTextRenderComponent>(Owner);
        Text->SetupAttachment(Owner->GetRootComponent());
        Text->SetRelativeLocation(Position);
        Text->SetRelativeRotation(FRotator(0, 180, 0));
        Text->SetHorizontalAlignment(EHTA_Center);
        Text->SetVerticalAlignment(EVRTA_TextCenter);
        Text->SetTextRenderColor(FColor(255, 241, 220));
        Text->SetWorldSize(Size);
        Text->RegisterComponent();
        ShadyportText::Sign(*Text,Label);
    }
}

FVector ShadyportPort::Destination()
{
    return FVector(15250, 0, 95);
}

bool ShadyportPort::AtQuay(const FVector& Position)
{
    return QuayZone.IsInsideOrOn(Position);
}

void ShadyportPort::Build(UWorld* World)
{
    if (!World) return;
    for (TActorIterator<AActor> It(World); It; ++It)
        if (It->ActorHasTag(PortDressingTag)) return;

    ShadyportRoads::JoinRoads(World);
    auto* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
    if (!Cube) return;

    auto* Owner = World->SpawnActor<AActor>();
    if (!Owner) return;
    Owner->Tags.Add(PortDressingTag);
    auto* Root = NewObject<USceneComponent>(Owner);
    Root->SetMobility(EComponentMobility::Static);
    Owner->SetRootComponent(Root);
    Root->RegisterComponent();

    TMap<FName, UMaterialInterface*> Materials;
    auto Block = [&](const FVector& Center, const FVector& Size, const TCHAR* Color, bool bSolid = false)
    {
        auto* Mesh = NewObject<UStaticMeshComponent>(Owner);
        // Static, so a character standing here moves in world space. Runtime pieces
        // have no network name: a Movable base makes clients send positions relative
        // to a floor the server cannot resolve, and every move gets corrected.
        Mesh->SetMobility(EComponentMobility::Static);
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
            const FString Path = FString::Printf(TEXT("/Game/Shadyport/Art/Barro/M_%s.M_%s"), Color, Color);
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
    Counter(ShadyportCity::Market,TEXT("TIDE HOUSE"),TEXT("mint"));
    Counter(ShadyportCity::Raids[0],TEXT("FABRIC SHOP"),TEXT("terracotta"));
    Counter(ShadyportCity::Raids[1],TEXT("JEWELRY STORE"),TEXT("salmon"));
    // A ground-level delivery lane and a separate counter on the paved quay.
    Block({15488,420,50},{86,210,100},TEXT("petrol"),true);
    Block({15488,420,104},{96,222,10},TEXT("mint"));
    Block({15580,420,210},{22,265,80},TEXT("petrol"));
    AddSign(Owner,{15565,420,210},TEXT("SELL"),36);
    Block({15300,420,0.7},{245,235,1},TEXT("mint"));
    for (const double Side : {-1.0, 1.0})
    {
        Block({15250,Side*175,0.7},{500,10,1},TEXT("mint"));
        Block({15250,Side*265,181},{34,34,362},TEXT("petrol"));
        Block({15230,Side*265,312},{12,274,90},TEXT("petrol"));
        AddSign(Owner,{15222,Side*265,315},TEXT("LOADING DOCK"),31);
    }

    // Bollard study (Assets/Ambientes/Foz/Modelos/Estudos/CabecoPolyHaven): Poly Haven
    // finish to the west, Barro mate to the east, outside the delivery lane.
    for (const auto& [Side, Variant] : {TPair<double, const TCHAR*>(-1.0, TEXT("PolyHaven")),
                                        TPair<double, const TCHAR*>(1.0, TEXT("BarroMate"))})
    {
        for (const TCHAR* Part : {TEXT(""), TEXT("_Base")})
        {
            const FString Path = FString::Printf(
                TEXT("/Game/Shadyport/Ambientes/Estudos/CabecoPolyHaven/SM_Cabeco_%s_SM_Cabeco_%s%s.SM_Cabeco_%s_SM_Cabeco_%s%s"),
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
