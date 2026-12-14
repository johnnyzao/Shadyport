#include "FugaGame.h"
#include "FugaConsume.h"
#include "FugaPlateMotion.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"

namespace
{
    UStaticMeshComponent* MakeSupply(AFugaCharacter* Owner,USceneComponent* Hand,const TCHAR* Name,bool bView)
    {
        auto* Part=NewObject<UStaticMeshComponent>(Owner,Name);
        Part->SetupAttachment(Hand,TEXT("HandGrip_R"));
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        if (bView)
        {
            Part->SetOnlyOwnerSee(true);
            Part->SetCastShadow(false);
            Part->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
        }
        Part->RegisterComponent();
        return Part;
    }
}

bool AFugaCharacter::ShowConsumeGesture() const
{
    if (!Consuming || !OnFootNow()) return false;
    const double Now=Clock();
    // Give attacks the hands without changing the replicated application timer.
    return Now<ConsumeEnd && Now-(IsLocallyControlled() ? LastShotAt : RemoteAt)>.3;
}

void AFugaCharacter::UpdateConsume(bool bCarry)
{
    if (GetNetMode()==NM_DedicatedServer || !FApp::CanEverRender()) return;
    const uint8 Item=ShowConsumeGesture() ? Consuming : 0;
    const auto Gesture=FugaConsume::For(Item);
    const bool bUsing=Gesture!=FugaConsume::EGesture::None && Clock()<ConsumeEnd;
    if (!bUsing && !bSupplyShown)
    {
        // Parent visibility changes propagate to children when switching poses.
        if (ViewSupply && ViewSupply->IsVisible()) ViewSupply->SetVisibility(false);
        if (BodySupply && BodySupply->IsVisible()) BodySupply->SetVisibility(false);
        return;
    }
    if (bUsing && !BodySupply)
    {
        BodySupply=MakeSupply(this,GetMesh(),TEXT("SupplyBody"),false);
        ViewSupply=MakeSupply(this,Arms,TEXT("SupplyView"),true);
    }
    if (!BodySupply || !ViewSupply) return;
    // A recursive visibility change on the arms must never resurrect a spent item.
    if (!bUsing && DressedSupply)
    {
        BodySupply->SetStaticMesh(nullptr);
        ViewSupply->SetStaticMesh(nullptr);
        DressedSupply=0;
    }
    if (bUsing && DressedSupply!=Item)
    {
        FugaConsume::Dress(BodySupply,Item);
        FugaConsume::Dress(ViewSupply,Item);
        DressedSupply=Item;
    }
    // Vests are put on with empty hands.
    const float Phase=FugaConsume::Progress(ConsumeStart,ConsumeEnd,Clock());
    const bool bPlate=Gesture==FugaConsume::EGesture::Plate;
    const bool bProp=BodySupply->GetStaticMesh()!=nullptr && (!bPlate || FugaConsume::PlateMotion(Phase).Held);
    // Follow the perspective switch, which only walks the components that existed at the time.
    if (BodySupply->bOwnerNoSee!=GetMesh()->bOwnerNoSee) BodySupply->SetOwnerNoSee(GetMesh()->bOwnerNoSee);
    if (ViewSupply->bOwnerNoSee!=Arms->bOwnerNoSee) ViewSupply->SetOwnerNoSee(Arms->bOwnerNoSee);
    BodySupply->SetVisibility(bUsing && bProp && !bRagdoll);
    ViewSupply->SetVisibility(bUsing && bProp && IsLocallyControlled() && Arms->IsVisible());
    if (bUsing)
    {
        // The weapon is stowed for the whole use and drawn again by the equip clip afterwards.
        if (Prop->IsVisible()) Prop->SetVisibility(false,true);
        if (OuterProp->IsVisible()) OuterProp->SetVisibility(false,true);
    }
    else
    {
        Prop->SetVisibility(Arms->IsVisible(),true);
        OuterProp->SetVisibility(!bCarry,true);
    }
    bSupplyShown=bUsing;
}

void AFugaCharacter::PoseConsumeView()
{
    if (!ShowConsumeGesture()) return;
    const auto Gesture=FugaConsume::For(Consuming);
    if (Gesture==FugaConsume::EGesture::None) return;
    const double Now=Clock();
    const float Weight=FugaConsume::Blend(ConsumeStart,ConsumeEnd,Now);
    if (Weight<=0.f) return;
    const auto View=FugaConsume::View(Gesture,FugaConsume::Progress(ConsumeStart,ConsumeEnd,Now),Now-ConsumeStart);
    // Same base as the Caldeira hold: the free hand pose of the compact clip, low in the frame.
    const double Motion=bComfort && Gesture!=FugaConsume::EGesture::Plate ? .4 : 1.;
    const FQuat Turn=FRotator(2+Motion*View.Turn.Pitch,-89-Sway*.45f+Motion*View.Turn.Yaw,Motion*View.Turn.Roll).Quaternion();
    // Rotate around the upper body, keeping the grip in frame during large turns.
    const FVector Pivot(0,0,145);
    const FVector Place=FVector(-6-Inertia,2-Lean,-157-Dip)+View.Offset*Motion+Pivot-Turn.RotateVector(Pivot);
    const FTransform Current=Arms->GetRelativeTransform();
    Arms->SetRelativeLocationAndRotation(FMath::Lerp(Current.GetLocation(),Place,double(Weight)),
        FQuat::Slerp(Current.GetRotation(),Turn,Weight));
}
