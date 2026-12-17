#include "ShadyportGame.h"
#include "ShadyportConnection.h"
#include "ShadyportConsume.h"
#include "ShadyportPlateMotion.h"
#include "ShadyportTradeRules.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportSnortClip.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/UObjectHash.h"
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

    // Cocaine: the bag rides hand_r as recorded from the study, the pinch of powder sits in the
    // thumb's hollow on the back of the left hand. Both follow ShadyportSnortClip's timeline.
    void PlaceInHand(UStaticMeshComponent* Part,const USkeletalMeshComponent& Body,FName Bone,const FTransform& InHand)
    {
        const FTransform Hand=Body.GetSocketTransform(Bone);
        const FTransform Socket=Body.GetSocketTransform(Part->GetAttachSocketName());
        const FVector Place=Hand.TransformPositionNoScale(InHand.GetLocation());
        const FQuat Turn=Hand.GetRotation()*InHand.GetRotation();
        Part->SetRelativeLocationAndRotation(Socket.InverseTransformPositionNoScale(Place),Socket.GetRotation().Inverse()*Turn);
    }

    void ShowPowder(AShadyportCharacter* Owner,bool bShow,const FVector& InHand,bool bOwnerNoSee)
    {
        auto* Powder=FindObjectFast<UStaticMeshComponent>(Owner,TEXT("SupplyPowder"));
        if (!Powder && !bShow) return;
        if (!Powder)
        {
            Powder=NewObject<UStaticMeshComponent>(Owner,TEXT("SupplyPowder"));
            Powder->SetupAttachment(Owner->GetMesh(),TEXT("hand_l"));
            Powder->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Powder->SetGenerateOverlapEvents(false);
            Powder->SetCastShadow(false);
            Powder->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
            if (auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Equipamento/Cocaine/MI_Equip_powder.MI_Equip_powder")))
                Powder->SetMaterial(0,Paint);
            // A small heap of 1.1 x 1.1 x 0.6 cm.
            Powder->SetRelativeScale3D(FVector(.011,.011,.006));
            Powder->RegisterComponent();
        }
        if (bShow) Powder->SetRelativeLocation(InHand);
        if (Powder->bOwnerNoSee!=bOwnerNoSee) Powder->SetOwnerNoSee(bOwnerNoSee);
        if (Powder->IsVisible()!=bShow) Powder->SetVisibility(bShow);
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
    // Knocked: only the legendary syringe, injected even while crawling.
    if (Downed() && SupplyInHand()!=ShadyportTrade::Seringa) return false;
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
        ShowPowder(this,false,FVector::ZeroVector,false);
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
    const bool bInject=Gesture==ShadyportConsume::EGesture::Inject;
    // Cocaine follows the recorded clip: the bag is out from 0.6 to 1.3 s, the powder from 0.9 to 1.36 s.
    const bool bSnort=Gesture==ShadyportConsume::EGesture::Snort && ShadyportSnortClip::Seconds()>0.;
    const double SnortAt=Consuming ? ShadyportSnortClip::Seconds()*Phase : .8;
    FTransform BagInHand;
    FVector PowderInHand;
    const bool bBag=bSnort && ShadyportSnortClip::Bag(SnortAt,BagInHand);
    const bool bPowder=bSnort && Consuming && ShadyportSnortClip::Powder(SnortAt,PowderInHand);
    const bool bProp=BodySupply->GetStaticMesh()!=nullptr && (!bPlate || ShadyportConsume::PlateMotion(Phase).Held) &&
        (!bInject || ShadyportConsume::SyringeHeld(Phase)) && (!bSnort || bBag);
    // Follow the perspective switch, which only walks the components that existed at the time.
    if (BodySupply->bOwnerNoSee!=GetMesh()->bOwnerNoSee) BodySupply->SetOwnerNoSee(GetMesh()->bOwnerNoSee);
    if (ViewSupply->bOwnerNoSee!=Arms->bOwnerNoSee) ViewSupply->SetOwnerNoSee(Arms->bOwnerNoSee);
    BodySupply->SetVisibility(bUsing && bProp && !bRagdoll);
    ViewSupply->SetVisibility(bUsing && bProp && IsLocallyControlled() && Arms->IsVisible());
    if (bInject && bUsing && bProp)
    {
        ShadyportConsume::AimSyringe(BodySupply,*GetMesh());
        ShadyportConsume::AimSyringe(ViewSupply,*Arms);
    }
    if (bBag && bUsing && bProp) PlaceInHand(BodySupply,*GetMesh(),TEXT("hand_r"),BagInHand);
    ShowPowder(this,bUsing && bPowder && !bRagdoll,PowderInHand,GetMesh()->bOwnerNoSee);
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
    // Reviving: both hands low in front, pressing on the squad mate.
    const auto* Body=Cast<UShadyportBodyMesh>(GetMesh());
    if (!ShowConsumeGesture() && Body && Body->ReviveBlend()>0.f)
    {
        const float Weight=FMath::SmoothStep(0.f,1.f,Body->ReviveBlend());
        const float Press=2.f*FMath::Max(0.f,float(FMath::Sin(Clock()*2.*PI*1.4)));
        const FQuat Turn=FRotator(-42.f-3.f*Press,-89.f-Sway*.45f,0).Quaternion();
        const FVector Pivot(0,0,145);
        const FVector Place=FVector(2.f-Inertia,2.f-Lean,-166.f-Dip-Press)+Pivot-Turn.RotateVector(Pivot);
        const FTransform Current=Arms->GetRelativeTransform();
        Arms->SetRelativeLocationAndRotation(FMath::Lerp(Current.GetLocation(),Place,double(Weight)),
            FQuat::Slerp(Current.GetRotation(),Turn,Weight));
        return;
    }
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
