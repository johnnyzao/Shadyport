#include "ShadyportCasings.h"
#include "ShadyportCharacter.h"
#include "ShadyportFieldGrid.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    constexpr int32 Limit=48, Parts=3;
    constexpr float Life=3.5f, Fade=.3f, Reach=3000.f;

    // One plain cylinder: centre and size in centimetres along the case, mouth up.
    struct FPart { float Z,Width,Height; FLinearColor Tint; };
    struct FLook { FPart Part[Parts]; };
    const FLinearColor Gold(.62f,.36f,.085f), Bronze(.30f,.155f,.055f), Nickel(.34f,.36f,.39f), Red(.47f,.025f,.02f), Dark(.012f,.011f,.01f);
    // Same calibres and colours as the ammunition pictures, half again the real size so the third person view reads them.
    const FLook Looks[ShadyportFieldGrid::AmmoCount]={
        {{{0,1.5f,3.f,Gold},{-1.35f,1.65f,.35f,Gold},{1.48f,1.2f,.08f,Dark}}},           // Pistol: short and straight
        {{{0,1.35f,3.3f,Nickel},{-1.5f,1.5f,.35f,Nickel},{1.63f,1.05f,.08f,Dark}}},      // SMG: nickel
        {{{-.45f,1.6f,4.7f,Gold},{2.3f,1.05f,1.f,Gold},{2.78f,.8f,.08f,Dark}}},          // Rifle: necked
        {{{-.6f,2.f,7.f,Bronze},{3.5f,1.3f,1.4f,Bronze},{4.18f,1.f,.08f,Dark}}},         // Sniper: long and dark
        {{{.5f,2.1f,5.f,Red},{-2.5f,2.35f,1.5f,Gold},{2.98f,1.7f,.08f,Dark}}}            // Shotgun: red hull, brass head
    };

    struct FCase
    {
        TWeakObjectPtr<UStaticMeshComponent> Part[Parts];
        TWeakObjectPtr<const AShadyportCharacter> Shooter;
        FVector At,Speed,Axis;
        FQuat Turn;
        float Spin=0,Age=-1;
        int32 Look=0;
        bool bRest=false;
    };
    struct FPool
    {
        TWeakObjectPtr<UWorld> World;
        TArray<FCase> Cases;
        FTSTicker::FDelegateHandle Ticker;
        int32 Next=0;
    } Pool;

    void Hide(FCase& Spent)
    {
        Spent.Age=-1;
        for (auto& Part:Spent.Part) if (Part.IsValid()) Part->SetVisibility(false);
    }
    void Place(FCase& Spent)
    {
        const float Size=FMath::Clamp((Life-Spent.Age)/Fade,0.f,1.f);
        for (int32 I=0;I<Parts;++I)
            if (auto* Part=Spent.Part[I].Get())
            {
                const auto& Shape=Looks[Spent.Look].Part[I];
                Part->SetWorldTransform(FTransform(Spent.Turn,Spent.At+Spent.Turn.GetUpVector()*(Shape.Z*Size),
                    FVector(Shape.Width,Shape.Width,Shape.Height)*(.01f*Size)));
            }
    }
    bool Tick(float)
    {
        UWorld* World=Pool.World.Get();
        if (!World) { Pool.Ticker.Reset(); return false; }
        if (World->IsPaused()) return true;
        const float Step=World->GetDeltaSeconds(),Dt=FMath::Min(Step,.05f);  // The fall never jumps, the age never lags.
        bool bLive=false;
        for (auto& Spent:Pool.Cases)
        {
            if (Spent.Age<0) continue;
            Spent.Age+=Step;
            if (Spent.Age>=Life) { Hide(Spent); continue; }
            bLive=true;
            if (!Spent.bRest)
            {
                Spent.Speed.Z-=980.f*Dt;
                const FVector To=Spent.At+Spent.Speed*Dt;
                const float Radius=Looks[Spent.Look].Part[0].Width*.5f;
                FCollisionQueryParams Query(SCENE_QUERY_STAT(ShadyportCasing),false,Spent.Shooter.Get());
                FHitResult Hit;
                if (World->LineTraceSingleByChannel(Hit,Spent.At,To-FVector(0,0,Radius),ECC_Visibility,Query))
                {
                    Spent.At=Hit.ImpactPoint+Hit.ImpactNormal*Radius;
                    Spent.Speed=FVector::VectorPlaneProject(Spent.Speed,Hit.ImpactNormal)*.5f-
                        Hit.ImpactNormal*((Spent.Speed|Hit.ImpactNormal)*.32f);
                    Spent.Spin*=.5f;
                    if (Hit.ImpactNormal.Z>.6f && Spent.Speed.SizeSquared()<FMath::Square(70.f))
                    {
                        // It settles on its side.
                        Spent.bRest=true;
                        const FVector Side=FVector::VectorPlaneProject(Spent.Turn.GetUpVector(),Hit.ImpactNormal).GetSafeNormal(UE_SMALL_NUMBER,FVector::ForwardVector);
                        Spent.Turn=FRotationMatrix::MakeFromZX(Side,Hit.ImpactNormal).ToQuat();
                    }
                }
                else Spent.At=To;
                if (!Spent.bRest) Spent.Turn=FQuat(Spent.Axis,Spent.Spin*Dt)*Spent.Turn;
                Place(Spent);
            }
            else if (Spent.Age>Life-Fade) Place(Spent);
        }
        if (!bLive) Pool.Ticker.Reset();
        return bLive;
    }
}

void ShadyportCasings::Eject(const AShadyportCharacter& Shooter,const FVector& Port,const FVector& Right,int32 Design)
{
    using namespace ShadyportFieldGrid;
    UWorld* World=Shooter.GetWorld();
    auto* Owner=World ? World->GetGameState() : nullptr;
    const auto* Camera=World ? World->GetFirstPlayerController() : nullptr;
    const int32 Look=int32(AmmoOf(Design))-AmmoBase;
    if (!Owner || !Camera || Look<0 || Look>=AmmoCount) return;
    FVector Eye; FRotator Gaze;
    Camera->GetPlayerViewPoint(Eye,Gaze);
    if (FVector::DistSquared(Eye,Port)>FMath::Square(Reach)) return;
    if (Pool.World.Get()!=World)
    {
        Pool.World=World;
        Pool.Cases.Reset();
        Pool.Next=0;
    }
    if (Pool.Cases.Num()<Limit) Pool.Next=Pool.Cases.AddDefaulted();
    auto& Spent=Pool.Cases[Pool.Next];
    Pool.Next=(Pool.Next+1)%Limit;
    for (int32 I=0;I<Parts;++I)
    {
        auto* Part=Spent.Part[I].Get();
        if (!Part)
        {
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder"));
            auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Estaleiro/MI_brass"));
            if (!Mesh || !Paint) return;
            Part=NewObject<UStaticMeshComponent>(Owner);
            Part->SetStaticMesh(Mesh);
            Part->SetMaterial(0,UMaterialInstanceDynamic::Create(Paint,Part));
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetCanEverAffectNavigation(false);
            Part->SetCastShadow(false);
            Part->RegisterComponent();
            Spent.Part[I]=Part;
        }
        if (auto* Paint=Cast<UMaterialInstanceDynamic>(Part->GetMaterial(0)))
            Paint->SetVectorParameterValue(TEXT("Tint"),Looks[Look].Part[I].Tint);
        Part->SetVisibility(true);
    }
    const FVector Forward=FVector::CrossProduct(Right,FVector::UpVector).GetSafeNormal();
    Spent.Shooter=&Shooter;
    Spent.Look=Look;
    Spent.At=Port;
    Spent.Speed=Shooter.GetVelocity()+Right*FMath::FRandRange(150.f,210.f)+FVector(0,0,FMath::FRandRange(130.f,180.f))-
        Forward*FMath::FRandRange(0.f,45.f);
    // It leaves lying along the barrel and tumbles end over end.
    Spent.Turn=FRotationMatrix::MakeFromZX(Forward,FVector::UpVector).ToQuat();
    Spent.Axis=(Right+FMath::VRand()*.35f).GetSafeNormal();
    Spent.Spin=FMath::FRandRange(14.f,24.f);
    Spent.Age=0;
    Spent.bRest=false;
    Place(Spent);
    if (!Pool.Ticker.IsValid()) Pool.Ticker=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick));
}

int32 ShadyportCasings::Count(const AShadyportCharacter& Shooter)
{
    int32 Live=0;
    if (Pool.World.Get()==Shooter.GetWorld())
        for (const auto& Spent:Pool.Cases) Live+=Spent.Age>=0 && Spent.Shooter.Get()==&Shooter;
    return Live;
}
