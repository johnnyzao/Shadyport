#include "ShadyportGame.h"
#include "ShadyportConnection.h"
#include "ShadyportConsume.h"
#include "ShadyportPlateMotion.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"

namespace
{
    UStaticMeshComponent* MakeSupply(AShadyportCharacter* Owner,USceneComponent* Hand,const TCHAR* Name,bool bView)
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

uint8 AShadyportCharacter::SupplyInHand() const
{
    if (Consuming) return Consuming;
    const auto* PC=Cast<AShadyportPlayerController>(GetController());
    return PC && IsLocallyControlled() && !Out() && !HasCase() ? PC->HeldSupply() : 0;
}

bool AShadyportCharacter::ShowConsumeGesture() const
{
    if (Out() || !SupplyInHand()) return false;
    if (!Consuming) return true;
    const double Now=Clock();
    // Give attacks the hands without changing the replicated application timer.
    return Now<ConsumeEnd && Now-(IsLocallyControlled() ? LastShotAt : RemoteAt)>.3;
}

void AShadyportCharacter::UpdateConsume(bool bCarry)
{
    if (GetNetMode()==NM_DedicatedServer || !FApp::CanEverRender()) return;
    const uint8 Item=ShowConsumeGesture() ? SupplyInHand() : 0;
    const auto Gesture=ShadyportConsume::For(Item);
    const bool bUsing=Gesture!=ShadyportConsume::EGesture::None;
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
        ShadyportConsume::Dress(BodySupply,Item);
        ShadyportConsume::Dress(ViewSupply,Item);
        DressedSupply=Item;
    }
    // Vests are put on with empty hands.
    const float Phase=!Consuming ? .35f : ShadyportConsume::Progress(ConsumeStart,ConsumeEnd,Clock());
    const bool bPlate=Gesture==ShadyportConsume::EGesture::Plate;
    const bool bProp=BodySupply->GetStaticMesh()!=nullptr && (!bPlate || ShadyportConsume::PlateMotion(Phase).Held);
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

void AShadyportCharacter::PoseConsumeView()
{
    if (!ShowConsumeGesture()) return;
    const auto Gesture=ShadyportConsume::For(SupplyInHand());
    if (Gesture==ShadyportConsume::EGesture::None) return;
    const double Now=Clock();
    const float Weight=!Consuming ? 1.f : ShadyportConsume::Blend(ConsumeStart,ConsumeEnd,Now);
    if (Weight<=0.f) return;
    const auto View=ShadyportConsume::View(Gesture,!Consuming ? .35f : ShadyportConsume::Progress(ConsumeStart,ConsumeEnd,Now),Consuming ? Now-ConsumeStart : .5);
    // Same base as the Caldeira hold: the free hand pose of the compact clip, low in the frame.
    const FQuat Turn=FRotator(2+View.Turn.Pitch,-89-Sway*.45f+View.Turn.Yaw,View.Turn.Roll).Quaternion();
    // Rotate around the upper body, keeping the grip in frame during large turns.
    const FVector Pivot(0,0,145);
    const FVector Place=FVector(-6-Inertia,2-Lean,-157-Dip)+View.Offset+Pivot-Turn.RotateVector(Pivot);
    const FTransform Current=Arms->GetRelativeTransform();
    Arms->SetRelativeLocationAndRotation(FMath::Lerp(Current.GetLocation(),Place,double(Weight)),
        FQuat::Slerp(Current.GetRotation(),Turn,Weight));
}
