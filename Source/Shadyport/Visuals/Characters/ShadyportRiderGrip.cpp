#include "ShadyportRiderGrip.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

namespace ShadyportRiderGrip
{
    static const FName Grip(TEXT("RiderGrip"));

    void Apply(USkeletalMeshComponent& Body,bool bRider)
    {
        const float Weight=bRider ? 1.f : 0.f;
        if (Body.GetMorphTarget(Grip)!=Weight && Body.GetSkeletalMeshAsset() &&
            Body.GetSkeletalMeshAsset()->FindMorphTarget(Grip))
            Body.SetMorphTarget(Grip,Weight);
    }
}

#if WITH_EDITOR
#include "ShadyportStreet.h"
#include "Animation/MorphTarget.h"
#include "AssetCompilingManager.h"
#include "HAL/IConsoleManager.h"
#include "MeshDescription.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace ShadyportRiderGrip
{
    // The Firme study was solved on the canonical SK_Ladrao topology. Export
    // each edited point using the inverse of its blended skinning matrix.
    // The resulting file consists of little-endian pairs of float3 in cm
    // (bind position, bind delta). Importing it is an editor-only operation.
    struct FSample
    {
        FVector3f Position,Delta;
    };

    static bool Bake()
    {
        FString Source;
        TArray<uint8> Bytes;
        if (!FParse::Value(FCommandLine::Get(),TEXT("RiderGripSource="),Source) ||
            !FFileHelper::LoadFileToArray(Bytes,*Source) || Bytes.Num()!=5041*sizeof(FSample))
        {
            UE_LOG(LogTemp,Error,TEXT("RIDER_GRIP missing or invalid Firm bind-space samples"));
            return false;
        }
        TArray<FSample> Samples;
        Samples.SetNumUninitialized(Bytes.Num()/sizeof(FSample));
        FMemory::Memcpy(Samples.GetData(),Bytes.GetData(),Bytes.Num());
        TMap<FIntVector,TArray<int32>> Grid;
        const auto Cell=[](const FVector3f& P)
        {
            return FIntVector(FMath::RoundToInt(P.X*100.f),FMath::RoundToInt(P.Y*100.f),FMath::RoundToInt(P.Z*100.f));
        };
        for (int32 I=0;I<Samples.Num();++I)
        {
            const FSample& S=Samples[I];
            if (S.Position.ContainsNaN() || S.Delta.ContainsNaN() || S.Delta.Size()>6.1f ||
                FMath::Abs(S.Position.X)<32.f || FMath::Abs(S.Position.X)>60.f ||
                FMath::Abs(S.Position.Y)>32.f || S.Position.Z<85.f || S.Position.Z>124.f) return false;
            Grid.FindOrAdd(Cell(S.Position)).Add(I);
        }
        auto* Mesh=LoadObject<USkeletalMesh>(nullptr,ShadyportStreet::Driver);
        if (!Mesh) return false;
        Mesh->GetOutermost()->FullyLoad();
        FAssetCompilingManager::Get().FinishAllCompilation();
        const FName Attribute(TEXT("Morph-RiderGrip"));
        if (!Mesh->GetMeshDescription(0)) return false;
        Mesh->PreEditChange(nullptr);
        for (int32 LOD=0;LOD<Mesh->GetLODNum();++LOD)
        {
            FMeshDescription* MD=Mesh->GetMeshDescription(LOD);
            if (!MD) continue;
            auto& Attributes=MD->VertexAttributes();
            if (!Attributes.HasAttribute(Attribute))
                Attributes.RegisterAttribute<FVector3f>(Attribute,1,FVector3f::ZeroVector,EMeshAttributeFlags::None);
            auto Deltas=Attributes.GetAttributesRef<FVector3f>(Attribute);
            const auto Positions=MD->GetVertexPositions();
            TSet<int32> Used;
            int32 Left=0,Right=0;
            float MaxErrorSq=0.f;
            for (const FVertexID Id:MD->Vertices().GetElementIDs())
            {
                Deltas[Id]=FVector3f::ZeroVector;
                const FVector3f P=Positions[Id];
                if (FMath::Abs(P.X)<31.f || P.Z<84.f || P.Z>125.f) continue;
                // The GLB and Unreal round metre-to-centimetre conversion
                // differently. Resolve seam duplicates by bind position.
                const FIntVector Key=Cell(P);
                int32 Best=INDEX_NONE;
                float ErrorSq=1.e-6f;
                for (int32 X=-1;X<=1;++X)
                    for (int32 Y=-1;Y<=1;++Y)
                        for (int32 Z=-1;Z<=1;++Z)
                            if (const auto* Bucket=Grid.Find(Key+FIntVector(X,Y,Z)))
                                for (int32 I:*Bucket)
                                {
                                    const float D=(P-Samples[I].Position).SizeSquared();
                                    if (D<ErrorSq) { ErrorSq=D; Best=I; }
                                }
                if (Best==INDEX_NONE) continue;
                Deltas[Id]=Samples[Best].Delta;
                MaxErrorSq=FMath::Max(MaxErrorSq,ErrorSq);
                Used.Add(Best);
                if (P.X>0.f) ++Left; else ++Right;
            }
            UE_LOG(LogTemp,Display,TEXT("RIDER_GRIP Firm LOD=%d left=%d right=%d matched=%d/%d maxBindErrorCm=%.7f"),
                LOD,Left,Right,Used.Num(),Samples.Num(),FMath::Sqrt(MaxErrorSq));
            if (LOD==0 && (Used.Num()<Samples.Num()*.99 || !Left || !Right)) return false;
            if (!Mesh->CommitMeshDescription(LOD)) return false;
        }
        Mesh->PostEditChange();
        FAssetCompilingManager::Get().FinishAllCompilation();
        const auto* Morph=Mesh->FindMorphTarget(Grip);
        if (!Morph || Morph->GetDeltaIteratorForLOD(0).AtEnd()) return false;
        const FString File=FPackageName::LongPackageNameToFilename(Mesh->GetOutermost()->GetName(),FPackageName::GetAssetPackageExtension());
        FSavePackageArgs Save;
        Save.TopLevelFlags=RF_Public|RF_Standalone;
        Save.bSlowTask=false;
        return UPackage::SavePackage(Mesh->GetOutermost(),Mesh,*File,Save);
    }

    static FAutoConsoleCommand BakeCommand(TEXT("Shadyport.BakeRiderGrip"),TEXT("Bake the closed glove shape on SK_Ladrao."),
        FConsoleCommandDelegate::CreateLambda([]()
        {
            const bool Good=Bake();
            UE_LOG(LogTemp,Display,TEXT("RIDER_GRIP bake %s"),Good ? TEXT("PASS") : TEXT("FAIL"));
        }));
}
#endif
