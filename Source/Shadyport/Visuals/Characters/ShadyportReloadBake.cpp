#if WITH_EDITOR
#include "ShadyportEstaleiro.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "HAL/FileManager.h"
#include "MeshDescription.h"
#include "MeshElementRemappings.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "StaticMeshResources.h"
#include "StaticMeshAttributes.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace
{
    struct FMovingIsland
    {
        double MinX,MaxX,MinZ,MaxZ,MaxLength;

        bool Contains(const FBox& Bounds) const
        {
            const FVector Centre=Bounds.GetCenter();
            return Centre.X>MinX && Centre.X<MaxX && Centre.Z>MinZ && Centre.Z<MaxZ && Bounds.GetSize().X<MaxLength;
        }
    };

    // Bounds of the visible moving pieces in the nine imported art assets, in centimetres.
    // The limit on the two front pieces leaves the long fixed geometry in the original body.
    constexpr FMovingIsland Moving[]={
        {12.,24.,-11.,1.,12.}, // Breaker (imported already split beside the art)
        {-3.,5.,-9.,-6.7,8.}, // Ember talão (imported already split beside the art)
        {32.,51.,-3.6,3.2,19.}, // Brine (imported already split beside the art)
        {9.,23.,-4.5,1.2,13.}, // Crag (imported already split beside the art)
        {-5.,5.,-16.,-2.9,17.}, // Duna
        {-4.,6.,-17.,-6.,9.}, // Northwind (imported already split beside the art)
        {14.,24.,-5.,0.,13.}, // Basalt (imported already split beside the art)
        {8.,16.,-9.,-1.,9.}, // Riptide (imported already split beside the art)
        {-3.,3.,-7.,-5.8,6.}, // Anchor base plate (imported already split beside the art)
    };
    static_assert(UE_ARRAY_COUNT(Moving)==Estaleiro::Count);

    int32 RootOf(TArray<int32>& Parents,int32 Polygon)
    {
        while (Polygon!=Parents[Polygon])
        {
            Parents[Polygon]=Parents[Parents[Polygon]];
            Polygon=Parents[Polygon];
        }
        return Polygon;
    }

    bool Partition(const FMeshDescription& Source,const FMovingIsland& MovingArea,
        FMeshDescription& Fixed,FMeshDescription& Piece,FBox& PieceBounds)
    {
        const auto Positions=Source.GetVertexPositions();
        TArray<int32> Welded;
        Welded.SetNumUninitialized(Source.Vertices().GetArraySize());
        TMap<FIntVector,int32> ByPosition;
        for (const FVertexID Vertex : Source.Vertices().GetElementIDs())
        {
            // Associate UV and normal seams for identification without changing the source vertices.
            const FVector3f Position=Positions[Vertex]*10000.f;
            const FIntVector Key(FMath::RoundToInt(Position.X),FMath::RoundToInt(Position.Y),FMath::RoundToInt(Position.Z));
            const int32 Next=ByPosition.Num();
            Welded[Vertex.GetValue()]=ByPosition.FindOrAdd(Key,Next);
        }

        TArray<int32> Parents;
        Parents.SetNumUninitialized(Source.Polygons().GetArraySize());
        TArray<FBox> Bounds;
        Bounds.Init(FBox(ForceInit),Parents.Num());
        TMap<FIntPoint,int32> EdgeOwners;
        for (const FPolygonID Polygon : Source.Polygons().GetElementIDs())
        {
            const int32 Index=Polygon.GetValue();
            Parents[Index]=Index;
            const auto Corners=Source.GetPolygonPerimeterVertexInstances<TInlineAllocator<8>>(Polygon);
            int32 Previous=INDEX_NONE;
            if (!Corners.IsEmpty()) Previous=Welded[Source.GetVertexInstanceVertex(Corners.Last()).GetValue()];
            for (const FVertexInstanceID Corner : Corners)
            {
                const FVertexID Vertex=Source.GetVertexInstanceVertex(Corner);
                Bounds[Index]+=FVector(Positions[Vertex]);
                const int32 Current=Welded[Vertex.GetValue()];
                if (Current!=Previous)
                {
                    const FIntPoint Edge(FMath::Min(Current,Previous),FMath::Max(Current,Previous));
                    const int32 First=EdgeOwners.FindOrAdd(Edge,Index);
                    if (First!=Index) Parents[RootOf(Parents,Index)]=RootOf(Parents,First);
                }
                Previous=Current;
            }
        }

        TMap<int32,FBox> Islands;
        for (const FPolygonID Polygon : Source.Polygons().GetElementIDs())
            Islands.FindOrAdd(RootOf(Parents,Polygon.GetValue()),FBox(ForceInit))+=Bounds[Polygon.GetValue()];

        TSet<int32> MoveIslands;
        for (const auto& Entry : Islands)
        {
            if (!MovingArea.Contains(Entry.Value)) continue;
            MoveIslands.Add(Entry.Key);
            PieceBounds+=Entry.Value;
        }

        TArray<FPolygonID> FixedPolygons,PiecePolygons;
        for (const FPolygonID Polygon : Source.Polygons().GetElementIDs())
            (MoveIslands.Contains(RootOf(Parents,Polygon.GetValue())) ? PiecePolygons : FixedPolygons).Add(Polygon);
        if (FixedPolygons.IsEmpty() || PiecePolygons.IsEmpty()) return false;

        // Using complementary deletions preserves original attributes, polygon groups and winding.
        Fixed=Source;
        Piece=Source;
        Fixed.DeletePolygons(PiecePolygons);
        Piece.DeletePolygons(FixedPolygons);
        FElementIDRemappings FixedRemapping,PieceRemapping;
        Fixed.Compact(FixedRemapping);
        Piece.Compact(PieceRemapping);
        return Fixed.Triangles().Num()>0 && Piece.Triangles().Num()>0 &&
            Fixed.Polygons().Num()+Piece.Polygons().Num()==Source.Polygons().Num() &&
            Fixed.Triangles().Num()+Piece.Triangles().Num()==Source.Triangles().Num();
    }

    bool SavePart(const UStaticMesh& Source,FMeshDescription Description,const TCHAR* Suffix,int32& BuiltTriangles)
    {
        const FString Name=Source.GetName()+Suffix;
        const FString Path=TEXT("/Game/Shadyport/Estaleiro/Recarga/")+Name;
        FString Filename;
        if (!FPackageName::TryConvertLongPackageNameToFilename(Path,Filename,FPackageName::GetAssetPackageExtension())) return false;
        const FString ObjectPath=Path+TEXT(".")+Name;
        auto* Mesh=LoadObject<UStaticMesh>(nullptr,*ObjectPath,nullptr,LOAD_NoWarn);
        const bool bNew=Mesh==nullptr;
        if (bNew) Mesh=NewObject<UStaticMesh>(CreatePackage(*Path),*Name,RF_Public | RF_Standalone);
        if (!Mesh) return false;

        Mesh->GetOutermost()->FullyLoad();
        Mesh->SetStaticMaterials(Source.GetStaticMaterials());
        Mesh->SetNumSourceModels(1);
        // Stripping islands compacts the sections. A compact section number is
        // not an index into the unmodified source material array.
        const FStaticMeshConstAttributes Attributes(Description);
        const auto Slots=Attributes.GetPolygonGroupMaterialSlotNames();
        TArray<int32> ExpectedSlots;
        Mesh->GetSectionInfoMap().Clear();
        Mesh->GetOriginalSectionInfoMap().Clear();
        for (const FPolygonGroupID Group : Description.PolygonGroups().GetElementIDs())
        {
            const FName Imported=Slots[Group];
            const int32 MaterialIndex=Source.GetMaterialIndexFromImportedMaterialSlotName(Imported);
            if (MaterialIndex==INDEX_NONE)
            {
                UE_LOG(LogTemp,Error,TEXT("SHADYPORT_RELOAD_BAKE %s unknown slot %s"),*Name,*Imported.ToString());
                return false;
            }
            const int32 Section=ExpectedSlots.Add(MaterialIndex);
            const FMeshSectionInfo Info(MaterialIndex);
            Mesh->GetSectionInfoMap().Set(0,Section,Info);
            Mesh->GetOriginalSectionInfoMap().Set(0,Section,Info);
        }
        Mesh->GetSourceModel(0).BuildSettings=Source.GetSourceModel(0).BuildSettings;
        Mesh->SetLightMapCoordinateIndex(Source.GetLightMapCoordinateIndex());
        Mesh->SetLightMapResolution(Source.GetLightMapResolution());
        Mesh->CreateMeshDescription(0,MoveTemp(Description));
        Mesh->CommitMeshDescription(0);

        TArray<FText> Errors;
        Mesh->Build(true,&Errors);
        for (const FText& Error : Errors) UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_RELOAD_BAKE %s %s"),*Name,*Error.ToString());
        const auto* Render=Mesh->GetRenderData();
        if (!Render || Render->LODResources.IsEmpty()) return false;
        BuiltTriangles=Render->LODResources[0].GetNumTriangles();
        if (!BuiltTriangles || Render->LODResources[0].Sections.Num()!=ExpectedSlots.Num()) return false;
        for (int32 Section=0;Section<ExpectedSlots.Num();++Section)
        {
            const int32 Found=Render->LODResources[0].Sections[Section].MaterialIndex;
            if (Found!=ExpectedSlots[Section])
            {
                UE_LOG(LogTemp,Error,TEXT("SHADYPORT_RELOAD_BAKE %s index=%d material=%d expected=%d"),
                    *Name,Section,Found,ExpectedSlots[Section]);
                return false;
            }
        }

        IFileManager::Get().MakeDirectory(*FPaths::GetPath(Filename),true);
        FSavePackageArgs Save;
        Save.TopLevelFlags=RF_Public | RF_Standalone;
        Save.bSlowTask=false;
        if (!UPackage::SavePackage(Mesh->GetOutermost(),Mesh,*Filename,Save)) return false;
        if (bNew) FAssetRegistryModule::AssetCreated(Mesh);
        return true;
    }
}

bool BakeShadyportReloadMeshes()
{
    bool bPassed=true;
    for (int32 Index=0;Index<Estaleiro::Count;++Index)
    {
        const auto& Design=Estaleiro::Designs[Index];
        auto* Source=LoadObject<UStaticMesh>(nullptr,*Design.MeshPath());
        const FMeshDescription* Original=Source ? Source->GetMeshDescription(0) : nullptr;
        FMeshDescription Fixed,Piece;
        FBox Bounds(ForceInit);
        if (!Original || !Partition(*Original,Moving[Index],Fixed,Piece,Bounds))
        {
            UE_LOG(LogTemp,Error,TEXT("SHADYPORT_RELOAD_BAKE %s could not partition source geometry"),Design.Asset);
            bPassed=false;
            continue;
        }

        const int32 FixedTriangles=Fixed.Triangles().Num(),PieceTriangles=Piece.Triangles().Num();
        int32 FixedRender=0,PieceRender=0;
        const bool bSaved=SavePart(*Source,MoveTemp(Fixed),TEXT("_Fixed"),FixedRender) &&
            SavePart(*Source,MoveTemp(Piece),TEXT("_Piece"),PieceRender);
        const auto* Render=Source->GetRenderData();
        const int32 OriginalRender=Render && !Render->LODResources.IsEmpty() ? Render->LODResources[0].GetNumTriangles() : 0;
        const FVector Centre=Bounds.GetCenter();
        UE_LOG(LogTemp,Display,TEXT("SHADYPORT_RELOAD_BAKE %s saved=%d source=%d fixed=%d piece=%d rendered=%d/%d/%d centre=(%.3f,%.3f,%.3f)"),
            Design.Asset,int32(bSaved),Original->Triangles().Num(),FixedTriangles,PieceTriangles,OriginalRender,FixedRender,PieceRender,
            Centre.X,Centre.Y,Centre.Z);
        bPassed &= bSaved && (!OriginalRender || FixedRender+PieceRender==OriginalRender);
    }
    return bPassed;
}
#endif
