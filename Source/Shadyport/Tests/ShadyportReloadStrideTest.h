#pragma once
#include "ShadyportCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"

namespace ShadyportReloadStrideTest
{
    inline void Tick(AShadyportCharacter& Player)
    {
        static double Start=-1.;
        static bool Slowed=false, Stepped=false, Restored=false;
        static FQuat First=FQuat::Identity;
        const double Now=Player.Clock();
        if (Start<0.) Start=Now+2.;
        const double Age=Now-Start;
        if (Age<0.) return;
        auto* Move=Player.GetCharacterMovement();
        auto* Mesh=Player.GetMesh();
        Player.AddMovementInput(Player.GetActorForwardVector());
        if (Age<.5)
        {
            Player.ReloadUntil=Start+1.9;
            return;
        }
        if (Age<1.85 && Age>.85 && Player.GetVelocity().Size2D()>100.)
        {
            const FQuat Leg=Mesh->GetSocketTransform(TEXT("calf_l"),RTS_ParentBoneSpace).GetRotation();
            if (!Slowed) First=Leg;
            Slowed|=FMath::IsNearlyEqual(Move->MaxWalkSpeed,ShadyportFps::Pace(0)*.7f);
            Stepped|=First.AngularDistance(Leg)>.15;
        }
        if (Age>2.2)
        {
            Restored=FMath::IsNearlyEqual(Move->MaxWalkSpeed,ShadyportFps::Pace(0));
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RELOAD_STRIDE slow=%d step=%d restored=%d"),Slowed,Stepped,Restored);
            FPlatformMisc::RequestExit(false);
        }
    }
}