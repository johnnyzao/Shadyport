#include "ShadyportDrink.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportCharacter.h"
#include "ShadyportConsume.h"
#include "ShadyportTradeRules.h"
#include "AnimationRuntime.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include <cmath>
#include "ShadyportDrinkSolver.inl"

namespace ShadyportDrink
{
    using namespace ShadyportDrinkMotion;

    // Seconds between the hold of the weapon and the vial.
    constexpr double Blend=.14;
    // How long the cap lies on the floor.
    constexpr double CapSeconds=2.8;

    double Time(const AShadyportCharacter& Runner)
    {
        const auto& Drink=Runner.Drink;
        return FMath::Clamp((Runner.Clock()-Drink.Start)/FMath::Max(.1,Drink.End-Drink.Start),0.,1.)*Use;
    }
    bool Active(const AShadyportCharacter& Runner) { return Runner.Drink.Start>=0. && Runner.Drink.Weight>0.f; }

    void SetShown(UStaticMeshComponent* Part,bool bShow)
    {
        if (!Part) return;
        // Parent visibility changes (vehicle exit, ragdoll) propagate to children; HiddenInGame stays closed.
        if (Part->bHiddenInGame==bShow) Part->SetHiddenInGame(!bShow);
        if (Part->IsVisible()!=bShow) Part->SetVisibility(bShow);
    }

    void Hide(FShadyportDrink& Drink)
    {
        for (const auto& Part:{Drink.Vial,Drink.Liquid,Drink.Cap})
            SetShown(Part.Get(),false);
        Drink.bVial=Drink.bCap=false;
        Drink.Spat=-1;
    }
    UStaticMeshComponent* Make(AShadyportCharacter& Runner,const TCHAR* Name)
    {
        auto* Part=NewObject<UStaticMeshComponent>(&Runner);
        Part->SetMobility(EComponentMobility::Movable);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->SetHiddenInGame(true);
        Part->SetVisibility(false);
        Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Equipment/Drinks/%s.%s"),Name,Name)));
        Part->SetupAttachment(Runner.GetMesh());
        Part->RegisterComponent();
        return Part;
    }
    void Dress(AShadyportCharacter& Runner)
    {
        if (Runner.GetNetMode()==NM_DedicatedServer || !FApp::CanEverRender()) return;
        auto& Drink=Runner.Drink;
        if (!Drink.Vial.IsValid()) Drink.Vial=Make(Runner,TEXT("SM_Drink_Vial"));
        if (!Drink.Liquid.IsValid()) Drink.Liquid=Make(Runner,TEXT("SM_Drink_Liquid"));
        if (!Drink.Cap.IsValid()) Drink.Cap=Make(Runner,TEXT("SM_Drink_Cap"));
        const FString Name=FString::Printf(TEXT("MI_Drink_%s"),Drink.Item==ShadyportTrade::Adrenaline ? TEXT("ADREX") : TEXT("ORVEX"));
        const auto Paint=[](const FString& Asset)
        {
            return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Equipment/Drinks/%s.%s"),*Asset,*Asset));
        };
        Drink.Vial->SetMaterialByName(TEXT("Label"),Paint(Name+TEXT("_Label")));
        Drink.Liquid->SetMaterial(0,Paint(Name));
        Drink.Cap->SetAbsolute(false,false,false);
    }

    void Spit(AShadyportCharacter& Runner)
    {
        auto& Drink=Runner.Drink;
        auto* Cap=Drink.Cap.Get();
        const auto& Body=*Runner.GetMesh();
        Drink.bCap=false;
        if (!Cap) return;
        const FQuat Facing=Body.GetComponentQuat()*FQuat(FVector::UpVector,FMath::DegreesToRadians(CastChecked<UShadyportBodyMesh>(&Body)->ShownTurn()));
        const double Side=Drink.bMirror ? -1. : 1.;
        Drink.CapFrom=Cap->GetComponentTransform();
        Drink.CapSpeed=Facing.RotateVector(FVector(120.*Side,85.,95.));
        Drink.CapAxis=Facing.RotateVector(FVector(.8,-.5*Side,.3*Side).GetSafeNormal());
        Drink.Spat=Runner.Clock();
        const FVector From=Drink.CapFrom.GetLocation();
        Drink.CapFloor=Body.GetComponentLocation().Z;
        FHitResult Hit;
        if (Runner.GetWorld()->LineTraceSingleByChannel(Hit,From,From-FVector(0,0,600),ECC_Visibility,
            FCollisionQueryParams(SCENE_QUERY_STAT(DrinkCap),false,&Runner))) Drink.CapFloor=Hit.ImpactPoint.Z;
        Cap->SetAbsolute(true,true,false);
    }
    void Fall(FShadyportDrink& Drink,double Age)
    {
        auto* Cap=Drink.Cap.Get();
        if (!Cap) return;
        // It flies, lands and slides a hand's width.
        const FVector Middle(0,0,8.3), From=Drink.CapFrom.TransformPosition(Middle);
        constexpr double Gravity=981.;
        const double Drop=FMath::Max(0.,From.Z-Drink.CapFloor-1.3), Up=Drink.CapSpeed.Z;
        const double Land=(Up+FMath::Sqrt(Up*Up+2.*Gravity*Drop))/Gravity, Air=FMath::Min(Age,Land);
        const double Slide=1.-FMath::Exp(-7.*FMath::Max(0.,Age-Land));
        const FVector At=From+Drink.CapSpeed*Air-FVector(0,0,.5*Gravity*Air*Air)+FVector(Drink.CapSpeed.X,Drink.CapSpeed.Y,0)*.075*Slide;
        const FQuat Turn=FQuat(Drink.CapAxis,FMath::DegreesToRadians(900.*Air+70.*Slide))*Drink.CapFrom.GetRotation();
        Cap->SetWorldLocationAndRotation(At-Turn.RotateVector(Middle),Turn);
        SetShown(Cap,true);
    }

    void Update(AShadyportCharacter& Runner,float Dt)
    {
        auto& Drink=Runner.Drink;
        const bool bKit=ShadyportTrade::TrialKit(Runner.Consuming);
        if (!bKit && Drink.Start<0. && Drink.Spat<0.) return;
        auto* Body=Cast<UShadyportBodyMesh>(Runner.GetMesh());
        const double Now=Runner.Clock();
        // Both hands, or the whole body, belong to something else.
        if (!Body || Runner.Out() || Runner.Downed() || Runner.Ride || !Runner.OnFootNow() || Runner.HasCase() || Body->IsSimulatingPhysics())
        {
            Hide(Drink);
            Drink.Start=-1;
            Drink.Weight=0.f;
            Drink.bOwns=false;
            return;
        }
        const bool bUse=bKit && Now<Runner.ConsumeEnd;
        if (bUse && Drink.Start!=Runner.ConsumeStart)
        {
            Hide(Drink);
            Drink.Start=Runner.ConsumeStart;
            Drink.End=Runner.ConsumeEnd;
            Drink.Item=Runner.Consuming;
            Drink.bMirror=Body->HandMirror()>.5f && !Body->bMotionFree;
            // The gesture itself leaves from the arm of the game. Joined late, it has to be blended.
            // A grenade still being put away keeps the hand, so the vial waits for it.
            Drink.Weight=Now-Drink.Start<.15 && !Runner.Utility && !Body->Throw.Active() ? 1.f : 0.f;
            Dress(Runner);
        }
        if (Drink.Start>=0.)
        {
            const double T=Time(Runner), ShotAt=Runner.ShownShotAt();
            const bool bTaken=Now-ShotAt<ShadyportConsume::ShotHold || Runner.ReloadUntil>Now || Runner.Utility || Body->Throw.Active();
            // Once the hand has left, it only comes back when there is something left to see.
            Drink.bOwns=bUse && !bTaken && (Drink.Weight>0.f || T+Blend<=Away-.1);
            // At the end of the use the pose is already the game's.
            Drink.Weight=Now>=Drink.End ? 0.f : FMath::FInterpConstantTo(Drink.Weight,Drink.bOwns ? 1.f : 0.f,Dt,float(1./Blend));
            if (Drink.bCap && T>=ShadyportDrinkMotion::Spit) Spit(Runner);
            if (Drink.Weight<=0.f)
            {
                for (const auto& Part:{Drink.Vial,Drink.Liquid})
                    SetShown(Part.Get(),false);
                if (Drink.Spat<0.) SetShown(Drink.Cap.Get(),false);
                Drink.bVial=Drink.bCap=false;
                if (!bUse) Drink.Start=-1;
            }
        }
        if (Drink.Spat>=0.)
        {
            if (const double Age=Now-Drink.Spat; Age<CapSeconds) Fall(Drink,Age);
            else
            {
                Drink.Spat=-1;
                SetShown(Drink.Cap.Get(),false);
            }
        }
    }

    const FRig& Rig(const USkeletalMesh& Mesh)
    {
        static TWeakObjectPtr<const USkeletalMesh> Key;
        static FRig Rig;
        const auto& Ref=Mesh.GetRefSkeleton();
        if (Key.Get()==&Mesh && Rig.Parent.Num()==Ref.GetNum()) return Rig;
        Key=&Mesh;
        Rig=FRig();
        for (int32 Bone=0;Bone<Ref.GetNum();++Bone)
        {
            FString Name=Ref.GetBoneName(Bone).ToString();
            if (Name.EndsWith(TEXT("_l"),ESearchCase::CaseSensitive)) Name=Name.LeftChop(2)+TEXT("_r");
            else if (Name.EndsWith(TEXT("_r"),ESearchCase::CaseSensitive)) Name=Name.LeftChop(2)+TEXT("_l");
            const int32 Other=Ref.FindBoneIndex(FName(*Name));
            Rig.Parent.Add(Ref.GetParentIndex(Bone));
            Rig.Partner.Add(Other==INDEX_NONE ? Bone : Other);
            Rig.Ref.Add(FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Bone).GetRotation());
        }
        Rig.Build([&Ref](const TCHAR* Name){ return Ref.FindBoneIndex(FName(Name)); });
        if (!Rig.bValid) UE_LOG(LogTemp,Error,TEXT("Drink: %s misses bones of the gesture"),*Mesh.GetName());
        return Rig;
    }

    void Apply(TArray<FTransform>& Pose,const USkeletalMesh& Mesh,AShadyportCharacter& Runner,double Turned)
    {
        auto& Drink=Runner.Drink;
        const FRig& Bones=Rig(Mesh);
        const int32 Num=Pose.Num();
        if (!Bones.bValid || Num!=Bones.Parent.Num()) return;
        auto* Body=CastChecked<UShadyportBodyMesh>(Runner.GetMesh());
        const FQuat Facing(FVector::UpVector,FMath::DegreesToRadians(Turned)), Ahead=Facing.Inverse();
        FPose Solved;
        Solved.P.SetNum(Num);
        Solved.Q.SetNum(Num);
        for (int32 I=0;I<Num;++I)
        {
            Solved.P[I]=Ahead.RotateVector(Pose[I].GetLocation());
            Solved.Q[I]=(Ahead*Pose[I].GetRotation()).GetNormalized();
        }
        if (Drink.bMirror) Bones.Flip(Solved);
        const double T=Time(Runner);
        const FHeld Held=FSolver(Bones,Bodies[Body->Throw.bHush ? 1 : 0],Solved,T).Run();
        if (Drink.bMirror) Bones.Flip(Solved);
        const auto Shown=[&](const FPlace& In)
        {
            const FPlace Out=Drink.bMirror ? FRig::Flip(In) : In;
            return FTransform((Facing*Out.Q).GetNormalized(),Facing.RotateVector(Out.P));
        };
        const auto Joint=[&](int32 Bone){ return FTransform((Facing*Solved.Q[Bone]).GetNormalized(),Facing.RotateVector(Solved.P[Bone])); };
        const int32 Hand=Drink.bMirror ? Bones.Partner[Bones.Hand] : Bones.Hand, Head=Bones.Neck[2];
        const FTransform Palm=Joint(Hand), Skull=Joint(Head);

        // Hips and legs stay with the game. The rest is mixed joint by joint, so nothing changes length.
        const double Weight=Ease(0.,1.,Drink.Weight);
        TArray<FTransform,TInlineAllocator<128>> Live;
        Live.Append(Pose);
        TArray<bool,TInlineAllocator<128>> Upper;
        Upper.Init(false,Num);
        for (int32 I=Bones.Spine[0];I<Num;++I)
        {
            const int32 Parent=Bones.Parent[I];
            Upper[I]=I==Bones.Spine[0] || (Parent>=0 && Upper[Parent]);
            if (!Upper[I]) continue;
            const FVector Scale=Pose[I].GetScale3D();
            FTransform To=Joint(I).GetRelativeTransform(Joint(Parent));
            if (Weight<1.)
            {
                FTransform From=Live[I], Base=Live[Parent];
                From.SetScale3D(FVector::OneVector);
                Base.SetScale3D(FVector::OneVector);
                FTransform Mixed;
                Mixed.Blend(From.GetRelativeTransform(Base),To,Weight);
                To=Mixed;
            }
            FTransform Base=Pose[Parent];
            Base.SetScale3D(FVector::OneVector);
            Pose[I]=To*Base;
            Pose[I].NormalizeRotation();
            Pose[I].SetScale3D(Scale);
        }

        auto* Vial=Drink.Vial.Get();
        auto* Liquid=Drink.Liquid.Get();
        auto* Cap=Drink.Cap.Get();
        if (!Vial || !Liquid || !Cap) return;
        for (auto* Part:{Vial,Liquid,Cap})
            if (Part->bOwnerNoSee!=Body->bOwnerNoSee) Part->SetOwnerNoSee(Body->bOwnerNoSee);
        const auto With=[&](const FTransform& Thing,const FTransform& Was,int32 Bone)
        {
            FTransform Is=Pose[Bone];
            Is.SetScale3D(FVector::OneVector);
            return Thing.GetRelativeTransform(Was)*Is;
        };
        // On the way back from a shot the vial returns with the hand already near it.
        Drink.bVial=Held.bVial && (Drink.Weight>=.4f || (Drink.bVial && !Drink.bOwns));
        if (Drink.bVial)
        {
            const FTransform At=With(Shown(Held.Vial),Palm,Hand);
            Vial->SetRelativeLocationAndRotation(At.GetLocation(),At.GetRotation());
            Liquid->SetRelativeLocationAndRotation(At.GetLocation(),At.GetRotation());
            double Depth=0.;
            const FVector Up=Surface(At.GetRotation(),Held.Level,Depth);
            Liquid->SetCustomPrimitiveDataVector4(0,FVector4(Up.X,Up.Y,Up.Z,Depth));
        }
        SetShown(Vial,Drink.bVial);
        SetShown(Liquid,Drink.bVial && Held.Level>.01);
        if (Drink.Spat>=0.) return;
        Drink.bCap=Held.bCap && Drink.bVial;
        if (Drink.bCap)
        {
            // In the hand with the vial, then between the teeth.
            const FTransform At=T<Bite ? With(Shown(Held.Cap),Palm,Hand) : With(Shown(Held.Cap),Skull,Head);
            Cap->SetRelativeLocationAndRotation(At.GetLocation(),At.GetRotation());
        }
        SetShown(Cap,Drink.bCap);
    }
}
