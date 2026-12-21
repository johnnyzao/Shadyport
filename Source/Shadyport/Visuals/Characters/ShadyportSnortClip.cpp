#include "ShadyportSnortClip.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

namespace
{
    // Per frame: seconds, wR, wL, wHead, contact, bag shown, powder shown, bag XYZ + XYZW, powder XYZ.
    constexpr int32 SnortExtra=17;
    enum ESnortPart : uint8 { SnortSkip, SnortSpine, SnortHead, SnortLeft, SnortRight };

    struct FSnortClip
    {
        TArray<FName> Names;
        TArray<float> Data;
        FVector Nose=FVector::ZeroVector;
        int32 Frames=0, Width=0;
        float Hz=0, Duration=0;
        bool bValid=false;

        FSnortClip()
        {
            if (!(bValid=Load()))
                UE_LOG(LogTemp,Error,TEXT("ShadyportSnortClip: invalid or missing Shadyport/Motion/Sniff.bin"));
        }

        bool Load()
        {
            TArray<uint8> Bytes;
            if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Shadyport/Motion/Sniff.bin")))) return false;
            FMemoryReader Reader(Bytes);
            uint32 Magic=0,Version=0,Bones=0,Count=0;
            float N[3]={};
            Reader << Magic << Version << Bones << Count << Hz << Duration << N[0] << N[1] << N[2];
            if (Magic!=0x42524E53 || Version!=1 || !Bones || Bones>512 || Count<2 || Count>1000 || !(Hz>0) || !(Duration>0 && Duration<10))
                return false;
            Nose=FVector(N[0],N[1],N[2]);
            Frames=int32(Count);
            Width=SnortExtra+4*int32(Bones);
            for (uint32 I=0;I<Bones;++I)
            {
                uint16 Length=0;
                Reader << Length;
                ANSICHAR Name[128]={};
                if (!Length || Length>=sizeof(Name)) return false;
                Reader.Serialize(Name,Length);
                if (Reader.IsError()) return false;
                Names.Add(FName(ANSI_TO_TCHAR(Name)));
            }
            Data.SetNumUninitialized(Width*Frames);
            Reader.Serialize(Data.GetData(),Data.Num()*sizeof(float));
            if (Reader.IsError() || !Reader.AtEnd()) return false;
            for (float V:Data) if (!FMath::IsFinite(V)) return false;
            UE_LOG(LogTemp,Display,TEXT("ShadyportSnortClip: %d frames of %d bones, %.2f s"),Frames,Names.Num(),Duration);
            return true;
        }

        // The two frames around Time and the mix between them.
        void At(double Time,const float*& A,const float*& B,float& Alpha) const
        {
            const double Frame=FMath::Clamp(Time,0.,double(Duration))*Hz;
            const int32 Index=FMath::Clamp(FMath::FloorToInt(Frame),0,Frames-2);
            A=Data.GetData()+Width*Index;
            B=A+Width;
            Alpha=float(FMath::Clamp(Frame-Index,0.,1.));
        }
    };

    const FSnortClip& SnortData()
    {
        static const FSnortClip Loaded;
        return Loaded;
    }

    // Moves the bone Root and every bone below it rigidly: rotation Turn about Pivot.
    void SnortCarry(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,int32 Root,const FQuat& Turn,const FVector& Pivot)
    {
        for (int32 I=Root;I<Pose.Num();++I)
        {
            if (I!=Root && !Ref.BoneIsChildOf(I,Root)) continue;
            Pose[I].SetLocation(Pivot+Turn.RotateVector(Pose[I].GetLocation()-Pivot));
            Pose[I].SetRotation((Turn*Pose[I].GetRotation()).GetNormalized());
        }
    }

    // Two-bone reach: the hand to Target, the elbow bending on its own side. The hand keeps its turn.
    void SnortReach(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const int32 Bones[3],const FVector& Target)
    {
        const FVector A=Pose[Bones[0]].GetLocation(), B=Pose[Bones[1]].GetLocation(), C=Pose[Bones[2]].GetLocation();
        const double Upper=FVector::Dist(A,B), Lower=FVector::Dist(B,C);
        if (Upper<1. || Lower<1.) return;
        const FVector ToTarget=Target-A;
        const double Span=FMath::Clamp(ToTarget.Size(),FMath::Abs(Upper-Lower)+.5,Upper+Lower-.05);
        const FVector Dir=ToTarget.GetSafeNormal();
        FVector Bend=(B-A)-Dir*FVector::DotProduct(B-A,Dir);
        if (!Bend.Normalize()) return;
        const double Cos=FMath::Clamp((Upper*Upper+Span*Span-Lower*Lower)/(2.*Upper*Span),-1.,1.);
        const FVector Elbow=A+Dir*Upper*Cos+Bend*Upper*FMath::Sqrt(1.-Cos*Cos);
        const FQuat HandTurn=Pose[Bones[2]].GetRotation();
        SnortCarry(Pose,Ref,Bones[0],FQuat::FindBetweenVectors(B-A,Elbow-A),A);
        const FVector Hand=Pose[Bones[2]].GetLocation();
        SnortCarry(Pose,Ref,Bones[1],FQuat::FindBetweenVectors(Hand-Elbow,A+Dir*Span-Elbow),Elbow);
        const FVector Now=Pose[Bones[2]].GetLocation();
        SnortCarry(Pose,Ref,Bones[2],(HandTurn*Pose[Bones[2]].GetRotation().Inverse()).GetNormalized(),Now);
    }

    // Bone indices and layer of the clip's tracks on one mesh, rebuilt when the mesh changes.
    struct FSnortMap
    {
        TWeakObjectPtr<const USkeletalMesh> Mesh;
        TArray<int32> Indices;
        TArray<ESnortPart> Parts;
        int32 LeftArm[3]={};
        int32 Head=INDEX_NONE, Neck=INDEX_NONE;
        bool bReady=false;
    };
}

double ShadyportSnortClip::Seconds()
{
    return SnortData().bValid ? SnortData().Duration : 0.;
}

bool ShadyportSnortClip::Apply(const USkeletalMesh& Mesh,TArrayView<FTransform> Pose,double Time,double Weight)
{
    const FSnortClip& C=SnortData();
    const FReferenceSkeleton& Ref=Mesh.GetRefSkeleton();
    if (!C.bValid || Weight<=0. || Pose.Num()!=Ref.GetNum()) return false;
    static FSnortMap Map;
    if (Map.Mesh.Get()!=&Mesh)
    {
        Map=FSnortMap();
        Map.Mesh=&Mesh;
        const int32 Left=Ref.FindBoneIndex(TEXT("clavicle_l")), Right=Ref.FindBoneIndex(TEXT("clavicle_r"));
        Map.Head=Ref.FindBoneIndex(TEXT("head"));
        Map.Neck=Ref.FindBoneIndex(TEXT("neck_01"));
        static const TCHAR* Arm[3]={TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l")};
        Map.bReady=Left>0 && Right>0 && Map.Head>0;
        for (int32 K=0;K<3;++K) Map.bReady&=(Map.LeftArm[K]=Ref.FindBoneIndex(Arm[K]))>0;
        for (const FName Name:C.Names)
        {
            const int32 I=Ref.FindBoneIndex(Name);
            Map.Indices.Add(I);
            ESnortPart Part=SnortSkip;
            if (I>0)
            {
                if (Name.ToString().StartsWith(TEXT("spine_"))) Part=SnortSpine;
                else if (I==Left || Ref.BoneIsChildOf(I,Left)) Part=SnortLeft;
                else if (I==Right || Ref.BoneIsChildOf(I,Right)) Part=SnortRight;
                else Part=SnortHead;
            }
            Map.Parts.Add(Part);
        }
        if (!Map.bReady) UE_LOG(LogTemp,Error,TEXT("ShadyportSnortClip: incompatible skeleton %s"),*Mesh.GetName());
    }
    if (!Map.bReady) return false;

    const float *A,*B;
    float Alpha;
    C.At(Time,A,B,Alpha);
    const auto Mix=[A,B,Alpha](int32 K){ return FMath::Lerp(A[K],B[K],Alpha); };
    const double W=FMath::Min(Weight,1.);
    // Windows of the study: the right arm, the left arm and the head with the chest.
    double Share[5]={0.,W,W*Mix(3),W*Mix(2),W*Mix(1)};

    TArray<FTransform,TInlineAllocator<160>> Local;
    Local.SetNum(Pose.Num());
    Local[0]=Pose[0];
    for (int32 I=1;I<Pose.Num();++I) Local[I]=Pose[I].GetRelativeTransform(Pose[Ref.GetParentIndex(I)]);
    for (int32 K=0;K<Map.Indices.Num();++K)
    {
        const ESnortPart Part=Map.Parts[K];
        const double S=Share[Part];
        if (Part==SnortSkip || S<=0.) continue;
        const float* QA=A+SnortExtra+4*K;
        const float* QB=B+SnortExtra+4*K;
        const FQuat Q=FQuat::Slerp(FQuat(QA[0],QA[1],QA[2],QA[3]),FQuat(QB[0],QB[1],QB[2],QB[3]),Alpha).GetNormalized();
        FTransform& Bone=Local[Map.Indices[K]];
        // The spine keeps the game's own lean and twist and takes the study's change over the plain run.
        if (Part==SnortSpine) Bone.SetRotation((Bone.GetRotation()*FQuat::Slerp(FQuat::Identity,Q,S)).GetNormalized());
        else Bone.SetRotation(FQuat::Slerp(Bone.GetRotation(),Q,S).GetNormalized());
    }
    for (int32 I=1;I<Pose.Num();++I) Pose[I]=Local[I]*Pose[Ref.GetParentIndex(I)];

    // The powder on the back of the left hand meets the right nostril, as contacto.js does in the
    // study: bodies of other proportions would leave it short of the face.
    const double Contact=W*Mix(4);
    if (Contact>0.)
    {
        const FTransform& Hand=Pose[Map.LeftArm[2]];
        const FVector Powder=Hand.TransformPositionNoScale(FVector(Mix(14),Mix(15),Mix(16)));
        const FVector Nostril=Pose[Map.Head].TransformPositionNoScale(C.Nose);
        FVector Error=Nostril-Powder;
        if (Error.Size()>8.) Error=Error.GetSafeNormal()*8.;
        SnortReach(Pose,Ref,Map.LeftArm,Hand.GetLocation()+Error*Contact);
    }
    // Once both hands are down, a quick shake of the head to take the hit, before the weapon is drawn again.
    // Authored in Clay Graph on the earlier driver (Assets/Equipment/Cocaine/Anim_Shake_ClayGraph.usda) and sampled at
    // 30 Hz: neck turn, head turn on top of the neck, and the head's small tilt back, in degrees. Peak 17°, well
    // inside the neck's ±75°.
    static constexpr float Shake[][3]={{0,0,0},{-1.7f,-6.2f,2},{-3.4f,-12.4f,3.9f},{-1,-3.6f,4.3f},{1.5f,5.1f,4.6f},
        {3.9f,13.9f,4.9f},{1.6f,6,5},{-.7f,-2,5},{-2.9f,-9.9f,4.9f},{-1.4f,-4.5f,4.5f},{.2f,.9f,4},{1.8f,6.3f,3.5f},
        {.9f,3.2f,3},{.1f,.2f,2.5f},{-.8f,-2.8f,2},{-.6f,-2.2f,1.6f},{-.5f,-1.7f,1.2f},{-.3f,-1.1f,.8f},{-.2f,-.6f,.4f},{0,0,0}};
    constexpr int32 ShakeFrames=UE_ARRAY_COUNT(Shake);
    constexpr double ShakeStart=2.4;
    const double ShakeFrame=(Time-ShakeStart)*30.;
    if (ShakeFrame>0. && ShakeFrame<ShakeFrames-1)
    {
        const int32 Key=FMath::FloorToInt32(ShakeFrame);
        const float Blend=float(ShakeFrame-Key);
        const auto Sample=[&](int32 Axis){ return W*FMath::Lerp(Shake[Key][Axis],Shake[Key+1][Axis],Blend); };
        const FVector Up=FVector::UpVector;
        if (Map.Neck>0)
            SnortCarry(Pose,Ref,Map.Neck,FQuat(Up,FMath::DegreesToRadians(Sample(0))),Pose[Map.Neck].GetLocation());
        // Mesh space faces +Y, so X runs across the shoulders.
        const FVector Side=FVector::ForwardVector;
        SnortCarry(Pose,Ref,Map.Head,FQuat(Up,FMath::DegreesToRadians(Sample(1)))*FQuat(Side,FMath::DegreesToRadians(Sample(2))),
            Pose[Map.Head].GetLocation());
    }
    return true;
}

bool ShadyportSnortClip::Bag(double Time,FTransform& InHand)
{
    const FSnortClip& C=SnortData();
    if (!C.bValid) return false;
    const float *A,*B;
    float Alpha;
    C.At(Time,A,B,Alpha);
    const auto Mix=[A,B,Alpha](int32 K){ return FMath::Lerp(A[K],B[K],Alpha); };
    InHand=FTransform(FQuat::Slerp(FQuat(A[10],A[11],A[12],A[13]),FQuat(B[10],B[11],B[12],B[13]),Alpha).GetNormalized(),
        FVector(Mix(7),Mix(8),Mix(9)));
    return A[5]>.5f && B[5]>.5f;
}

bool ShadyportSnortClip::Powder(double Time,FVector& InHand)
{
    const FSnortClip& C=SnortData();
    if (!C.bValid) return false;
    const float *A,*B;
    float Alpha;
    C.At(Time,A,B,Alpha);
    InHand=FVector(FMath::Lerp(A[14],B[14],Alpha),FMath::Lerp(A[15],B[15],Alpha),FMath::Lerp(A[16],B[16],Alpha));
    return A[6]>.5f && B[6]>.5f;
}
