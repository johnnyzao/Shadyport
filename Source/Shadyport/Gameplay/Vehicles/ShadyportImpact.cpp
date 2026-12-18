#include "ShadyportGameState.h"
#include "ShadyportEstaleiro.h"
#include "Components/StaticMeshComponent.h"
#include "ShadyportContact.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

AShadyportGameState::AShadyportGameState()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=false;
}

void AShadyportGameState::PrepareEffects()
{
    // Bounded pool, regular mesh permutations already cooked for the palette.
    auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube"));
    auto Make=[&](UMaterialInterface* Material)
    {
        auto* Part=NewObject<UStaticMeshComponent>(this);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->SetStaticMesh(Cube);
        Part->SetMaterial(0,Material);
        Part->SetVisibility(false);
        Part->RegisterComponent();
        return Part;
    };
    ShadyportContact::Prepare(GetWorld());
    for (const auto& Design:Estaleiro::Designs)
        TrailPaint.Add(LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Art/Palette/M_%s"),Design.Trail)));
    auto* Glow=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_light"));
    for (int32 N=0;N<UE_ARRAY_COUNT(TrailState);++N) Trails.Add(Make(Glow));

}

void AShadyportGameState::ShowTrail(FVector Start,FVector End,int32 Design)
{
    if (Trails.IsEmpty() || FVector::DistSquared(Start,End)<100) return;
    const int32 Slot=NextTrail;
    NextTrail=(NextTrail+1)%Trails.Num();
    // A short streak advances to the authoritative endpoint. No new actors or hit tests.
    if (TrailPaint.IsValidIndex(Design)) Trails[Slot]->SetMaterial(0,TrailPaint[Design]);
    TrailState[Slot]={Start,End,.105f};
    SetActorTickEnabled(true);
}

void AShadyportGameState::Tick(float Dt)
{
    Super::Tick(Dt);
    bool Active=false;
    for (int32 I=0;I<Trails.Num();++I)
    {
        auto& Path=TrailState[I];
        if (Path.Life<=0) continue;
        auto* Line=Trails[I].Get();
        const float Progress=1-Path.Life/.105f;
        // Keep the near end readable at low frame rates and let the tip lead the fade.
        const double Tail=FMath::Square(Progress*Progress);
        const double Head=FMath::Min(1.,.34+Progress*1.55);
        const FVector Delta=Path.End-Path.Start;
        const double Width=(1.-Progress*.72)*.58;
        Line->SetWorldTransform(FTransform(Delta.Rotation(),Path.Start+Delta*((Tail+Head)*.5),
            FVector(Delta.Size()*(Head-Tail),Width,Width)*.01));
        if (!Line->IsVisible()) Line->SetVisibility(true);
        Path.Life=FMath::Max(0.f,Path.Life-FMath::Min(Dt,.045f));
        if (Path.Life==0) Line->SetVisibility(false);
        Active|=Path.Life>0;
    }
    if (!Active) SetActorTickEnabled(false);
}
