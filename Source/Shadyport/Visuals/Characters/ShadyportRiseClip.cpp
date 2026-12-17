#include "ShadyportRiseClip.h"
#include "Engine/SkeletalMesh.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

static constexpr int32 ShadyportRiseContacts=6;

namespace
{
    // Weight of a contact the study holds on the floor: full below 8 cm, none from 20 cm.
    double Planted(double StudyCm) { return 1.-FMath::SmoothStep(8.,20.,StudyCm); }

    // Moves the bone Root and every bone below it rigidly: rotation Turn about Pivot, then Shift.
    void Carry(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,int32 Root,const FQuat& Turn,const FVector& Pivot,const FVector& Shift)
    {
        for (int32 I=Root;I<Pose.Num();++I)
        {
            if (I!=Root && !Ref.BoneIsChildOf(I,Root)) continue;
            Pose[I].SetLocation(Pivot+Turn.RotateVector(Pose[I].GetLocation()-Pivot)+Shift);
            Pose[I].SetRotation((Turn*Pose[I].GetRotation()).GetNormalized());
        }
    }

    // Two-bone reach: the hand to Target, the elbow bending on its own side. The hand keeps its turn.
    void Reach(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const int32 Bones[3],const FVector& Target)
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
        Carry(Pose,Ref,Bones[0],FQuat::FindBetweenVectors(B-A,Elbow-A),A,FVector::ZeroVector);
        const FVector Hand=Pose[Bones[2]].GetLocation();
        Carry(Pose,Ref,Bones[1],FQuat::FindBetweenVectors(Hand-Elbow,A+Dir*Span-Elbow),Elbow,FVector::ZeroVector);
        const FVector Now=Pose[Bones[2]].GetLocation();
        Carry(Pose,Ref,Bones[2],(HandTurn*Pose[Bones[2]].GetRotation().Inverse()).GetNormalized(),Now,FVector::ZeroVector);
    }

    struct FRiseClip
    {
        TArray<FName> Names;
        TArray<float> Data;
        int32 Frames=0, Width=0;
        // Study heights (cm) of hand_l, hand_r, calf_l, calf_r, ball_l, ball_r closing each frame.
        static constexpr int32 Contacts=6;
        float Hz=0, Duration=0;
        bool bValid=false;

        FRiseClip()
        {
            if (!(bValid=Load()))
                UE_LOG(LogTemp,Error,TEXT("ShadyportRiseClip: invalid or missing Shadyport/Motion/Erguer.bin"));
        }

        bool Load()
        {
            TArray<uint8> Bytes;
            if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Shadyport/Motion/Erguer.bin")))) return false;
            FMemoryReader Reader(Bytes);
            uint32 Magic=0,Version=0,Bones=0,Count=0;
            Reader << Magic << Version << Bones << Count << Hz << Duration;
            if (Magic!=0x42475245 || Version!=2 || !Bones || Bones>512 || Count<2 || Count>1000 || !(Hz>0) || !(Duration>0 && Duration<10))
                return false;
            Frames=int32(Count);
            Width=4+4*int32(Bones)+Contacts;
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
            UE_LOG(LogTemp,Display,TEXT("ShadyportRiseClip: %d frames of %d bones, %.2f s"),Frames,Names.Num(),Duration);
            return true;
        }
    };

    const FRiseClip& Clip()
    {
        static const FRiseClip Loaded;
        return Loaded;
    }

    // Bone indices of the clip's tracks on one mesh, rebuilt when the mesh changes.
    struct FMap
    {
        TWeakObjectPtr<const USkeletalMesh> Mesh;
        TArray<int32> Indices;
        int32 Pelvis=INDEX_NONE;
        int32 Joint[ShadyportRiseContacts]={};
        int32 Arm[2][3]={};
        int32 Spine=INDEX_NONE;
        bool bReady=false;
    };
}

double ShadyportRiseClip::Seconds()
{
    return Clip().bValid ? Clip().Duration : 0.;
}

bool ShadyportRiseClip::Apply(const USkeletalMesh& Mesh,TArrayView<FTransform> Pose,double Time,double Weight)
{
    const FRiseClip& C=Clip();
    const FReferenceSkeleton& Ref=Mesh.GetRefSkeleton();
    if (!C.bValid || Weight<=0. || Pose.Num()!=Ref.GetNum()) return false;
    static FMap Map;
    if (Map.Mesh.Get()!=&Mesh)
    {
        Map=FMap();
        Map.Mesh=&Mesh;
        Map.Pelvis=Ref.FindBoneIndex(TEXT("pelvis"));
        Map.bReady=Map.Pelvis>0;
        static const TCHAR* Joints[ShadyportRiseContacts]={TEXT("hand_l"),TEXT("hand_r"),TEXT("calf_l"),TEXT("calf_r"),TEXT("ball_l"),TEXT("ball_r")};
        for (int32 K=0;K<ShadyportRiseContacts;++K) Map.bReady&=(Map.Joint[K]=Ref.FindBoneIndex(Joints[K]))>0;
        static const TCHAR* Arms[2][3]={{TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l")},{TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r")}};
        for (int32 S=0;S<2;++S) for (int32 K=0;K<3;++K) Map.bReady&=(Map.Arm[S][K]=Ref.FindBoneIndex(Arms[S][K]))>0;
        for (const FName Name:C.Names)
        {
            const int32 Index=Ref.FindBoneIndex(Name);
            Map.Indices.Add(Index);
        }
        Map.bReady&=(Map.Spine=Ref.FindBoneIndex(TEXT("spine_01")))>0;
        if (!Map.bReady) UE_LOG(LogTemp,Error,TEXT("ShadyportRiseClip: incompatible skeleton %s"),*Mesh.GetName());
    }
    if (!Map.bReady) return false;

    const double At=FMath::Clamp(Time,0.,double(C.Duration))*C.Hz;
    const int32 Index=FMath::Clamp(FMath::FloorToInt(At),0,C.Frames-2);
    const float* A=C.Data.GetData()+C.Width*Index;
    const float* B=A+C.Width;
    const double Alpha=FMath::Clamp(At-Index,0.,1.);

    TArray<FTransform,TInlineAllocator<160>> Local;
    Local.Append(Ref.GetRefBonePose());
    Local[Map.Pelvis].SetTranslation(FMath::Lerp(FVector(A[1],A[2],A[3]),FVector(B[1],B[2],B[3]),Alpha));
    for (int32 K=0;K<Map.Indices.Num();++K)
    {
        const int32 I=Map.Indices[K];
        if (I<=0) continue;
        const float* QA=A+4+4*K;
        const float* QB=B+4+4*K;
        Local[I].SetRotation(FQuat::Slerp(FQuat(QA[0],QA[1],QA[2],QA[3]),FQuat(QB[0],QB[1],QB[2],QB[3]),Alpha).GetNormalized());
    }
    // As in the study, helpers parented straight to root travel with the pelvis.
    const FVector Offset=Local[Map.Pelvis].GetLocation()-Ref.GetRefBonePose()[Map.Pelvis].GetLocation();
    for (int32 I=1;I<Local.Num();++I)
        if (I!=Map.Pelvis && Ref.GetParentIndex(I)==0) Local[I].AddToTranslation(Offset);

    TArray<FTransform,TInlineAllocator<160>> Component;
    Component.SetNum(Local.Num());
    Component[0]=Local[0];
    for (int32 I=1;I<Local.Num();++I) Component[I]=Local[I]*Component[Ref.GetParentIndex(I)];

    // Plant the study's floor contacts on this body: bones of other proportions leave hands and
    // knees in the air. The legs set the body's height, the arms reach the floor with two-bone IK.
    double Study[ShadyportRiseContacts];
    const int32 Tail=C.Width-ShadyportRiseContacts;
    for (int32 K=0;K<ShadyportRiseContacts;++K) Study[K]=FMath::Lerp(A[Tail+K],B[Tail+K],float(Alpha));
    const double Floor=Component[0].GetLocation().Z;
    double Drop=0., Held=0.;
    for (int32 K=2;K<ShadyportRiseContacts;++K)
    {
        const double W=Planted(Study[K]);
        Drop+=W*(Study[K]-(Component[Map.Joint[K]].GetLocation().Z-Floor));
        Held+=W;
    }
    if (Held>.01)
    {
        Drop*=FMath::Min(1.,Held)/Held;
        for (FTransform& Bone:Component) Bone.AddToTranslation(FVector(0,0,Drop));
    }
    // Arms shorter than the study's leave the hands short of the floor: the trunk leans over
    // from the waist, as far as the planted hands need, up to 30 degrees.
    double Short=0.;
    for (int32 S=0;S<2;++S)
    {
        const double W=Planted(Study[S]);
        if (W<=0.) continue;
        const FVector Shoulder=Component[Map.Arm[S][0]].GetLocation();
        const double Arm=FVector::Dist(Shoulder,Component[Map.Arm[S][1]].GetLocation())+FVector::Dist(Component[Map.Arm[S][1]].GetLocation(),Component[Map.Arm[S][2]].GetLocation());
        const FVector Hand=Component[Map.Arm[S][2]].GetLocation();
        const FVector Target(Hand.X,Hand.Y,Floor+Study[S]);
        Short=FMath::Max(Short,W*(FVector::Dist(Shoulder,Target)-Arm+.5));
    }
    if (Short>0.)
    {
        const FVector Pivot=Component[Map.Spine].GetLocation();
        const FVector Shoulders=(Component[Map.Arm[0][0]].GetLocation()+Component[Map.Arm[1][0]].GetLocation())*.5;
        FVector Ahead=Shoulders-Pivot;
        Ahead.Z=0.;
        if (Ahead.Normalize())
        {
            const FVector Axis=FVector::CrossProduct(Ahead,FVector::UpVector);
            const double Lever=FMath::Max(15.,FVector::Dist2D(Shoulders,Pivot));
            double Angle=FMath::Min(FMath::DegreesToRadians(30.),Short/Lever);
            // Lean towards the floor: the side that lowers the shoulders.
            if (FQuat(Axis,Angle).RotateVector(Shoulders-Pivot).Z>(Shoulders-Pivot).Z) Angle=-Angle;
            Carry(Component,Ref,Map.Spine,FQuat(Axis,Angle),Pivot,FVector::ZeroVector);
        }
    }
    for (int32 S=0;S<2;++S)
    {
        const double W=Planted(Study[S]);
        if (W<=0.) continue;
        const FVector Hand=Component[Map.Arm[S][2]].GetLocation();
        const double Want=Floor+Study[S];
        Reach(Component,Ref,Map.Arm[S],FVector(Hand.X,Hand.Y,FMath::Lerp(Hand.Z,Want,W)));
    }
    const float W=float(FMath::Min(Weight,1.));
    for (int32 I=0;I<Pose.Num();++I)
    {
        if (W>=1.f) Pose[I]=Component[I];
        else Pose[I].Blend(FTransform(Pose[I]),Component[I],W);
    }
    return true;
}
