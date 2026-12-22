#include "ShadyportFleetMeshes.h"
#include "ShadyportFleetHeight.h"
#include "ShadyportPassengerPose.h"
#include "ShadyportTyreMeshes.h"

#include "Async/Async.h"
#include "Containers/Ticker.h"
#include "UObject/StrongObjectPtr.h"
#include "Misc/CoreDelegates.h"
#include "Engine/StaticMesh.h"
#include "StaticMeshResources.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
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
        if (Slot==TEXT("amber")) return TEXT("amber");
        if (Slot==TEXT("rim") || Slot==TEXT("mark") || Slot==TEXT("aluminium") || Slot==TEXT("disc") || Slot==TEXT("rotor"))
            return TEXT("steel");
        if (Slot==TEXT("ply") || Slot==TEXT("wood") || Slot==TEXT("saddle")) return TEXT("timber");
        if (Slot==TEXT("liner") || Slot==TEXT("thread")) return TEXT("foam");
        if (Slot==TEXT("rubber") || Slot==TEXT("void") || Slot==TEXT("gasket") || Slot==TEXT("onyx")) return TEXT("rubber");
        return TEXT("slate");
    }

    bool IsUpholstery(FName Slot)
    {
        for (const TCHAR* Name : {TEXT("fabric"),TEXT("bluecloth"),TEXT("leather"),TEXT("saddle"),
                                  TEXT("canvas"),TEXT("thread"),TEXT("liner"),TEXT("foam"),TEXT("gasket"),
                                  TEXT("rotor")}) // headrest posts and belt guides
            if (Slot==Name) return true;
        return false;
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

    // Cars in parts with drawn UVs and two lower levels. See AShadyportCar::HasDoorParts and DoorLeaves.
    struct FDrawnCar
    {
        FName Slug;
        int32 Doors;
        // Coupes keep the glass beside the back seat in the body. It is what lies beyond this |Y|+Z/2, in cm.
        // The windscreen is told apart by X.
        // Measure it in every level: the rear window must stay below.
        float Quarter=0.f;
        // Two rear leaves instead of a boot. See AShadyportCar::HasCargoDoors.
        bool Cargo=false;
    };
    const FDrawnCar* DrawnCar(FName Model)
    {
        static const FDrawnCar Cars[]={{"auroch",4},{"tartan",4},{"stern",4},{"nightline",2,116.f},{"kouki",2,117.f},{"sopra",2,113.7f},{"rennard",2,109.4f},{"proxity",4,0.f,true},{"ironhorn",4}};
        for (const auto& Car:Cars) if (Car.Slug==Model) return &Car;
        return nullptr;
    }
    bool HasDoorParts(FName Model) { return DrawnCar(Model)!=nullptr; }

    // Midpoints of the seals between the glass islands in each FVC, in cm.
    // "window" is the cabin, "glass" the lenses, mirrors or roof trim.
    uint8 FleetPane(FName Model,FName Slot,const FVector3f& P)
    {
        if (Slot=="window" && Model=="Door-1") return 4;
        if (Slot=="window" && Model=="Door1") return 8;
        if (Slot=="window")
        {
            if (Model=="Front-1") return 4;
            if (Model=="Front1") return 8;
            if (Model=="Rear-1") return 16;
            if (Model=="Rear1") return 32;
            // A saloon keeps its rear window in the body and has no quarter panes there.
            if (Model=="stern") return P.X < -100.f ? 2 : 1;
            if (Model=="ironhorn") return P.X < 0.f ? 2 : 1; // the cab ends in front of the bed
            if (const auto* Car=DrawnCar(Model))
            {
                if (Car->Doors==4) return P.X < -100.f ? (P.Y<0 ? 64 : 128) : 1;
                if (P.X>0.f) return 1;
                return FMath::Abs(P.Y)+.5f*P.Z > Car->Quarter ? (P.Y<0 ? 16 : 32) : 2;
            }
        }
        if (Slot!="window") return 0;
        if (FMath::Abs(P.Y)<74.f) return P.X>0.f ? 1 : 2;
        return P.Y<0.f ? 4 : 8;
    }

    bool AppendFace(ShadyportFleetMeshes::FGeometry& Geometry,const FVector3f* Position,
                    const FVector3f* Normal,bool Glass,uint8 Pane)
    {
        const int32 First=Geometry.Points.Num();
        if (Geometry.Faces.Num()>=131071) return false;
        if (Geometry.Faces.Num()%FShadyportPanelSource::BatchSize==0)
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
        Geometry.PaneBits.Add(Pane);
        return true;
    }

    // Tools/Atelier/LamboCabin.py batches the flat-bottom rim, hub,
    // spokes, centre badge, switches and top marker by material.
    bool LamboWheel(FName Slot,uint32 Face)
    {
        if (Slot=="onyx") return Face>=1851 && Face<2199;
        if (Slot=="Bay252D38") return Face>=644 && Face<680;
        if (Slot=="BayB7252C") return Face>=272 && Face<284;
        if (Slot=="Bay9EAAB6") return Face>=12 && Face<48;
        return Slot=="Bay95E6F5" && Face>=180 && Face<204;
    }

    void FitLamboBucket(FName Slot,uint32 Face,FVector3f& P)
    {
        // Keep the seat inserts and the underlying stitched shell together.
        const bool Insert=(Slot=="Bay414D59" && Face<144) ||
            (Slot=="Bay252D38" && Face<528) || (Slot=="BayB7252C" && Face<224) ||
            (Slot=="onyx" && Face>=1683 && Face<1755);
        float Weight=1.f;
        if (!Insert)
        {
            if (Slot!="Bay242932" || FMath::Abs(P.Y)<=12.f || FMath::Abs(P.Y)>=59.f || P.X<=-60.f || P.X>=39.f) return;
            Weight=FMath::SmoothStep(14.f,22.f,P.Z)*(1.f-FMath::SmoothStep(103.f,107.f,P.Z))*
                FMath::SmoothStep(12.f,20.f,FMath::Abs(P.Y))*(1.f-FMath::SmoothStep(51.f,59.f,FMath::Abs(P.Y)))*
                FMath::SmoothStep(-60.f,-41.f,P.X)*(1.f-FMath::SmoothStep(24.f,39.f,P.X));
            if (P.X>12.f) Weight*=1.f-FMath::SmoothStep(38.f,50.f,P.Z);
        }
        const float Cushion=1.f-FMath::SmoothStep(31.f,82.f,P.Z);
        const float Front=FMath::SmoothStep(2.f,31.f,P.X);
        P.X-=Weight*(4.f+10.f*Cushion)*(1.f-.7f*Front);
        P.Y-=FMath::Sign(P.Y)*3.f*Weight;
        // The pad's low station in LamboCabin is at Z=28. Raise the centre
        // to the measured trouser contact and keep the front thigh support.
        constexpr float Drop=28.f-float(ShadyportDrivingPose::Fit(7).Z-ShadyportDrivingPose::Cushion(7));
        P.Z-=Weight*Cushion*FMath::Lerp(Drop,8.f,Front);
    }

    bool ReadGeometry(FName Model,bool HasUV,FMemoryReader& Reader,ShadyportFleetMeshes::FGeometry& Geometry,
                      ShadyportFleetMeshes::FGeometry& Mirrors)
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
            if (Count==0 || Count%3 || Count>1000000 || Reader.TotalSize()-Reader.Tell()<int64(Count)*(HasUV ? 32 : 24))
                return false;
            const bool Glass=Slot==TEXT("window") || Slot==TEXT("glass");
            const int32 MovingStart=Geometry.Steering ? Geometry.Steering->Points.Num() : 0;
            for (uint32 Index=0;Index<Count;Index+=3)
            {
                FVector3f Position[3], Normal[3];
                FVector2f UV[3]{};
                for (int32 I=0;I<3;++I)
                {
                    Reader << Position[I] << Normal[I];
                    if (HasUV)
                    {
                        Reader << UV[I];
                        if (UV[I].ContainsNaN()) return false;
                    }
                }
                bool Moving=HasDoorParts(Geometry.BodyModel) && Slot=="Bay272A30";
                if (Geometry.BodyModel=="lambo")
                {
                    Moving=LamboWheel(Slot,Index/3);
                    if (!Moving)
                        for (auto& V:Position) FitLamboBucket(Slot,Index/3,V);
                }
                if (HasUV && Model=="Door-1")
                {
                    // The padded door insert originally meets the left sleeve.
                    // Recess its inner surface without moving the hinge or glass.
                    for (auto& V:Position)
                        V.Y-=6.f*FMath::SmoothStep(19.f,34.f,V.Y)*(1.f-FMath::SmoothStep(5.f,12.f,V.Z));
                }
                const auto Face=FVector3f::CrossProduct(Position[2]-Position[0],Position[1]-Position[0]);
                if (Face.SizeSquared()<0.000001f) continue;
                if (FVector3f::DotProduct(Face,Normal[0]+Normal[1]+Normal[2])<0)
                {
                    Swap(Position[1],Position[2]);
                    Swap(Normal[1],Normal[2]);
                    if (HasUV) Swap(UV[1],UV[2]);
                }
                if (Moving)
                {
                    if (!Geometry.Steering)
                    {
                        Geometry.Steering=MakeShared<ShadyportFleetMeshes::FGeometry>();
                        Geometry.Steering->Paint=Geometry.Paint;
                    }
                    if (!AppendFace(*Geometry.Steering,Position,Normal,false,0)) return false;
                    if (HasUV) Geometry.Steering->UVs.Append(UV,3);
                    continue;
                }
                // FVC2 stores both mirror assemblies on the shell. Preserve
                // their seams and normals until the door hinges are known.
                if (HasUV && Geometry.BodyModel=="lambo" && Slot=="Bay192138")
                {
                    if (!AppendFace(Mirrors,Position,Normal,false,0)) return false;
                    Mirrors.UVs.Append(UV,3);
                    continue;
                }
                if (HasUV) Geometry.UVs.Append(UV,3);
                const uint8 Pane=Model=="Hatch" && Glass ? 2 :
                    Glass ? FleetPane(Model,Slot,(Position[0]+Position[1]+Position[2])/3.f) : 0;
                if (!AppendFace(Geometry,Position,Normal,Glass,Pane)) return false;
            }
            if (Geometry.Steering && MovingStart!=Geometry.Steering->Points.Num())
                Geometry.Steering->Sections.Add({Slot,Geometry.Steering->Points.Num()});
            Geometry.Sections.Add({Slot,Geometry.Points.Num()});
        }
        return !Reader.IsError() && !Geometry.Faces.IsEmpty();
    }
}

UMaterialInterface* ShadyportFleetMeshes::WindowMaterial(bool Open)
{
    static TWeakObjectPtr<UMaterialInstanceDynamic> Materials[2];
    auto& Cached=Materials[Open];
    if (Cached.IsValid()) return Cached.Get();
    auto* Pass=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent"));
    auto* White=LoadObject<UTexture2D>(nullptr,TEXT("/Engine/EngineResources/WhiteSquareTexture"));
    if (!Pass || !White) return nullptr;
    auto* Tint=UMaterialInstanceDynamic::Create(Pass,GetTransientPackage());
    Tint->SetTextureParameterValue(TEXT("SlateUI"),White);
    Tint->SetVectorParameterValue(TEXT("BackColor"),FLinearColor::Transparent);
    Tint->SetVectorParameterValue(TEXT("TintColorAndOpacity"),Open ? FLinearColor::Transparent : FLinearColor(.12f,.25f,.31f,.16f));
    Tint->SetScalarParameterValue(TEXT("OpacityFromTexture"),1.f);
    Cached=Tint;
    return Tint;
}

// Shared meshes stay immutable. Only the affected vehicle loses its tint.
void ShadyportFleetMeshes::ShowPanes(UStaticMeshComponent& Part,uint8 Broken)
{
    const UStaticMesh* Mesh=Part.GetStaticMesh();
    if (!Mesh) return;
    for (int32 Bit=1;Bit<=128;Bit<<=1)
    {
        const int32 Slot=Mesh->GetMaterialIndex(PaneSlot(Bit));
        if (Slot==INDEX_NONE) continue;
        auto* Surface=(Broken&Bit) ? WindowMaterial(true) : Mesh->GetMaterial(Slot);
        if (Surface && Part.GetMaterial(Slot)!=Surface) Part.SetMaterial(Slot,Surface);
    }
}

namespace
{
    // Only the immutable geometries owned by LoadRaised have stable addresses.
    // Share intact parts while in use. Dents always get their own mesh.
    struct FBodyTemplate
    {
        TUniquePtr<FMeshDescription> Layout;
        TWeakObjectPtr<UStaticMesh> Original;
    };
    TMap<const ShadyportFleetMeshes::FGeometry*,FBodyTemplate> BodyTemplates;
    TMap<const ShadyportFleetMeshes::FGeometry*,TWeakObjectPtr<UStaticMesh>> IntactParts;

    struct FPreparedPart
    {
        struct FSlot { FName Name,Slot; uint8 Pane; int32 Index; };
        TStrongObjectPtr<UStaticMesh> Mesh;
        FMeshDescription Description;
        TArray<FSlot> Slots;
        TArray<TUniquePtr<FMeshDescription>> Lower;
    };
    using FPreparedFleet=TMap<const ShadyportFleetMeshes::FGeometry*,FPreparedPart>;
    TFuture<FPreparedFleet> Preparing;
    FPreparedFleet PreparedFleet;
    FCriticalSection GeometryLock;

    // Development switch for comparisons on one build: separate colours and no far level, as before.
    bool Classic()
    {
#if UE_BUILD_SHIPPING
        return false;
#else
        static const bool bClassic=FParse::Param(FCommandLine::Get(),TEXT("FleetClassic"));
        return bClassic;
#endif
    }

    // Colours of the named slots, as in Content/Shadyport/Art/Palette. The BayRRGGBB slots carry their own.
    FLinearColor SkinColour(FName Slot)
    {
        const FString Name=Slot.ToString();
        if (Name.Len()==9 && Name.StartsWith(TEXT("Bay"))) return FLinearColor::FromSRGBColor(FColor::FromHex(Name.Right(6)));
        if (Slot==TEXT("paint")) return FLinearColor(.932277f,.827726f,.666117f);
        if (Slot==TEXT("ruby")) return FLinearColor(.425905f,.044553f,.051122f);
        if (Slot==TEXT("amber")) return FLinearColor::FromSRGBColor(FColor(217,119,43));
        if (Slot==TEXT("aluminium") || Slot==TEXT("rim")) return FLinearColor(.35f,.37f,.40f);
        return FLinearColor(.0065f,.0072f,.0085f); // rubber and onyx
    }

    bool IsTint(FName Slot)
    {
        const FString Name=Slot.ToString();
        return Name.Len()==9 && Name.StartsWith(TEXT("Bay"));
    }

    // Only CPU data crosses threads. Resolve materials and create UObjects in Build.
    // Merge draws every flat colour in one go, from vertex colours, and joins slots that share a finish.
    void PrepareLayout(const ShadyportFleetMeshes::FGeometry& Geometry,const TArray<FVector3f>& Points,FPreparedPart& Result,bool Merge=false)
    {
        using namespace ShadyportFleetMeshes;
        auto& Description=Result.Description;
        FStaticMeshAttributes Fields(Description);
        Fields.Register();
        const int32 Count=Points.Num();
        Description.ReserveNewVertices(Count);
        Description.ReserveNewVertexInstances(Count);
        Description.ReserveNewEdges(Count);
        Description.ReserveNewTriangles(Count/3);
        Description.ReserveNewPolygons(Count/3);
        Description.ReserveNewPolygonGroups(Geometry.Sections.Num());
        Fields.GetVertexInstanceUVs().SetNumChannels(1);
        TMap<uint8,FPolygonGroupID> Windows;
        TMap<FName,FPolygonGroupID> Shared,Dressed; // apart: Solid below points into Shared
        const FString Paint=Geometry.Paint.ToString();
        int32 Index=0;
        for (const auto& Section:Geometry.Sections)
        {
            const FName Slot=Section.Slot;
            const bool Tint=Merge && IsTint(Slot);
            const FName Surface=Tint ? FName(TEXT("Tint")) : Merge && Slot!="paint" ? FName(Finish(Slot,*Paint)) : Slot;
            const FVector4f Colour=Tint ? FVector4f(FLinearColor::FromSRGBColor(FColor::FromHex(Slot.ToString().Right(6)))) : FVector4f(1,1,1,1);
            FPolygonGroupID Separate=FPolygonGroupID(INDEX_NONE);
            FPolygonGroupID& Solid=Merge ? Shared.FindOrAdd(Surface,FPolygonGroupID(INDEX_NONE)) : Separate;

            for (;Index<Section.End;Index+=3)
            {
                const uint8 Pane=Geometry.Pane(Index/3);
                const auto* UV=Geometry.UVs.IsValidIndex(Index+2) ? Geometry.UVs.GetData()+Index : nullptr;
                // Written by Assets/Vehicles/Surface/dress.py: U = 100 * (finish + 1) + 50 + u. One surface for every finish, the paint apart so it can be recoloured.
                const int32 Finished=UV && !Pane && UV[0].X>=100.f ? FMath::FloorToInt32(UV[0].X/100.f)-1 : INDEX_NONE;
                const bool Skin=Finished>=0;
                const FName SkinName=Slot==TEXT("paint") ? Slot : FName(TEXT("Skin"));
                auto& Group=Pane ? Windows.FindOrAdd(Pane,FPolygonGroupID(INDEX_NONE)) : Skin ? Dressed.FindOrAdd(SkinName,FPolygonGroupID(INDEX_NONE)) : Solid;
                if (Group==FPolygonGroupID(INDEX_NONE))
                {
                    const FName Name=Pane ? PaneSlot(Pane) : Skin ? SkinName : Surface;
                    Group=Description.CreatePolygonGroup();
                    Fields.GetPolygonGroupMaterialSlotNames()[Group]=Name;
                    Result.Slots.Add({Name,Tint ? Surface : Slot,Pane,Index});
                }
                const auto* Position=Points.GetData()+Index;
                const auto* Normal=Geometry.Normals.GetData()+Index;
                FVector4f Shade=Colour;
                if (Skin)
                {
                    Shade=FVector4f(SkinColour(Slot));
                    Shade.W=Finished/16.f;
                }
                FVector3f Tangent=FVector3f::ZeroVector,Bitangent=FVector3f::ZeroVector;
                if (UV)
                {
                    const auto A=UV[1]-UV[0],B=UV[2]-UV[0];
                    const auto E=Position[1]-Position[0],F=Position[2]-Position[0];
                    const float Det=A.X*B.Y-A.Y*B.X;
                    if (FMath::Abs(Det)>1.e-12f)
                    {
                        Tangent=(E*B.Y-F*A.Y)/Det;
                        Bitangent=(F*A.X-E*B.X)/Det;
                    }
                }
                FVertexInstanceID Corners[3];
                for (int32 I=0;I<3;++I)
                {
                    const auto Vertex=Description.CreateVertex();
                    Fields.GetVertexPositions()[Vertex]=Position[I];
                    Corners[I]=Description.CreateVertexInstance(Vertex);
                    const auto N=Normal[I].GetSafeNormal();
                    const auto Axis=FMath::Abs(N.Z)>.9f ? FVector3f(1,0,0) : FVector3f(0,0,1);
                    Fields.GetVertexInstanceNormals()[Corners[I]]=N;
                    const auto T=(Tangent-N*N.Dot(Tangent)).GetSafeNormal(UE_SMALL_NUMBER,FVector3f::CrossProduct(Axis,N).GetSafeNormal());
                    Fields.GetVertexInstanceTangents()[Corners[I]]=T;
                    Fields.GetVertexInstanceBinormalSigns()[Corners[I]]=FVector3f::CrossProduct(N,T).Dot(Bitangent)<0.f ? -1.f : 1.f;
                    Fields.GetVertexInstanceColors()[Corners[I]]=Shade;
                    Fields.GetVertexInstanceUVs().Set(Corners[I],0,Skin ? UV[I]-FVector2f(100.f*(Finished+1)+50.f,0.f) : UV ? UV[I] : FVector2f(Position[I].X*.01f,(Position[I].Y+Position[I].Z)*.01f));
                }
                Description.CreateTriangle(Group,Corners);
            }
        }
    }

    void PrepareIntact(const ShadyportFleetMeshes::FGeometry& Geometry,FPreparedPart& Prepared)
    {
        // Without the tint material the car keeps one slot per colour instead of failing to load.
        static const bool bTint=FPackageName::DoesPackageExist(TEXT("/Game/Shadyport/Art/Palette/M_FleetTint"));
        const bool Merge=bTint && !Geometry.LowerLODs.IsEmpty() && !Classic();
        PrepareLayout(Geometry,Geometry.Points,Prepared,Merge);
        for (const auto& Level:Geometry.LowerLODs)
        {
            FPreparedPart Lower;
            PrepareLayout(*Level,Level->Points,Lower,Merge);
            Prepared.Lower.Add(MakeUnique<FMeshDescription>(MoveTemp(Lower.Description)));
        }
    }

    UStaticMesh* MakePart(const ShadyportFleetMeshes::FGeometry& Geometry,const FPreparedPart& Prepared)
    {
        using namespace ShadyportFleetMeshes;
        const FString Paint=Geometry.Paint.ToString();
        TArray<FStaticMaterial> Materials;
        for (const auto& Binding:Prepared.Slots)
        {
            const auto [Name,Slot,Pane,Index]=Binding;
            const TCHAR* Colour=Finish(Slot,*Paint);
            const FString Path=FString::Printf(TEXT("/Game/Shadyport/Art/Palette/M_%s.M_%s"),Colour,Colour);
            auto* Surface=Pane ? WindowMaterial() : LoadObject<UMaterialInterface>(nullptr,*Path);
            if (Geometry.UVs.IsValidIndex(Index) && !Pane && Geometry.UVs[Index].X>=100.f)
            {
                Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Vehicles/M_CarSurface.M_CarSurface"));
                if (!Surface) return nullptr;
            }
            else if (Index!=INDEX_NONE && Geometry.UVs.IsValidIndex(Index) && !Pane && Geometry.UVs[Index].X>=0.f)
            {
                Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Lambo/Bodywork/QuarterGlass/M_Lambo.M_Lambo"));
                if (!Surface) return nullptr;
            }
            else if (Slot==TEXT("Tint"))
            {
                Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_FleetTint.M_FleetTint"));
                if (!Surface) return nullptr;
            }
            else if (IsTint(Slot))
            {
                if (auto* BaseMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))
                {
                    auto* Tinted=UMaterialInstanceDynamic::Create(BaseMat,GetTransientPackage());
                    Tinted->SetVectorParameterValue(TEXT("Color"),FLinearColor::FromSRGBColor(FColor::FromHex(Slot.ToString().Right(6))));
                    Surface=Tinted;
                }
            }
            if (!Surface && Pane) return nullptr;
            Materials.Emplace_GetRef(Surface,Name).UVChannelData=FMeshUVChannelInfo(100.f);
        }
        auto* Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
        Mesh->GetStaticMaterials()=MoveTemp(Materials);
        // Dents rewrite this car's vertex positions in place, also in cooked builds.
        Mesh->bAllowCPUAccess=true;
        Mesh->CreateBodySetup();
        return Mesh;
    }

    bool BuildPart(UStaticMesh* Mesh,const FPreparedPart& Prepared)
    {
        UStaticMesh::FBuildMeshDescriptionsParams Params;
        Params.bMarkPackageDirty=false;
        Params.bCommitMeshDescription=false;
        Params.bFastBuild=true;
        TArray<const FMeshDescription*> Levels{&Prepared.Description};
        for (const auto& Lower:Prepared.Lower) Levels.Add(Lower.Get());
        const auto SlotOf=[Mesh](const FMeshDescription& Level,FPolygonGroupID Group)
        {
            const FName Name=FStaticMeshConstAttributes(Level).GetPolygonGroupMaterialSlotNames()[Group];
            return Mesh->GetStaticMaterials().IndexOfByPredicate([Name](const auto& Material){return Material.MaterialSlotName==Name;});
        };
#if WITH_EDITOR
        // InitResources resolves the sections from this map before the build fills it, and falls back to the
        // section index. A lower level with fewer surfaces then wore its neighbours' colours.
        for (int32 Level=0;Level<Levels.Num();++Level)
        {
            int32 Section=0;
            for (const FPolygonGroupID Group:Levels[Level]->PolygonGroups().GetElementIDs())
                if (Levels[Level]->GetNumPolygonGroupPolygons(Group)>0)
                    Mesh->GetSectionInfoMap().Set(Level,Section++,FMeshSectionInfo(SlotOf(*Levels[Level],Group)));
        }
#endif
        if (!Mesh->BuildFromMeshDescriptions(Levels,Params)) return false;
        if (Levels.Num()==1) return true;
        auto* Data=Mesh->GetRenderData();
        // Each part picks its level from its own bounds. Scale by its size against a whole car,
        // so doors, bonnet and wheels change together with the body. Fractions of the screen for the car.
        static constexpr float Switch[]={2.f,.4f,.16f,.07f}, CarRadius=250.f;
        const float Share=FMath::Min(1.f,float(Data->Bounds.SphereRadius)/CarRadius);
        for (int32 Level=1;Level<Levels.Num();++Level)
            Data->ScreenSize[Level].Default=Switch[FMath::Min(Level,3)]*Share;
#if !UE_BUILD_SHIPPING
        for (int32 Level=0;Level<Levels.Num();++Level)
        {
            int32 Section=0;
            for (const FPolygonGroupID Group:Levels[Level]->PolygonGroups().GetElementIDs())
            {
                if (Levels[Level]->GetNumPolygonGroupPolygons(Group)==0) continue;
                const int32 Slot=SlotOf(*Levels[Level],Group);
                if (Slot==INDEX_NONE || Data->LODResources[Level].Sections[Section].MaterialIndex!=Slot)
                    UE_LOG(LogTemp,Error,TEXT("FLEET_LOD_COLOUR level=%d section=%d"),Level,Section);
                ++Section;
            }
        }
#endif
        return true;
    }
}
UStaticMesh* ShadyportFleetMeshes::BuildDentable(const FGeometry& Geometry)
{
    if (!Geometry.LowerLODs.IsEmpty())
    {
        // Keep all LODs and give each car its own deformable vertex buffers.
        FPreparedPart Prepared;
        PrepareIntact(Geometry,Prepared);
        auto* Unique=MakePart(Geometry,Prepared);
        return Unique && BuildPart(Unique,Prepared) ? Unique : nullptr;
    }
    auto* Source=Build(Geometry,Geometry.Points);
    if (!Source) return nullptr;
    // Fleet parts are single-LOD transient meshes with CPU buffers. Preserve
    // their exact vertex order so the first fold can be uploaded directly.
    const auto* Original=Source->GetRenderData();
    if (!Original || Original->LODResources.Num()!=1) return nullptr;
    const auto& Src=Original->LODResources[0];
    const auto& Attributes=Src.VertexBuffers.StaticMeshVertexBuffer;
    const auto& Colors=Src.VertexBuffers.ColorVertexBuffer;
    if (Attributes.GetNumVertices()!=Src.VertexBuffers.PositionVertexBuffer.GetNumVertices() || !Src.IndexBuffer.GetAllowCPUAccess()) return nullptr;

    auto* Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
    Mesh->GetStaticMaterials()=Source->GetStaticMaterials();
    Mesh->bAllowCPUAccess=true;
    Mesh->NeverStream=true;
    Mesh->bDoFastBuild=true;
    Mesh->CreateBodySetup();
    Mesh->SetRenderData(MakeUnique<FStaticMeshRenderData>());
    auto* Data=Mesh->GetRenderData();
    Data->AllocateLODResources(1);
    Data->Bounds=Original->Bounds;
    Data->ScreenSize[0]=Original->ScreenSize[0];
    auto& Dst=Data->LODResources[0];
    Dst.Sections=Src.Sections;
    Dst.VertexBuffers.PositionVertexBuffer.Init(Src.VertexBuffers.PositionVertexBuffer);
    auto& Copy=Dst.VertexBuffers.StaticMeshVertexBuffer;
    Copy.SetUseFullPrecisionUVs(Attributes.GetUseFullPrecisionUVs());
    Copy.SetUseHighPrecisionTangentBasis(Attributes.GetUseHighPrecisionTangentBasis());
    Copy.Init(Attributes.GetNumVertices(),Attributes.GetNumTexCoords(),true);
    FMemory::Memcpy(Copy.GetTangentData(),Attributes.GetTangentData(),Copy.GetTangentSize());
    FMemory::Memcpy(Copy.GetTexCoordData(),Attributes.GetTexCoordData(),Copy.GetTexCoordSize());
    if (Colors.GetNumVertices())
    {
        Dst.VertexBuffers.ColorVertexBuffer.InitFromColorArray(&Colors.VertexColor(0),Colors.GetNumVertices(),Colors.GetStride());
        Dst.bHasColorVertexData=Src.bHasColorVertexData;
    }
    // Standard indices also serve depth and reverse-culling passes.
    TArray<uint32> Indices;
    Src.IndexBuffer.GetCopy(Indices);
    Dst.IndexBuffer.TrySetAllowCPUAccess(true);
    Dst.IndexBuffer.SetIndices(Indices,EIndexBufferStride::AutoDetect);
    if (Mesh->bSupportRayTracing && (WITH_EDITOR || IsRayTracingAllowed()))
        Data->InitializeRayTracingRepresentationFromRenderingLODs();
    Mesh->CalculateExtendedBounds();
    Mesh->InitResources();
    return Mesh;
}

UStaticMesh* ShadyportFleetMeshes::Build(const FGeometry& Geometry,const TArray<FVector3f>& Points)
{
    check(IsInGameThread());
    auto* Intact=&Points==&Geometry.Points ? IntactParts.Find(&Geometry) : nullptr;
    if (Intact && Intact->IsValid()) return Intact->Get();
    auto* Cached=BodyTemplates.Find(&Geometry);
    if (Cached && Cached->Layout && Cached->Original.IsValid() && Points.Num()==Geometry.Points.Num())
    {
        if (&Points==&Geometry.Points) return Cached->Original.Get();
        // Faces have separate, consecutive vertices. Only positions and UVs
        // change on impact. Preserve the intact normals and material groups.
        FMeshDescription& Layout=*Cached->Layout;
        FStaticMeshAttributes Attributes(Layout);
        auto Positions=Attributes.GetVertexPositions();
        auto UV=Attributes.GetVertexInstanceUVs();
        for (int32 I=0;I<Points.Num();++I)
        {
            const FVector3f P=Points[I];
            Positions[FVertexID(I)]=P;
            if (Geometry.UVs.IsEmpty()) UV.Set(FVertexInstanceID(I),0,FVector2f(P.X*.01f,(P.Y+P.Z)*.01f));
        }
        auto* Bent=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
        Bent->GetStaticMaterials()=Cached->Original->GetStaticMaterials();
        UStaticMesh::FBuildMeshDescriptionsParams Fast;
        Fast.bMarkPackageDirty=false;
        Fast.bCommitMeshDescription=false;
        Fast.bFastBuild=true;
        return Bent->BuildFromMeshDescriptions({&Layout},Fast) ? Bent : nullptr;
    }
    FPreparedPart Prepared;
    if (&Points==&Geometry.Points) PrepareIntact(Geometry,Prepared);
    else PrepareLayout(Geometry,Points,Prepared);
    auto& Description=Prepared.Description;
    auto* Mesh=MakePart(Geometry,Prepared);
    if (!Mesh || !BuildPart(Mesh,Prepared)) return nullptr;
    if (Intact) *Intact=Mesh;
    if (Cached && &Points==&Geometry.Points)
    {
        Cached->Original=Mesh;
        Cached->Layout=MakeUnique<FMeshDescription>(MoveTemp(Description));
    }
    return Mesh;
}

UStaticMesh* ShadyportFleetMeshes::Separate(const UStaticMesh& Shared,const TArray<FVector3f>& Positions)
{
    check(IsInGameThread());
    const auto* Source=Shared.GetRenderData();
    if (!Source || Source->LODResources.IsEmpty()) return nullptr;
    const auto& From=Source->LODResources[0];
    const auto& Surface=From.VertexBuffers.StaticMeshVertexBuffer;
    const auto& Colours=From.VertexBuffers.ColorVertexBuffer;
    const uint32 Count=From.VertexBuffers.PositionVertexBuffer.GetNumVertices();
    if (!Count || Count!=uint32(Positions.Num()) || Surface.GetNumVertices()!=Count || Colours.GetNumVertices()!=Count ||
        !Surface.GetAllowCPUAccess() || !Colours.GetAllowCPUAccess() || !From.IndexBuffer.GetAllowCPUAccess()) return nullptr;

    auto* Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
    Mesh->GetStaticMaterials()=Shared.GetStaticMaterials();
    Mesh->bAllowCPUAccess=true;
    Mesh->NeverStream=true;
    Mesh->bSupportRayTracing=Shared.bSupportRayTracing;
    Mesh->SetRenderData(MakeUnique<FStaticMeshRenderData>());
    auto* Data=Mesh->GetRenderData();
    Data->AllocateLODResources(1);
    auto& To=Data->LODResources[0];

    To.VertexBuffers.PositionVertexBuffer.Init(Positions);
    auto& Copied=To.VertexBuffers.StaticMeshVertexBuffer;
    Copied.SetUseHighPrecisionTangentBasis(Surface.GetUseHighPrecisionTangentBasis());
    Copied.SetUseFullPrecisionUVs(Surface.GetUseFullPrecisionUVs());
    Copied.Init(Count,Surface.GetNumTexCoords());
    check(Copied.GetTangentSize()==Surface.GetTangentSize() && Copied.GetTexCoordSize()==Surface.GetTexCoordSize());
    FMemory::Memcpy(Copied.GetTangentData(),Surface.GetTangentData(),Surface.GetTangentSize());
    FMemory::Memcpy(Copied.GetTexCoordData(),Surface.GetTexCoordData(),Surface.GetTexCoordSize());
    To.VertexBuffers.ColorVertexBuffer.InitFromColorArray(&Colours.VertexColor(0),Count,Colours.GetStride());
    To.bHasColorVertexData=From.bHasColorVertexData;

    // The main order alone draws every pass. The depth and reversed orders only save work on the intact mesh.
    TArray<uint32> Order;
    From.IndexBuffer.GetCopy(Order);
    To.IndexBuffer.TrySetAllowCPUAccess(true);
    To.IndexBuffer.SetIndices(Order,From.IndexBuffer.Is32Bit() ? EIndexBufferStride::Force32Bit : EIndexBufferStride::Force16Bit);
    To.Sections=From.Sections;

#if WITH_EDITOR
    Mesh->GetSectionInfoMap().CopyFrom(Shared.GetSectionInfoMap());
#else
    if (IsRayTracingAllowed())
#endif
    if (Mesh->bSupportRayTracing) Data->InitializeRayTracingRepresentationFromRenderingLODs();
    Mesh->InitResources();
    Data->Bounds=Source->Bounds;
    Data->ScreenSize[0]=Source->ScreenSize[0];
    Mesh->CalculateExtendedBounds();
    Mesh->CreateBodySetup();
    return Mesh;
}

bool ShadyportFleetMeshes::Load(const TCHAR* Slug,const TCHAR* Paint,TArray<FPart>& Parts)
{
    FScopeLock Guard(&GeometryLock);
    static TMap<FName,TArray<FPart>> Cache;
    if (const auto* Existing=Cache.Find(FName(Slug)))
    {
        Parts=*Existing;
        return true;
    }
    TArray<uint8> Bytes;
    const auto Path=FPaths::ProjectContentDir()/TEXT("Shadyport/Fleet")/(FString(Slug)+TEXT(".fvc"));
    if (!FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.Num()<8) return false;
    const bool HasUV=FMemory::Memcmp(Bytes.GetData(),"FVC2",4)==0;
    if (!HasUV && FMemory::Memcmp(Bytes.GetData(),"FVC1",4)!=0) return false;
    FString Base(Slug);
    const bool Reduced=Base.RemoveFromEnd(TEXT("LOD1")) || Base.RemoveFromEnd(TEXT("LOD2")) || Base.RemoveFromEnd(TEXT("LOD3"));
    const bool Bay=Base.EndsWith(TEXT("Bay"));
    const auto* Drawn=DrawnCar(FName(*(Bay ? Base.LeftChop(3) : Base)));
    if (Reduced && !Drawn) return false;
    if (Drawn && !HasUV) return false;
    if (HasUV && !Drawn && FName(Slug)!="lambo" && FName(Slug)!="lamboBay") return false;
    FMemoryReader Reader(Bytes,true);
    Reader.Seek(4);
    uint32 Count=0;
    Reader << Count;
    const bool Bike=FName(Slug)=="wind" || FName(Slug)=="spark";
    if (Drawn ? Count!=(Bay ? 5u : uint32((Drawn->Cargo ? 8 : 7)+Drawn->Doors)) : (Bike ? (Count<3 || Count>5) : Count<5) || Count>(FString(Slug).EndsWith(TEXT("Bay")) ? 6u : 8u)) return false;
    TArray<FPart> Loaded;
    FGeometry Mirrors;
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
        if (I==0) Part.Geometry->BodyModel=FName(*Base);
        // The scissor windows are stored relative to their own hinges.
        const bool SideDoor=Part.Name=="Door-1" || Part.Name=="Door1" || (Drawn && !Bay && I>=6 && I<uint32(6+Drawn->Doors));
        const FName Model=SideDoor ? Part.Name : Part.Name=="Boot" ? FName(TEXT("Hatch")) : FName(*Base);
        if (!ReadGeometry(Model,HasUV,Reader,*Part.Geometry,Mirrors)) return false;
        if (SideDoor && !Mirrors.Points.IsEmpty())
        {
            auto& Door=*Part.Geometry;
            for (int32 J=0;J<Mirrors.Points.Num();J+=3)
            {
                if ((Mirrors.Points[J].Y>0)!=(Offset.Y>0)) continue;
                FVector3f P[3];
                for (int32 K=0;K<3;++K) P[K]=Mirrors.Points[J+K]-Offset;
                if (!AppendFace(Door,P,Mirrors.Normals.GetData()+J,false,0)) return false;
                Door.UVs.Append(Mirrors.UVs.GetData()+J,3);
            }
            Door.Sections.Add({FName(TEXT("Bay192138")),Door.Points.Num()});
        }
        Loaded.Add(Part);
    }
    if (Reader.Tell()!=Reader.TotalSize() || Loaded[0].Name!=TEXT("Body")) return false;
    // New motorcycles append a boot after the two wheels.
    if (Bike && Count==5 && Loaded[4].Name!=TEXT("Handlebar")) return false;
    if (Bike && Count>=4 && Loaded[3].Name!=TEXT("Boot")) return false;
    for (auto& Part:Loaded)
    {
        auto& Geometry=*Part.Geometry;
        Geometry.Upholstery.Init(false,Geometry.Faces.Num());
        int32 Face=0;
        for (const auto& Section:Geometry.Sections)
        {
            const bool Soft=!Part.Name.ToString().StartsWith(TEXT("Roda_")) && IsUpholstery(Section.Slot);
            for (;Face<Section.End/3;++Face) Geometry.Upholstery[Face]=Soft;
        }
        if (!Part.Name.ToString().StartsWith(TEXT("Roda_"))) continue;
        TBitArray<> Rubber(false,Geometry.Faces.Num()),Trim(false,Geometry.Faces.Num());
        Face=0;
        for (const auto& Section:Geometry.Sections)
            for (;Face<Section.End/3;++Face)
            {
                Rubber[Face]=Section.Slot==TEXT("rubber");
                Trim[Face]=Section.Slot==TEXT("gasket");
            }
        Geometry.Tyre=ShadyportTyreMeshes::Shape(Geometry,Rubber,Trim);
        if (!Geometry.Tyre) return false;
    }
    if (Drawn && !Reduced)
    {
        for (const TCHAR* Suffix:{TEXT("LOD1"),TEXT("LOD2"),TEXT("LOD3")})
        {
            if (Classic() && FCString::Strcmp(Suffix,TEXT("LOD3"))==0) continue;
            TArray<FPart> Lower;
            if (!Load(*(Base+Suffix),Paint,Lower) || Lower.Num()!=Loaded.Num()) return false;
            for (int32 I=0;I<Loaded.Num();++I)
            {
                if (Lower[I].Name!=Loaded[I].Name || !Lower[I].Offset.Equals(Loaded[I].Offset,.01)) return false;
                Loaded[I].Geometry->LowerLODs.Add(Lower[I].Geometry);
            }
        }
    }
    Cache.Add(FName(Slug),Loaded);
    Parts=MoveTemp(Loaded);
    return true;
}

UStaticMesh* ShadyportFleetMeshes::BuildSteering(int32 Variant,const TArray<FPart>& Parts)
{
    if (!ShadyportDrivingPose::HasProfile(Variant) || ShadyportDrivingPose::IsRider(Variant)) return nullptr;
    static TWeakObjectPtr<UStaticMesh> Cache[UE_ARRAY_COUNT(ShadyportDrivingPose::Profiles)];
    if (Cache[Variant].IsValid()) return Cache[Variant].Get();
    TSharedPtr<FGeometry> Wheel;
    for (const auto& Part:Parts)
        if (Part.Geometry->Steering) { Wheel=Part.Geometry->Steering; break; }
    if (!Wheel || Wheel->Points.IsEmpty()) return nullptr;

    // Preserve the circular rim instead of stretching it with the roof.
    // Re-centre around the actual steering shaft, in unraised FVC space.
    static const FVector3f Centres[]={
        {},{},{},{},{},{},{}, // Retired IDs
        {26.f,-35.f,71.f},{0,0,0},{0,0,0},{29.f,-37.f,106.f},{24.f,-35.f,97.f},{34.f,-37.f,93.f},{27.f,-35.f,90.f},{24.f,-34.5f,84.5f},{13.f,-34.5f,84.5f},{21.f,-34.5f,84.f},{61.f,-39.f,122.f},{84.f,-41.f,131.f}};
    static_assert(UE_ARRAY_COUNT(Centres)==UE_ARRAY_COUNT(Cache));
    TArray<FVector3f> Points=Wheel->Points;
    for (auto& P:Points) P-=Centres[Variant];
    Cache[Variant]=Build(*Wheel,Points);
    return Cache[Variant].Get();
}

static bool ReadRaised(int32 Variant,const TCHAR* Slug,const TCHAR* Paint,TArray<ShadyportFleetMeshes::FPart>& Parts)
{
    using namespace ShadyportFleetMeshes;
    FScopeLock Guard(&GeometryLock);
    static TMap<FName,TArray<FPart>> Cache;
    if (const auto* Existing=Cache.Find(FName(Slug)))
    {
        Parts=*Existing;
        return true;
    }
    TArray<FPart> Loaded;
    if (!Load(Slug,Paint,Loaded)) return false;
    for (auto& Part:Loaded)
    {
        // Wheels keep their size and stay on the road.
        if (Part.Name.ToString().StartsWith(TEXT("Roda_"))) continue;
        const double Base=Part.Offset.Z;
        const double Raised=ShadyportFleetHeight::Raise(Variant,Base);
        auto Geometry=MakeShared<ShadyportFleetMeshes::FGeometry>(*Part.Geometry);
        Geometry->Bounds=FBox(ForceInit);
        for (auto& Batch:Geometry->Batches) Batch=FBox(ForceInit);
        for (int32 I=0;I<Geometry->Points.Num();++I)
        {
            auto& P=Geometry->Points[I];
            const double Z=P.Z+Base;
            Geometry->Normals[I]=ShadyportFleetHeight::RaiseNormal(Variant,Z,Geometry->Normals[I]);
            P.Z=float(ShadyportFleetHeight::Raise(Variant,Z)-Raised);
            Geometry->Bounds+=FVector(P);
            // Every face owns three consecutive points.
            Geometry->Batches[I/(3*FShadyportPanelSource::BatchSize)]+=FVector(P);
        }
        Part.Offset.Z=Raised;
        Part.Geometry=Geometry;
    }
    Cache.Add(FName(Slug),Loaded);
    Parts=MoveTemp(Loaded);
    return true;
}

bool ShadyportFleetMeshes::LoadRaised(int32 Variant,const TCHAR* Slug,const TCHAR* Paint,TArray<FPart>& Parts)
{
    check(IsInGameThread());
    if (!ReadRaised(Variant,Slug,Paint,Parts)) return false;
    for (const auto& Part:Parts) IntactParts.FindOrAdd(Part.Geometry.Get());
    if (!Parts.IsEmpty()) BodyTemplates.FindOrAdd(Parts[0].Geometry.Get());
    return true;
}

bool ShadyportFleetMeshes::Prepare(int32 Variant,const TCHAR* Slug,const TCHAR* Paint)
{
    // One background job at a time. Never expose a mesh to a component until
    // its render buffers are complete. A failed warm-up uses the normal loader.
    static TSet<int32> Finished;
    static TArray<TStrongObjectPtr<UStaticMesh>> Garage;
    static TFuture<bool> Building;
    static bool bClosed=false;
    if (bClosed || Finished.Contains(Variant)) return true;
    if (Preparing.IsValid() || Building.IsValid()) return false;
    static const auto ExitHandle=FCoreDelegates::OnEnginePreExit.AddLambda([]
    {
        bClosed=true;
        if (Preparing.IsValid()) Preparing.Wait();
        if (Building.IsValid()) Building.Wait();
        PreparedFleet.Reset();
        Garage.Reset();
    });
    Preparing=Async(EAsyncExecution::ThreadPool,[Variant,Model=FString(Slug),Colour=FString(Paint)]()
    {
        FPreparedFleet Result;
        for (const FString& Key:{Model,Model+TEXT("Bay")})
        {
            TArray<FPart> Parts;
            if (ShadyportDrivingPose::IsRider(Variant) && Key!=Model) break;
            if (!ReadRaised(Variant,*Key,*Colour,Parts)) break;
            for (const auto& Part:Parts)
                PrepareIntact(*Part.Geometry,Result.FindOrAdd(Part.Geometry.Get()));
        }
        return Result;
    });
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Variant](float)
    {
        if (bClosed) return false;
        if (Preparing.IsValid())
        {
            if (!Preparing.IsReady()) return true;
            PreparedFleet=Preparing.Consume();
            for (auto& Pair:PreparedFleet)
            {
                if (auto* Ready=IntactParts.Find(Pair.Key); Ready && Ready->IsValid()) continue;
                Pair.Value.Mesh.Reset(MakePart(*Pair.Key,Pair.Value));
            }
            Building=Async(EAsyncExecution::ThreadPool,[]
            {
                for (auto& Pair:PreparedFleet)
                    if (Pair.Value.Mesh.IsValid() && !BuildPart(Pair.Value.Mesh.Get(),Pair.Value)) return false;
                return true;
            });
            return true;
        }
        if (!Building.IsReady()) return true;
        if (Building.Consume())
        {
            for (auto& Pair:PreparedFleet)
            {
                if (!Pair.Value.Mesh.IsValid()) continue;
                auto* Mesh=Pair.Value.Mesh.Get();
                IntactParts.FindOrAdd(Pair.Key)=Mesh;
                if (!Pair.Key->BodyModel.IsNone())
                {
                    auto& Template=BodyTemplates.FindOrAdd(Pair.Key);
                    Template.Original=Mesh;
                    Template.Layout=MakeUnique<FMeshDescription>(MoveTemp(Pair.Value.Description));
                }
                Garage.Add(MoveTemp(Pair.Value.Mesh));
            }
        }
        Finished.Add(Variant);
        PreparedFleet.Reset();
        return false;
    }));
    return false;
}
