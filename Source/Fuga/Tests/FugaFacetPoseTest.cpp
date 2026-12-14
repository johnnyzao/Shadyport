#if !UE_BUILD_SHIPPING
#include "FugaGame.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "UnrealClient.h"

namespace FugaFacetPoseTest
{
    void Tick(AFugaCharacter& Runner,USkeletalMeshComponent& Arms,UStaticMeshComponent& Outer,const Facetas::FView& View)
    {
        static int32 Step=0;
        static bool Passed=true;
        const double Now=Runner.GetWorld()->GetTimeSeconds();
        static double Start=Now+1.;
        // Opt-in standalone showcase. Stop directing the camera after the second cut.
        static const bool Showcase=FParse::Param(FCommandLine::Get(),TEXT("FacetShowcase"));
        if (Showcase)
        {
            if (Now<Start || Step>=2) return;
            if (Step==0)
            {
                Runner.Facet=1;
                Runner.EquipUntil=Runner.Clock()+.47;
                Runner.PerspectiveOptions.Mode=FugaSettings::EPerspectiveMode::Third;
                Start=Now+6.;
            }
            else Runner.PerspectiveOptions.Mode=FugaSettings::EPerspectiveMode::First;
            ++Step;
            return;
        }
        if (Now<Start || Step>Facetas::Count*2) return;
        const bool First=Step%2!=0;
        const bool Done=Step==Facetas::Count*2;
        const int32 Choice=Done ? 0 : Step/2+1;
        if (Runner.Facet!=Choice)
        {
            Runner.Facet=Choice;
            Runner.EquipUntil=Runner.Clock()+.47;
        }
        Runner.bComfort=Choice==2;
        Runner.PerspectiveOptions.Mode=First ? FugaSettings::EPerspectiveMode::First : FugaSettings::EPerspectiveMode::Third;
        if (Choice==3) Runner.AddMovementInput(Runner.GetActorForwardVector());
        if (Now-Start<1.35) return;
        const auto* Body=Runner.GetMesh();
        const auto Bone=[&](FName Name){return Body->GetSocketTransform(Name,RTS_Component).GetLocation();};
        const FVector L=Bone(TEXT("hand_l")),R=Bone(TEXT("hand_r"));
        const FVector Axis=Body->GetComponentTransform().InverseTransformVectorNoScale(-Outer.GetForwardVector());
        const bool Ok=(Choice!=3 || Runner.GetVelocity().Size2D()>85.) && Runner.ShowsFirstPerson()==First && Outer.bOwnerNoSee==First &&
            (Done ? !View.Showing() && Arms.IsVisible() :
             View.Ready() && View.Index==Choice-1 && !Arms.IsVisible() && Outer.IsVisible() &&
             Outer.GetAttachParent()==Body && Outer.GetAttachSocketName()==TEXT("HandGrip_R") &&
             (First || (Axis.Z>.4 && Axis.X<-.15 && L.X>10. && R.X<-10. && L.X-R.X>35. && FVector::Dist(Bone(TEXT("HandGrip_R")),R)<20.)));
        Passed&=Ok;
        UE_LOG(LogTemp,Display,TEXT("FUGA_FACET_POSE id=%d first=%d actual=%d speed=%.1f l=%s r=%s grip=%s axis=%s view=%d arms=%d ok=%d"),
            Choice,First,Runner.ShowsFirstPerson(),Runner.GetVelocity().Size2D(),*L.ToString(),*R.ToString(),
            *Bone(TEXT("HandGrip_R")).ToString(),*Axis.ToString(),View.Index,Arms.IsVisible(),Ok);
        FString Folder;
        if (!Done && FParse::Value(FCommandLine::Get(),TEXT("FacetShots="),Folder))
            FScreenshotRequest::RequestScreenshot(Folder/FString::Printf(TEXT("pose%d.png"),Step),false,false);
        ++Step;
        Start=Now;
        if (Done)
        {
            UE_LOG(LogTemp,Display,TEXT("FUGA_TEST %s facet_pose"),Passed ? TEXT("PASS") : TEXT("FAIL"));
            FPlatformMisc::RequestExit(false);
        }
    }
}
#endif
