// Included once by ShadyportBodyMesh.cpp (kept out of its own translation unit so Live Coding can patch it).
#include "ShadyportDownClip.h"
#include "Engine/SkeletalMesh.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"

namespace
{
    constexpr int32 DownClipContacts=6;
    const TCHAR* const DownClipFiles[]={TEXT("queda"),TEXT("caido"),TEXT("frente"),TEXT("tras"),TEXT("esquerda"),TEXT("direita"),
        TEXT("seringa"),TEXT("erguer"),TEXT("reviver_caido"),TEXT("reviver_ajuda"),TEXT("levantar_caido"),TEXT("levantar_ajuda"),TEXT("seringa_gasp")};
    TAutoConsoleVariable<int32> CVarDownSyringe(TEXT("Shadyport.Seringa"),1,TEXT("0: original syringe, 1: GASPALS v6"));
    static_assert(UE_ARRAY_COUNT(DownClipFiles)==int32(ShadyportDownClip::EClip::Num),"One file per clip");

    // Weight of a contact the study holds on the floor: full below 8 cm, none from 20 cm.
    double ClipPlanted(double StudyCm) { return 1.-FMath::SmoothStep(8.,20.,StudyCm); }

    // Moves the bone Root and every bone below it rigidly: rotation Turn about Pivot, then Shift.
    void ClipCarry(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,int32 Root,const FQuat& Turn,const FVector& Pivot)
    {
        for (int32 I=Root;I<Pose.Num();++I)
        {
            if (I!=Root && !Ref.BoneIsChildOf(I,Root)) continue;
            Pose[I].SetLocation(Pivot+Turn.RotateVector(Pose[I].GetLocation()-Pivot));
            Pose[I].SetRotation((Turn*Pose[I].GetRotation()).GetNormalized());
        }
    }

    // Two-bone reach: the hand to Target, the elbow bending on its own side. The hand keeps its turn.
    void ClipReach(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const int32 Bones[3],const FVector& Target)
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
        ClipCarry(Pose,Ref,Bones[0],FQuat::FindBetweenVectors(B-A,Elbow-A),A);
        const FVector Hand=Pose[Bones[2]].GetLocation();
        ClipCarry(Pose,Ref,Bones[1],FQuat::FindBetweenVectors(Hand-Elbow,A+Dir*Span-Elbow),Elbow);
        const FVector Now=Pose[Bones[2]].GetLocation();
        ClipCarry(Pose,Ref,Bones[2],(HandTurn*Pose[Bones[2]].GetRotation().Inverse()).GetNormalized(),Now);
    }

    struct FDownClipData
    {
        TArray<FName> Names;
        TArray<float> Data;
        int32 Frames=0, Width=0;
        float Hz=0, Duration=0;
        bool bValid=false;

        bool Load(const TCHAR* Stem)
        {
            TArray<uint8> Bytes;
            if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Shadyport/Motion/Caido")/(FString(Stem)+TEXT(".bin"))))) return false;
            FMemoryReader Reader(Bytes);
            uint32 Magic=0,Version=0,Bones=0,Count=0;
            Reader << Magic << Version << Bones << Count << Hz << Duration;
            if (Magic!=0x42475245 || Version!=2 || !Bones || Bones>512 || Count<2 || Count>4000 || !(Hz>0) || !(Duration>0 && Duration<30))
                return false;
            Frames=int32(Count);
            Width=4+4*int32(Bones)+DownClipContacts;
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
            return true;
        }
    };

    struct FDownClipLibrary
    {
        TArray<FTransform> Grips;
        bool LoadGrips()
        {
            TArray<uint8> Bytes;
            if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Shadyport/Motion/Caido/seringa_gasp_grip.bin"))) ||
                Bytes.Num()!=241*7*sizeof(float)) return false;
            FMemoryReader Reader(Bytes);
            Grips.Reserve(241);
            for (int32 I=0;I<241;++I)
            {
                float X,Y,Z,Qx,Qy,Qz,Qw;
                Reader << X << Y << Z << Qx << Qy << Qz << Qw;
                const FVector P(X,Y,Z);
                const FQuat Q(Qx,Qy,Qz,Qw);
                if (P.ContainsNaN() || Q.ContainsNaN() || !Q.IsNormalized()) return false;
                Grips.Emplace(Q.GetNormalized(),P);
            }
            return !Reader.IsError();
        }
        FDownClipData Clips[int32(ShadyportDownClip::EClip::Num)];
        FDownClipLibrary()
        {
            for (int32 I=0;I<UE_ARRAY_COUNT(DownClipFiles);++I)
            {
                Clips[I].bValid=Clips[I].Load(DownClipFiles[I]);
                if (I==int32(ShadyportDownClip::EClip::SeringaGASP))
                {
                    const auto& Original=Clips[int32(ShadyportDownClip::EClip::Seringa)];
                    if (!Clips[I].bValid || Clips[I].Frames!=241 || Clips[I].Hz!=60.f ||
                        Clips[I].Duration!=4.f || Clips[I].Names!=Original.Names || !LoadGrips())
                    {
                        Clips[I].bValid=false;
                        UE_LOG(LogTemp,Warning,TEXT("ShadyportDownClip: GASP syringe unavailable, using original"));
                        continue;
                    }
                }
                if (Clips[I].bValid)
                {
                    UE_LOG(LogTemp,Display,TEXT("ShadyportDownClip: %s %d frames of %d bones, %.2f s"),DownClipFiles[I],Clips[I].Frames,Clips[I].Names.Num(),Clips[I].Duration);
                }
                else
                {
                    UE_LOG(LogTemp,Error,TEXT("ShadyportDownClip: invalid or missing Shadyport/Motion/Caido/%s.bin"),DownClipFiles[I]);
                }
            }
        }
    };

    const FDownClipLibrary& DownClipLibrary()
    {
        static const FDownClipLibrary Loaded;
        return Loaded;
    }

    // Bone indices of the clips' tracks on one mesh. Every clip shares the same track list.
    struct FDownClipMap
    {
        TWeakObjectPtr<const USkeletalMesh> Mesh;
        TArray<int32> Indices;
        int32 Pelvis=INDEX_NONE, Spine=INDEX_NONE;
        int32 Joint[DownClipContacts]={};
        int32 Arm[2][3]={};
        bool bReady=false;
    };

    const FDownClipMap* DownClipMap(const USkeletalMesh& Mesh,const FDownClipData& C)
    {
        static TMap<FObjectKey,FDownClipMap> Maps;
        FDownClipMap& Map=Maps.FindOrAdd(FObjectKey(&Mesh));
        if (Map.Mesh.Get()==&Mesh && Map.Indices.Num()==C.Names.Num()) return Map.bReady ? &Map : nullptr;
        const FReferenceSkeleton& Ref=Mesh.GetRefSkeleton();
        Map=FDownClipMap();
        Map.Mesh=&Mesh;
        Map.Pelvis=Ref.FindBoneIndex(TEXT("pelvis"));
        Map.Spine=Ref.FindBoneIndex(TEXT("spine_01"));
        Map.bReady=Map.Pelvis>0 && Map.Spine>0;
        static const TCHAR* JointBones[DownClipContacts]={TEXT("hand_l"),TEXT("hand_r"),TEXT("calf_l"),TEXT("calf_r"),TEXT("ball_l"),TEXT("ball_r")};
        for (int32 K=0;K<DownClipContacts;++K) Map.bReady&=(Map.Joint[K]=Ref.FindBoneIndex(JointBones[K]))>0;
        static const TCHAR* ArmBones[2][3]={{TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l")},{TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r")}};
        for (int32 S=0;S<2;++S) for (int32 K=0;K<3;++K) Map.bReady&=(Map.Arm[S][K]=Ref.FindBoneIndex(ArmBones[S][K]))>0;
        for (const FName Name:C.Names) Map.Indices.Add(Ref.FindBoneIndex(Name));
        if (!Map.bReady) UE_LOG(LogTemp,Error,TEXT("ShadyportDownClip: incompatible skeleton %s"),*Mesh.GetName());
        return Map.bReady ? &Map : nullptr;
    }
}

ShadyportDownClip::EClip ShadyportDownClip::SyringeClip()
{
    return CVarDownSyringe.GetValueOnAnyThread()==1 && DownClipLibrary().Clips[int32(EClip::SeringaGASP)].bValid
        ? EClip::SeringaGASP : EClip::Seringa;
}

FTransform ShadyportDownClip::SyringeGrip(float Phase)
{
    const auto& Grips=DownClipLibrary().Grips;
    if (Grips.Num()!=241) return FTransform::Identity;
    const float Frame=FMath::Clamp(Phase,0.f,1.f)*240.f;
    const int32 I=FMath::Min(239,FMath::FloorToInt(Frame));
    FTransform Grip;
    Grip.Blend(Grips[I],Grips[I+1],Frame-I);
    return Grip;
}

double ShadyportDownClip::Seconds(EClip Clip)
{
    const FDownClipData& C=DownClipLibrary().Clips[int32(Clip)];
    return C.bValid ? C.Duration : 0.;
}

bool ShadyportDownClip::Sample(const USkeletalMesh& Mesh,EClip Clip,double Time,bool bLoop,FMix& Out)
{
    Out.bValid=false;
    const FDownClipData& C=DownClipLibrary().Clips[int32(Clip)];
    const FReferenceSkeleton& Ref=Mesh.GetRefSkeleton();
    if (!C.bValid) return false;
    const FDownClipMap* Map=DownClipMap(Mesh,C);
    if (!Map) return false;
    const double Length=C.Duration;
    const double T=bLoop ? FMath::Fmod(FMath::Fmod(Time,Length)+Length,Length) : FMath::Clamp(Time,0.,Length);
    const double At=T*C.Hz;
    const int32 Index=FMath::Clamp(FMath::FloorToInt(At),0,C.Frames-2);
    const float* A=C.Data.GetData()+C.Width*Index;
    const float* B=A+C.Width;
    const double Alpha=FMath::Clamp(At-Index,0.,1.);

    Out.Local.Reset();
    Out.Local.Append(Ref.GetRefBonePose());
    Out.Local[Map->Pelvis].SetTranslation(FMath::Lerp(FVector(A[1],A[2],A[3]),FVector(B[1],B[2],B[3]),Alpha));
    for (int32 K=0;K<Map->Indices.Num();++K)
    {
        const int32 I=Map->Indices[K];
        if (I<=0) continue;
        const float* QA=A+4+4*K;
        const float* QB=B+4+4*K;
        Out.Local[I].SetRotation(FQuat::Slerp(FQuat(QA[0],QA[1],QA[2],QA[3]),FQuat(QB[0],QB[1],QB[2],QB[3]),Alpha).GetNormalized());
    }
    const int32 Tail=C.Width-DownClipContacts;
    for (int32 K=0;K<DownClipContacts;++K) Out.Contacts[K]=FMath::Lerp(A[Tail+K],B[Tail+K],float(Alpha));
    Out.bValid=true;
    return true;
}

void ShadyportDownClip::Mix(FMix& A,const FMix& B,double Alpha)
{
    if (!B.bValid || Alpha<=0.) return;
    if (!A.bValid || Alpha>=1. || A.Local.Num()!=B.Local.Num()) { A=B; return; }
    for (int32 I=0;I<A.Local.Num();++I)
    {
        FQuat From=A.Local[I].GetRotation(), To=B.Local[I].GetRotation();
        if ((From|To)<0.) To=-To;
        A.Local[I].SetRotation(FQuat::Slerp(From,To,Alpha).GetNormalized());
        A.Local[I].SetTranslation(FMath::Lerp(A.Local[I].GetTranslation(),B.Local[I].GetTranslation(),Alpha));
    }
    for (int32 K=0;K<DownClipContacts;++K) A.Contacts[K]=FMath::Lerp(A.Contacts[K],B.Contacts[K],Alpha);
}

bool ShadyportDownClip::Apply(const USkeletalMesh& Mesh,const FMix& In,TArrayView<FTransform> Pose,double Weight,const FTransform& Place)
{
    const FReferenceSkeleton& Ref=Mesh.GetRefSkeleton();
    if (!In.bValid || Weight<=0. || Pose.Num()!=Ref.GetNum() || In.Local.Num()!=Ref.GetNum()) return false;
    const FDownClipMap* Map=nullptr;
    for (const FDownClipData& C:DownClipLibrary().Clips) if (C.bValid) { Map=DownClipMap(Mesh,C); break; }
    if (!Map) return false;

    TArray<FTransform,TInlineAllocator<160>> Local(In.Local);
    // As in the study, helpers parented straight to root travel with the pelvis.
    const FVector Offset=Local[Map->Pelvis].GetLocation()-Ref.GetRefBonePose()[Map->Pelvis].GetLocation();
    for (int32 I=1;I<Local.Num();++I)
        if (I!=Map->Pelvis && Ref.GetParentIndex(I)==0) Local[I].AddToTranslation(Offset);
    TArray<FTransform,TInlineAllocator<160>> Component;
    Component.SetNum(Local.Num());
    Component[0]=Local[0];
    for (int32 I=1;I<Local.Num();++I) Component[I]=Local[I]*Component[Ref.GetParentIndex(I)];

    // Plant the study's floor contacts on this body: the legs set the body's height, the arms reach
    // the floor with two-bone IK, the trunk leans over when the arms are short (up to 30 degrees).
    const double* Study=In.Contacts;
    const double Floor=Component[0].GetLocation().Z;
    double Drop=0., Held=0.;
    for (int32 K=2;K<DownClipContacts;++K)
    {
        const double W=ClipPlanted(Study[K]);
        Drop+=W*(Study[K]-(Component[Map->Joint[K]].GetLocation().Z-Floor));
        Held+=W;
    }
    if (Held>.01)
    {
        Drop*=FMath::Min(1.,Held)/Held;
        for (FTransform& Bone:Component) Bone.AddToTranslation(FVector(0,0,Drop));
    }
    double Short=0.;
    for (int32 S=0;S<2;++S)
    {
        const double W=ClipPlanted(Study[S]);
        if (W<=0.) continue;
        const FVector Shoulder=Component[Map->Arm[S][0]].GetLocation();
        const double Arm=FVector::Dist(Shoulder,Component[Map->Arm[S][1]].GetLocation())+
            FVector::Dist(Component[Map->Arm[S][1]].GetLocation(),Component[Map->Arm[S][2]].GetLocation());
        const FVector Hand=Component[Map->Arm[S][2]].GetLocation();
        Short=FMath::Max(Short,W*(FVector::Dist(Shoulder,FVector(Hand.X,Hand.Y,Floor+Study[S]))-Arm+.5));
    }
    if (Short>0.)
    {
        const FVector Pivot=Component[Map->Spine].GetLocation();
        const FVector Shoulders=(Component[Map->Arm[0][0]].GetLocation()+Component[Map->Arm[1][0]].GetLocation())*.5;
        FVector Ahead=Shoulders-Pivot;
        Ahead.Z=0.;
        if (Ahead.Normalize())
        {
            const FVector Axis=FVector::CrossProduct(Ahead,FVector::UpVector);
            const double Lever=FMath::Max(15.,FVector::Dist2D(Shoulders,Pivot));
            double Angle=FMath::Min(FMath::DegreesToRadians(30.),Short/Lever);
            if (FQuat(Axis,Angle).RotateVector(Shoulders-Pivot).Z>(Shoulders-Pivot).Z) Angle=-Angle;
            ClipCarry(Component,Ref,Map->Spine,FQuat(Axis,Angle),Pivot);
        }
    }
    for (int32 S=0;S<2;++S)
    {
        const double W=ClipPlanted(Study[S]);
        if (W<=0.) continue;
        const FVector Hand=Component[Map->Arm[S][2]].GetLocation();
        ClipReach(Component,Ref,Map->Arm[S],FVector(Hand.X,Hand.Y,FMath::Lerp(Hand.Z,Floor+Study[S],W)));
    }
    if (!Place.Equals(FTransform::Identity,1e-4))
        for (FTransform& Bone:Component) Bone=Bone*Place;
    const float W=float(FMath::Min(Weight,1.));
    for (int32 I=0;I<Pose.Num();++I)
    {
        if (W>=1.f) Pose[I]=Component[I];
        else Pose[I].Blend(FTransform(Pose[I]),Component[I],W);
    }
    return true;
}
