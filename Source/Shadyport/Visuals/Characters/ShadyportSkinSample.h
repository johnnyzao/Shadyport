#pragma once
#include "CoreMinimal.h"
#include "Animation/MorphTarget.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Rendering/SkeletalMeshLODRenderData.h"
#include "Rendering/SkeletalMeshRenderData.h"
#include "Rendering/SkinWeightVertexBuffer.h"

// The visible body's own skin on the CPU, with its body morphs (Corpo_*, faces) applied, for the
// skin clearance and the collision test. Linear skinning, LOD 0. Empty when the mesh kept no CPU copy.
namespace ShadyportSkinSample
{
    inline const FSkeletalMeshLODRenderData* Lod(const USkeletalMeshComponent& Worn)
    {
        const FSkeletalMeshRenderData* Data=Worn.GetSkeletalMeshRenderData();
        const FSkinWeightVertexBuffer* Weights=Worn.GetSkinWeightBuffer(0);
        if (!Data || !Data->LODRenderData.Num() || !Weights || !Weights->GetDataVertexBuffer() ||
            !Weights->GetDataVertexBuffer()->GetWeightData()) return nullptr;
        const FSkeletalMeshLODRenderData& First=Data->LODRenderData[0];
        return First.StaticVertexBuffers.PositionVertexBuffer.GetVertexData() ? &First : nullptr;
    }

    // Rest positions with the active morphs. Key changes whenever the morph weights do.
    inline bool Bind(const USkeletalMeshComponent& Worn,TArray<FVector3f>& Out,uint32* Key=nullptr)
    {
        const FSkeletalMeshLODRenderData* Data=Lod(Worn);
        const USkeletalMesh* Mesh=Worn.GetSkeletalMeshAsset();
        if (!Data || !Mesh) return false;
        const uint32 Count=Data->GetNumVertices();
        Out.SetNumUninitialized(Count);
        for (uint32 V=0;V<Count;++V) Out[V]=Data->StaticVertexBuffers.PositionVertexBuffer.VertexPosition(V);
        uint32 Hash=GetTypeHash(Mesh);
        for (const UMorphTarget* Morph : Mesh->GetMorphTargets())
        {
            const float Weight=Morph ? Worn.GetMorphTarget(Morph->GetFName()) : 0.f;
            if (FMath::Abs(Weight)<1.e-4f) continue;
            Hash=HashCombine(Hash,HashCombine(GetTypeHash(Morph->GetFName()),GetTypeHash(Weight)));
            // The iterator also reads the compressed deltas of cooked builds (raw deltas are editor-only).
            for (FMorphTargetDeltaIterator Delta=Morph->GetDeltaIteratorForLOD(0); !Delta.AtEnd(); ++Delta)
                if (Delta->SourceIdx<Count) Out[Delta->SourceIdx]+=Delta->PositionDelta*Weight;
        }
        if (Key) *Key=Hash;
        return true;
    }

    // Mesh bone index with the largest weight on a vertex.
    inline int32 Dominant(const FSkeletalMeshLODRenderData& Data,const FSkinWeightVertexBuffer& Weights,uint32 V)
    {
        int32 Section=0, Local=0;
        Data.GetSectionFromVertexIndex(V,Section,Local);
        int32 Bone=INDEX_NONE; uint16 Best=0;
        for (uint32 K=0;K<Weights.GetMaxBoneInfluences();++K)
            if (const uint16 W=Weights.GetBoneWeight(V,K); W>Best) { Best=W; Bone=Data.RenderSections[Section].BoneMap[Weights.GetBoneIndex(V,K)]; }
        return Bone;
    }

    // Deformed positions of every Every-th vertex, in the worn component's space. bDrawn takes the matrices of the
    // renderer: CacheRefToLocalMatrices assumes that a part has the same bones, in the same order, as its leader.
    inline void Skin(const USkeletalMeshComponent& Worn,const TArray<FVector3f>& Rest,TArray<FVector3f>& Out,uint32 Every,bool bDrawn=false)
    {
        Out.Reset();
        const FSkeletalMeshLODRenderData* Data=Lod(Worn);
        const FSkinWeightVertexBuffer* Weights=Worn.GetSkinWeightBuffer(0);
        if (!Data || !Weights || Rest.Num()!=int32(Data->GetNumVertices())) return;
        TArray<FMatrix44f> Spaces;
        if (bDrawn) Worn.GetCurrentRefToLocalMatrices(Spaces,0);
        else Worn.CacheRefToLocalMatrices(Spaces);
        for (uint32 V=0;V<uint32(Rest.Num());V+=Every)
        {
            int32 Section=0, Local=0;
            Data->GetSectionFromVertexIndex(V,Section,Local);
            const TArray<FBoneIndexType>& Map=Data->RenderSections[Section].BoneMap;
            FVector3f Sum=FVector3f::ZeroVector; float Total=0.f;
            for (uint32 K=0;K<Weights->GetMaxBoneInfluences();++K)
            {
                const float W=Weights->GetBoneWeight(V,K);
                if (W<=0.f) continue;
                const int32 Bone=Map[Weights->GetBoneIndex(V,K)];
                if (!Spaces.IsValidIndex(Bone)) continue;
                Sum+=Spaces[Bone].TransformPosition(Rest[V])*W; Total+=W;
            }
            Out.Add(Total>0.f ? Sum/Total : Rest[V]);
        }
    }
}
