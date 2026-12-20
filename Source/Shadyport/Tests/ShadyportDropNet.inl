#include "ShadyportFieldCache.h"
#include "ShadyportFieldInventoryUI.h"
#include "ShadyportGameMode.h"
#include "ShadyportTrade.h"
#include "Components/InstancedStaticMeshComponent.h"

// Only under -ShadyportDamageNet -ShadyportDropNet in the local TestZone test room.
static void TickDropNet(AShadyportCharacter& Runner)
{
    using namespace ShadyportFieldInventoryUI;
    UWorld* World=Runner.GetWorld();
    auto* PC=Cast<AShadyportPlayerController>(Runner.GetController());
    if (!PC || !Runner.IsLocallyControlled() || !PC->FieldReady()) return;
    const double Now=World->GetTimeSeconds();
    static double At=0;
    static int32 Step=0;
    static TWeakObjectPtr<ACameraActor> Camera;
    if (Now<At) return;
    if (World->GetNetMode()==NM_ListenServer && Step==0)
    {
        for (TActorIterator<AShadyportCharacter> It(World);It;++It)
        {
            auto* Other=Cast<AShadyportPlayerController>(It->GetController());
            if (!Other || Other==PC || !Other->FieldReady() || !It->OnFootNow()) continue;
            if (!At) { At=Now+6; return; }
            Other->ClearFieldLoot(*It,false,true);
            It->SetActorLocation(Runner.GetActorLocation()+FVector(145,0,0),false,nullptr,ETeleportType::TeleportPhysics);
            // Alpha normally replaces the kit. Exercise the actual base-backed death branch for this call only.
            TGuardValue<bool> Base(PC->bHasBase,true);
            Step=1;
            World->GetAuthGameMode<AShadyportGameMode>()->Eliminate(&Runner);
            UE_LOG(LogTemp,Display,TEXT("DROP_NET death=%d"),int32(Runner.Out()));
            return;
        }
    }
    for (TActorIterator<AShadyportFieldCache> It(World);It;++It)
    {
        if (It->Kind!=AShadyportFieldCache::Person) continue;
        auto* Mesh=CastChecked<UStaticMeshComponent>(It->GetRootComponent());
        if (World->GetNetMode()==NM_ListenServer)
        {
            static int32 Count=0;
            const int32 Current=ShadyportFieldGrid::Units(It->Stock,ShadyportTrade::MedicKit);
            if (Current!=Count)
            {
                UE_LOG(LogTemp,Display,TEXT("DROP_NET server kits=%d mesh=%s"),Current,*GetNameSafe(Mesh->GetStaticMesh()));
                Count=Current;
            }
            return;
        }
        if (World->GetNetMode()!=NM_Client || Step>=5) return;
        if (!Step)
        {
            if (!It->CanReach(Runner)) return;
            auto* Notes=It->FindComponentByClass<UInstancedStaticMeshComponent>();
            if (!Notes || Notes->GetInstanceCount()!=18 || GetNameSafe(Notes->GetStaticMesh())!=TEXT("SM_CashStack")) return;
            UE_LOG(LogTemp,Display,TEXT("DROP_NET cash=SM_CashStack instances=%d"),Notes->GetInstanceCount());
            UE_LOG(LogTemp,Display,TEXT("DROP_NET client mesh=%s slots=%d reach=1 pos=%s"),
                *GetNameSafe(Mesh->GetStaticMesh()),Mesh->GetNumMaterials(),*It->GetActorLocation().ToString());
            Camera=World->SpawnActor<ACameraActor>();
            if (!Camera.IsValid()) return;
            Camera->GetCameraComponent()->SetFieldOfView(56);
            PC->SetViewTarget(Camera.Get());
            Step=1;
        }
        if (Step==1)
        {
            static const FVector Views[]={{32,-55,49},{-32,55,49},{0,0,82},{0,-78,2},{0,78,2},
                {72,0,4},{-72,0,4},{35,-130,98},{75,-330,160},{130,-650,240}};
            static int32 Frame=0;
            if (!Camera.IsValid()) return;
            const FVector Aim=It->GetActorLocation()+FVector(0,0,10);
            if (Frame%2==0)
            {
                const FVector Eye=Aim+It->GetActorTransform().TransformVectorNoScale(Views[Frame/2]);
                Camera->SetActorLocationAndRotation(Eye,(Aim-Eye).Rotation());
                At=Now+(Frame==0 ? 3. : .45);
                ++Frame;
                return;
            }
            FString Folder;
            FParse::Value(FCommandLine::Get(),TEXT("DropFolder="),Folder);
            const FString File=Frame==1 ? FString(TEXT("duffel.png")) : FString::Printf(TEXT("angle%d.png"),Frame/2);
            FScreenshotRequest::RequestScreenshot(FPaths::Combine(Folder,File),false,false);
            if (++Frame==2*UE_ARRAY_COUNT(Views)) Step=2;
            At=Now+.25;
            return;
        }
        if (Step==2)
        {
            PC->SetViewTarget(&Runner);
            if (Camera.IsValid()) Camera->Destroy();
            PC->ServerFieldAccess(0,uint8(EMode::Loot),*It);
            Step=3;
            At=Now+1;
            return;
        }
        const auto View=PC->FieldView();
        if (View.Mode!=EMode::Loot) return;
        const FString Name=ShadyportFieldGrid::Describe(ShadyportTrade::MedicKit).Name;
        if (Step==3)
        {
            for (const auto& Item:View.External)
                if (Item.Name==Name)
                {
                    UE_LOG(LogTemp,Display,TEXT("DROP_NET opened kits=%d"),Item.Count);
                    PC->ServerFieldMove(0,Item.Id,uint8(EZone::Pack),INDEX_NONE);
                    Step=4;
                    return;
                }
        }
        else if (Step==4)
        {
            for (const auto& Item:View.External) if (Item.Name==Name) return;
            for (const auto& Item:View.Pack)
                if (Item.Name==Name)
                {
                    UE_LOG(LogTemp,Display,TEXT("DROP_NET collected kits=%d"),Item.Count);
                    Step=5;
                    return;
                }
        }
    }
}
