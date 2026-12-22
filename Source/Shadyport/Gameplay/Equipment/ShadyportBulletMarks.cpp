#include "ShadyportBulletMarks.h"
#include "ShadyportContact.h"
#include "ShadyportFieldGrid.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Misc/App.h"
#include "GameFramework/GameStateBase.h"

// Nested, so these short names never meet those of the casings.
namespace ShadyportBulletMarks
{
namespace
{
    using namespace ShadyportFieldGrid;
    constexpr int32 Limit=96, Variants=3, HoleBatches=ShadyportContact::Count*Variants, Batches=HoleBatches+AmmoCount;
    constexpr double Life=25., Fade=.5;
    const TCHAR* const Surfaces[]={TEXT("Stone"),TEXT("Metal"),TEXT("Glass"),TEXT("Wood")};
    const TCHAR* const Rounds[]={TEXT("Pistol"),TEXT("SMG"),TEXT("Rifle"),TEXT("Sniper"),TEXT("Shotgun")};
    // Size of the break beside the pistol's. The rounds are already modelled at their own size.
    constexpr float Breaks[]={1.f,.86f,1.04f,1.42f,.58f};
    static_assert(UE_ARRAY_COUNT(Surfaces)==ShadyportContact::Count);
    static_assert(UE_ARRAY_COUNT(Rounds)==AmmoCount && UE_ARRAY_COUNT(Breaks)==AmmoCount);

    struct FMark
    {
        FTransform Hole,Round;
        int32 HoleBatch=INDEX_NONE,RoundBatch=INDEX_NONE;
        double Born=0;
        bool bLive=false;
    };
    // Each mark owns the instance with its own number in every batch, so nothing is ever added or removed while shooting.
    struct FPool
    {
        TWeakObjectPtr<UWorld> World;
        TWeakObjectPtr<UInstancedStaticMeshComponent> Batch[Batches];
        FMark Marks[Limit];
        FTSTicker::FDelegateHandle Ticker;
        int32 Next=0;
    } Pool;

    const FTransform Hidden(FQuat::Identity,FVector::ZeroVector,FVector::ZeroVector);

    void Draw(int32 Batch,int32 Slot,const FTransform& Pose)
    {
        if (Batch!=INDEX_NONE)
            if (auto* Mesh=Pool.Batch[Batch].Get()) Mesh->UpdateInstanceTransform(Slot,Pose,true,true,true);
    }
    void Hide(int32 Slot)
    {
        auto& Mark=Pool.Marks[Slot];
        if (!Mark.bLive) return;
        Mark.bLive=false;
        Draw(Mark.HoleBatch,Slot,Hidden);
        Draw(Mark.RoundBatch,Slot,Hidden);
    }
    bool Tick(float)
    {
        const UWorld* World=Pool.World.Get();
        bool bLive=false;
        if (World)
            for (int32 Slot=0;Slot<Limit;++Slot)
            {
                const auto& Mark=Pool.Marks[Slot];
                if (!Mark.bLive) continue;
                const double Left=Life-(World->GetTimeSeconds()-Mark.Born);
                if (Left<=0) { Hide(Slot); continue; }
                bLive=true;
                if (Left>=Fade) continue;
                auto Shrunk=[Left](FTransform Pose) { Pose.SetScale3D(Pose.GetScale3D()*(Left/Fade)); return Pose; };
                Draw(Mark.HoleBatch,Slot,Shrunk(Mark.Hole));
                Draw(Mark.RoundBatch,Slot,Shrunk(Mark.Round));
            }
        if (!bLive) Pool.Ticker.Reset();
        return bLive;
    }
    bool Prepare(AActor& Owner,int32 Index)
    {
        if (Pool.Batch[Index].IsValid()) return true;
        const FString Name=Index<HoleBatches ? FString::Printf(TEXT("SM_Mark_%s%d"),Surfaces[Index/Variants],Index%Variants)
                                             : FString::Printf(TEXT("SM_Round_%s"),Rounds[Index-HoleBatches]);
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Effects/BulletMarks/%s"),*Name));
        if (!Mesh) return false;
        auto* Batch=NewObject<UInstancedStaticMeshComponent>(&Owner,NAME_None,RF_Transient);
        Batch->SetStaticMesh(Mesh);
        Batch->SetMobility(EComponentMobility::Movable);
        Batch->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Batch->SetGenerateOverlapEvents(false);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetCastShadow(false);
        Batch->SetReceivesDecals(false);
        Batch->SetCullDistances(0,Index<HoleBatches ? 6000 : 2500);
        Batch->RegisterComponent();
        TArray<FTransform> Empty;
        Empty.Init(Hidden,Limit);
        Batch->AddInstances(Empty,false,true);
        Pool.Batch[Index]=Batch;
        return true;
    }
}
}

void ShadyportBulletMarks::Add(UWorld* World,const FVector& Point,const FVector& Normal,const FVector& Travel,uint8 Surface,uint8 Ammo)
{
    auto* Owner=World ? World->GetGameState() : nullptr;
    const FVector Face=Normal.GetSafeNormal();
    if (!Owner || !FApp::CanEverRender() || Surface>=ShadyportContact::Count || !IsAmmo(Ammo) || Face.IsZero()) return;
    if (Pool.World.Get()!=World)
    {
        // The batches of the previous map went with its game state.
        for (auto& Batch:Pool.Batch) Batch.Reset();
        for (auto& Mark:Pool.Marks) Mark=FMark();
        Pool.World=World;
        Pool.Next=0;
    }
    const int32 Calibre=Ammo-AmmoBase;
    const int32 Hole=Surface*Variants+FMath::RandHelper(Variants),Round=HoleBatches+Calibre;
    if (!Prepare(*Owner,Hole) || !Prepare(*Owner,Round)) return;
    const int32 Slot=Pool.Next;
    Pool.Next=(Pool.Next+1)%Limit;
    Hide(Slot);
    auto& Mark=Pool.Marks[Slot];
    // Local X follows the horizon and Y climbs the wall, so torn wood keeps its upright grain.
    const FQuat Wall=(FMath::Abs(Face.Z)>.95 ? FRotationMatrix::MakeFromZX(Face,FVector::ForwardVector)
                                            : FRotationMatrix::MakeFromZY(Face,FVector::UpVector)).ToQuat();
    const double Turn=Surface==ShadyportContact::Wood ? FMath::FRandRange(-.17,.17) : FMath::FRandRange(0.,2.*PI);
    // A different height for each mark, so those that overlap never flicker.
    const FVector At=Point+Face*(.2+Slot*.004);
    Mark.Hole=FTransform(Wall*FQuat(FVector::UpVector,Turn),At,FVector(Breaks[Calibre]*FMath::FRandRange(.92f,1.1f)));
    Mark.HoleBatch=Hole;
    Mark.RoundBatch=INDEX_NONE;
    // Glass lets the round through. Everywhere else it stays, leaning back towards the shooter.
    if (Surface!=ShadyportContact::Glass)
    {
        const FVector Back=(-Travel).GetSafeNormal(UE_SMALL_NUMBER,Face);
        const FVector Axis=(Face*1.6+Back+FMath::VRand()*.22).GetSafeNormal(UE_SMALL_NUMBER,Face);
        Mark.Round=FTransform(FRotationMatrix::MakeFromZ(Axis).ToQuat(),At);
        Mark.RoundBatch=Round;
        Draw(Round,Slot,Mark.Round);
    }
    Draw(Hole,Slot,Mark.Hole);
    Mark.Born=World->GetTimeSeconds();
    Mark.bLive=true;
    if (!Pool.Ticker.IsValid()) Pool.Ticker=FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateStatic(&Tick));
}

void ShadyportBulletMarks::Clear(UWorld* World)
{
    if (World && Pool.World.Get()==World)
        for (int32 Slot=0;Slot<Limit;++Slot) Hide(Slot);
}

int32 ShadyportBulletMarks::Count(const UWorld* World)
{
    int32 Live=0;
    if (World && Pool.World.Get()==World)
        for (const auto& Mark:Pool.Marks) Live+=Mark.bLive;
    return Live;
}
