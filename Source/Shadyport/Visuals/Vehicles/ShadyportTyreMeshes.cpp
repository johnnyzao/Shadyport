#include "ShadyportTyreMeshes.h"
#include "ShadyportDents.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "StaticMeshAttributes.h"

namespace
{
    float Reach(const FVector3f& P) { return FMath::Sqrt(P.X*P.X+P.Z*P.Z); }

    // A plain steel hoop where the tyre used to sit. Some models only draw the spokes.
    void Hoop(const FShadyportTyreShape& Shape,TArray<FVector3f>& Points,TArray<FVector3f>& Normals)
    {
        constexpr int32 Segments=48;
        const float Middle=(Shape.Inner+Shape.Outer)*.5f, Half=(Shape.Outer-Shape.Inner)*.40f, R=Shape.Rim;
        const FVector2f Profile[]={{R-1.8f,-Half},{R,-Half},{R,-Half+1.6f},{R*.93f,-Half+3.4f},
                                   {R*.93f,Half-3.4f},{R,Half-1.6f},{R,Half},{R-1.8f,Half}};
        for (int32 I=0;I+1<UE_ARRAY_COUNT(Profile);++I)
        {
            const FVector2f A=Profile[I],B=Profile[I+1],Along=(B-A).GetSafeNormal();
            for (int32 S=0;S<Segments;++S)
            {
                const float T[]={2.f*PI*S/Segments,2.f*PI*(S+1)/Segments};
                FVector3f Corner[4],Out[4];
                for (int32 K=0;K<4;++K)
                {
                    const float Angle=T[K/2];
                    const FVector2f P=K%2 ? B : A;
                    const FVector3f Spoke(FMath::Cos(Angle),0,FMath::Sin(Angle));
                    Corner[K]=Spoke*P.X+FVector3f(0,Middle+P.Y,0);
                    Out[K]=Spoke*Along.Y-FVector3f(0,Along.X,0);
                }
                const auto Face=[&](int32 X,int32 Y,int32 Z,float Side)
                {
                    // The renderer wants the winding that FVC files use.
                    const FVector3f Cross=FVector3f::CrossProduct(Corner[Z]-Corner[X],Corner[Y]-Corner[X]);
                    if (Cross.Dot(Out[X])*Side<0) Swap(Y,Z);
                    for (int32 K:{X,Y,Z}) { Points.Add(Corner[K]); Normals.Add(Out[K]*Side); }
                };
                // Both sides show, one through the spokes.
                for (float Side:{1.f,-1.f}) { Face(0,1,2,Side); Face(2,1,3,Side); }
            }
        }
    }

    TMap<const void*,TWeakObjectPtr<UStaticMesh>>& Built()
    {
        static TMap<const void*,TWeakObjectPtr<UStaticMesh>> Cache;
        return Cache;
    }
}

TSharedPtr<FShadyportTyreShape> ShadyportTyreMeshes::Shape(const FShadyportPanelSource& Source,
    const TBitArray<>& Rubber,const TBitArray<>& Trim)
{
    auto Out=MakeShared<FShadyportTyreShape>();
    Out->Inner=MAX_flt;
    Out->Outer=-MAX_flt;
    const auto Corners=[&](int32 Face,auto&& Visit)
    {
        const auto F=Source.Faces[Face];
        for (int32 Index:{F.X,F.Y,F.Z}) Visit(Source.Points[Index]);
    };
    for (int32 I=0;I<Source.Faces.Num();++I)
        Corners(I,[&](const FVector3f& P)
        {
            if (Rubber[I])
            {
                Out->Radius=FMath::Max(Out->Radius,Reach(P));
                Out->Inner=FMath::Min(Out->Inner,P.Y);
                Out->Outer=FMath::Max(Out->Outer,P.Y);
            }
            else if (!Trim[I]) Out->Rim=FMath::Max(Out->Rim,Reach(P));
        });
    if (Out->Rim<=0 || Out->Radius<=Out->Rim+1.f) return nullptr;
    Out->Gone.Init(false,Source.Faces.Num());
    for (int32 I=0;I<Source.Faces.Num();++I)
    {
        bool Beyond=Rubber[I];
        Corners(I,[&](const FVector3f& P) { Beyond|=Reach(P)>Out->Rim+.2f; });
        Out->Gone[I]=Beyond;
    }
    return Out;
}

UStaticMesh* ShadyportTyreMeshes::Fleet(const ShadyportFleetMeshes::FGeometry& Source)
{
    if (!Source.Tyre) return nullptr;
    auto& Ready=Built().FindOrAdd(&Source);
    if (Ready.IsValid()) return Ready.Get();
    const auto& Shape=*Source.Tyre;
    ShadyportFleetMeshes::FGeometry Bare;
    Bare.Paint=Source.Paint;
    int32 Index=0;
    for (const auto& Section:Source.Sections)
    {
        for (;Index<Section.End;Index+=3)
        {
            if (Shape.Gone[Index/3]) continue;
            Bare.Points.Append(Source.Points.GetData()+Index,3);
            Bare.Normals.Append(Source.Normals.GetData()+Index,3);
            if (Source.UVs.IsValidIndex(Index+2)) Bare.UVs.Append(Source.UVs.GetData()+Index,3);
        }
        if (Bare.Points.Num()>(Bare.Sections.IsEmpty() ? 0 : Bare.Sections.Last().End))
            Bare.Sections.Add({Section.Slot,Bare.Points.Num()});
    }
    Hoop(Shape,Bare.Points,Bare.Normals);
    Bare.Sections.Add({FName(TEXT("rim")),Bare.Points.Num()});
    Ready=ShadyportFleetMeshes::Build(Bare,Bare.Points);
    return Ready.Get();
}

UStaticMesh* ShadyportTyreMeshes::GT(UStaticMesh& Wheel,const FShadyportPanelSource& Source)
{
    if (!Source.Tyre) return nullptr;
    auto& Ready=Built().FindOrAdd(&Source);
    if (Ready.IsValid()) return Ready.Get();
    const auto* Rest=FShadyportDents::RestMesh(Wheel);
    if (!Rest || Rest->Triangles().Num()!=Source.Faces.Num()) return nullptr;
    const auto& Shape=*Source.Tyre;
    FMeshDescription Description(*Rest);
    FStaticMeshAttributes Fields(Description);
    auto* Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
    Mesh->GetStaticMaterials()=Wheel.GetStaticMaterials();
#if WITH_EDITORONLY_DATA
    for (const auto Group:Description.PolygonGroups().GetElementIDs())
    {
        FName& Name=Fields.GetPolygonGroupMaterialSlotNames()[Group];
        if (const auto* Slot=Mesh->GetStaticMaterials().FindByPredicate(
                [Name](const FStaticMaterial& Entry) { return Entry.ImportedMaterialSlotName==Name; }))
            Name=Slot->MaterialSlotName;
    }
#endif
    TArray<FPolygonID> Gone;
    int32 Face=0;
    for (const auto T:Rest->Triangles().GetElementIDs())
        if (Shape.Gone[Face++]) Gone.AddUnique(Description.GetTrianglePolygon(T));
    Description.DeletePolygons(Gone);
    TArray<FVector3f> Points,Normals;
    Hoop(Shape,Points,Normals);
    const FName Slot(TEXT("BareRim"));
    const auto Group=Description.CreatePolygonGroup();
    Fields.GetPolygonGroupMaterialSlotNames()[Group]=Slot;
    Mesh->GetStaticMaterials().Emplace_GetRef(
        LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_steel.M_steel")),Slot).UVChannelData=FMeshUVChannelInfo(100.f);
    for (int32 I=0;I<Points.Num();I+=3)
    {
        FVertexInstanceID Corners[3];
        for (int32 K=0;K<3;++K)
        {
            const auto Vertex=Description.CreateVertex();
            Fields.GetVertexPositions()[Vertex]=Points[I+K];
            Corners[K]=Description.CreateVertexInstance(Vertex);
            const auto N=Normals[I+K];
            Fields.GetVertexInstanceNormals()[Corners[K]]=N;
            Fields.GetVertexInstanceTangents()[Corners[K]]=FVector3f::CrossProduct(FMath::Abs(N.Y)>.9f ? FVector3f(1,0,0) : FVector3f(0,1,0),N).GetSafeNormal();
            Fields.GetVertexInstanceBinormalSigns()[Corners[K]]=1.f;
            Fields.GetVertexInstanceColors()[Corners[K]]=FVector4f(1,1,1,1);
        }
        Description.CreateTriangle(Group,Corners);
    }
    FElementIDRemappings Remap;
    Description.Compact(Remap);
    // Sections follow the order of the polygon groups, so an emptied one would shift the materials.
    TArray<FStaticMaterial> Used;
    for (const auto G:Description.PolygonGroups().GetElementIDs())
    {
        const FName Name=Fields.GetPolygonGroupMaterialSlotNames()[G];
        const int32 Index=Mesh->GetMaterialIndex(Name);
        if (Index!=INDEX_NONE) Used.Add(Mesh->GetStaticMaterials()[Index]);
    }
    Mesh->GetStaticMaterials()=MoveTemp(Used);
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bMarkPackageDirty=false;
    Params.bCommitMeshDescription=false;
    Params.bFastBuild=true;
    Ready=Mesh->BuildFromMeshDescriptions({&Description},Params) ? Mesh : nullptr;
    return Ready.Get();
}
