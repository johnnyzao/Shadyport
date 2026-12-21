#pragma once
#include "CoreMinimal.h"

class USkeletalMesh;
class USkeletalMeshComponent;
struct FReferenceSkeleton;

// No body part enters another (AGENTS.md, anatomy rule): the arms are kept outside the visible body's own
// trunk, hips and thighs, measured on that body's skin, with 1.2 cm of skin contact. An arm that would
// sink into the body is raised outwards from the shoulder, the hand and whatever it holds with it.
// Tests/skin.py checks the same rule on the deformed skin, frame by frame.
struct FShadyportSkinClearance
{
    // Pose: component space of the leader skeleton, in the body's own frame. Weight 0..1 per arm (left, right).
    void Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const USkeletalMeshComponent* Worn,
        const double (&Weight)[2],double Dt);

    double Pushed(int32 Side) const { return Push[Side]; }
private:
    struct FBand
    {
        double Z=0, X0=0, Y0=0, A=1, B=1, H=1;
        int32 Bone=INDEX_NONE;
        FTransform Rest;
    };
    TWeakObjectPtr<const USkeletalMesh> Source;
    const FReferenceSkeleton* LeadRef=nullptr;
    bool bReady=false;
    uint32 Shape=0;
    TArray<FBand> Bands;
    double UpperRadius=0, ForeRadius=0, HandRadius=0, ThighRadius=0;
    double Push[2]={0.,0.};

    void Build(const USkeletalMeshComponent& Worn,const FReferenceSkeleton& Ref);
    // Distance of a point outside the trunk's surface (negative inside), in centimetres.
    double Outside(const FVector& Point,TArrayView<const FTransform> Pose) const;
};
