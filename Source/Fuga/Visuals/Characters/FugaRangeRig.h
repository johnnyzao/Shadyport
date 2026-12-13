#pragma once

#include "FugaEstaleiro.h"
#include "FugaReloadView.h"
#include "FugaRunnerAppearance.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

// Same skeleton, C2 gloves, socket and animations as the local character in Baía.
// The range has a camera actor instead of a character and never spawns a pawn.
namespace FugaRangeRig
{
    struct FRig
    {
        struct FSleeve
        {
            TWeakObjectPtr<UPrimitiveComponent> Part;
            FTransform Bind;
            bool Left;
        };
        TArray<FSleeve> Sleeves;
        TArray<FSleeve> SupportGlove;
        TWeakObjectPtr<USkeletalMeshComponent> Arms;
        TWeakObjectPtr<UStaticMeshComponent> Model;
        int32 LastPose=INDEX_NONE;
        float Duration=0;
        bool Compact=false;
        FTransform ModelInRig;
        FFugaReloadView ReloadView;

        void Setup(AActor* Owner,UStaticMeshComponent* Piece,int32 Index)
        {
            Compact=Index==1;
            auto* Skin=NewObject<USkeletalMeshComponent>(Owner);
            Skin->SetupAttachment(Owner->GetRootComponent());
            Skin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Skin->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,
                TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple")));
            Skin->RegisterComponent();
            Skin->SetComponentTickEnabled(false);
            Skin->SetCastShadow(false);
            FugaRunnerAppearance::Apply(*Skin,false,true,false,0);
            for (USceneComponent* Child:Skin->GetAttachChildren())
            {
                auto* Part=Cast<UPrimitiveComponent>(Child);
                if (!Part) continue;
                Part->SetOnlyOwnerSee(false);
                const FName Bone=Part->GetAttachSocketName();
                if (Bone==TEXT("upperarm_l") || Bone==TEXT("upperarm_r")) Part->SetVisibility(false);
                else if (Bone==TEXT("lowerarm_l") || Bone==TEXT("lowerarm_r"))
                {
                    // Extend the fabric towards the elbow only. At a wide field of
                    // view the end of the original third-person sleeve enters frame.
                    auto Bind=Part->GetRelativeTransform();
                    const double Length=2.*Part->CalcBounds(FTransform::Identity).BoxExtent.Z*Bind.GetScale3D().Z;
                    if (Length>18.)
                    {
                        Bind.AddToTranslation(Bind.GetRotation().RotateVector(FVector(0,0,-Length*.32)));
                        Bind.SetScale3D(Bind.GetScale3D()*FVector(1,1,1.64));
                        Part->SetRelativeTransform(Bind);
                    }
                    Sleeves.Add({Part,Bind,Bone==TEXT("lowerarm_l")});
                }
                else if (Bone.ToString().EndsWith(TEXT("_l")))
                    SupportGlove.Add({Part,Part->GetRelativeTransform(),true});
            }
            Piece->AttachToComponent(Skin,FAttachmentTransformRules::SnapToTargetIncludingScale,TEXT("HandGrip_R"));
            Estaleiro::AttachModel(Piece,Index);
            Arms=Skin;
            Model=Piece;
        }

        void Animate(float Aim,float Run,float ReloadPhase,float Swap,bool Reduced,float Motion)
        {
            if (!Arms.IsValid()) return;
            const int32 Pose=ReloadPhase>=0 ? 2 : Swap>0 ? 3 : Run>.45f && Aim<.05f && !Reduced ? 1 : 0;
            auto* Skin=Arms.Get();
            if (Pose==0 && LastPose==0) return;
            if (Pose!=LastPose)
            {
                const FString Group=Compact ? TEXT("Pistol") : TEXT("Rifle");
                const FString Base=TEXT("/Game/Characters/Mannequins/Anims/")+Group+TEXT("/");
                const FString Names[]={TEXT("MF_")+Group+TEXT("_Idle_ADS"),TEXT("Jog/MF_")+Group+TEXT("_Jog_Fwd"),
                    TEXT("MM_")+Group+TEXT("_Reload"),TEXT("MM_")+Group+TEXT("_Equip")};
                auto* Clip=LoadObject<UAnimSequence>(nullptr,*(Base+Names[Pose]));
                if (!Clip) return;
                Skin->PlayAnimation(Clip,Pose<2);
                Duration=Clip->GetPlayLength();
                Skin->SetPlayRate(0.f);
                LastPose=Pose;
            }
            const float Positions[]={0.f,FMath::Fmod(Motion/(4.f*PI),1.f),ReloadPhase,1.f-Swap};
            Skin->SetPosition(Duration*Positions[Pose],false);
            Skin->TickAnimation(0.f,false);
            Skin->RefreshBoneTransforms();
            ModelInRig=Model->GetRelativeTransform()*Skin->GetSocketTransform(TEXT("HandGrip_R"),RTS_Component);
        }

        void FrameSleeves(const FTransform& Camera,float Reload,int32 Design)
        {
            const FVector Palm=FMath::Lerp(Arms->GetSocketLocation(TEXT("hand_l")),
                Arms->GetSocketLocation(TEXT("middle_01_l")),.73);
            const FVector Offset=ReloadView.SupportOffset(Palm,Design)+
                Model->GetComponentTransform().TransformVectorNoScale(FVector(-.65,1.48,.5)*(Compact ? 1.-Reload : 0.));
            for (const auto& Piece:SupportGlove)
            {
                if (!Piece.Part.IsValid()) continue;
                const auto Socket=Arms->GetSocketTransform(Piece.Part->GetAttachSocketName());
                Piece.Part->SetWorldLocation((Piece.Bind*Socket).GetLocation()+Offset);
            }
            // Third-person clips can swing an elbow between the lens and the centre.
            // Keep the glove on its animation and turn the forearm about the wrist.
            for (bool Left:{true,false})
            {
                const auto Elbow=Arms->GetSocketTransform(Left ? TEXT("lowerarm_l") : TEXT("lowerarm_r"));
                const auto Wrist=Arms->GetSocketLocation(Left ? TEXT("hand_l") : TEXT("hand_r"));
                const auto TowardEdge=Camera.TransformVectorNoScale(FVector(-.87,Left ? -.47 : .48,-.80));
                const auto Turn=FQuat::FindBetweenNormals((Elbow.GetLocation()-Wrist).GetSafeNormal(),TowardEdge.GetSafeNormal());
                for (const auto& Sleeve:Sleeves)
                {
                    if (Sleeve.Left!=Left || !Sleeve.Part.IsValid()) continue;
                    const auto Original=Sleeve.Bind*Elbow;
                    const FVector Shift=Left ? Offset : FVector::ZeroVector;
                    Sleeve.Part->SetWorldLocationAndRotation(Wrist+Turn.RotateVector(Original.GetLocation()-Wrist)+Shift,
                        Turn*Original.GetRotation());
                }
            }
        }
    };
}
