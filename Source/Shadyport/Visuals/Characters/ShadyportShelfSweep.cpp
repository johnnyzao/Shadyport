#include "ShadyportShelfSweep.h"
#include "ShadyportBodyMesh.h"
#include "ShadyportCharacter.h"
#include "ShadyportFieldCache.h"
#include "AnimationRuntime.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include <cmath>
#include "ShadyportSweepSolver.inl"

using namespace ShadyportSweepMotion;

struct FShadyportShelfSweep
{
    struct FObject
    {
        TWeakObjectPtr<UStaticMeshComponent> Part;
        FTransform Home;
    };
    TWeakObjectPtr<AShadyportFieldCache> Shelf;
    TArray<uint8> Places;
    TArray<FObject> Objects;
    FPlan Plan;
    // Objects already inside the sack.
    int32 Taken=0;
    float Crouch=0;
    bool bMirror=false;
};

namespace
{
    struct FBones { FRig Rig; int32 Foot=INDEX_NONE; };

    const FBones* BonesOf(const USkeletalMesh& Mesh)
    {
        static TMap<TWeakObjectPtr<const USkeletalMesh>,FBones> Known;
        const auto& Ref=Mesh.GetRefSkeleton();
        FBones* Bones=Known.Find(&Mesh);
        if (!Bones || Bones->Rig.Parent.Num()!=Ref.GetNum())
        {
            for (auto It=Known.CreateIterator();It;++It) if (!It.Key().IsValid()) It.RemoveCurrent();
            Bones=&Known.Add(&Mesh,FBones());
            auto& Rig=Bones->Rig;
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
            Bones->Foot=Ref.FindBoneIndex(TEXT("foot_l"));
            Rig.bValid=Rig.bValid && Bones->Foot!=INDEX_NONE && Rig.Partner[Rig.Thigh]!=Rig.Thigh && Rig.Partner[Rig.Calf]!=Rig.Calf &&
                Rig.Partner[Bones->Foot]!=Bones->Foot;
            if (!Rig.bValid) UE_LOG(LogTemp,Error,TEXT("ShelfSweep: %s misses bones of the gesture"),*Mesh.GetName());
        }
        return Bones->Rig.bValid ? Bones : nullptr;
    }

    // Between the component and the space of the solver, where the body looks ahead and the left hand is free.
    struct FView
    {
        const FBones* Bones=nullptr;
        const FGrip* Grip=nullptr;
        FQuat Facing=FQuat::Identity;
        bool bMirror=false;
        FPose Solved;

        FView(TArrayView<const FTransform> Pose,const AShadyportCharacter& Runner,double Turned,bool bInMirror) :
            Facing(FVector::UpVector,FMath::DegreesToRadians(Turned)),bMirror(bInMirror)
        {
            const auto* Body=Cast<UShadyportBodyMesh>(Runner.GetMesh());
            const auto* Mesh=Body ? Body->GetSkeletalMeshAsset() : nullptr;
            Bones=Mesh ? BonesOf(*Mesh) : nullptr;
            if (!Bones || Bones->Rig.Parent.Num()!=Pose.Num()) { Bones=nullptr; return; }
            Grip=&Grips[Body->Throw.bHush ? 1 : 0];
            const FQuat Ahead=Facing.Inverse();
            Solved.P.SetNum(Pose.Num());
            Solved.Q.SetNum(Pose.Num());
            for (int32 I=0;I<Pose.Num();++I)
            {
                Solved.P[I]=Ahead.RotateVector(Pose[I].GetLocation());
                Solved.Q[I]=(Ahead*Pose[I].GetRotation()).GetNormalized();
            }
            if (bMirror) Bones->Rig.Flip(Solved);
        }
        FVector In(const FVector& P) const
        {
            const FVector V=Facing.UnrotateVector(P);
            return FVector(bMirror ? -V.X : V.X,V.Y,V.Z);
        }
        FVector Out(const FVector& P) const { return Facing.RotateVector(FVector(bMirror ? -P.X : P.X,P.Y,P.Z)); }
        FQuat Out(const FQuat& Q) const { return (Facing*(bMirror ? FRig::Flat(Q) : Q)).GetNormalized(); }
    };
}

TSharedPtr<FShadyportShelfSweep> ShadyportShelfSweep::Make(AShadyportCharacter& Runner,AShadyportFieldCache& Shelf,const TArray<uint8>& Places,double Wait)
{
    if (Places.Num()<2) return nullptr;
    auto Sweep=MakeShared<FShadyportShelfSweep>();
    Sweep->Shelf=&Shelf;
    Sweep->Places=Places;
    // A little longer than the gesture, in case the runner disappears halfway.
    Shelf.Lend(Places,Wait+Clip+ShadyportLootReveal::SweepGap(Places.Num())*(Places.Num()-1)+.5);
    return Sweep;
}

void ShadyportShelfSweep::Begin(FShadyportShelfSweep& Sweep,const AShadyportCharacter& Runner,bool bMirror)
{
    Sweep.bMirror=bMirror;
    Sweep.Crouch=Runner.bIsCrouched ? 1.f : 0.f;
    Sweep.Taken=0;
    Sweep.Objects.Reset();
    TArray<FSpot> Spots;
    const auto* Shelf=Sweep.Shelf.Get();
    const FTransform Body=Runner.GetMesh()->GetComponentTransform();
    for (const uint8 Place:Sweep.Places)
    {
        FSpot& Spot=Spots.AddDefaulted_GetRef();
        auto& Object=Sweep.Objects.AddDefaulted_GetRef();
        if (!Shelf) continue;
        Spot.X=Shelf->ShelfSide(Place)*(bMirror ? -1. : 1.);
        Spot.Z=Body.InverseTransformPosition(Shelf->ShelfFoot(Place)).Z;
        Object.Part=Shelf->ShownPart(Place);
        if (const auto* Part=Object.Part.Get()) Object.Home=Part->GetComponentTransform();
    }
    Sweep.Plan.Bake(Spots);
}

double ShadyportShelfSweep::Seconds(const FShadyportShelfSweep& Sweep) { return Sweep.Plan.Seconds(); }
double ShadyportShelfSweep::ClipTime(const FShadyportShelfSweep& Sweep,double T) { return Sweep.Plan.ClipTime(T); }

void ShadyportShelfSweep::Tend(FShadyportShelfSweep& Sweep,const AShadyportCharacter& Runner,double T,float Dt)
{
    Sweep.Crouch=FMath::FInterpConstantTo(Sweep.Crouch,Runner.bIsCrouched ? 1.f : 0.f,Dt,5.f);
    if (!Sweep.Shelf.IsValid()) return;
    for (;Sweep.Objects.IsValidIndex(Sweep.Taken) && T>=Sweep.Plan.LeaveAt(Sweep.Taken)+Fly;++Sweep.Taken)
        if (auto* Part=Sweep.Objects[Sweep.Taken].Part.Get()) Part->SetVisibility(false);
}

void ShadyportShelfSweep::GiveBack(FShadyportShelfSweep& Sweep)
{
    if (auto* Shelf=Sweep.Shelf.Get()) Shelf->Return();
    Sweep.Shelf.Reset();
    Sweep.Objects.Reset();
}

void ShadyportShelfSweep::Apply(TArrayView<FTransform> Pose,const FShadyportShelfSweep& Sweep,const AShadyportCharacter& Runner,double T,double Turned,double Weight)
{
    FView View(Pose,Runner,Turned,Sweep.bMirror);
    if (!View.Bones || Weight<=0.) return;
    const FRig& Rig=View.Bones->Rig;
    FSweep(Rig,View.Bones->Foot,*View.Grip,View.Solved,Sweep.Plan,T,Sweep.Crouch,Runner.Loot.Legs).Run(Weight);
    if (Sweep.bMirror) Rig.Flip(View.Solved);
    for (int32 I=Rig.Pelvis;I<Pose.Num();++I)
    {
        Pose[I].SetLocation(View.Facing.RotateVector(View.Solved.P[I]));
        Pose[I].SetRotation((View.Facing*View.Solved.Q[I]).GetNormalized());
    }
}

void ShadyportShelfSweep::Place(TArrayView<const FTransform> Pose,const FShadyportShelfSweep& Sweep,const AShadyportCharacter& Runner,
    double T,double Turned,const FVector& Flight,UStaticMeshComponent& Sack)
{
    FView View(Pose,Runner,Turned,Sweep.bMirror);
    if (!View.Bones) return;
    const FSweep Solver(View.Bones->Rig,View.Bones->Foot,*View.Grip,View.Solved,Sweep.Plan,T,Sweep.Crouch,Runner.Loot.Legs);
    const FSack Held=Solver.Sack(View.In(Flight));
    // The mesh starts at the mouth, so growing never moves it in the hand.
    Sack.SetRelativeTransform(FTransform(View.Out(Held.At.Q),View.Out(Held.At.P),Held.Scale.ComponentMax(FVector(.01))));

    const FTransform World=Runner.GetMesh()->GetComponentTransform();
    const FVector Mouth=Solver.Mouth();
    for (int32 I=Sweep.Taken;I<Sweep.Objects.Num();++I)
    {
        const double U=(T-Sweep.Plan.LeaveAt(I))/Fly;
        if (U<=0.) break;
        auto* Part=Sweep.Objects[I].Part.Get();
        const UStaticMesh* Mesh=Part ? Part->GetStaticMesh().Get() : nullptr;
        if (!Mesh || U>=1.) continue;
        const FTransform& Home=Sweep.Objects[I].Home;
        const FVector Middle=Mesh->GetBoundingBox().GetCenter();
        const FVector From=View.In(World.InverseTransformPosition(Home.TransformPosition(Middle)));
        const FVector Centre=World.TransformPosition(View.Out(Hop(From,Mouth,U)));
        // Everything ends smaller than the mouth of the sack. A whole row of decoration goes straight in, without turning.
        const double Long=(Mesh->GetBoundingBox().GetSize()*Home.GetScale3D()).GetMax();
        const double Spin=Long>45. ? 0. : Sweep.bMirror ? -70. : 70.;
        const FQuat Turn=FQuat(FVector::UpVector,FMath::DegreesToRadians(Spin*U))*Home.GetRotation();
        const FVector Size=Home.GetScale3D()*FMath::Lerp(1.,FMath::Min(.32,12./FMath::Max(1.,Long)),Ease(0.,1.,U));
        Part->SetWorldTransform(FTransform(Turn,Centre-Turn.RotateVector(Middle*Size),Size));
    }
}
