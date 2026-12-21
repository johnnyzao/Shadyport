#include "ShadyportFitting.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/MorphTarget.h"
#include "GameFramework/Actor.h"
#include "Engine/SkeletalMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace StreetFitting
{
namespace
{
    struct FSample
    {
        FName Morph, ExtraA, ExtraB;
        TArray<double> Values;
        double Error=0;
    };

    FString Path(int32 Piece,int32 Sex)
    {
        if (Piece==Wave)
            return FString::Printf(TEXT("/Game/Shadyport/Pessoas/Rua/Clothing/Onda/SK_Onda_%s"),Sex ? TEXT("F") : TEXT("M"));
        return FString::Printf(TEXT("/Game/Shadyport/Pessoas/Rua/Clothing/SK_%s_%s"),
            Piece==Jacket ? TEXT("Jacket") : TEXT("Mask"),Sex ? TEXT("F") : TEXT("M"));
    }

    FString RavenPath(int32 Piece)
    {
        const TCHAR* Name=Piece==Jacket ? TEXT("Jacket") : Piece==Wave ? TEXT("Onda") : TEXT("Mask");
        return FString::Printf(TEXT("/FitLab/SK_%s_Raven"),Name);
    }

    TArray<FSample> LoadDriver(int32 Sex,bool bVariants=false)
    {
        const FString File=FPaths::ProjectDir()/TEXT("Assets/Characters/Models/Street/fbx/Clothing")/
            (FString(Sex ? TEXT("F") : TEXT("M"))+(bVariants ? TEXT("variants.json") : TEXT("driver.json")));
        FString Text;
        TSharedPtr<FJsonObject> Root;
        TArray<FSample> Result;
        if (!FFileHelper::LoadFileToString(Text,*File) ||
            !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root) || !Root) return Result;
        for (const auto& Pair : Root->Values)
        {
            FSample Sample;
            if (Pair.Key!=TEXT("rest")) Sample.Morph=FName(*(FString(TEXT("Fit_"))+Pair.Key));
            if (bVariants && !Sample.Morph.IsNone())
            {
                const FString Pose=FString()+Pair.Key;
                const bool bJog=Pose.StartsWith(TEXT("jog")) || Pose.StartsWith(TEXT("half")) ||
                    Pose.StartsWith(TEXT("quarter")) || Pair.Key==TEXT("idle0");
                if (bJog) Sample.ExtraA=FName(*(FString(TEXT("AdjustA_"))+Pair.Key));
                if (bJog || !Sex) Sample.ExtraB=FName(*(FString(TEXT("AdjustB_"))+Pair.Key));
            }
            const TArray<TSharedPtr<FJsonValue>>* Array=nullptr;
            if (!Pair.Value->TryGetArray(Array) || Array->Num()!=30) return {};
            for (const auto& Number : *Array)
            {
                double Value=0;
                if (!Number->TryGetNumber(Value) || !FMath::IsFinite(Value)) return {};
                Sample.Values.Add(Value);
            }
            Result.Add(MoveTemp(Sample));
        }
        return Result;
    }

    TArray<FSample>& Samples(int32 Sex)
    {
        static TArray<FSample> Data[2]={LoadDriver(0),LoadDriver(1)};
        return Data[Sex];
    }

    USkeletalMeshComponent* Find(USkeletalMeshComponent& Rig,FName Tag)
    {
        for (USceneComponent* Child : Rig.GetAttachChildren())
            if (Child->ComponentHasTag(Tag)) return Cast<USkeletalMeshComponent>(Child);
        return nullptr;
    }
}

bool HasWave()
{
    static const bool Ready=FPackageName::DoesPackageExist(Path(Wave,0)) && FPackageName::DoesPackageExist(Path(Wave,1));
    return Ready;
}

bool RavenInstalled()
{
    static const bool Ready=ShadyportStreet::RavenAvailable() && Installed() && HasWave() &&
        FPackageName::DoesPackageExist(RavenPath(Jacket)) && FPackageName::DoesPackageExist(RavenPath(Mask)) &&
        FPackageName::DoesPackageExist(RavenPath(Wave));
    return Ready;
}

bool Installed()
{
    static const bool Ready=[]{
        for (int32 Sex=0;Sex<2;++Sex)
            if (!FPackageName::DoesPackageExist(Path(Jacket,Sex)) || !FPackageName::DoesPackageExist(Path(Mask,Sex)) ||
                Samples(Sex).Num()!=29) return false;
        return true;
    }();
    return Ready;
}

void Dress(USkeletalMeshComponent& Rig,const ShadyportStreet::FLook& Look,int32 Pieces)
{
    using namespace ShadyportStreet;
    const int32 S=Look[Sex];
    const bool bRaven=S==1 && RavenAvailable();
    if (bRaven && !RavenInstalled()) Pieces=0;
    for (const int32 Piece : {Jacket,(Pieces&Wave) ? Wave : Mask})
    {
        const FName Tag=Piece==Jacket ? TEXT("RuaJacket") : TEXT("RuaMask");
        auto* Part=Find(Rig,Tag);
        auto* Mesh=(Pieces&Piece) ? LoadObject<USkeletalMesh>(nullptr,*(bRaven ? RavenPath(Piece) : Path(Piece,S)),nullptr,LOAD_NoWarn) : nullptr;
        if (!Mesh)
        {
            if (Part) Part->DestroyComponent();
            continue;
        }
        if (!Part)
        {
            Part=NewObject<USkeletalMeshComponent>(Rig.GetOwner());
            Part->ComponentTags.Add(Tag);
            Part->SetupAttachment(&Rig);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetGenerateOverlapEvents(false);
            Part->RegisterComponent();
        }
        if (Mesh!=Part->GetSkeletalMeshAsset())
        {
            Part->SetLeaderPoseComponent(nullptr);
            Part->ClearMorphTargets();
            Part->EmptyOverrideMaterials();
            Part->SetSkeletalMesh(Mesh);
            Part->SetLeaderPoseComponent(&Rig);
            // Match the approved fitting materials until the texture pass replaces them.
            const FLinearColor Colors[]={{.04f,.04f,.055f},{.012f,.012f,.017f},{.08f,.105f,.15f},
                {.14f,.155f,.20f},{.026f,.028f,.034f}};
            auto* Base=Piece==Wave ? nullptr : LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Pessoas/Rua/Clothing/M_RuaFit.M_RuaFit"));
            for (int32 I=0;Base && I<Part->GetNumMaterials();++I)
                if (auto* Mat=Part->CreateDynamicMaterialInstance(I,Base))
                    Mat->SetVectorParameterValue(TEXT("Color"),Colors[Piece==Jacket ? 2 : I%5]);
        }
        Part->ClearMorphTargets();
        // Fit12 has its own rest shape. Legacy Rua face/body morphs must not deform it.
        if (bRaven) continue;
        const FString BodyName=FString(TEXT("Corpo_"))+Options(Body,S)[Look[Body]].Id;
        const FString FaceName=FString(TEXT("Cara_"))+Options(Face,S)[Look[Face]].Id;
        for (const auto& Target : Mesh->GetMorphTargets())
        {
            if (!Target) continue;
            const FString Name=Target->GetName();
            if (Name.Contains(TEXT("Corpo_")) || Name.Contains(TEXT("Cara_")))
                Part->SetMorphTarget(Target->GetFName(),Name.EndsWith(BodyName) || Name.EndsWith(FaceName) ? 1.f : 0.f);
        }
    }
    if (Pieces&Jacket) Update(Rig,S);
}

void Update(USkeletalMeshComponent& Rig,int32 Sex)
{
    auto* Coat=Find(Rig,TEXT("RuaJacket"));
    if (!Coat) return;
    static const FName Bones[]={TEXT("upperarm_l"),TEXT("upperarm_r"),TEXT("lowerarm_l"),TEXT("lowerarm_r"),
        TEXT("hand_l"),TEXT("hand_r"),TEXT("pelvis"),TEXT("thigh_l"),TEXT("thigh_r"),TEXT("spine_05")};
    double Row[30];
    int32 I=0;
    for (const FName Bone : Bones)
    {
        const FVector P=Rig.GetSocketTransform(Bone,RTS_Component).GetLocation();
        Row[I++]=P.X; Row[I++]=P.Y; Row[I++]=P.Z;
    }
    const auto Drive=[&](TArray<FSample>& Data,int32 Mode)
    {
        if (Data.Num()<3) return;
        for (FSample& Sample : Data)
        {
            Sample.Error=0;
            for (int32 K=0;K<30;++K) Sample.Error+=FMath::Square(Row[K]-Sample.Values[K]);
        }
        Data.Sort([](const FSample& A,const FSample& B){return A.Error<B.Error;});
        double Total=0;
        for (int32 K=0;K<3;++K) Total+=1./(1.e-6+Data[K].Error);
        for (int32 K=0;K<Data.Num();++K)
        {
            const FName Target=Mode==1 ? Data[K].ExtraA : Mode==2 ? Data[K].ExtraB : Data[K].Morph;
            if (Target.IsNone()) continue;
            const float Weight=K<3 ? float(1./((1.e-6+Data[K].Error)*Total)) : 0.f;
            const float Value=Weight>1.e-4f ? Weight : 0.f;
            if (!FMath::IsNearlyEqual(Coat->GetMorphTarget(Target),Value,1.e-5f))
                Coat->SetMorphTarget(Target,Value);
        }
    };
    Drive(Samples(Sex),0);
    static TArray<FSample> Variants[2]={LoadDriver(0,true),LoadDriver(1,true)};
    if (Coat->GetMorphTarget(Sex ? TEXT("Corpo_strong") : TEXT("Corpo_bulky"))>.5f)
        Drive(Variants[Sex],1);
    else if (Coat->GetMorphTarget(Sex ? TEXT("Corpo_curvy") : TEXT("Corpo_heavy"))>.5f)
        Drive(Variants[Sex],2);
}
}
