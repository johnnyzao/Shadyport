#include "ShadyportGameState.h"
#include "ShadyportRewind.h"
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

namespace
{
    // Tick can run after the shot but before the first rendered frame.
    constexpr float TrailHold=.04f;
    constexpr float TrailFade=.05f;
    constexpr float TrailLifetime=TrailHold+TrailFade;
    void DrawStreak(UStaticMeshComponent& Line,const FVector& Start,const FVector& End,float Progress)
    {
        const FVector Delta=End-Start;
        const double Tail=Progress*Progress;
        const double Width=(1.-Progress*.85)*.78;
        Line.SetWorldTransform(FTransform(Delta.Rotation(),Start+Delta*((Tail+1.)*.5),
            FVector(Delta.Size()*(1.-Tail),Width,Width)*.01));
        if (!Line.IsVisible()) Line.SetVisibility(true);
    }
}

void AShadyportGameState::ShowTrail(FVector Start,FVector End,int32 Design)
{
    if (Trails.IsEmpty() || FVector::DistSquared(Start,End)<100) return;
    const int32 Slot=NextTrail;
    NextTrail=(NextTrail+1)%Trails.Num();
    if (ShadyportRewind::Testing()) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_TRAIL_TEST event=show frame=%llu"),GFrameCounter);
    if (TrailPaint.IsValidIndex(Design)) Trails[Slot]->SetMaterial(0,TrailPaint[Design]);
    TrailState[Slot]={Start,End,TrailLifetime};
    DrawStreak(*Trails[Slot],Start,End,0.f);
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
        Path.Life=FMath::Max(0.f,Path.Life-FMath::Min(Dt,TrailHold));
        if (Path.Life==0) Line->SetVisibility(false);
        else DrawStreak(*Line,Path.Start,Path.End,FMath::Max(0.f,1.f-Path.Life/TrailFade));
        Active|=Path.Life>0;
    }
    if (!Active) SetActorTickEnabled(false);
}
