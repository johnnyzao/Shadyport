#include "FugaFleetMeshes.h"

#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "StaticMeshAttributes.h"

namespace
{
    const TCHAR* Finish(FName Slot,const TCHAR* Paint)
    {
        if (Slot==TEXT("paint")) return Paint;
        if (Slot==TEXT("window")) return TEXT("pane");
        if (Slot==TEXT("glass")) return TEXT("glass");
        if (Slot==TEXT("lamp") || Slot==TEXT("worklight") || Slot==TEXT("plate")) return TEXT("light");
        if (Slot==TEXT("rear") || Slot==TEXT("brake") || Slot==TEXT("signal") || Slot==TEXT("caliper") || Slot==TEXT("ruby"))
            return TEXT("red");
        if (Slot==TEXT("rim") || Slot==TEXT("mark") || Slot==TEXT("aluminium") || Slot==TEXT("disc") || Slot==TEXT("rotor"))
            return TEXT("steel");
        if (Slot==TEXT("ply") || Slot==TEXT("wood") || Slot==TEXT("saddle")) return TEXT("timber");
        if (Slot==TEXT("liner") || Slot==TEXT("thread")) return TEXT("foam");
        if (Slot==TEXT("rubber") || Slot==TEXT("void") || Slot==TEXT("gasket") || Slot==TEXT("onyx")) return TEXT("rubber");
        return TEXT("slate");
    }

    bool ReadName(FMemoryReader& Reader,FName& Name)
    {
        uint32 Size=0;
        Reader << Size;
        if (Reader.IsError() || Size==0 || Size>48 || Reader.TotalSize()-Reader.Tell()<Size) return false;
        ANSICHAR Text[49]={};
        Reader.Serialize(Text,Size);
        Name=FName(ANSI_TO_TCHAR(Text));
        return true;
    }

    bool ReadGeometry(FMemoryReader& Reader,FugaFleetMeshes::FGeometry& Geometry)
    {
        uint32 Sections=0;
        Reader << Sections;
        if (!Sections || Sections>40) return false;
        for (uint32 Section=0;Section<Sections;++Section)
        {
            FName Slot;
            if (!ReadName(Reader,Slot)) return false;
            uint32 Count=0;
            Reader << Count;
            if (Count==0 || Count%3 || Count>1000000 || Reader.TotalSize()-Reader.Tell()<int64(Count)*24)
                return false;
            const bool Glass=Slot==TEXT("window") || Slot==TEXT("glass");
            for (uint32 Index=0;Index<Count;Index+=3)
            {
                FVector3f Position[3], Normal[3];
                for (int32 I=0;I<3;++I) Reader << Position[I] << Normal[I];
                const auto Face=FVector3f::CrossProduct(Position[2]-Position[0],Position[1]-Position[0]);
                if (Face.SizeSquared()<0.000001f) continue;
                if (FVector3f::DotProduct(Face,Normal[0]+Normal[1]+Normal[2])<0)
                {
                    Swap(Position[1],Position[2]);
                    Swap(Normal[1],Normal[2]);
                }
                const int32 First=Geometry.Points.Num();
                if (Geometry.Faces.Num()>=131071) return false;
                if (Geometry.Faces.Num()%FFugaPanelSource::BatchSize==0)
                    Geometry.Batches.Emplace(ForceInit);
                for (int32 I=0;I<3;++I)
                {
                    if (Position[I].ContainsNaN() || Normal[I].ContainsNaN()) return false;
                    Geometry.Points.Add(Position[I]);
                    Geometry.Normals.Add(Normal[I]);
                    Geometry.Bounds+=FVector(Position[I]);
                    Geometry.Batches.Last()+=FVector(Position[I]);
                }
                Geometry.Faces.Emplace(First,First+1,First+2);
                Geometry.Glazing.Add(Glass);
            }
            Geometry.Sections.Add({Slot,Geometry.Points.Num()});
        }
        return !Reader.IsError() && !Geometry.Faces.IsEmpty();
    }
}

UStaticMesh* FugaFleetMeshes::Build(const FGeometry& Geometry,const TArray<FVector3f>& Points)
{
    const FString Paint=Geometry.Paint.ToString();
    FMeshDescription Description;
    FStaticMeshAttributes Fields(Description);
    Fields.Register();
    Fields.GetVertexInstanceUVs().SetNumChannels(1);
    TArray<FStaticMaterial> Materials;
    int32 Index=0;
    for (const auto& Section:Geometry.Sections)
    {
        const FName Slot=Section.Slot;
        const auto Group=Description.CreatePolygonGroup();
        Fields.GetPolygonGroupMaterialSlotNames()[Group]=Slot;
        const TCHAR* Colour=Finish(Slot,*Paint);
        const FString Path=FString::Printf(TEXT("/Game/Fuga/Art/Palette/M_%s.M_%s"),Colour,Colour);
        auto& Material=Materials.Emplace_GetRef(LoadObject<UMaterialInterface>(nullptr,*Path),Slot);
        Material.UVChannelData=FMeshUVChannelInfo(100.f);

        for (;Index<Section.End;Index+=3)
        {
            const auto* Position=Points.GetData()+Index;
            const auto* Normal=Geometry.Normals.GetData()+Index;
            FVertexInstanceID Corners[3];
            for (int32 I=0;I<3;++I)
            {
                const auto Vertex=Description.CreateVertex();
                Fields.GetVertexPositions()[Vertex]=Position[I];
                Corners[I]=Description.CreateVertexInstance(Vertex);
                const auto N=Normal[I].GetSafeNormal();
                const auto Axis=FMath::Abs(N.Z)>.9f ? FVector3f(1,0,0) : FVector3f(0,0,1);
                Fields.GetVertexInstanceNormals()[Corners[I]]=N;
                Fields.GetVertexInstanceTangents()[Corners[I]]=FVector3f::CrossProduct(Axis,N).GetSafeNormal();
                Fields.GetVertexInstanceBinormalSigns()[Corners[I]]=1.f;
                Fields.GetVertexInstanceColors()[Corners[I]]=FVector4f(1,1,1,1);
                Fields.GetVertexInstanceUVs().Set(Corners[I],0,FVector2f(Position[I].X*.01f,(Position[I].Y+Position[I].Z)*.01f));
            }
            Description.CreateTriangle(Group,Corners);
        }
    }
    auto* Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
    Mesh->GetStaticMaterials()=MoveTemp(Materials);
    UStaticMesh::FBuildMeshDescriptionsParams Params;
    Params.bMarkPackageDirty=false;
    Params.bCommitMeshDescription=false;
    Params.bFastBuild=true;
    return Mesh->BuildFromMeshDescriptions({&Description},Params) ? Mesh : nullptr;
}

bool FugaFleetMeshes::Load(const TCHAR* Slug,const TCHAR* Paint,TArray<FPart>& Parts)
{
    static TMap<FName,TArray<FPart>> Cache;
    if (const auto* Existing=Cache.Find(FName(Slug)))
    {
        Parts=*Existing;
        return true;
    }
    TArray<uint8> Bytes;
    const auto Path=FPaths::ProjectContentDir()/TEXT("Fuga/Frota")/(FString(Slug)+TEXT(".fvc"));
    if (!FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.Num()<8 || FMemory::Memcmp(Bytes.GetData(),"FVC1",4)!=0)
        return false;
    FMemoryReader Reader(Bytes,true);
    Reader.Seek(4);
    uint32 Count=0;
    Reader << Count;
    if (Count<5 || Count>8) return false;
    TArray<FPart> Loaded;
    for (uint32 I=0;I<Count;++I)
    {
        FPart Part;
        FVector3f Offset;
        if (!ReadName(Reader,Part.Name)) return false;
        Reader << Offset;
        if (Reader.IsError() || Offset.ContainsNaN()) return false;
        Part.Offset=FVector(Offset);
        Part.Geometry=MakeShared<FGeometry>();
        Part.Geometry->Paint=FName(Paint);
        if (!ReadGeometry(Reader,*Part.Geometry)) return false;
        Loaded.Add(Part);
    }
    if (Reader.Tell()!=Reader.TotalSize() || Loaded[0].Name!=TEXT("Body")) return false;
    Cache.Add(FName(Slug),Loaded);
    Parts=MoveTemp(Loaded);
    return true;
}
