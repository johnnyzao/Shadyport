#include "ShadyportMedkit.h"
#include "ShadyportCharacter.h"
#include "ShadyportPlateMotion.h"
#include "AnimationRuntime.h"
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
static TAutoConsoleVariable<int32> Variant(TEXT("Shadyport.Medkit"),2,
    TEXT("0 original, 1 Ribs, 2 Shoulder over locomotion. Does not change the replicated healing timer."));

bool KitShoulder() { return Variant.GetValueOnAnyThread()==2; }

struct FClip
{
    TArray<FName> Names;
    TArray<bool> Additive;
    TArray<float> Data;
    int32 Width=0,Frames=0;
    double Seconds=0;
    // Seconds over which the arms leave and regain the weapon carry. Costelas cuts straight in, as approved.
    double In=0,Out=0;
    bool Load(const TCHAR* File,double Length)
    {
        TArray<uint8> Bytes;
        if (!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Shadyport/Motion")/File))) return false;
        FMemoryReader R(Bytes);
        uint32 Magic=0,Version=0,Count=0,Poses=0,Modes=0;
        float Hz=0,Duration=0;
        R<<Magic<<Version<<Count<<Poses<<Modes<<Hz<<Duration;
        if (Magic!=0x42545350 || Version!=1 || !Count || Count>128 || Modes!=3 || Hz!=60 || Duration!=Length || Poses!=uint32(Length*60.)+1) return false;
        Frames=Poses;
        Seconds=Length;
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
        const int32 Size=Width*Frames*3;
        if (R.TotalSize()-R.Tell()!=int64(Size)*sizeof(float)) return false;
        Data.SetNumUninitialized(Size);
        R.Serialize(Data.GetData(),Size*sizeof(float));
        for (float V:Data) if (!FMath::IsFinite(V)) return false;
        return !R.IsError();
    }
};

static const FClip* LoadOnce(const TCHAR* File,double Seconds,double In,double Out)
{
    auto* Clip=new FClip;
    Clip->In=In;
    Clip->Out=Out;
    if (Clip->Load(File,Seconds)) return Clip;
    UE_LOG(LogTemp,Error,TEXT("Gesture: invalid %s, using the original"),File);
    delete Clip;
    return nullptr;
}

static const FClip* GetClip()
{
    const int32 Pick=Variant.GetValueOnGameThread();
    if (Pick==1)
    {
        static const FClip* Ribs=LoadOnce(TEXT("MedicKit.bin"),5.,0.,0.);
        return Ribs;
    }
    if (Pick!=2) return nullptr;
    static const FClip* Shoulder=LoadOnce(TEXT("ShoulderKit.bin"),5.,.18,.18);
    return Shoulder;
}

static const FClip* PlateData()
{
    if (!ShadyportConsume::PlatePalm()) return nullptr;
    static const FClip* Palm=LoadOnce(TEXT("PlatePalm.bin"),2.,.18,.28);
    return Palm;
}

bool PlateClip() { return PlateData()!=nullptr; }

static const FClip* PillsData()
{
    static const FClip* Toss=LoadOnce(TEXT("PillsToss.bin"),2.,.18,.18);
    return Toss;
}

// Blend neighbouring speeds without restarting the action. Sample time comes only from the server clock.
struct FSample
{
    const float *A,*B;
    int32 Width;
    double T,W;
    FSample(const FClip& Clip,double Phase,double Speed)
    {
        const double Frame=FMath::Clamp(Phase,0.,1.)*(Clip.Frames-1);
        const int32 I=FMath::Min(Clip.Frames-2,FMath::FloorToInt32(Frame));
        T=Frame-I;
        Width=Clip.Width;
        const int32 Mode=Speed>440. ? 1 : 0;
        W=Mode ? FMath::SmoothStep(440.,630.,Speed) : FMath::SmoothStep(5.,420.,Speed);
        A=Clip.Data.GetData()+(Clip.Frames*Mode+I)*Width;
        B=A+Clip.Frames*Width;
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
    double Value(int32 K) const
    {
        return FMath::Lerp(FMath::Lerp(A[K],A[K+Width],T),FMath::Lerp(B[K],B[K+Width],T),W);
    }
    bool Visible(int32 K) const { return A[K+(T>=.5 ? Width : 0)]>.5f; }
};

// The recorded turn adds to the one of the stance or stride underneath. Take what exceeds the human range
// out below the ribs, so the chest, the arms and the compress keep their contact.
static void LimitWaist(const FReferenceSkeleton& Ref,TArrayView<FTransform> Pose)
{
    constexpr double Limit=38.;
    const int32 Hip=Ref.FindBoneIndex(TEXT("pelvis")),Chest=Ref.FindBoneIndex(TEXT("spine_05"));
    const int32 Waist[]={Ref.FindBoneIndex(TEXT("spine_01")),Ref.FindBoneIndex(TEXT("spine_02"))};
    if (Hip<0 || Chest<0 || Waist[1]<0) return;
    const auto Delta=[&](int32 Bone)
    {
        return Pose[Bone].GetRotation()*FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Bone).GetRotation().Inverse();
    };
    const FQuat Pelvis=Delta(Hip);
    const FVector Front=(Pelvis.Inverse()*Delta(Chest)).RotateVector(FVector::RightVector);
    const double Yaw=FMath::RadiansToDegrees(FMath::Atan2(-Front.X,Front.Y));
    const double Excess=Yaw-FMath::Clamp(Yaw,-Limit,Limit);
    if (FMath::IsNearlyZero(Excess)) return;
    const FQuat Turn(Pelvis.RotateVector(FVector::UpVector),FMath::DegreesToRadians(-Excess*.5));
    for (const int32 Bone:Waist)
    {
        const FVector Pivot=Pose[Bone].GetLocation();
        for (int32 I=Bone;I<Pose.Num();++I)
            if (I==Bone || Ref.BoneIsChildOf(I,Bone))
            {
                Pose[I].SetLocation(Pivot+Turn.RotateVector(Pose[I].GetLocation()-Pivot));
                Pose[I].SetRotation((Turn*Pose[I].GetRotation()).GetNormalized());
            }
    }
}

// The recorded glance adds to the head underneath. The unarmed idle already hangs it towards the chest, so
// raise that part first: the nod keeps the depth of the study and the neck its human range.
static void LevelHead(const FReferenceSkeleton& Ref,TArrayView<FTransform> Pose,double Weight,double Allowed=0.)
{
    const int32 Chest=Ref.FindBoneIndex(TEXT("spine_05"));
    const int32 Chain[]={Ref.FindBoneIndex(TEXT("neck_01")),Ref.FindBoneIndex(TEXT("head"))};
    if (Chest<0 || Chain[0]<0 || Chain[1]<0) return;
    const auto Delta=[&](int32 Bone)
    {
        return Pose[Bone].GetRotation()*FAnimationRuntime::GetComponentSpaceTransformRefPose(Ref,Bone).GetRotation().Inverse();
    };
    const FQuat Frame=Delta(Chest);
    const FVector Face=(Frame.Inverse()*Delta(Chain[1])).RotateVector(FVector::RightVector);
    const double Down=(FMath::Asin(FMath::Clamp(-Face.Z,-1.,1.))-FMath::DegreesToRadians(Allowed))*Weight;
    if (Down<=0.) return;
    const FQuat Turn(Frame.RotateVector(FVector::ForwardVector),Down*.5);
    for (const int32 Bone:Chain)
    {
        const FVector Pivot=Pose[Bone].GetLocation();
        for (int32 I=Bone;I<Pose.Num();++I)
            if (I==Bone || Ref.BoneIsChildOf(I,Bone))
            {
                Pose[I].SetLocation(Pivot+Turn.RotateVector(Pose[I].GetLocation()-Pivot));
                Pose[I].SetRotation((Turn*Pose[I].GetRotation()).GetNormalized());
            }
    }
}

bool Apply(const USkeletalMesh& Mesh,TArrayView<FTransform> Pose,EAction Action,double Phase,double Speed)
{
    const FClip* Clip=Action==EAction::Plate ? PlateData() : Action==EAction::Pills ? PillsData() : GetClip();
    if (!Clip) return false;
    const auto& Ref=Mesh.GetRefSkeleton();
    const int32 Spine=Ref.FindBoneIndex(TEXT("spine_01"));
    if (Spine<=0 || Pose.Num()!=Ref.GetNum()) return false;
    const FSample S(*Clip,Phase,Speed);
    const double Age=FMath::Clamp(Phase,0.,1.)*Clip->Seconds;
    const double Hold=(Clip->In>0. ? FMath::SmoothStep(0.,Clip->In,Age) : 1.)*
        (Clip->Out>0. ? 1.-FMath::SmoothStep(Clip->Seconds-Clip->Out,Clip->Seconds,Age) : 1.);
    // Costelas keeps the approved look.
    if (Clip->In>0.) LevelHead(Ref,Pose,Hold);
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
        Local[I].SetRotation(Clip->Additive[K] ? (Local[I].GetRotation()*Q).GetNormalized() :
            FQuat::Slerp(Local[I].GetRotation(),Q,Hold).GetNormalized());
    }
    for (int32 I:Upper) Pose[I]=Local[I]*Pose[Ref.GetParentIndex(I)];
    // A sprint bends the spine further: past this the nod would leave the human range.
    if (Clip->In>0.) LevelHead(Ref,Pose,Hold,36.);
    LimitWaist(Ref,Pose);
    return true;
}

bool PlacePlate(const AShadyportCharacter& Owner,double Phase,FTransform& Centre,bool& Seated)
{
    const FClip* Clip=PlateData();
    if (!Clip) return false;
    const FSample S(*Clip,Phase,Owner.GetVelocity().Size2D());
    const auto& Body=*Owner.GetMesh();
    const auto At=[&](int32 K,const TCHAR* Bone)
    {
        FTransform Joint=Body.GetSocketTransform(Bone);
        Joint.SetScale3D(FVector::OneVector);
        return S.Transform(K)*Joint;
    };
    const double Rail=S.Value(2);
    Centre.Blend(At(4,TEXT("hand_r")),At(11,TEXT("spine_05")),float(Rail));
    Seated=Rail>=.5;
    return S.Visible(1);
}

struct FPiece { const TCHAR* Name; const TCHAR* Mesh; const TCHAR* Bone; int32 Set; };
static constexpr FPiece Pieces[]={
    {TEXT("MedicKitKit"),TEXT("SM_MedicKit_Kit"),TEXT("hand_l"),1},
    {TEXT("MedicKitLid"),TEXT("SM_MedicKit_Lid"),TEXT("hand_l"),1},
    {TEXT("MedicKitGauze"),TEXT("SM_MedicKit_Gauze"),TEXT("hand_r"),1},
    {TEXT("MedicKitWrapper"),TEXT("SM_MedicKit_Wrapper"),TEXT("hand_r"),1},
    // Hollow case of the Ombro study, with its contents and both latches.
    {TEXT("MedicKitCase"),TEXT("SM_OpenKit_Case"),TEXT("hand_l"),2},
    {TEXT("MedicKitLid"),TEXT("SM_OpenKit_Lid"),TEXT("hand_l"),2},
    {TEXT("MedicKitLatchL"),TEXT("SM_OpenKit_LatchL"),TEXT("hand_l"),2},
    {TEXT("MedicKitLatchR"),TEXT("SM_OpenKit_LatchR"),TEXT("hand_l"),2},
    {TEXT("MedicKitPad"),TEXT("SM_OpenKit_Pad"),TEXT("hand_r"),2}
};

bool Props(AShadyportCharacter& Owner,bool Active,double Phase)
{
    const FClip* Clip=Active ? GetClip() : nullptr;
    const int32 Set=Clip ? Variant.GetValueOnGameThread() : 0;
    constexpr int32 Count=UE_ARRAY_COUNT(Pieces);
    UStaticMeshComponent* Parts[Count]={};
    bool Ready=Clip!=nullptr;
    for (int32 I=0;I<Count;++I)
    {
        const FPiece& Piece=Pieces[I];
        auto*& Part=Parts[I];
        Part=FindObjectFast<UStaticMeshComponent>(&Owner,Piece.Name);
        if (Piece.Set!=Set) continue;
        if (!Part)
        {
            Part=NewObject<UStaticMeshComponent>(&Owner,Piece.Name);
            Part->SetupAttachment(Owner.GetMesh(),Piece.Bone);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(
                TEXT("/Game/Shadyport/Equipment/MedicKit/%s.%s"),Piece.Mesh,Piece.Mesh)));
            Part->RegisterComponent();
        }
        Ready &= Part->GetStaticMesh()!=nullptr;
    }
    const auto Show=[](UStaticMeshComponent* Part,bool Visible)
    {
        Part->SetHiddenInGame(!Visible);
        Part->SetVisibility(Visible);
    };
    for (int32 I=0;I<Count;++I)
        if (Parts[I] && (!Ready || Pieces[I].Set!=Set)) Show(Parts[I],false);
    if (!Ready) return false;
    const FSample S(*Clip,Phase,Owner.GetVelocity().Size2D());
    const FTransform Kit=S.Transform(4),Gauze=S.Transform(18);
    const auto Latch=[&](double X,double Open,double Close)
    {
        const double Age=Phase*Clip->Seconds;
        const double Turn=1.15*FMath::SmoothStep(Open,Open+.07,Age)*(1.-FMath::SmoothStep(Close,Close+.07,Age));
        return FTransform(FQuat(FVector::ForwardVector,-Turn),FVector(X,8.96,-1.28))*Kit;
    };
    const bool Held=S.Visible(1),Dressing=S.Visible(2);
    const FTransform Places[Count]={Kit,S.Transform(11)*Kit,Gauze,Gauze,
        Kit,S.Transform(11)*Kit,Latch(7.28,.60,4.40),Latch(-7.28,.76,4.50),Gauze};
    const bool Visible[Count]={Held,Held,Dressing,Dressing && S.Visible(3),Held,Held,Held,Held,Dressing};
    for (int32 I=0;I<Count;++I)
    {
        if (Pieces[I].Set!=Set) continue;
        auto* Part=Parts[I];
        Part->SetRelativeTransform(Places[I]);
        if (Part->bOwnerNoSee!=Owner.GetMesh()->bOwnerNoSee) Part->SetOwnerNoSee(Owner.GetMesh()->bOwnerNoSee);
        Show(Part,Visible[I]);
    }
    return true;
}

static TAutoConsoleVariable<float> TabletScale(TEXT("Shadyport.PillScale"),1.f,
    TEXT("Size of the Painkillers tablet while it flies to the mouth. 1 is the real 16 mm."));

// The lips part for the tablet and close on it. Heads without the shape keep the mouth shut.
static void OpenMouth(AShadyportCharacter& Owner,float Weight)
{
    static const FName Shape(TEXT("Mouth"));
    TArray<USceneComponent*> Parts;
    Owner.GetMesh()->GetChildrenComponents(true,Parts);
    for (USceneComponent* Part : Parts)
        if (auto* Skin=Cast<USkeletalMeshComponent>(Part))
            if (Skin->ComponentHasTag(TEXT("ShadyportStreet")) || Skin->ComponentHasTag(TEXT("StreetBeard")))
                if (Skin->GetMorphTarget(Shape)!=Weight) Skin->SetMorphTarget(Shape,Weight);
}

bool PillProps(AShadyportCharacter& Owner,bool Active,double Phase)
{
    static constexpr const TCHAR* Names[]={TEXT("PillsBottle"),TEXT("PillsCap"),TEXT("PillsPill")};
    static constexpr const TCHAR* Meshes[]={TEXT("SM_Pills_Bottle"),TEXT("SM_Pills_Cap"),TEXT("SM_Pills_Pill")};
    const FClip* Clip=Active ? PillsData() : nullptr;
    auto& Body=*Owner.GetMesh();
    UStaticMeshComponent* Parts[3]={};
    bool Ready=Clip!=nullptr;
    for (int32 I=0;I<3;++I)
    {
        auto*& Part=Parts[I];
        Part=FindObjectFast<UStaticMeshComponent>(&Owner,Names[I]);
        if (!Part && Clip)
        {
            Part=NewObject<UStaticMeshComponent>(&Owner,Names[I]);
            Part->SetupAttachment(&Body,I<2 ? TEXT("hand_r") : TEXT("head"));
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(
                TEXT("/Game/Shadyport/Equipment/Pills/%s.%s"),Meshes[I],Meshes[I])));
            // The tablet is too small for its shadow to read.
            Part->SetCastShadow(I<2);
            Part->RegisterComponent();
        }
        Ready&=Part && Part->GetStaticMesh();
    }
    const auto Show=[&](int32 I,bool Visible)
    {
        auto* Part=Parts[I];
        if (!Part) return;
        if (Part->bOwnerNoSee!=Body.bOwnerNoSee) Part->SetOwnerNoSee(Body.bOwnerNoSee);
        Part->SetHiddenInGame(!Visible);
        Part->SetVisibility(Visible);
    };
    if (!Ready)
    {
        OpenMouth(Owner,0.f);
        for (int32 I=0;I<3;++I) Show(I,false);
        return false;
    }
    const double Speed=Owner.GetVelocity().Size2D();
    const FSample S(*Clip,Phase,Speed);
    const FTransform Bottle=S.Transform(4);
    // The living hinge of the study: the cap falls back over the edge away from the face.
    const FVector Back=FVector(-.3,-.95,0).GetSafeNormal();
    const FVector Hinge=Back*2.62+FVector(0,0,2.48);
    const FQuat Turn(FVector(Back.Y,-Back.X,0),-FMath::DegreesToRadians(128.*S.Value(3)));
    Parts[0]->SetRelativeTransform(Bottle);
    Parts[1]->SetRelativeTransform(FTransform(Turn,Hinge-Turn.RotateVector(Hinge))*Bottle);
    Show(0,S.Visible(1));
    Show(1,S.Visible(1));

    // Free flight between the neck of the bottle, fixed to the chest it left from, and the mouth where it lands.
    // Both ends follow the live body, so the tablet reaches the lips on the run and with any aim.
    constexpr double Toss=.755, Catch=1.215, Gravity=981.;
    const double Age=FMath::Clamp(Phase,0.,1.)*Clip->Seconds;
    const bool Flying=Age>=Toss && Age<Catch;
    if (Flying)
    {
        const auto Joint=[&](const TCHAR* Bone)
        {
            FTransform At=Body.GetSocketTransform(Bone);
            At.SetScale3D(FVector::OneVector);
            return At;
        };
        const double U=(Age-Toss)/(Catch-Toss), Span=Catch-Toss;
        const FTransform Head=Joint(TEXT("head"));
        const FVector From=(FSample(*Clip,Toss/Clip->Seconds,Speed).Transform(11)*Joint(TEXT("spine_05"))).GetLocation();
        const FVector To=(FSample(*Clip,1.25/Clip->Seconds,Speed).Transform(18)*Head).GetLocation();
        const FVector Place=FMath::Lerp(From,To,U)+FVector(0,0,.5*Gravity*Span*Span*U*(1.-U));
        const FQuat Tumble=Body.GetComponentQuat()*FQuat(FVector(1,.25,0).GetSafeNormal(),-(1.2+11.*U));
        Parts[2]->SetRelativeTransform(FTransform(Tumble,Place,FVector(TabletScale.GetValueOnGameThread())).GetRelativeTransform(Head));
    }
    Show(2,Flying);
    OpenMouth(Owner,.65f*float(FMath::SmoothStep(.84,1.08,Age)*(1.-FMath::SmoothStep(Catch+.02,1.42,Age))));
    return true;
}
}
