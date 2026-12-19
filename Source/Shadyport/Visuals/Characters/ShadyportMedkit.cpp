#include "ShadyportMedkit.h"
#include "ShadyportCharacter.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "UObject/UObjectHash.h"

namespace ShadyportMedkit
{
static TAutoConsoleVariable<int32> Variant(TEXT("Shadyport.Medkit"),0,
    TEXT("0 original, 1 Costelas over locomotion. Does not change the replicated healing timer."));

struct FClip
{
    TArray<FName> Names;
    TArray<bool> Additive;
    TArray<float> Data;
    int32 Width=0;
    bool Load()
    {
        TArray<uint8> Bytes;
        if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Shadyport/Motion/Posto.bin")))) return false;
        FMemoryReader R(Bytes);
        uint32 Magic=0,Version=0,Count=0,Frames=0,Modes=0;
        float Hz=0,Seconds=0;
        R<<Magic<<Version<<Count<<Frames<<Modes<<Hz<<Seconds;
        if (Magic!=0x42545350 || Version!=1 || !Count || Count>128 || Frames!=301 || Modes!=3 || Hz!=60 || Seconds!=5) return false;
        for (uint32 I=0;I<Count;++I)
        {
            uint16 N=0;
            R<<N;
            ANSICHAR Raw[96]={};
            if (!N || N>=sizeof(Raw)) return false;
            R.Serialize(Raw,N);
            if (R.IsError()) return false;
            const FString Name(ANSI_TO_TCHAR(Raw));
            Names.Add(FName(*Name));
            Additive.Add(Name.StartsWith(TEXT("spine_")) || Name.StartsWith(TEXT("neck_")) || Name==TEXT("head"));
        }
        Width=25+4*Names.Num();
        const int32 Size=Width*301*3;
        if (R.TotalSize()-R.Tell()!=int64(Size)*sizeof(float)) return false;
        Data.SetNumUninitialized(Size);
        R.Serialize(Data.GetData(),Size*sizeof(float));
        for (float V:Data) if (!FMath::IsFinite(V)) return false;
        return !R.IsError();
    }
};

static const FClip* GetClip()
{
    if (!Variant.GetValueOnGameThread()) return nullptr;
    static FClip Clip;
    static const bool Loaded=Clip.Load();
    if (!Loaded)
    {
        static bool Reported=false;
        if (!Reported) UE_LOG(LogTemp,Error,TEXT("Medkit: invalid Posto.bin, using A"));
        Reported=true;
    }
    return Loaded ? &Clip : nullptr;
}

// Blend neighbouring speeds without restarting the action. Sample time comes only from the server clock.
struct FSample
{
    const float *A,*B;
    int32 Width;
    double T,W;
    FSample(const FClip& Clip,double Phase,double Speed)
    {
        const double Frame=FMath::Clamp(Phase,0.,1.)*300.;
        const int32 I=FMath::Min(299,FMath::FloorToInt32(Frame));
        T=Frame-I;
        Width=Clip.Width;
        const int32 Mode=Speed>560. ? 1 : 0;
        W=Mode ? FMath::SmoothStep(560.,850.,Speed) : FMath::SmoothStep(5.,420.,Speed);
        A=Clip.Data.GetData()+(301*Mode+I)*Width;
        B=A+301*Width;
    }
    FQuat Rotation(int32 K) const
    {
        auto Q=[](const float* P){ return FQuat(P[0],P[1],P[2],P[3]); };
        auto At=[&](const float* P){ return FQuat::Slerp(Q(P+K),Q(P+K+Width),T); };
        return FQuat::Slerp(At(A),At(B),W).GetNormalized();
    }
    FTransform Transform(int32 K) const
    {
        auto V=[](const float* P){ return FVector(P[0],P[1],P[2]); };
        auto At=[&](const float* P){ return FMath::Lerp(V(P+K),V(P+K+Width),T); };
        return FTransform(Rotation(K+3),FMath::Lerp(At(A),At(B),W));
    }
    bool Visible(int32 K) const { return A[K+(T>=.5 ? Width : 0)]>.5f; }
};

bool Apply(const USkeletalMesh& Mesh,TArrayView<FTransform> Pose,double Phase,double Speed)
{
    const FClip* Clip=GetClip();
    if (!Clip) return false;
    const auto& Ref=Mesh.GetRefSkeleton();
    const int32 Spine=Ref.FindBoneIndex(TEXT("spine_01"));
    if (Spine<=0 || Pose.Num()!=Ref.GetNum()) return false;
    const FSample S(*Clip,Phase,Speed);
    TArray<FTransform,TInlineAllocator<160>> Local;
    Local.SetNum(Pose.Num());
    TArray<int32,TInlineAllocator<128>> Upper;
    for (int32 I=Spine;I<Pose.Num();++I)
        if (I==Spine || Ref.BoneIsChildOf(I,Spine))
        {
            Upper.Add(I);
            Local[I]=Pose[I].GetRelativeTransform(Pose[Ref.GetParentIndex(I)]);
        }
    for (int32 K=0;K<Clip->Names.Num();++K)
    {
        const int32 I=Ref.FindBoneIndex(Clip->Names[K]);
        if (I<0 || (I!=Spine && !Ref.BoneIsChildOf(I,Spine))) return false;
        const FQuat Q=S.Rotation(25+4*K);
        Local[I].SetRotation(Clip->Additive[K] ? (Local[I].GetRotation()*Q).GetNormalized() : Q);
    }
    for (int32 I:Upper) Pose[I]=Local[I]*Pose[Ref.GetParentIndex(I)];
    return true;
}

bool Props(AShadyportCharacter& Owner,bool Active,double Phase)
{
    const FClip* Clip=Active ? GetClip() : nullptr;
    static const FName Names[]={TEXT("PostoKit"),TEXT("PostoLid"),TEXT("PostoGauze"),TEXT("PostoWrapper")};
    static const TCHAR* Parts[]={TEXT("Kit"),TEXT("Lid"),TEXT("Gauze"),TEXT("Wrapper")};
    UStaticMeshComponent* Pieces[4]={};
    for (int32 I=0;I<4;++I)
    {
        auto*& Part=Pieces[I];
        Part=FindObjectFast<UStaticMeshComponent>(&Owner,Names[I]);
        if (!Part && !Clip && I==0) return false;
        if (!Part && Clip)
        {
            Part=NewObject<UStaticMeshComponent>(&Owner,Names[I]);
            Part->SetupAttachment(Owner.GetMesh(),I<2 ? TEXT("hand_l") : TEXT("hand_r"));
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(
                TEXT("/Game/Shadyport/Equipamento/Posto/SM_Posto_%s.SM_Posto_%s"),Parts[I],Parts[I])));
            Part->RegisterComponent();
        }
        if (!Part || !Part->GetStaticMesh()) Clip=nullptr;
    }
    if (!Clip)
    {
        for (auto* Part:Pieces) if (Part)
        {
            Part->SetHiddenInGame(true);
            Part->SetVisibility(false);
        }
        return false;
    }
    const FSample S(*Clip,Phase,Owner.GetVelocity().Size2D());
    const FTransform Kit=S.Transform(4),Gauze=S.Transform(18);
    const FTransform InHand[]={Kit,S.Transform(11)*Kit,Gauze,Gauze};
    const bool Visible[]={S.Visible(1),S.Visible(1),S.Visible(2),S.Visible(2) && S.Visible(3)};
    for (int32 I=0;I<4;++I)
    {
        auto* Part=Pieces[I];
        Part->SetRelativeTransform(InHand[I]);
        if (Part->bOwnerNoSee!=Owner.GetMesh()->bOwnerNoSee) Part->SetOwnerNoSee(Owner.GetMesh()->bOwnerNoSee);
        Part->SetHiddenInGame(!Visible[I]);
        Part->SetVisibility(Visible[I]);
    }
    return true;
}
}
