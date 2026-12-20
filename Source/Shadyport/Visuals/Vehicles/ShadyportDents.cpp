#include "ShadyportDents.h"
#include "Async/Async.h"
#include "ShadyportFleetMeshes.h"
#include "ShadyportFleetHeight.h"
#include "MeshElementRemappings.h"
#include "Async/ParallelFor.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshResources.h"
#include "ShadyportMareCabin.inl"

namespace
{
    constexpr uint32 Zones=4;
    constexpr uint32 PanelsPerSide=3;
    constexpr double PanelCentres[]={-.73,0.,.73};

    FVector3f RaiseGT(FVector3f P)
    {
        using namespace ShadyportFleetHeight;
        P.Z=float(Raise(0,P.Z+GTBase)-GTBase);
        return P;
    }

    FVector3f RestoreGT(FVector3f P)
    {
        using namespace ShadyportFleetHeight;
        P.Z=float(Restore(0,P.Z+GTBase)-GTBase);
        return P;
    }

    void RaiseGT(FMeshDescription& Mesh)
    {
        FStaticMeshAttributes Attributes(Mesh);
        auto Positions=Attributes.GetVertexPositions();
        auto Normals=Attributes.GetVertexInstanceNormals();
        auto Tangents=Attributes.GetVertexInstanceTangents();
        for (const FVertexID Vertex:Mesh.Vertices().GetElementIDs())
        {
            const double Z=Positions[Vertex].Z+ShadyportFleetHeight::GTBase;
            for (const FVertexInstanceID Corner:Mesh.GetVertexVertexInstanceIDs(Vertex))
            {
                const FVector3f N=ShadyportFleetHeight::RaiseNormal(0,Z,Normals[Corner]);
                const FVector3f T=Tangents[Corner];
                Normals[Corner]=N;
                Tangents[Corner]=(T-N*N.Dot(T)).GetSafeNormal();
            }
            Positions[Vertex]=RaiseGT(Positions[Vertex]);
        }
    }

    struct FDamageSignature
    {
        uint32 Packed=0;
        uint64 SideFolds=0;

        bool operator==(const FDamageSignature& Other) const
        {
            return Packed==Other.Packed && SideFolds==Other.SideFolds;
        }

        friend uint32 GetTypeHash(const FDamageSignature& Value)
        {
            return HashCombine(::GetTypeHash(Value.Packed),::GetTypeHash(Value.SideFolds));
        }

        bool HasSideFolds(uint32 Side) const
        {
            return ((SideFolds>>(Side*PanelsPerSide*8))&0xffffffull)!=0;
        }
    };

    double DentAmount(uint64 Packed,uint32 Zone)
    {
        const double Damage=FMath::Min(uint8(100),uint8(Packed>>(Zone*8)))*.01;
        if (Damage==0.) return 0.;
        // The first bend should read at chase-camera distance. The linear term
        // keeps the following hits visible even on an already crushed panel.
        return .08+.92*(.66*Damage+.34*Damage/(.16+.84*Damage));
    }

    struct FDeformation
    {
        FVector Centre;
        FVector Extent;
        double Front,Rear,LeftSide,RightSide;
        double SidePanels[2][PanelsPerSide];
        bool HasPanels[2];

        FDeformation(FVector InCentre,FVector InExtent,const FDamageSignature& Damage)
            : Centre(InCentre),Extent(InExtent),Front(DentAmount(Damage.Packed,0)),Rear(DentAmount(Damage.Packed,1)),
              LeftSide(Damage.HasSideFolds(0) ? 0. : DentAmount(Damage.Packed,2)),
              RightSide(Damage.HasSideFolds(1) ? 0. : DentAmount(Damage.Packed,3)),
              HasPanels{Damage.HasSideFolds(0),Damage.HasSideFolds(1)}
        {
            for (uint32 Side=0;Side<2;++Side)
                for (uint32 Panel=0;Panel<PanelsPerSide;++Panel)
                    SidePanels[Side][Panel]=DentAmount(Damage.SideFolds,Side*PanelsPerSide+Panel);
        }

        // Conservative bounds for the same creases as Evaluate. The oblique
        // folds can reach farther inwards than the longitudinal compression.
        bool Affects(const FBox& Box) const
        {
            if (!Box.IsValid) return true;
            const FVector Lo=(Box.Min-Centre)/Extent,Hi=(Box.Max-Centre)/Extent;
            return (Front && (Hi.X>=.47 || Hi.X+.045*Hi.Y>=.36)) ||
                   (Rear && (Lo.X<=-.5 || Lo.X-.11*Hi.Y<=-.586)) ||
                   (LeftSide && Lo.Y<=-.63) || (RightSide && Hi.Y>=.63) ||
                   (Lo.Z<=.59 && ((HasPanels[0] && Lo.Y<=-.26) || (HasPanels[1] && Hi.Y>=.26)));
        }

        FVector Evaluate(FVector P) const
        {
            const FVector Local=(P-Centre)/Extent;
            const auto Fold=[](double V,double Begin,double End)
            {
                const double T=FMath::Clamp((V-Begin)/(End-Begin),0.,1.);
                return T*T*(3.-2.*T);
            };
            // Reject untouched vertices before evaluating the creases.
            if (!(Front && (Local.X>.47 || FMath::Abs(Local.X-.66+.045*Local.Y)<.30)) &&
                !(Rear && (Local.X<-.5 || FMath::Abs(Local.X+.756-.11*Local.Y)<.17)) &&
                !(LeftSide && Local.Y<-.63) && !(RightSide && Local.Y>.63) &&
                !(HasPanels[Local.Y<0. ? 0 : 1] && FMath::Abs(Local.Y)>.26 && Local.Z<.59)) return P;
            const double Height=1.-.88*Fold(Local.Z,.33,.79);
            const double Nose=Fold(Local.X,.47,1.)*Front*Height;
            const double Tail=Fold(-Local.X,.5,1.)*Rear*Height;
            const double Door=(1.-Fold(FMath::Abs(Local.X),.29,.85))*Height;
            const double Left=Fold(-Local.Y,.63,1.)*LeftSide*Door;
            const double Right=Fold(Local.Y,.63,1.)*RightSide*Door;
            // A crease in the bonnet, bumper or door breaks the smooth shape.
            const double CentreCrease=1.-.23*Fold(FMath::Abs(Local.Y-.13),0.,.78);
            const double DoorCrease=1.-.24*Fold(FMath::Abs(Local.Z+.1),0.,.46);
            // The leading edge rolls under while the upper bonnet buckles
            // along an oblique ridge. Keep the sill and glass line intact.
            const double Upper=Fold(Local.Z,-.52,-.03);
            const double BonnetFold=Front==0. ? 0. : 1.-Fold(FMath::Abs(Local.X-.66+.045*Local.Y),.015,.30);
            const double BootFold=Rear==0. ? 0. : 1.-Fold(FMath::Abs(Local.X+.756-.11*Local.Y),.029,.17);
            const double Buckle=(.18*BonnetFold*Front+.24*BootFold*Rear)*Upper*Height*CentreCrease;
            const double Kink=(Left==0. && Right==0.) ? 0. : 1.-Fold(FMath::Abs(Local.X+.1+.23*Local.Z),.025,.18);
            P.X+=Extent.X*(.19*Tail-.195*Nose)*CentreCrease;
            P.Y+=Extent.Y*(.23+.14*Kink)*(Left-Right)*DoorCrease;
            P.Z+=Extent.Z*(Buckle-(.12*Nose+.24*Tail)*CentreCrease*Upper
                -.17*(Left+Right)*Kink);

            const uint32 Side=Local.Y<0. ? 0 : 1;
            if (HasPanels[Side] && FMath::Abs(Local.Y)>.26 && Local.Z<.59)
            {
                const double OuterPanel=Fold(FMath::Abs(Local.X),.15,.55);
                // The outer panels retain most of their depth past the wheel arch.
                const double Fender=OuterPanel*(1.-.22*Fold(FMath::Abs(Local.X),.78,1.));
                const double Weights[]={Local.X<0. ? Fender : 0.,1.-OuterPanel,Local.X>0. ? Fender : 0.};
                const double SideHeight=(1.-Fold(Local.Z,.22,.59))*(1.-.55*Fold(-Local.Z,.52,1.));
                const double Skin=Fold(FMath::Abs(Local.Y),.26,.82)*SideHeight;
                double Dent=0.,Crease=0.,Flank=0.;
                for (uint32 Panel=0;Panel<PanelsPerSide;++Panel)
                {
                    const double Amount=SidePanels[Side][Panel];
                    if (Amount==0. || Weights[Panel]==0.) continue;
                    const double Depth=Weights[Panel]*(.71*Amount+.29*FMath::Sqrt(Amount));
                    const double DX=Local.X-PanelCentres[Panel];
                    const double Diagonal=DX+.22*(Local.Z+.08)-.055*FMath::Abs(Local.Z+.11);
                    const double Shoulder=DX-.15*(Local.Z+.18)+.115;
                    Dent+=Depth;
                    Crease+=Depth*(1.-Fold(FMath::Abs(Diagonal),.012,.205));
                    Flank+=Depth*(1.-Fold(FMath::Abs(Shoulder),.01,.094));
                }
                // A diagonal trough and a shorter counter-fold catch different light.
                // Keep the sill, glass and far side out of the crease.
                const double Inward=Side==0 ? 1. : -1.;
                P.Y+=Inward*Extent.Y*Skin*DoorCrease*(.15*Dent+.245*Crease-.085*Flank);
                P.Z+=Extent.Z*Skin*(.20*Flank-.26*Crease-.035*Dent);
            }
            return P;
        }

        FVector Direction(FVector At,FVector Along) const
        {
            return (Evaluate(At+Along)-Evaluate(At-Along)).GetSafeNormal();
        }
    };

    bool CopyRenderMesh(const UStaticMesh& Source,FMeshDescription& Description)
    {
        const auto* Render=Source.GetRenderData();
        if (!Render || Render->LODResources.IsEmpty()) return false;
        const auto& Lod=Render->LODResources[0];
        const auto& Vertices=Lod.VertexBuffers;
        const auto& Position=Vertices.PositionVertexBuffer;
        const auto& Tangents=Vertices.StaticMeshVertexBuffer;
        const auto& Colour=Vertices.ColorVertexBuffer;
        if (!Position.GetAllowCPUAccess() || !Tangents.GetAllowCPUAccess() || !Lod.IndexBuffer.GetAllowCPUAccess())
            return false;
        const uint32 Count=Position.GetNumVertices();
        if (Count==0 || Count>50000 || Tangents.GetNumVertices()!=Count) return false;
        const FIndexArrayView Indices=Lod.IndexBuffer.GetArrayView();
        const auto& Slots=Source.GetStaticMaterials();
        for (const FStaticMeshSection& Section:Lod.Sections)
        {
            if (!Slots.IsValidIndex(Section.MaterialIndex) ||
                Section.FirstIndex+3*uint64(Section.NumTriangles)>uint64(Indices.Num()))
                return false;
        }

        FStaticMeshAttributes Attributes(Description);
        Attributes.Register();
        auto UV=Attributes.GetVertexInstanceUVs();
        UV.SetNumChannels(FMath::Max(1,int32(Tangents.GetNumTexCoords())));
        TArray<FVertexInstanceID> Instances;
        Instances.Reserve(Count);
        const bool HasColour=Colour.GetNumVertices()==Count && Colour.GetAllowCPUAccess();
        for (uint32 I=0;I<Count;++I)
        {
            const auto Vertex=Description.CreateVertex();
            const auto Instance=Description.CreateVertexInstance(Vertex);
            Instances.Add(Instance);
            Attributes.GetVertexPositions()[Vertex]=Position.VertexPosition(I);
            const FVector4f N=Tangents.VertexTangentZ(I);
            const FVector4f T=Tangents.VertexTangentX(I);
            Attributes.GetVertexInstanceNormals()[Instance]=FVector3f(N.X,N.Y,N.Z);
            Attributes.GetVertexInstanceTangents()[Instance]=FVector3f(T.X,T.Y,T.Z);
            Attributes.GetVertexInstanceBinormalSigns()[Instance]=N.W;
            const FLinearColor C=HasColour ? FLinearColor(Colour.VertexColor(I)) : FLinearColor::White;
            Attributes.GetVertexInstanceColors()[Instance]=FVector4f(C.R,C.G,C.B,C.A);
            for (uint32 Channel=0;Channel<Tangents.GetNumTexCoords();++Channel)
                UV.Set(Instance,Channel,Tangents.GetVertexUV(I,Channel));
        }

        // Long, flat door triangles otherwise span the entire crease. Split
        // their longest edges once at preparation, sharing the interpolated
        // vertices across neighbouring faces, including all source UV channels.
        const auto Positions=Attributes.GetVertexPositions();
        const auto Normals=Attributes.GetVertexInstanceNormals();
        const auto Axes=Attributes.GetVertexInstanceTangents();
        const auto Signs=Attributes.GetVertexInstanceBinormalSigns();
        const auto Colours=Attributes.GetVertexInstanceColors();
        TMap<uint64,FVertexInstanceID> Splits;
        const auto PositionOf=[&](FVertexInstanceID Id) { return FVector3f(Positions[Description.GetVertexInstanceVertex(Id)]); };
        const auto Split=[&](FVertexInstanceID A,FVertexInstanceID B)
        {
            const uint64 Key=(uint64(FMath::Min(A.GetValue(),B.GetValue()))<<32)|uint32(FMath::Max(A.GetValue(),B.GetValue()));
            if (const auto* Ready=Splits.Find(Key)) return *Ready;
            const auto Vertex=Description.CreateVertex();
            const auto Mid=Description.CreateVertexInstance(Vertex);
            Attributes.GetVertexPositions()[Vertex]=(PositionOf(A)+PositionOf(B))*.5f;
            Attributes.GetVertexInstanceNormals()[Mid]=(Normals[A]+Normals[B]).GetSafeNormal();
            Attributes.GetVertexInstanceTangents()[Mid]=(Axes[A]+Axes[B]).GetSafeNormal();
            Attributes.GetVertexInstanceBinormalSigns()[Mid]=Signs[A];
            Attributes.GetVertexInstanceColors()[Mid]=(Colours[A]+Colours[B])*.5f;
            for (uint32 Channel=0;Channel<Tangents.GetNumTexCoords();++Channel)
                UV.Set(Mid,Channel,(UV.Get(A,Channel)+UV.Get(B,Channel))*.5f);
            Splits.Add(Key,Mid);
            return Mid;
        };
        const auto DrawFace=[&](auto&& Self,FPolygonGroupID Group,FVertexInstanceID A,FVertexInstanceID B,FVertexInstanceID C,int Depth)->void
        {
            const FVertexInstanceID Corners[]={A,B,C};
            const FVector3f Points[]={PositionOf(A),PositionOf(B),PositionOf(C)};
            int32 Longest=INDEX_NONE;
            float LongestSq=FMath::Square(14.f);
            if (Depth<12 && Splits.Num()<10000)
                for (int32 I=0;I<3;++I)
                {
                    const auto& Start=Points[I];
                    const auto& End=Points[(I+1)%3];
                    if (FMath::Abs(Start.Y+End.Y)<105.f) continue;
                    const float LengthSq=(Start-End).SizeSquared();
                    if (LengthSq>LongestSq) { LongestSq=LengthSq; Longest=I; }
                }
            if (Longest==INDEX_NONE)
            {
                Description.CreateTriangle(Group,Corners);
                return;
            }
            const auto U=Corners[Longest],V=Corners[(Longest+1)%3],W=Corners[(Longest+2)%3];
            const auto Mid=Split(U,V);
            Self(Self,Group,U,Mid,W,Depth+1);
            Self(Self,Group,Mid,V,W,Depth+1);
        };
        for (const FStaticMeshSection& Section:Lod.Sections)
        {
            const auto Group=Description.CreatePolygonGroup();
            Attributes.GetPolygonGroupMaterialSlotNames()[Group]=Slots[Section.MaterialIndex].MaterialSlotName;
            for (uint32 I=Section.FirstIndex,End=I+3*Section.NumTriangles;I<End;I+=3)
            {
                const uint32 A=Indices[I], B=Indices[I+1], C=Indices[I+2];
                if (A>=Count || B>=Count || C>=Count) return false;
                if (A!=B && B!=C && A!=C)
                    DrawFace(DrawFace,Group,Instances[A],Instances[B],Instances[C],0);
            }
        }
        return Description.Triangles().Num()>0;
    }

    void Deform(FMeshDescription& Description,const FBox& Bounds,const FDamageSignature& Damage)
    {
        const FDeformation Shape{Bounds.GetCenter(),Bounds.GetExtent().ComponentMax(FVector(1.)),Damage};
        FStaticMeshAttributes Attr(Description);
        auto Positions=Attr.GetVertexPositions();
        auto Normals=Attr.GetVertexInstanceNormals();
        auto Tangents=Attr.GetVertexInstanceTangents();
        for (const FVertexID Vertex:Description.Vertices().GetElementIDs())
        {
            const FVector P(Positions[Vertex]);
            const FVector Bent=Shape.Evaluate(P);
            if (P.Equals(Bent,.0001)) continue;
            // Reuse identical tangent frames at shared corners, preserving hard edges.
            FVector LastN,LastT;
            FVector3f BentN,BentT;
            bool HaveFrame=false;
            for (const FVertexInstanceID Corner:Description.GetVertexVertexInstanceIDs(Vertex))
            {
                const FVector N(Normals[Corner]);
                const FVector T(Tangents[Corner]);
                if (HaveFrame && N==LastN && T==LastT)
                {
                    Normals[Corner]=BentN;
                    Tangents[Corner]=BentT;
                    continue;
                }
                const FVector NewT=Shape.Direction(P,T);
                const FVector NewB=Shape.Direction(P,FVector::CrossProduct(N,T));
                const FVector NewN=FVector::CrossProduct(NewT,NewB).GetSafeNormal();
                if (NewN.IsNearlyZero()) continue;
                LastN=N;
                LastT=T;
                HaveFrame=true;
                BentN=FVector3f(NewN);
                BentT=FVector3f(NewT);
                Normals[Corner]=BentN;
                Tangents[Corner]=BentT;
            }
            Positions[Vertex]=FVector3f(Bent);
        }

    }

    // Only the intact template and in-flight work need strong references.
    struct FVariants
    {
        TSharedPtr<const FMeshDescription> Base;
        TStrongObjectPtr<UStaticMesh> Intact;
        TMap<FDamageSignature,TFuture<bool>> Jobs;
        TMap<FDamageSignature,TStrongObjectPtr<UStaticMesh>> Pending;
        TWeakObjectPtr<UStaticMesh> Source;
        TWeakObjectPtr<UStaticMesh> Body;
        TMap<FDamageSignature,TWeakObjectPtr<UStaticMesh>> Built;
    };

    UStaticMesh* BuildDentedMesh(UStaticMesh& Source,UStaticMesh& Body,const FDamageSignature& Damage,bool* Waiting=nullptr)
    {
        check(IsInGameThread());
        static FVariants Panels,Lenses;
        auto& Cache=(&Source==&Body) ? Panels : Lenses;
        if (Cache.Source.Get()!=&Source || Cache.Body.Get()!=&Body)
        {
            Cache.Base.Reset();
            Cache.Intact.Reset();
            Cache.Jobs.Reset();
            Cache.Pending.Reset();
            Cache.Source=&Source;
            Cache.Body=&Body;
            Cache.Built.Reset();
        }
        // Publish only completed meshes on the game thread. A repair or a later
        // hit can supersede a job, so never install a result from a callback.
        for (auto It=Cache.Jobs.CreateIterator();It;++It)
        {
            if (!It.Value().IsReady()) continue;
            const auto Key=It.Key();
            if (Cache.Built.Num()>=48) Cache.Built.Reset();
            Cache.Built.Add(Key,It.Value().Get() ? Cache.Pending[Key].Get() : nullptr);
            Cache.Pending.Remove(Key);
            It.RemoveCurrent();
        }
        if (auto* Ready=Cache.Built.FindRef(Damage).Get()) return Ready;
        if (Cache.Intact.IsValid() && Damage==FDamageSignature{}) return Cache.Intact.Get();
        if (Waiting && Cache.Base && Cache.Intact.IsValid())
        {
            if (const auto* Failed=Cache.Built.Find(Damage); Failed && Failed->IsExplicitlyNull()) return nullptr;
            *Waiting=true;
            if (Cache.Jobs.Contains(Damage) || Cache.Jobs.Num()>=4) return nullptr;
            auto* Result=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
            Result->GetStaticMaterials()=Cache.Intact->GetStaticMaterials();
            Result->CreateBodySetup();
            Cache.Pending.Add(Damage,TStrongObjectPtr<UStaticMesh>(Result));
            const FBox Bounds=FShadyportDents::RaisedBounds(Body);
            Cache.Jobs.Add(Damage,Async(EAsyncExecution::ThreadPool,
                [Base=Cache.Base,Keep=TStrongObjectPtr<UStaticMesh>(Result),Bounds,Damage]()
                {
                    FMeshDescription Copy(*Base);
                    Deform(Copy,Bounds,Damage);
                    UStaticMesh::FBuildMeshDescriptionsParams Params;
                    Params.bMarkPackageDirty=false;
                    Params.bCommitMeshDescription=false;
                    Params.bFastBuild=true;
                    return Keep->BuildFromMeshDescriptions({&Copy},Params);
                }));
            return nullptr;
        }
        const auto* Rest=FShadyportDents::RestMesh(Source);
        if (!Rest) return nullptr;
        FMeshDescription Description(*Rest);
        const FBox Bounds=FShadyportDents::RaisedBounds(Body);
        FStaticMeshAttributes Attr(Description);
        auto* Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
        Mesh->GetStaticMaterials()=Source.GetStaticMaterials();
        if (&Source==&Body)
        {
            TMap<uint8,FPolygonGroupID> Groups;
            const auto UV=Attr.GetVertexInstanceUVs();
            const auto RestPositions=Rest->GetVertexPositions();
            for (const auto T:Description.Triangles().GetElementIDs())
            {
                const auto V=Description.GetTriangleVertices(T);
                const auto C=Description.GetTriangleVertexInstances(T);
                const uint8 Pane=FShadyportDents::GTPane(
                    RestoreGT((RestPositions[V[0]]+RestPositions[V[1]]+RestPositions[V[2]])/3.f),
                    (UV.Get(C[0],0)+UV.Get(C[1],0)+UV.Get(C[2],0))/3.f);
                if (!Pane) continue;
                auto& Windows=Groups.FindOrAdd(Pane,FPolygonGroupID(INDEX_NONE));
                if (Windows==FPolygonGroupID(INDEX_NONE))
                {
                    Windows=Description.CreatePolygonGroup();
                    Attr.GetPolygonGroupMaterialSlotNames()[Windows]=ShadyportFleetMeshes::PaneSlot(Pane);
                }
                Description.SetPolygonPolygonGroup(Description.GetTrianglePolygon(T),Windows);
            }
        }
        auto GroupNames=Attr.GetPolygonGroupMaterialSlotNames();
        for (const FPolygonGroupID Group:Description.PolygonGroups().GetElementIDs())
        {
            FName& Name=GroupNames[Group];
            if (Mesh->GetMaterialIndex(Name)!=INDEX_NONE) continue;
            // Fast-built sections use polygon group order. Install the glass
            // after all cabin materials, matching its final group index.
            if (Name.GetPlainNameString()==TEXT("CabinGlass"))
            {
                auto* Surface=ShadyportFleetMeshes::WindowMaterial();
                if (!Surface) return nullptr;
                Mesh->GetStaticMaterials().Emplace_GetRef(Surface,Name).UVChannelData=FMeshUVChannelInfo(100.f);
                continue;
            }
            FString Finish=Name.ToString();
            if (Finish.RemoveFromStart(TEXT("GT_")))
            {
                const FString Path=FString::Printf(TEXT("/Game/Shadyport/Art/Palette/M_%s.M_%s"),*Finish,*Finish);
                auto* Surface=LoadObject<UMaterialInterface>(nullptr,*Path);
                if (!Surface) return nullptr;
                Mesh->GetStaticMaterials().Emplace_GetRef(Surface,Name).UVChannelData=FMeshUVChannelInfo(100.f);
                continue;
            }
#if WITH_EDITORONLY_DATA
            const auto* Slot=Mesh->GetStaticMaterials().FindByPredicate(
                [Name](const FStaticMaterial& Entry){return Entry.ImportedMaterialSlotName==Name;});
            if (!Slot) return nullptr;
            Name=Slot->MaterialSlotName;
#else
            return nullptr;
#endif
        }

        // Keep the GT bonnet in the same deformation cache as the surrounding panels.
        if (&Source==&Body)
        {
            const auto Positions=Attr.GetVertexPositions();
            FPolygonGroupID Hood(INDEX_NONE);
            for (const auto T:Description.Triangles().GetElementIDs())
            {
                const auto V=Description.GetTriangleVertices(T);
                const FVector3f P=(Positions[V[0]]+Positions[V[1]]+Positions[V[2]])/3.f;
                if (P.X<92 || P.X>207 || FMath::Abs(P.Y)>56 || P.Z<45) continue;
                const auto Polygon=Description.GetTrianglePolygon(T);
                const int32 Slot=Mesh->GetMaterialIndex(GroupNames[Description.GetPolygonPolygonGroup(Polygon)]);
                const auto* Material=Slot==INDEX_NONE ? nullptr : Mesh->GetMaterial(Slot);
                if (!Material || !Material->GetName().Contains(TEXT("Body"))) continue;
                if (Hood==FPolygonGroupID(INDEX_NONE))
                {
                    Hood=Description.CreatePolygonGroup();
                    GroupNames[Hood]=TEXT("GTBonnet");
                    FStaticMaterial Panel=Mesh->GetStaticMaterials()[Slot];
                    Panel.MaterialSlotName=TEXT("GTBonnet");
                    Mesh->GetStaticMaterials().Add(Panel);
                }
                Description.SetPolygonPolygonGroup(Polygon,Hood);
            }
        }
        if (!(Damage==FDamageSignature{})) Deform(Description,Bounds,Damage);
        UStaticMesh::FBuildMeshDescriptionsParams Params;
        Params.bMarkPackageDirty=false;
        Params.bCommitMeshDescription=false;
        Params.bFastBuild=true;
        if (!Mesh->BuildFromMeshDescriptions({&Description},Params)) return nullptr;
        if (Damage==FDamageSignature{})
        {
            Cache.Base=MakeShared<FMeshDescription>(MoveTemp(Description));
            Cache.Intact.Reset(Mesh);
        }
        if (Cache.Built.Num()>=48) Cache.Built.Reset();
        Cache.Built.Add(Damage,Mesh);
        return Mesh;
    }
}

uint8 FShadyportDents::GTPane(const FVector3f& Centre,const FVector2f& Mid)
{
    // Four islands on the GT paint atlas. Keep seals and pillars opaque.
    if (Centre.Z<76.f) return 0;
    if (Mid.X>.008f && Mid.X<.089f && Mid.Y>.005f && Mid.Y<.155f) return Centre.Y<0 ? 4 : 8;
    if (Mid.X>.091f && Mid.X<.22f && Mid.Y>.005f && Mid.Y<.094f) return 1;
    if (Mid.X>.23f && Mid.X<.315f && Mid.Y>.021f && Mid.Y<.086f) return 2;
    return 0;
}

const FMeshDescription* FShadyportDents::RestMesh(UStaticMesh& Source)
{
    check(IsInGameThread());
    // Share the exact tessellation between panel queries, visual folds and the
    // observer. A mark on a long subdivided door face must follow its crease.
    static TMap<TWeakObjectPtr<UStaticMesh>,TUniquePtr<FMeshDescription>> Bases;
    if (const auto* Ready=Bases.Find(&Source)) return Ready->Get();
    for (auto It=Bases.CreateIterator();It;++It)
        if (!It.Key().IsValid()) It.RemoveCurrent();
    auto Base=MakeUnique<FMeshDescription>();
    if (!CopyRenderMesh(Source,*Base))
    {
#if WITH_EDITOR
        const auto* EditorMesh=Source.GetMeshDescription(0);
        if (!EditorMesh || EditorMesh->Triangles().Num()==0 || EditorMesh->Triangles().Num()>60000)
            return nullptr;
        *Base=*EditorMesh;
#else
        return nullptr;
#endif
    }
    const bool Shell=Source.GetFName()==TEXT("SM_SportsCar");
    if (Shell) MareCabin::Install(*Base);
    if (Shell || Source.GetFName()==TEXT("SM_SportsCar_Glass")) RaiseGT(*Base);
    return Bases.Add(&Source,MoveTemp(Base)).Get();
}

FBox FShadyportDents::RaisedBounds(const UStaticMesh& Body)
{
    FBox Box=Body.GetBoundingBox();
    Box.Min.Z=RaiseGT(FVector3f(Box.Min)).Z;
    Box.Max.Z=RaiseGT(FVector3f(Box.Max)).Z;
    return Box;
}

void FShadyportDents::Bend(TArray<FVector3f>& Points,const UStaticMesh& Body,uint32 Packed,uint64 SideFolds)
{
    Bend(Points,RaisedBounds(Body),Packed,SideFolds);
}

void FShadyportDents::Bend(TArray<FVector3f>& Points,const FBox& Bounds,uint32 Packed,uint64 SideFolds,
    TConstArrayView<FBox> Batches,int32 BatchVertices)
{
    const FDeformation Shape{Bounds.GetCenter(),Bounds.GetExtent().ComponentMax(FVector(1.)),{Packed,SideFolds}};
    // Client work is already parallel across parts. Keep each part on one
    // worker instead of dispatching another set of jobs for the same buffer.
    if (!IsInGameThread())
    {
        int32 Start=0;
        if (BatchVertices>0)
        {
            for (const FBox& Box:Batches)
            {
                if (Start>=Points.Num()) break;
                const int32 End=FMath::Min(Start+BatchVertices,Points.Num());
                if (Shape.Affects(Box))
                    for (int32 I=Start;I<End;++I) Points[I]=FVector3f(Shape.Evaluate(FVector(Points[I])));
                Start=End;
            }
        }
        // Unindexed parts and the cabin liner must still be folded.
        for (int32 I=Start;I<Points.Num();++I) Points[I]=FVector3f(Shape.Evaluate(FVector(Points[I])));
        return;
    }
    // The Regent's body and trim hold over half a million vertices. Fold them
    // across the worker threads so a crash does not stall the frame.
    constexpr int32 Batch=8192;
    ParallelFor((Points.Num()+Batch-1)/Batch,[&](int32 Chunk)
    {
        for (int32 I=Chunk*Batch,End=FMath::Min(I+Batch,Points.Num());I<End;++I)
            Points[I]=FVector3f(Shape.Evaluate(FVector(Points[I])));
    });
}

void FShadyportDents::Prepare(UStaticMeshComponent* Body,UStaticMeshComponent* Lenses)
{
    if (!FApp::CanEverRender() || !Body || !Body->GetStaticMesh()) return;
    Original=Body->GetStaticMesh();
    // Read the shared vertex buffers at map load, outside the collision frame.
    if (auto* Ready=BuildDentedMesh(*Original.Get(),*Original.Get(),{})) Body->SetStaticMesh(Ready);
    if (Lenses && Lenses->GetStaticMesh())
    {
        Glass=Lenses;
        OriginalGlass.Reset(Lenses->GetStaticMesh());
        if (auto* Ready=BuildDentedMesh(*OriginalGlass.Get(),*Original.Get(),{})) Lenses->SetStaticMesh(Ready);
    }
}

bool FShadyportDents::Apply(UStaticMeshComponent* Body,uint32 Packed,uint8 /*Integrity*/,uint64 SideFolds,uint8 Broken)
{
    if (!IsValid(Body) || !FApp::CanEverRender() || !Body->GetStaticMesh()) return true;
    if (!Original.IsValid()) Original=Body->GetStaticMesh();
    const FDamageSignature Next{Packed,SideFolds&0xffffffffffffull};
    if (VisibleBroken!=Broken)
    {
        ShadyportFleetMeshes::ShowPanes(*Body,Broken);
        VisibleBroken=Broken;
    }
    if (Next==FDamageSignature{VisibleDamage,VisibleSideFolds}) return true;
    bool Waiting=false;

#if !UE_BUILD_SHIPPING
    const double Start=FPlatformTime::Seconds();
#endif
    UStaticMesh* Mesh=BuildDentedMesh(*Original.Get(),*Original.Get(),Next,&Waiting);
    if ((Mesh || Waiting) && Glass.IsValid() && OriginalGlass.IsValid())
    {
        auto* Lenses=BuildDentedMesh(*OriginalGlass.Get(),*Original.Get(),Next,&Waiting);
        if (!Waiting && Lenses) Glass->SetStaticMesh(Lenses);
    }
#if !UE_BUILD_SHIPPING
    if (!Waiting) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_DENTS zones=%08x mesh=%d ms=%.2f side=%012llx"),
        Next.Packed,int(Mesh!=nullptr),1000.*(FPlatformTime::Seconds()-Start),static_cast<unsigned long long>(Next.SideFolds));
#endif
    if (Waiting) return false;
    VisibleDamage=Next.Packed;
    VisibleSideFolds=Next.SideFolds;
    if (Mesh)
    {
        Body->SetStaticMesh(Mesh);
        ShadyportFleetMeshes::ShowPanes(*Body,Broken);
        for (auto& Part:Fallback)
            if (Part.IsValid()) Part->SetVisibility(false);
        return true;
    }

    // Some cooked meshes release their CPU buffers. Use a short crease on each
    // damaged panel so the state still reads at driving distance.
    const FBoxSphereBounds Bounds=Original->GetBounds();
    for (uint32 Zone=0;Zone<FallbackZoneCount;++Zone)
    {
        const bool LocalPanel=Zone>=Zones;
        double Scale=0.;
        if (LocalPanel)
            Scale=DentAmount(Next.SideFolds,Zone-Zones);
        else if (Zone<2 || !Next.HasSideFolds(Zone-2))
            Scale=DentAmount(Next.Packed,Zone);
        if (Scale==0)
        {
            if (Fallback[Zone].IsValid()) Fallback[Zone]->SetVisibility(false);
            continue;
        }
        auto* Part=Fallback[Zone].Get();
        if (!Part)
        {
            Part=NewObject<UStaticMeshComponent>(Body->GetOwner(),NAME_None,RF_Transient);
            if (!Part) continue;
            Part->SetupAttachment(Body);
            Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Part->SetCanEverAffectNavigation(false);
            Part->SetCastShadow(false);
            Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Art/Barro/SM_Soap")));
            Part->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Barro/M_shale")));
            Part->RegisterComponent();
            Fallback[Zone]=Part;
        }
        const FVector3d Directions[]={FVector::ForwardVector,-FVector::ForwardVector,-FVector::RightVector,FVector::RightVector};
        const uint32 Direction=LocalPanel ? 2+(Zone-Zones)/PanelsPerSide : Zone;
        const FVector Axis=Directions[Direction];
        const double Height=Zone<2 ? .54 : .4;
        FVector Location=Bounds.Origin+Axis*(Bounds.BoxExtent-FVector(3.))-FVector(0,0,Bounds.BoxExtent.Z*Height);
        if (LocalPanel) Location.X+=Bounds.BoxExtent.X*PanelCentres[(Zone-Zones)%PanelsPerSide];
        Part->SetRelativeLocationAndRotation(Location,Axis.Rotation()+FRotator(0,0,Zone%2 ? -13 : 13));
        Part->SetRelativeScale3D(FVector(.045,.15+.48*Scale,.035+.09*Scale));
        Part->SetVisibility(true);
    }
    return true;
}
