#pragma once
#include "ShadyportMotionPlayer.h"

// itens.js at b93e534. Preserve unfinished edges when the input reverses.
struct FShadyportFreeArm
{
    struct FEdge { double Age, Delta; bool Rapid; };
    TArray<FEdge> Edges;
    double Goal=0, Base=0, Balance=0, Damper=0, Focus=0;
    double Phase=0, Run=0, Walk=0, Soft=0, Clock=0, Flow=0, RunPhase=0, WalkPhase=0;
    // Stride is the normalized leg cycle. Negative keeps the arm on its own clock.
    void Tick(int32 Mode,double Target,double Dt,double Stride=-1.);
    void Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,double Weight);
private:
    struct FJoint
    {
        int32 Index;
        bool Twist,Upper;
        double Portion,Curl,Closure;
    };
    const FReferenceSkeleton* CachedRef=nullptr;
    TArray<FJoint> Chain;
    TArray<FTransform> BindPose;
    TArray<FQuat> TargetPose;
    void Cache(const FReferenceSkeleton& Ref,int32 Clav);
};
