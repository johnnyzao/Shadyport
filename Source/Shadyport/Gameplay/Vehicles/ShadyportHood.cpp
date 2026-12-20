#include "ShadyportCar.h"
#include "ShadyportConnection.h"
#include "ShadyportTrade.h"
#include "ShadyportFleetMeshes.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/StaticMeshComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "GameFramework/Pawn.h"

void PlayHoodAudio(AActor* Car,bool bOpening);

double AShadyportCar::RepairHeightOffset() const
{
    // The alternate hoods turn about their fixed component origin. The GT
    // instead rotates around a hinge at Z=78 in body space (see below).
    return FleetIndex()!=0 && Bonnet ? Bonnet->GetRelativeLocation().Z-78. : 0.;
}

void AShadyportCar::UpdateHood(float Dt,bool Toggle,float Cycle)
{
    // Only cars being repaired need to check for cancellation or a disconnected mechanic.
    if (bRepairHood && HasAuthority())
    {
        bool Active=false;
        for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
        {
            const auto* PC=Cast<AShadyportPlayerController>(It->Get());
            if (PC && PC->Applying==ShadyportTrade::Estiva && PC->RepairTarget.Get()==this && PC->GetPawn())
            {
                Active=true;
                break;
            }
        }
        if (!Active || bBurnt)
        {
            bRepairHood=false;
            ForceNetUpdate();
        }
    }
    const bool GT=FleetIndex()==0;
    if (!GT && (!Bonnet || MotorParts.Num()<5)) return;
    if (Cycle<0 && GetNetMode()==NM_Standalone && IsActorTickEnabled())
    {
        auto* PC=GetWorld()->GetFirstPlayerController();
        if (PC && PC->WasInputKeyJustPressed(EKeys::O) && PC->GetPawn())
        {
            const FVector Nose=GetActorLocation()+GetActorForwardVector()*FleetExtent(FleetIndex()).X;
            if (FVector::DistSquared(Nose,PC->GetPawn()->GetActorLocation())<225.*225.) Toggle=true;
        }
    }
    if (Toggle && !bRepairHood) HoodOpen=!HoodOpen;
    if (GT && !Bonnet && (HoodOpen || bRepairHood || Cycle>0))
    {
        UStaticMesh* Mesh=Body->GetStaticMesh();
        const int32 Slot=Mesh ? Mesh->GetMaterialIndex(TEXT("GTBonnet")) : INDEX_NONE;
        auto* HiddenPanel=Slot!=INDEX_NONE ? ShadyportFleetMeshes::WindowMaterial(true) : nullptr;
        if (!HiddenPanel) return;
        Bonnet=NewObject<UStaticMeshComponent>(this);
        Bonnet->SetupAttachment(Body);
        Bonnet->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Bonnet->SetStaticMesh(Mesh);
        for (int32 I=0;I<Body->GetNumMaterials();++I)
            Bonnet->SetMaterial(I,I==Slot ? Body->GetMaterial(Slot) : HiddenPanel);
        Bonnet->RegisterComponent();
        Body->SetMaterial(Slot,HiddenPanel);
    }
    if (!Bonnet) return;
    const float Previous=HoodPhase;
    HoodPhase=Cycle>=0 ? Cycle : FMath::Clamp(HoodPhase+((HoodOpen || bRepairHood) ? Dt/.95f : -Dt/.72f),0.f,1.f);
    if (HoodPhase==Previous) return;
    if (Previous==0 || HoodPhase==0) PlayHoodAudio(this,Previous==0);
    const FRotator Rotation((FleetIndex()==UrusVariant ? 48. : 40.)*HoodPhase*HoodPhase*(3.-2.*HoodPhase),0,0);
    Bonnet->SetRelativeRotation(Rotation);
    if (GT)
    {
        const FVector Hinge(92,0,78);
        Bonnet->SetRelativeLocation(Hinge-Rotation.RotateVector(Hinge));
        if (HoodPhase==0) ReleaseGTBonnet();
        return;
    }
    const FVector Pivot=Bonnet->GetRelativeLocation();
    for (int32 I=1;I<5;I+=2)
    {
        const FVector Base=HoodAnchors[I],Rest=HoodAnchors[I+1];
        const FVector Tip=Pivot+Rotation.RotateVector(Rest-Pivot);
        const FQuat Swing=FQuat::FindBetweenNormals((Rest-Base).GetSafeNormal(),(Tip-Base).GetSafeNormal());
        MotorParts[I]->SetRelativeRotation(Swing);
        MotorParts[I+1]->SetRelativeLocationAndRotation(Tip,Swing);
    }
}

void AShadyportCar::ReleaseGTBonnet()
{
    if (!Bonnet || !MotorParts.IsEmpty() || FleetParts.Contains(Bonnet) || !Body->GetStaticMesh()) return;
    const int32 Slot=Body->GetStaticMesh()->GetMaterialIndex(TEXT("GTBonnet"));
    if (Slot!=INDEX_NONE) Body->SetMaterial(Slot,Bonnet->GetMaterial(Slot));
    Bonnet->DestroyComponent();
    Bonnet=nullptr;
}
