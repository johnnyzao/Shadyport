// Included by ShadyportConsumeRig.cpp. Only the presentation follows the A/B switch.
#include "ShadyportDownClip.h"
#include "UObject/UObjectHash.h"

namespace ShadyportSyringe
{
    void Update(AShadyportCharacter& Runner,UStaticMeshComponent& Supply,bool Inject,float Phase)
    {
        auto* Piston=FindObjectFast<UStaticMeshComponent>(&Runner,TEXT("SyringePlunger"));
        const bool UseV6=Inject && ShadyportDownClip::SyringeClip()==ShadyportDownClip::EClip::SyringeGASP;
        if (!UseV6)
        {
            if (Piston)
            {
                Piston->SetVisibility(false);
                Piston->SetHiddenInGame(true);
            }
            if (Inject)
            {
                if (Supply.GetStaticMesh() && Supply.GetStaticMesh()->GetFName()==TEXT("SM_SyringeBarrel"))
                    ShadyportConsume::Dress(&Supply,ShadyportTrade::Syringe);
                ShadyportConsume::AimSyringe(&Supply,*Runner.GetMesh());
            }
            return;
        }

        if (!Piston)
        {
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipment/Syringe/SM_SyringePlunger.SM_SyringePlunger"));
            if (Mesh)
            {
                Piston=NewObject<UStaticMeshComponent>(&Runner,TEXT("SyringePlunger"));
                Piston->SetupAttachment(&Supply);
                Piston->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Piston->SetGenerateOverlapEvents(false);
                Piston->SetStaticMesh(Mesh);
                Piston->RegisterComponent();
            }
        }
        if (Piston && Supply.GetStaticMesh() && Supply.GetStaticMesh()->GetFName()==TEXT("SM_Syringe"))
        {
            if (auto* Barrel=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Equipment/Syringe/SM_SyringeBarrel.SM_SyringeBarrel")))
                Supply.SetStaticMesh(Barrel);
        }
        // The approved viewer normalises the model's 13.56 cm span to 13 cm.
        constexpr double Scale=13./13.56;
        Supply.SetRelativeScale3D(FVector(Scale));
        const auto* Body=Runner.GetMesh();
        const FTransform World=ShadyportDownClip::SyringeGrip(Phase)*Body->GetSocketTransform(TEXT("hand_r"));
        const FTransform Local=World.GetRelativeTransform(Body->GetSocketTransform(Supply.GetAttachSocketName()));
        Supply.SetRelativeLocationAndRotation(Local.GetLocation(),Local.GetRotation());
        if (Piston)
        {
            const bool Visible=Supply.IsVisible() && Supply.GetStaticMesh() && Supply.GetStaticMesh()->GetFName()==TEXT("SM_SyringeBarrel");
            Piston->SetOwnerNoSee(Supply.bOwnerNoSee);
            Piston->SetHiddenInGame(!Visible);
            Piston->SetVisibility(Visible);
            Piston->SetRelativeLocation(FVector((1.1/Scale)*FMath::SmoothStep(112.f,139.f,Phase*240.f),0.,0.));
        }
    }
}
