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
    return Bonnet ? Bonnet->GetRelativeLocation().Z-78. : 0.;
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
            if (PC && PC->Applying==ShadyportTrade::RepairKit && PC->RepairTarget.Get()==this && PC->GetPawn())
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
    if (!Bonnet || MotorParts.Num()<5) return;
    if (Cycle<0 && GetNetMode()==NM_Standalone && IsActorTickEnabled())
    {
        auto* PC=GetWorld()->GetFirstPlayerController();
        if (PC && PC->WasInputKeyJustPressed(EKeys::O) && PC->GetPawn())
        {
            const FVector Nose=GetActorLocation()+GetActorForwardVector()*(EngineEnd()*FleetExtent(FleetIndex()).X);
            if (FVector::DistSquared(Nose,PC->GetPawn()->GetActorLocation())<225.*225.) Toggle=true;
        }
    }
    if (Toggle && !bRepairHood) HoodOpen=!HoodOpen;
    const float Previous=HoodPhase;
    HoodPhase=Cycle>=0 ? Cycle : FMath::Clamp(HoodPhase+((HoodOpen || bRepairHood) ? Dt/.95f : -Dt/.72f),0.f,1.f);
    if (HoodPhase==Previous) return;
    if (Previous==0 || HoodPhase==0) PlayHoodAudio(this,Previous==0);
    const FRotator Rotation(EngineEnd()*(HasDoorParts(FleetIndex()) ? 48. : 40.)*HoodPhase*HoodPhase*(3.-2.*HoodPhase),0,0);
    Bonnet->SetRelativeRotation(Rotation);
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
