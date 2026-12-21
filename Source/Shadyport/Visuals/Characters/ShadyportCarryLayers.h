#pragma once
// Private to ShadyportMotionPlayer.cpp, where the validated Gesture11 clip reader lives.
#include "Engine/Engine.h"
#include "Misc/DelayedAutoRegister.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "ShadyportText.h"
#include "ShadyportCarryStudy.h"

namespace ShadyportCarryLayers
{
    static TWeakObjectPtr<const AShadyportCharacter> Owner;
    static bool Active=false;
    static double Mix=0.;
    static bool NetworkProbe(const AActor* Actor)
    {
        static const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("ShadyportGestureNet"));
        return Probe && Actor && Actor->GetNetMode()==NM_Client && Actor->GetWorld()->GetMapName().EndsWith(TEXT("TestZone"));
    }
    double WeightFor(const AActor* OwnerActor)
    {
        return Active && OwnerActor && (Owner.Get()==OwnerActor || NetworkProbe(OwnerActor)) ? FMath::SmoothStep(0.,1.,Mix) : 0.;
    }
    static TAutoConsoleVariable<int32> Enable(TEXT("Shadyport.CarryLayers"),0,TEXT("TestZone A/B: GASP upper body over the current gait"));
    // -CarryLayers turns B on. Read after engine init: the packaged game has no command line during static init.
    static FDelayedAutoRegisterHelper EnableFromCommandLine(EDelayedRegisterRunPhase::EndOfEngineInit,[]()
    {
        if (FParse::Param(FCommandLine::Get(),TEXT("CarryLayers"))) Enable->Set(1,ECVF_SetByCommandline);
    });
    void Update(const AShadyportCharacter& Actor,float Dt)
    {
        if (!Actor.IsLocallyControlled() || (Actor.GetNetMode()!=NM_Standalone && !NetworkProbe(&Actor))) return;
        if (Owner.Get()!=&Actor)
        {
            Owner=&Actor;
            Active=Actor.GetWorld()->GetMapName().EndsWith(TEXT("TestZone"));
            // Starting directly in B has no previous pose to fade from.
            Mix=Active && Enable.GetValueOnGameThread() ? 1. : 0.;
        }
        if (!Active) return;
        const auto* PC=Cast<APlayerController>(Actor.GetController());
        if (PC && PC->WasInputKeyJustPressed(EKeys::Insert))
        {
            Enable->Set(Enable.GetValueOnGameThread() ? 0 : 1,ECVF_SetByConsole);
            const bool On=Enable.GetValueOnGameThread()!=0;
            if (GEngine) GEngine->AddOnScreenDebugMessage(87421,2.f,FColor::White,
                ShadyportText::Show(On ? TEXT("B - GASP layers") : TEXT("A - Current carry")));
            UE_LOG(LogTemp,Display,TEXT("CarryLayers switch %d"),int(On));
        }
        Mix=FMath::FInterpConstantTo(Mix,Enable.GetValueOnGameThread() ? 1. : 0.,double(Dt),6.25);
    }

    // Sample the rotation relative to the centre of this take, never its rest orientation.
    FQuat Delta(const Gesture11::FGroundOverlay& Bank,int32 Id,double Phase,int32 Track)
    {
        if (!Gesture11::IsGait(Id) || Gesture11::IsLowClip(Id) || !Bank.Has[Id]) return FQuat::Identity;
        const auto& Clip=Bank.Clips[Id];
        const double Frame=FMath::Clamp(Phase,0.,1.)*(Clip.Frames-1);
        const int32 J=FMath::Min(FMath::FloorToInt(Frame),Clip.Frames-2);
        const int32 Width=Gesture11::Library().Width;
        const float* A=Clip.Data.GetData()+Width*J+5+4*Track;
        const float* B=A+Width;
        const FQuat Q=FQuat::Slerp(FQuat(A[0],A[1],A[2],A[3]),FQuat(B[0],B[1],B[2],B[3]),Frame-J);
        return (Clip.Mean[Track].Inverse()*Q).GetNormalized();
    }
}

void FShadyportMotionPlayer::LayerCarry(const FReferenceSkeleton& Ref,TArrayView<FTransform> Pose,double Weight) const
{
    using namespace Gesture11;
    Weight*=FMath::SmoothStep(0.,1.,ShadyportCarryLayers::Mix);
    if (!ShadyportCarryLayers::Active ||
        Weight<=.001 || !IsGait(Current) || IsLowClip(Current) || !bReady || Pose.Num()!=Ref.GetNum()) return;
    static FGroundOverlay Bank;
    static const bool Loaded=Bank.Load(Library());
    if (!Loaded || !Bank.Has[Current]) return;
    static bool Logged=false;
    if (!Logged) { UE_LOG(LogTemp,Display,TEXT("CarryLayers applied GASP clip=%d weight=%.3f"),Current,Weight); Logged=true; }
    const double Phase=Stride(), Alpha=FMath::SmoothStep(0.,.16,Blend);
    const double OldPhase=IsGait(Leaving) ? LeavingTime/ClipOf(Leaving,bAlt,GGround).Duration : 0.;
    // Local rotations only. Descendants inherit each change once, including fingers and weapon sockets.
    struct FMask { FName Bone; double Gain,Limit; };
    static const FMask Masks[]={
        {TEXT("spine_01"),.38,1.8},{TEXT("spine_02"),.38,1.8},{TEXT("spine_03"),.38,1.8},
        {TEXT("spine_04"),.38,1.8},{TEXT("spine_05"),.38,1.8},
        {TEXT("neck_01"),.28,1.5},{TEXT("neck_02"),.28,1.5},
        {TEXT("clavicle_l"),.48,3.},{TEXT("upperarm_l"),.30,8.},{TEXT("lowerarm_l"),.18,4.},
        {TEXT("clavicle_r"),.20,1.5}};
    TArray<FTransform,TInlineAllocator<256>> Parts;
    Parts.SetNumUninitialized(Pose.Num());
    TArray<int32,TInlineAllocator<256>> Branch;
    for (int32 I=Spine;I<Pose.Num();++I)
    {
        if (I!=Spine && !Ref.BoneIsChildOf(I,Spine)) continue;
        Branch.Add(I);
        Parts[I]=Pose[I].GetRelativeTransform(Pose[Ref.GetParentIndex(I)]);
    }
    for (const FMask& M:Masks)
    {
        const int32 Track=Library().Names.IndexOfByKey(M.Bone);
        if (!Indices.IsValidIndex(Track)) continue;
        const int32 Root=Indices[Track];
        FQuat D=ShadyportCarryLayers::Delta(Bank,Current,Phase,Track);
        if (Alpha<1.) D=FQuat::Slerp(ShadyportCarryLayers::Delta(Bank,Leaving,OldPhase,Track),D,Alpha);
        if (!Branch.Contains(Root)) continue;
        // The free arm already follows the ground clip. Blend towards the captured
        // arm, then add a small residual only. Never double the entire arm swing.
        const FQuat Base=Parts[Root].GetRotation();
        const FQuat Captured=Bank.Clips[Current].Mean[Track]*D;
        const bool Free=M.Bone==FName(TEXT("upperarm_l")) || M.Bone==FName(TEXT("lowerarm_l"));
        const FQuat Target=Free ? FQuat::Slerp(Base,Captured,M.Gain*Alpha)*FQuat::Slerp(FQuat::Identity,D,.08)
                                : Base*FQuat::Slerp(FQuat::Identity,D,M.Gain);
        FQuat Correction=(Base.Inverse()*Target).GetNormalized();
        Correction.EnforceShortestArcWith(FQuat::Identity);
        const FVector V=Correction.ToRotationVector().GetClampedToMaxSize(FMath::DegreesToRadians(M.Limit));
        Parts[Root].SetRotation((Base*FQuat::MakeFromRotationVector(V*Weight)).GetNormalized());
    }
    for (const int32 I:Branch) Pose[I]=Parts[I]*Pose[Ref.GetParentIndex(I)];
}
