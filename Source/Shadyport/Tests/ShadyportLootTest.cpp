#include "ShadyportConnection.h"

#if !UE_BUILD_SHIPPING
#include "ShadyportBodyMesh.h"
#include "ShadyportCharacter.h"
#include "ShadyportFieldCache.h"
#include "ShadyportFieldInventoryUI.h"
#include "ShadyportLootGesture.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformMisc.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkinWeightVertexBuffer.h"
#include "UnrealClient.h"

// Shadyport.TestLoot FOLDER in the TestZone: both items of the drawers through the server path, then a kit on the
// floor, a rifle on a high shelf, a kit taken on the run, one with the other hand and one cut short by a shot.
// Slow motion, seen from the side of the free hand, or from the front with "front" as second argument.
// With "items" every model the gesture can carry is taken once instead. In all of them the box around the object
// has to stay clear of the drawn skin and clothes. Driven by Tests/loot_gesture.py.
struct FShadyportLootTest
{
    enum ECase { Drawer0, Drawer1, Ground, Shelf, Running, Mirrored, Shot, Count };

    // Smallest distance in cm between the box around the object and the skinned vertices, negative inside it.
    // The forearm and the hand that carry the object do not count.
    static double Gap(const AShadyportCharacter& Runner,const UStaticMeshComponent& Object,FString& Where)
    {
        const FBox Box=Object.GetStaticMesh()->GetBoundingBox();
        const FTransform Frame=Object.GetComponentTransform();
        const FName Arm=Runner.Loot.bMirror ? TEXT("lowerarm_r") : TEXT("lowerarm_l");
        double Best=UE_BIG_NUMBER;
        TArray<USkeletalMeshComponent*> Layers;
        Runner.GetComponents(Layers);
        for (auto* Layer:Layers)
        {
            const auto* Asset=Layer->GetSkeletalMeshAsset();
            const auto* Data=Layer->GetSkeletalMeshRenderData();
            if (!Asset || !Data || !Layer->IsVisible() || Asset->GetRefSkeleton().FindBoneIndex(Arm)==INDEX_NONE) continue;
            const int32 Level=Data->GetFirstValidLODIdx(0);
            const auto* Weights=Layer->GetSkinWeightBuffer(Level);
            if (!Weights) continue;
            const auto& Shape=Data->LODRenderData[Level];
            const auto& Ref=Asset->GetRefSkeleton();
            const int32 Root=Ref.FindBoneIndex(Arm);
            TArray<FMatrix44f> Matrices;
            TArray<FVector3f> Points;
            Layer->CacheRefToLocalMatrices(Matrices);
            USkeletalMeshComponent::ComputeSkinnedPositions(Layer,Points,Matrices,Shape,*Weights);
            const FTransform ToObject=Layer->GetComponentTransform().GetRelativeTransform(Frame);
            for (const auto& Section:Shape.RenderSections)
                for (uint32 V=Section.BaseVertexIndex;V<Section.BaseVertexIndex+Section.NumVertices;++V)
                {
                    const FVector P=ToObject.TransformPosition(FVector(Points[V]));
                    const FVector Out=(P-Box.GetCenter()).GetAbs()-Box.GetExtent();
                    const double Distance=(FVector::Max(Out,FVector::ZeroVector).Size()+FMath::Min(0.,Out.GetMax()))*Frame.GetScale3D().X;
                    if (Distance>=Best) continue;
                    int32 Main=0;
                    for (uint32 I=1;I<Weights->GetMaxBoneInfluences();++I)
                        if (Weights->GetBoneWeight(V,I)>Weights->GetBoneWeight(V,Main)) Main=I;
                    const int32 Bone=Section.BoneMap[Weights->GetBoneIndex(V,Main)];
                    if (Bone==Root || Ref.BoneIsChildOf(Bone,Root)) continue;
                    Best=Distance;
                    Where=Ref.GetBoneName(Bone).ToString()+TEXT(" ")+FVector(Points[V]).ToCompactString();
                }
        }
        return Best;
    }

    static void Run(const TArray<FString>& Args)
    {
        const FString Folder=Args.Num() ? Args[0] : FString();
        const bool bFront=Args.Num()>1 && Args[1]==TEXT("front"),bItems=Args.Num()>1 && Args[1]==TEXT("items");
        TArray<uint8> Items;
        TArray<UStaticMesh*> Known;
        for (int32 Kind=1;bItems && Kind<96;++Kind)
            if (auto* Mesh=ShadyportLootGesture::Model(uint8(Kind),1); Mesh && !Known.Contains(Mesh))
            {
                Known.Add(Mesh);
                Items.Add(uint8(Kind));
            }
        FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Folder,bFront,bItems,Items,Case=0,Next=0,Ready=-1.,Begun=-1.,Worst=0.,Tight=0.,TightAt=0.,Seen=-1.,TightBone=FString(),Left=0,Pack=0,bFailed=false,bFired=false,
            Lens=TWeakObjectPtr<ACameraActor>()](float) mutable
        {
            UWorld* World=nullptr;
            for (const FWorldContext& Context:GEngine->GetWorldContexts())
                if (Context.WorldType==EWorldType::Game && Context.World()) World=Context.World();
            auto* PC=World ? Cast<AShadyportPlayerController>(World->GetFirstPlayerController()) : nullptr;
            auto* Runner=PC ? Cast<AShadyportCharacter>(PC->GetPawn()) : nullptr;
            if (!Runner || !PC->FieldReady()) return true;
            AShadyportFieldCache* Box=nullptr;
            for (TActorIterator<AShadyportFieldCache> It(World);It;++It) if (It->HeistSite==-2) Box=*It;
            if (!Box) return true;
            const double Now=World->GetTimeSeconds();
            const auto Fail=[&](const TCHAR* Why)
            {
                bFailed=true;
                UE_LOG(LogTemp,Error,TEXT("LOOT_TEST FAIL case=%d %s"),Case,Why);
            };
            const auto Press=[&](FKey Key,EInputEvent Event)
            {
                PC->InputKey(FInputKeyEventArgs(World->GetGameViewport()->Viewport,FInputDeviceId::CreateFromInternalId(0),Key,Event,
                    Event==IE_Pressed ? 1.f : 0.f,false,FPlatformTime::Cycles64()));
            };
            const FVector Front=Box->GetActorForwardVector();
            const auto Pose=[&]
            {
                FVector At=Box->GetActorLocation()+Front*105.;
                At.Z=Runner->GetActorLocation().Z;
                Runner->SetActorLocationAndRotation(At,(-Front).Rotation());
                PC->SetControlRotation((-Front).Rotation());
            };
            if (Ready<0)
            {
                Ready=Now+2.;
                Pose();
                if (PC->MyHUD) PC->MyHUD->bShowHUD=false;
                auto* Camera=World->SpawnActor<ACameraActor>();
                auto* View=Camera->GetCameraComponent();
                View->SetFieldOfView(50);
                View->PostProcessSettings.bOverride_MotionBlurAmount=true;
                View->PostProcessSettings.MotionBlurAmount=0.f;
                Lens=Camera;
                Box->SetFurnitureState(1);
                Box->RevealAll();
                return true;
            }
            if (Now<Ready) return true;
            auto* Body=CastChecked<UShadyportBodyMesh>(Runner->GetMesh());
            if (Begun<0)
            {
                World->GetWorldSettings()->SetTimeDilation(bItems ? .4f : .12f);
                const FVector Foot=Runner->GetActorLocation()-FVector(0,0,Runner->GetSimpleCollisionHalfHeight());
                const FVector Ahead=Runner->GetActorForwardVector(),Side=-Runner->GetActorRightVector();
                const auto Lay=[&](uint8 Kind,double Height)
                {
                    ShadyportLootGesture::Play(*Runner,Kind,1,FTransform(Runner->GetActorRotation(),Foot+Ahead*62.+Side*16.+FVector(0,0,Height)),false);
                };
                if (bItems)
                {
                    PC->CloseFieldInventory();
                    Lay(Items[Case],80.);
                }
                else if (Case<=Drawer1)
                {
                    PC->ServerFieldAccess(++PC->FieldRequest,uint8(ShadyportFieldInventoryUI::EMode::Loot),Box);
                    if (Box->Stock.IsEmpty()) { Fail(TEXT("empty drawers")); Case=Ground; return true; }
                    const auto Item=Box->Stock[0];
                    Left=Box->Stock.Num();
                    Pack=PC->FieldPack.Num();
                    PC->ServerFieldMove(PC->FieldRequest,Item.Id,uint8(ShadyportFieldInventoryUI::EZone::Pack),INDEX_NONE);
                    if (Box->Stock.Num()!=Left-1 || PC->FieldPack.Num()!=Pack+1) Fail(TEXT("the item did not change hands"));
                }
                else if (Case==Ground) { PC->CloseFieldInventory(); Lay(ShadyportTrade::MedicKit,6.); }
                else if (Case==Shelf) Lay(ShadyportFieldGrid::WeaponBase,150.);
                else Lay(ShadyportTrade::MedicKit,80.);
                if (ShadyportLootGesture::Phase(*Runner)<0.) { Fail(TEXT("no gesture")); ++Case; return Case<(bItems ? Items.Num() : int32(Count)); }
                if (!bItems && Case==Mirrored && !Runner->Loot.bMirror) Fail(TEXT("the weapon stayed in the right hand"));
                Begun=Now;
                Next=0;
                Worst=0.;
                Tight=UE_BIG_NUMBER;
                Seen=-1.;
            }
            const double T=Now-Begun;
            if (!bItems && Case==Running) Runner->AddMovementInput(-Runner->GetActorForwardVector(),1.f);
            const FVector Ahead=Runner->GetActorForwardVector();
            const FVector Free=Runner->GetActorRightVector()*(Runner->Loot.bMirror ? 1. : -1.);
            const FVector Eye=Runner->GetActorLocation()+(bFront ? Ahead*225.+Free*60. : Ahead*95.+Free*215.)+FVector(0,0,55);
            if (auto* Camera=Lens.Get())
            {
                Camera->SetActorLocationAndRotation(Eye,(Runner->GetActorLocation()+Ahead*18.+FVector(0,0,15)-Eye).Rotation());
                PC->SetViewTarget(Camera);
            }
            const auto* Object=Runner->Loot.Object.Get();
            if (Object && Object->IsVisible() && T>.33 && T<.62)
            {
                // Between the grab and the release some finger or the palm stays at the object.
                const TCHAR* Side=Runner->Loot.bMirror ? TEXT("_r") : TEXT("_l");
                const FBox Shape=Object->GetStaticMesh()->GetBoundingBox();
                double Nearest=UE_BIG_NUMBER;
                for (const TCHAR* Joint:{TEXT("middle_01"),TEXT("index_03"),TEXT("middle_03"),TEXT("ring_03"),TEXT("thumb_03")})
                {
                    const FVector Hand=Object->GetComponentTransform().InverseTransformPosition(Body->GetBoneLocation(FName(FString(Joint)+Side)));
                    Nearest=FMath::Min(Nearest,FMath::Sqrt(Shape.ComputeSquaredDistanceToPoint(Hand))*Object->GetComponentScale().X);
                }
                Worst=FMath::Max(Worst,Nearest);
            }
            // Until it drops into the open bag, which lies against the back.
            if (Object && Object->IsVisible() && T>.34 && T<.86 && T-Seen>=.02)
            {
                Seen=T;
                FString Bone;
                const double Room=Gap(*Runner,*Object,Bone);
                if (Room<Tight) { Tight=Room; TightAt=T; TightBone=Bone; }
            }
            if (!bItems && Case==Shot && T>.4)
            {
                // The real button, held for a moment.
                if (!bFired) Press(EKeys::LeftMouseButton,IE_Pressed);
                bFired=true;
                if (T<.5) return true;
                Press(EKeys::LeftMouseButton,IE_Released);
                if (Runner->Loot.Object.IsValid()) Fail(TEXT("a shot must drop the gesture"));
                Case=Count;
            }
            constexpr double At[]={.22,.29,.36,.48,.62,.76,.92};
            if (!bItems && Next<int32(UE_ARRAY_COUNT(At)) && T>=At[Next] && !FScreenshotRequest::IsScreenshotRequested())
                FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("%d-%d.png"),Case,Next++),false,false);
            const int32 Last=bItems ? Items.Num() : int32(Count);
            if (Case<Last && T<1.4) return true;
            if (Case<Last)
            {
                UE_LOG(LogTemp,Display,TEXT("LOOT_TEST case=%d kind=%d shots=%d palm=%.1f body=%.1f at %.2f %s"),Case,
                    bItems ? Items[Case] : 0,Next,Worst,Tight,TightAt,*TightBone);
                if (Worst>6.) Fail(TEXT("the object left the hand"));
                if (Tight<0. || Tight>200.) Fail(TEXT("the object went through the body"));
                if (Runner->Loot.Object.IsValid() || ShadyportLootGesture::Phase(*Runner)>=0.) Fail(TEXT("the gesture did not end"));
                Begun=-1;
                World->GetWorldSettings()->SetTimeDilation(1.f);
                Pose();
                Ready=Now+(bItems ? .2 : 1.);
                ++Case;
                if (bItems && Case<Last) return true;
                if (!bItems)
                {
                    if (Case==Mirrored || Case==Shot)
                        for (const EInputEvent Event:{IE_Pressed,IE_Released}) Press(EKeys::N,Event);
                    return true;
                }
            }
            UE_LOG(LogTemp,Display,TEXT("LOOT_TEST %s"),bFailed ? TEXT("DONE WITH FAILURES") : TEXT("PASS"));
            FPlatformMisc::RequestExit(false);
            return false;
        }));
    }
};

namespace
{
    FAutoConsoleCommand LootTest(TEXT("Shadyport.TestLoot"),TEXT("Photograph the loot gesture in the TestZone. Args: folder and optionally front or items."),
        FConsoleCommandWithArgsDelegate::CreateStatic(&FShadyportLootTest::Run));
}
#endif
