#include "ShadyportCar.h"
#include "ShadyportRewind.h"
#include "Async/Async.h"
#include "ShadyportGlassBurst.h"
#include "ShadyportContact.h"
#include "ShadyportDents.h"
#include "ShadyportPitting.h"
#include "ShadyportFleetMeshes.h"
#include "ShadyportFleetHeight.h"
#include "ShadyportTyreMeshes.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "StaticMeshResources.h"
#include "RenderingThread.h"
#include "RHICommandList.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace
{
    // The largest body has more than 65535 faces. Reserve 17 bits for the triangle,
    // 13 and 14 for barycentric coordinates, sign, 3 for part and 16 for sequence.
    constexpr int32 PitLimit=64;
    constexpr uint64 WeightMask=16383, UMask=8191;
    int32 PitFace(uint64 Anchor) { return int32(Anchor&0x1ffff); }
    constexpr uint64 FlipBit=1ull<<44;
    constexpr int32 ShellPart=0,WindowPart=1,LidPart=2,WheelPart=3;
    // Urus has 11 interactive parts. Take one bit from its sequence only.
    int32 PitPart(uint64 Anchor,int32 Variant) { return (Anchor>>45)&(Variant==AShadyportCar::UrusVariant ? 15 : 7); }

    struct FGTGeometry : FShadyportPanelSource
    {
        TWeakObjectPtr<UStaticMesh> Source;

        void Load(UStaticMesh* Mesh)
        {
            if (!Mesh) return;
            Source=Mesh;
            Bounds=Mesh->GetBoundingBox();
            const auto* Rest=FShadyportDents::RestMesh(*Mesh);
            if (!Rest || Rest->Triangles().Num()>65535)
            {
                UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_GT no usable panel geometry %s"),*Mesh->GetName());
                return;
            }
            const auto P=Rest->GetVertexPositions();
            Points.SetNum(Rest->Vertices().GetArraySize());
            Bounds=FBox(ForceInit);
            for (auto V:Rest->Vertices().GetElementIDs())
            {
                Points[V.GetValue()]=P[V];
                Bounds+=FVector(P[V]);
            }
            Faces.Reserve(Rest->Triangles().Num());
            Glazing.Init(false,Rest->Triangles().Num());
            Upholstery.Init(false,Rest->Triangles().Num());
            const bool Shell=Mesh->GetFName()==TEXT("SM_SportsCar");
            FStaticMeshConstAttributes Attributes(*Rest);
            const auto UV=Attributes.GetVertexInstanceUVs();
            const auto Slots=Attributes.GetPolygonGroupMaterialSlotNames();
            TBitArray<> Rubber(false,Rest->Triangles().Num());
            for (auto T:Rest->Triangles().GetElementIDs())
            {
                const auto V=Rest->GetTriangleVertices(T);
                const int32 Index=Faces.Emplace(V[0].GetValue(),V[1].GetValue(),V[2].GetValue());
                Rubber[Index]=Slots[Rest->GetTrianglePolygonGroup(T)].ToString().Contains(TEXT("Tire"));
                if (!Shell) continue;
                // The four tinted panes occupy separate UV islands in the GT
                // paint atlas. The surrounding seals, roof and pillars belong
                // to different islands. The small lenses are a separate part.
                const auto F=Faces[Index];

                const auto Corners=Rest->GetTriangleVertexInstances(T);
                const auto Mid=(UV.Get(Corners[0],0)+UV.Get(Corners[1],0)+UV.Get(Corners[2],0))/3.f;
                using namespace ShadyportFleetHeight;
                FVector3f Centre=(Points[F.X]+Points[F.Y]+Points[F.Z])/3.f;
                Centre.Z=float(Restore(0,Centre.Z+GTBase)-GTBase);
                PaneBits.Add(FShadyportDents::GTPane(Centre,Mid));
                Glazing[Index]=PaneBits.Last()!=0;
                const FName Slot=Slots[Rest->GetTrianglePolygonGroup(T)];
                Upholstery[Index]=Slot==TEXT("GT_rubber") || Slot==TEXT("GT_slate");
            }
            if (Rubber.Contains(true)) Tyre=ShadyportTyreMeshes::Shape(*this,Rubber,TBitArray<>(false,Faces.Num()));
            UE_LOG(LogTemp,Verbose,TEXT("SHADYPORT_GT mesh=%s triangles=%d"),*Mesh->GetName(),Faces.Num());
        }
    };

    // The four source buffers are shared by all vehicles. Folded positions are
    // computed only for the GT that was struck, once per new damage signature.
    TSharedPtr<FGTGeometry> GTSource(int32 Part,UStaticMesh* Mesh)
    {
        static TSharedPtr<FGTGeometry> Cache[4];
        auto& Data=Cache[FMath::Min(Part,WheelPart)];
        if (!Data || Data->Source.Get()!=Mesh)
        {
            Data=MakeShared<FGTGeometry>();
            Data->Load(Mesh);
        }
        return Data;
    }

    FVector Barycentre(const TArray<FVector3f>& Points,FIntVector Face,uint64 Anchor,FVector& N)
    {
        const FVector A(Points[Face.X]),AB=FVector(Points[Face.Y])-A,AC=FVector(Points[Face.Z])-A;
        N=FVector::CrossProduct(AB,AC).GetSafeNormal();
        if (Anchor&FlipBit) N=-N;
        return A+AB*(double((Anchor>>17)&UMask)/UMask)+AC*(double((Anchor>>30)&WeightMask)/WeightMask);
    }
}

struct FShadyportPanelGeometry
{
    TSharedPtr<FShadyportPanelSource> Shapes[11];
    uint8 Broken=0;
    bool Fleet=false;
    bool HasSource(int32 Part) const
    {
        // GT wheels share one mesh, but each still has its own deformation slot.
        return Part>=0 && Part<int32(UE_ARRAY_COUNT(Shapes)) &&
            Shapes[Fleet ? Part : FMath::Min(WheelPart,Part)].IsValid();
    }
    const FShadyportPanelSource& Source(int32 Part) const
    {
        return *Shapes[Fleet ? Part : FMath::Min(WheelPart,Part)];
    }
    bool Glass(int32 Part,int32 Face) const
    {
        return (!Fleet && Part==WindowPart) || Source(Part).Glazing[Face];
    }
    TArray<FVector3f> Bent[UE_ARRAY_COUNT(Shapes)];
    // Intact render positions of this car's fleet meshes, in buffer order.
    // Visual-only bay parts follow the shell without consuming network panel IDs.
    static constexpr int32 BayStart=UE_ARRAY_COUNT(Shapes);
    static constexpr int32 RenderCount=BayStart+9;
    TArray<FVector3f> Rest[RenderCount];
    // Contact faces index the prefix of the render mesh, before any cabin lining.
    // The positions are immutable after publication and owned per car.
    bool ContactPrefix[BayStart]={};
    TSharedPtr<const TArray<FVector3f>,ESPMode::ThreadSafe> Published[BayStart];

    void InitRest(int32 Part,const FPositionVertexBuffer& Buffer)
    {
        auto& Positions=Rest[Part];
        Positions.Append(&Buffer.VertexPosition(0),Buffer.GetNumVertices());
        if (Part<BayStart && HasSource(Part))
        {
            const auto& Original=Source(Part).Points;
            ContactPrefix[Part]=Positions.Num()>=Original.Num() &&
                !FMemory::Memcmp(Positions.GetData(),Original.GetData(),Original.NumBytes());
        }
    }
    bool Dented[RenderCount]={};
    uint64 Revision=0;
    int32 Pending=0;
    uint32 Damage=0;
    uint64 Folds=0;

    const TArray<FVector3f>& Vertices(int32 Part) const
    {
        if (Published[Part]) return *Published[Part];
        if (!Bent[Part].IsEmpty()) return Bent[Part];
        return Source(Part).Points;
    }

    void Update(UStaticMesh& Body,uint32 Packed,uint64 Side)
    {
        if (Damage==Packed && Folds==Side) return;
        Damage=Packed;
        Folds=Side;
        for (int32 I=0;I<2;++I)
        {
            if (!Packed && !Side) { Bent[I].Reset(); continue; }
            Bent[I]=Shapes[I]->Points;
            FShadyportDents::Bend(Bent[I],Body,Packed,Side);
        }
    }
};

UStaticMeshComponent* AShadyportCar::ContactPart(int32 Part) const
{
    if (FleetVariant) return FleetParts.IsValidIndex(Part) ? FleetParts[Part].Get() : nullptr;
    if (Part==ShellPart) return Body;
    if (Part==WindowPart) return Lenses;
    if (Part==LidPart) return Lid;
    return Wheels.IsValidIndex(Part-WheelPart) ? Wheels[Part-WheelPart].Get() : nullptr;
}

bool AShadyportCar::IsAudioLamp(uint64 Anchor) const
{
    if (!Panels) return false;
    const int32 Part=PitPart(Anchor,FleetVariant);
    if (!Panels->Fleet) return Part==WindowPart;
    if (Part>=int32(UE_ARRAY_COUNT(Panels->Shapes)) || !Panels->Shapes[Part]) return false;
    const auto& Shape=Panels->Source(Part);
    const int32 Face=PitFace(Anchor);
    if (!Shape.Faces.IsValidIndex(Face)) return false;
    const auto Triangle=Shape.Faces[Face];
    for (const auto& Section:Shape.Sections)
    {
        if (Triangle.X>=Section.End) continue;
        if (Section.Slot==TEXT("lamp") || Section.Slot==TEXT("worklight")) return true;
        // Front lenses sometimes cover the lamp with a separate glass section.
        // Use rest coordinates so that dents cannot change the audio material.
        if (Part!=ShellPart || Section.Slot!=TEXT("glass")) return false;
        const auto Centre=(Shape.Points[Triangle.X]+Shape.Points[Triangle.Y]+Shape.Points[Triangle.Z])/3.f;
        return Centre.X>Shape.Bounds.Max.X-30.f && FMath::Abs(Centre.Y)>20.f;
    }
    return false;
}

void AShadyportCar::PrepareFleetPanels(const TArray<TSharedPtr<FShadyportPanelSource>>& Sources)
{
    Panels.Reset();
    PitsDirty=true;
    if (Sources.IsEmpty() || Sources.Num()>FShadyportPanelGeometry::BayStart) return;
    Panels=MakeShared<FShadyportPanelGeometry>();
    Panels->Fleet=true;
    for (int32 I=0;I<Sources.Num();++I) Panels->Shapes[I]=Sources[I];
    // Warm large immutable inputs while assembling the car. A first hit should
    // only schedule the fold, even when both cars have a high vertex count.
    if (GetNetMode()!=NM_Client) return;
    auto Warm=[&](int32 Index,UStaticMeshComponent* Piece)
    {
        auto* Mesh=Piece ? Piece->GetStaticMesh().Get() : nullptr;
        auto* Data=Mesh ? Mesh->GetRenderData() : nullptr;
        if (!Data || Data->LODResources.IsEmpty()) return;
        const auto& Buffer=Data->LODResources[0].VertexBuffers.PositionVertexBuffer;
        if (Buffer.GetNumVertices()>=8192 && Buffer.GetAllowCPUAccess() && Buffer.GetStride()==sizeof(FVector3f))
            Panels->InitRest(Index,Buffer);
    };
    for (int32 I=0;I<FleetParts.Num();++I)
        if (!FleetWheels.Contains(FleetParts[I])) Warm(I,FleetParts[I].Get());
    for (int32 I=0;I<MotorParts.Num();++I)
        Warm(FShadyportPanelGeometry::BayStart+I,MotorParts[I].Get());
}

bool AShadyportCar::FleetFoldsReady() const
{
    return !Panels || !Panels->Pending;
}

void AShadyportCar::UpdateFleetDamage()
{
    if (!Panels || !Panels->Fleet || FleetParts.IsEmpty() || !Panels->HasSource(0) ||
        (Panels->Damage==Crumple && Panels->Folds==SideFolds && Panels->Broken==BrokenPanes)) return;
    const uint8 Changed=Panels->Broken^BrokenPanes;
    Panels->Broken=BrokenPanes;
    if (Changed && FleetOriginal)
        for (auto& Part:FleetParts) ShadyportFleetMeshes::ShowPanes(*Part,BrokenPanes);
    if (Panels->Damage==Crumple && Panels->Folds==SideFolds) return;
    ++Panels->Revision;
    Panels->Pending=0;
    Panels->Damage=Crumple;
    Panels->Folds=SideFolds;
    // Trim, lamps and doors are separate parts on some models. They share the
    // body's fold, measured in the body's frame, so nothing is left behind.
    const auto& Shell=Panels->Source(0);
    const FVector Origin=FleetParts[0]->GetRelativeLocation();
#if !UE_BUILD_SHIPPING
    const double Started=FPlatformTime::Seconds();
#endif
    const int32 Count=FMath::Min(FleetParts.Num(),int32(UE_ARRAY_COUNT(Panels->Shapes)));
    const int32 BayStart=FShadyportPanelGeometry::BayStart;
    for (int32 Part=0;Part<BayStart+MotorParts.Num();++Part)
    {
        const int32 Bay=Part-BayStart;
        if (Bay<0 && (Part>=Count || !Panels->Shapes[Part] || FleetWheels.Contains(FleetParts[Part]))) continue;
        auto* Piece=Bay<0 ? FleetParts[Part].Get() : MotorParts[Bay].Get();
        // Use closed mounts even during a repair or while the hatch is raised.
        FVector Mount=Piece->GetRelativeLocation();
        if (Bay>=0 && Bay<5) Mount=HoodAnchors[Bay];
        else if (Bay>=5 && Piece->GetAttachParent()!=Body.Get()) Mount+=Piece->GetAttachParent()->GetRelativeLocation();
        const FVector3f Shift(Mount-Origin);
        // The worker retains Panels, including the immutable source batches.
        TConstArrayView<FBox> Batches;
        const int32 BatchVertices=3*FShadyportPanelSource::BatchSize;
        if (Bay<0 && Panels->ContactPrefix[Part] && Shift.IsZero())
        {
            const auto& Source=Panels->Source(Part);
            // A partial final batch may share its range with render-only vertices.
            Batches=MakeArrayView(Source.Batches).Left(FMath::Min(Source.Batches.Num(),Source.Points.Num()/BatchVertices));
        }
        const auto Fold=[Shift,Bay,Bounds=Shell.Bounds,Packed=Crumple,Sides=SideFolds,Batches,BatchVertices](TArray<FVector3f>& Points,const TArray<FVector3f>& Rest)
        {
            if (Shift.IsZero() && Bay!=0)
            {
                Points=Rest;
                FShadyportDents::Bend(Points,Bounds,Packed,Sides,Batches,BatchVertices);
                for (int32 I=0;I<Points.Num();++I)
                    if (!Points[I].Equals(Rest[I],.01f)) return true;
                return false;
            }
            Points.Reset(Rest.Num());
            for (const auto& P:Rest) Points.Add(P+Shift);
            FShadyportDents::Bend(Points,Bounds,Packed,Sides);
            bool Moved=false;
            for (int32 I=0;I<Points.Num();++I)
            {
                Points[I]-=Shift;
                // The engine compresses under the bonnet but cannot buckle upwards with the sheet metal.
                if (Bay==0 && (Packed&255u) && Rest[I].X+Shift.X>Bounds.GetCenter().X)
                    Points[I].Z=FMath::Min(Points[I].Z,Rest[I].Z);
                Moved|=!Points[I].Equals(Rest[I],.01f);
            }
            return Moved;
        };
        DentFleetPart(Part,Fold);
    }
#if !UE_BUILD_SHIPPING
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_FLEET_DENT %s dents=%08x folds=%012llx ms=%.2f"),FleetName(),Crumple,
        static_cast<unsigned long long>(SideFolds),1000.*(FPlatformTime::Seconds()-Started));
#endif
}

void AShadyportCar::DentFleetPart(int32 Part,TFunction<bool(TArray<FVector3f>&,const TArray<FVector3f>&)> Fold)
{
    // The part already has private buffers before registration.
    const int32 Bay=Part-FShadyportPanelGeometry::BayStart;
    // Headless peers still need contact geometry without render resources.
    auto UpdateContacts=[&]()
    {
        if (Bay>=0) return;
        Panels->Published[Part].Reset();
        auto& Bent=Panels->Bent[Part];
        if (!(Crumple || SideFolds) || !Fold(Bent,Panels->Source(Part).Points)) Bent.Reset();
    };
    auto* Piece=Bay<0 ? FleetParts[Part].Get() : MotorParts[Bay].Get();
    auto* Mesh=Piece->GetStaticMesh().Get();
    auto* Render=Mesh ? Mesh->GetRenderData() : nullptr;
    if (!Render || Render->LODResources.IsEmpty()) return UpdateContacts();
    auto& Buffer=Render->LODResources[0].VertexBuffers.PositionVertexBuffer;
    const uint32 Count=Buffer.GetNumVertices();
    if (!Count || !Buffer.GetAllowCPUAccess() || Buffer.GetStride()!=sizeof(FVector3f)) return UpdateContacts();
    auto& Rest=Panels->Rest[Part];
    if (Rest.Num()!=int32(Count))
    {
        // Smaller parts are copied lazily. Never resize input used by a worker.
        if (!ensure(Rest.IsEmpty())) return;
        Panels->InitRest(Part,Buffer);
    }
    // Keep authoritative contacts synchronous. Large client meshes use only
    // immutable rest positions on the worker. Superseded jobs never publish.
    if (GetNetMode()==NM_Client && (Crumple || SideFolds) && Count>=8192)
    {
        ++Panels->Pending;
        Async(EAsyncExecution::ThreadPool,[Weak=TWeakObjectPtr<AShadyportCar>(this),State=Panels,
            Revision=Panels->Revision,Part,Fold=MoveTemp(Fold)]()
        {
            TArray<FVector3f> Result;
            const bool Moved=Fold(Result,State->Rest[Part]);
            AsyncTask(ENamedThreads::GameThread,[Weak,State,Revision,Part,Moved,Result=MoveTemp(Result),Fold]() mutable
            {
                auto* Car=Weak.Get();
                if (!Car || Car->Panels!=State || State->Revision!=Revision) return;
                --State->Pending;
                Car->PublishFleetPart(Part,Moved,MoveTemp(Result),Fold);
            });
        });
        return;
    }
    TArray<FVector3f> Points;
    const bool Moved=(Crumple || SideFolds) && Fold(Points,Rest);
    PublishFleetPart(Part,Moved,MoveTemp(Points),Fold);
}

void AShadyportCar::PublishFleetPart(int32 Part,bool Moved,TArray<FVector3f>&& Points,
    TFunctionRef<bool(TArray<FVector3f>&,const TArray<FVector3f>&)> Fold)
{
    const int32 Bay=Part-FShadyportPanelGeometry::BayStart;
    const auto& Rest=Panels->Rest[Part];
    if (Bay<0)
    {
        Panels->Published[Part].Reset();
        auto& Bent=Panels->Bent[Part];
        Bent.Reset();
        if (!Panels->ContactPrefix[Part] && (Crumple || SideFolds) &&
            !Fold(Bent,Panels->Source(Part).Points)) Bent.Reset();
    }
    if (!Moved && !Panels->Dented[Part]) return;
    auto* Piece=Bay<0 ? FleetParts[Part].Get() : MotorParts[Bay].Get();
    auto* Mesh=Piece->GetStaticMesh().Get();
    auto* Render=Mesh ? Mesh->GetRenderData() : nullptr;
    if (!Render || Render->LODResources.IsEmpty()) return;
    auto& Buffer=Render->LODResources[0].VertexBuffers.PositionVertexBuffer;
    if (!Moved) Points=Rest;
    if (Buffer.GetNumVertices()!=uint32(Points.Num()) || !Buffer.GetAllowCPUAccess()) return;
    Panels->Dented[Part]=Moved;
    // Keep one snapshot alive for both the contact queries and the queued GPU
    // upload. A subsequent impact can replace it before the render thread runs.
    const auto Snapshot=MakeShared<TArray<FVector3f>,ESPMode::ThreadSafe>(MoveTemp(Points));
    if (Bay<0 && Moved && Panels->ContactPrefix[Part]) Panels->Published[Part]=Snapshot;
    FMemory::Memcpy(&Buffer.VertexPosition(0),Snapshot->GetData(),Snapshot->NumBytes());
    ENQUEUE_RENDER_COMMAND(ShadyportDentFleet)([Target=&Buffer,Snapshot](FRHICommandListImmediate& RHICmdList)
    {
        if (!Target->VertexBufferRHI || Target->GetNumVertices()!=uint32(Snapshot->Num())) return;
        void* Mapped=RHICmdList.LockBuffer(Target->VertexBufferRHI,0,Snapshot->NumBytes(),RLM_WriteOnly);
        FMemory::Memcpy(Mapped,Snapshot->GetData(),Snapshot->NumBytes());
        RHICmdList.UnlockBuffer(Target->VertexBufferRHI);
    });
}

void AShadyportCar::PreparePanels()
{
    if (FleetVariant) { UpdateFleetDamage(); return; }
    if (!Panels || Panels->Fleet)
    {
        Panels=MakeShared<FShadyportPanelGeometry>();
        Panels->Shapes[0]=GTSource(0,OriginalBody);
        Panels->Shapes[1]=GTSource(1,OriginalGlass);
        Panels->Shapes[2]=GTSource(2,Lid->GetStaticMesh());
        Panels->Shapes[3]=GTSource(3,OriginalWheel);
    }
    if (OriginalBody) Panels->Update(*OriginalBody,Crumple,SideFolds);
}

#if !UE_BUILD_SHIPPING
bool AShadyportCar::TestPaneAnchor(uint8 Bit,uint64& Anchor)
{
    PreparePanels();
    if (!Bit || !Panels) return false;
    for (int32 Part=0;Part<(FleetVariant ? FleetParts.Num() : 1);++Part)
    {
        if (!Panels->HasSource(Part)) continue;
        const auto& Source=Panels->Source(Part);
        int32 Face=INDEX_NONE;
        double Area=0;
        for (int32 I=0;I<Source.PaneBits.Num();++I)
        {
            if (Source.PaneBits[I]!=Bit) continue;
            const auto F=Source.Faces[I];
            const FVector3f A=Source.Points[F.X];
            const double Size=FVector3f::CrossProduct(Source.Points[F.Y]-A,Source.Points[F.Z]-A).SizeSquared();
            if (Size>Area) { Face=I; Area=Size; }
        }
        if (Face==INDEX_NONE) continue;
        const uint64 Centre=uint64(Face) | (uint64(UMask/3)<<17) | (uint64(WeightMask/3)<<30) | (uint64(Part)<<45);
        FVector P,N;
        bool Glass=false;
        if (!ReadPit(Centre,P,N,Glass) || !Glass) return false;
        FHitResult Hit;
        uint8 Kind=0;
        return PanelContact(P+N,P-N,Hit,Anchor,Kind) && Kind==ShadyportContact::Glass &&
            PitPart(Anchor,FleetVariant)==Part && Source.Pane(PitFace(Anchor))==Bit;
    }
    return false;
}

bool AShadyportCar::FleetBodyDented() const
{
    return Panels && Panels->Fleet && Panels->Dented[0];
}

float AShadyportCar::PartDrift(FString& Worst)
{
    // Every vertex a part draws must sit, in the frame of the body, within a
    // centimetre of a rest vertex carried by the body's fold, and the other way
    // round. Wheels turn and steer on their own and are left out.
    PreparePanels();
    Worst.Reset();
    UStaticMeshComponent* Root=FleetVariant ? (FleetParts.IsEmpty() ? nullptr : FleetParts[0].Get()) : Body.Get();
    if (!Panels || !Root) { Worst=TEXT("no panels"); return FLT_MAX; }
    const FTransform Frame=Root->GetComponentTransform();
    constexpr double Reach=1.;
    const auto Cell=[](const FVector& P){ return FIntVector(FMath::FloorToInt(P.X/Reach),FMath::FloorToInt(P.Y/Reach),FMath::FloorToInt(P.Z/Reach)); };
    const auto Near=[&](const TMap<FIntVector,TArray<FVector>>& Grid,const FVector& P)
    {
        const FIntVector C=Cell(P);
        for (int32 X=-1;X<=1;++X) for (int32 Y=-1;Y<=1;++Y) for (int32 Z=-1;Z<=1;++Z)
            if (const auto* Bucket=Grid.Find(C+FIntVector(X,Y,Z)))
                for (const FVector& Q:*Bucket) if (FVector::DistSquared(P,Q)<=Reach*Reach) return true;
        return false;
    };
    float Stray=0.f;
    int32 WorstCount=0;
    const int32 Count=FleetVariant ? FleetParts.Num() : WindowPart+1;
    for (int32 Part=0;Part<Count;++Part)
    {
        auto* Piece=ContactPart(Part);
        if (!Piece || (FleetVariant && FleetWheels.Contains(Piece))) continue;
        const UStaticMesh* Mesh=Piece->GetStaticMesh();
        const auto* Render=Mesh ? Mesh->GetRenderData() : nullptr;
        if (!Render || Render->LODResources.IsEmpty()) { Worst=TEXT("no render data"); return FLT_MAX; }
        const auto& Buffer=Render->LODResources[0].VertexBuffers.PositionVertexBuffer;
        if (!Buffer.GetAllowCPUAccess()) { Worst=TEXT("no vertex access"); return FLT_MAX; }
        const FTransform Pose=Piece->GetComponentTransform();
        TMap<FIntVector,TArray<FVector>> Drawn,Expected;
        for (uint32 V=0;V<Buffer.GetNumVertices();++V)
        {
            const FVector P=Frame.InverseTransformPosition(Pose.TransformPosition(FVector(Buffer.VertexPosition(V))));
            Drawn.FindOrAdd(Cell(P)).Add(P);
        }
        const auto& Shape=Panels->Source(Part);
        TArray<FVector3f> Points;
        if (FleetVariant)
        {
            // The fold is defined in the body's space, from its bounds.
            const FVector3f Shift(Piece->GetRelativeLocation()-Root->GetRelativeLocation());
            Points.Reserve(Shape.Points.Num());
            for (const auto& P:Shape.Points) Points.Add(P+Shift);
            if (Crumple || SideFolds) FShadyportDents::Bend(Points,Panels->Source(0).Bounds,Crumple,SideFolds);
        }
        else Points=Panels->Vertices(Part);
        for (const auto& P:Points) Expected.FindOrAdd(Cell(FVector(P))).Add(FVector(P));
        // Name the material of the first stray rest vertex, for the report.
        TMap<FName,int32> Missing;
        int32 Face=0;
        for (const auto& Section:Shape.Sections)
            for (;Face<Section.End/3 && Face<Shape.Faces.Num();++Face)
            {
                const auto F=Shape.Faces[Face];
                for (const int32 I:{F.X,F.Y,F.Z})
                    if (!Near(Drawn,FVector(Points[I]))) ++Missing.FindOrAdd(Section.Slot);
            }
        if (Shape.Sections.IsEmpty())
            for (const auto& P:Points) if (!Near(Drawn,FVector(P))) ++Missing.FindOrAdd(NAME_None);
        for (const auto& Bucket:Drawn)
            for (const FVector& P:Bucket.Value) if (!Near(Expected,P)) ++Missing.FindOrAdd(TEXT("drawn"));
        for (const auto& [Slot,Lost]:Missing)
        {
            Stray+=Lost;
            if (Lost<=WorstCount) continue;
            WorstCount=Lost;
            Worst=FString::Printf(TEXT("part%d/%s:%d"),Part,*Slot.ToString(),Lost);
        }
    }
    return Stray;
}
#endif

ShadyportTyres::State AShadyportCar::PanelTyre(int32 Part) const
{
    if (!TyreHits || !Panels || !Panels->HasSource(Part) || !Panels->Source(Part).Tyre) return ShadyportTyres::State::Sound;
    return TyreState(TyreIndex(ContactPart(Part)));
}

UStaticMesh* AShadyportCar::WornWheel(int32 Wheel) const
{
    if (TyreState(Wheel)==ShadyportTyres::State::Sound) return nullptr;
    if (!FleetVariant) return OriginalWheel ? ShadyportTyreMeshes::GT(*OriginalWheel,*GTSource(WheelPart,OriginalWheel)) : nullptr;
    const int32 Part=FleetParts.IndexOfByKey(FleetWheels[Wheel]);
    return Panels && Panels->HasSource(Part)
        ? ShadyportTyreMeshes::Fleet(static_cast<const ShadyportFleetMeshes::FGeometry&>(Panels->Source(Part))) : nullptr;
}

float AShadyportCar::WheelRim(int32 Wheel)
{
    if (!FleetVariant && OriginalWheel)
        if (const auto& Tyre=GTSource(WheelPart,OriginalWheel)->Tyre) return Tyre->Rim;
    const int32 Part=FleetVariant ? FleetParts.IndexOfByKey(FleetWheels[Wheel]) : INDEX_NONE;
    if (Panels && Panels->HasSource(Part) && Panels->Source(Part).Tyre) return Panels->Source(Part).Tyre->Rim;
    return float(WheelHub(Wheel).Z+14.)*.75f;
}

bool AShadyportCar::PanelContact(const FVector& Start,const FVector& End,FHitResult& Hit,uint64& Anchor,uint8& Kind)
{
    const FVector Ray=End-Start;
    if (Ray.IsNearlyZero()) return false;
    double Best=Hit.bBlockingHit ? Ray.Dot(Hit.ImpactPoint-Start)/Ray.SizeSquared() : 1.;
    if (!FleetVariant && (!Body || !OriginalBody || !Lid || Wheels.IsEmpty() ||
        !FMath::LineBoxIntersection(Body->Bounds.GetBox().ExpandBy(130.),Start,Start+Ray*Best,Ray*Best))) return false;
    PreparePanels();
    if (!Panels || Panels->Fleet!=(FleetVariant!=0)) return false;
    int32 Closest=INDEX_NONE;
    // Seats and trim do not stop a shot that came in through an open window.
    // They are kept apart until the nearest open pane on the ray is known.
    double Opening=2.,Soft=2.;
    int32 SoftPart=INDEX_NONE;
    uint64 SoftAnchor=0;
    const int32 Count=FleetVariant ? FleetParts.Num() : WheelPart+Wheels.Num();
    for (int32 Part=0;Part<Count;++Part)
    {
        const auto* Piece=ContactPart(Part);
        if (!IsValid(Piece) || !Panels->HasSource(Part)) continue;
        const FTransform& Pose=Piece->GetComponentTransform();
        const auto& Shape=Panels->Source(Part);
        if (Shape.Faces.IsEmpty()) continue;
        const FVector Local=Pose.InverseTransformPosition(Start),Delta=Pose.InverseTransformVector(Ray);
        const auto Tyre=PanelTyre(Part);
        const auto Bounds=Shape.Bounds.ExpandBy(!Panels->Published[Part] && Panels->Bent[Part].IsEmpty() ? .05 : 120.);
        if (!FMath::LineBoxIntersection(Bounds,Local,Local+Delta*Best,Delta*Best)) continue;
        const auto& Points=Panels->Vertices(Part);
        const FVector3f D(Delta),O(Local);
        for (int32 I=0;I<Shape.Faces.Num();++I)
        {
            if (I%FShadyportPanelSource::BatchSize==0 && !Shape.Batches.IsEmpty() &&
                &Points==&Shape.Points && !FMath::LineBoxIntersection(
                    Shape.Batches[I/FShadyportPanelSource::BatchSize].ExpandBy(.05),Local,Local+Delta*Best,Delta*Best))
            {
                I+=FShadyportPanelSource::BatchSize-1;
                continue;
            }
            if (Tyre==ShadyportTyres::State::Rim && Shape.Tyre->Gone[I]) continue;
            const bool Open=(BrokenPanes & Shape.Pane(I))!=0;
            const auto Tri=Shape.Faces[I];
            const FVector3f A=Points[Tri.X],AB=Points[Tri.Y]-A,AC=Points[Tri.Z]-A;
            const FVector3f H=FVector3f::CrossProduct(D,AC);
            const float Det=AB.Dot(H);
            if (FMath::Abs(Det)<1.e-6f) continue;
            const FVector3f S=O-A;
            const float U=S.Dot(H)/Det;
            if (U<0 || U>1) continue;
            const FVector3f Q=FVector3f::CrossProduct(S,AB);
            const float V=D.Dot(Q)/Det;
            if (V<0 || V+U>1.f) continue;
            const double T=AC.Dot(Q)/Det;
            if (T<=0. || T>=Best) continue;
            if (Open) { Opening=FMath::Min(Opening,T); continue; }
            const bool Padding=BrokenPanes && Shape.Upholstery.IsValidIndex(I) && Shape.Upholstery[I];
            if (Padding && T>=Soft) continue;
            (Padding ? Soft : Best)=T;
            (Padding ? SoftPart : Closest)=Part;
            (Padding ? SoftAnchor : Anchor)=uint64(I)|(uint64(FMath::RoundToInt(U*float(UMask)))<<17)
                 |(uint64(FMath::RoundToInt(V*float(WeightMask)))<<30)|(Det<0 ? FlipBit : 0)|(uint64(Part)<<45);
        }
    }
    if (SoftPart!=INDEX_NONE && Soft<Best && Soft<=Opening)
    {
        Best=Soft;
        Closest=SoftPart;
        Anchor=SoftAnchor;
    }
    if (Closest==INDEX_NONE) return false;
    FVector Point,Normal;
    bool Glass=false;
    if (!ReadPit(Anchor,Point,Normal,Glass)) return false;
    Hit=FHitResult(this,ContactPart(Closest),Point,Normal);
    Hit.bBlockingHit=true;
    Hit.TraceStart=Start;
    Hit.TraceEnd=End;
    Hit.Time=float(Best);
    Hit.Distance=float(Best*Ray.Size());
    Kind=Glass ? ShadyportContact::Glass : ShadyportContact::Metal;
    return true;
}

bool AShadyportCar::ReadPit(uint64 Anchor,FVector& Point,FVector& Normal,bool& Glass) const
{
    const int32 Part=PitPart(Anchor,FleetVariant);
    const auto* Piece=ContactPart(Part);
    if (!IsValid(Piece) || !Panels || !Panels->HasSource(Part)) return false;
    const auto& Faces=Panels->Source(Part).Faces;
    if (!Faces.IsValidIndex(PitFace(Anchor))) return false;
    const auto& Pose=Piece->GetComponentTransform();
    Point=Pose.TransformPosition(Barycentre(Panels->Vertices(Part),Faces[PitFace(Anchor)],Anchor,Normal));
    Normal=Pose.TransformVectorNoScale(Normal);
    Glass=Panels->Glass(Part,PitFace(Anchor));
    return !Normal.IsNearlyZero();
}

bool AShadyportCar::RegisterModuleHit(ShadyportDriving::Module Zone)
{
    if (Zone==ShadyportDriving::Module::None) return false;
    if (Zone==ShadyportDriving::Module::Motor) ++MotorHits;
    else ++ReserveHits;
    ApplyIntegrity(ShadyportDriving::Remaining(Integrity,CriticalCount()),CriticalCount()>=ShadyportDriving::CriticalLimit);
    return true;
}

bool AShadyportCar::BreakPane(uint64 Anchor)
{
    if (!HasAuthority() || bBurnt || !Panels || !Panels->HasSource(PitPart(Anchor,FleetVariant)) || !ContactPart(PitPart(Anchor,FleetVariant))) return false;
    const uint8 Bit=Panels->Source(PitPart(Anchor,FleetVariant)).Pane(PitFace(Anchor));
    if (!Bit || (BrokenPanes&Bit)) return false;
    BrokenPanes|=Bit;
    GlassBurst(Anchor);
    ForceNetUpdate();
    return true;
}

void AShadyportCar::GlassBurst_Implementation(uint64 Anchor)
{
    if (GetNetMode()==NM_DedicatedServer || !FApp::CanEverRender() || IsHidden()) return;
    const int32 Part=PitPart(Anchor,FleetVariant), Face=PitFace(Anchor);
    if (FleetVariant && !FleetParts.IsValidIndex(Part)) return;
    PreparePanels();
    auto* Piece=ContactPart(Part);
    if (!Piece || !Panels || !Panels->HasSource(Part)) return;
    const auto& Source=Panels->Source(Part);
    if (!Source.Faces.IsValidIndex(Face)) return;
    const uint8 Bit=Source.Pane(Face);
    if (!Bit) return;
    const auto& Points=Panels->Vertices(Part);
    FVector N;
    const FVector Origin=Barycentre(Points,Source.Faces[Face],Anchor,N);
    auto* FX=NewObject<UShadyportGlassBurst>(this);
    FX->Start(*Piece,Source.PaneBits,Source.Faces,Points,Bit,Origin);
    // The pane rains down as loose splinters that outlive the breaking wave.
    const FTransform& Pose=Piece->GetComponentTransform();
    ShadyportContact::ShatterGlass(GetWorld(),Pose.TransformPosition(Origin),Pose.TransformVectorNoScale(N),1.f,GetVelocity());
}

void AShadyportCar::RegisterPulse(uint64 Anchor,bool CountDamage)
{
    if (!HasAuthority() || bBurnt) return;
    const int32 Part=PitPart(Anchor,FleetVariant);
    if (!Panels || !Panels->HasSource(Part) || !ContactPart(Part)) return;
    const auto& Shape=Panels->Source(Part);
    if (!Shape.Faces.IsValidIndex(PitFace(Anchor))) return;
    BreakPane(Anchor);
    if (Pits.Num()==PitLimit)
    {
        Pits.RemoveAt(0,1,EAllowShrinking::No);
        PitsDirty=true;
    }
    Pits.Add(Anchor|(uint64(++Stamp)<<(FleetVariant==UrusVariant ? 49 : 48)));
    if (Part==ShellPart && !Shape.Glazing[PitFace(Anchor)] && CountDamage)
    {
        FVector N;
        FVector P=Barycentre(Shape.Points,Shape.Faces[PitFace(Anchor)],Anchor,N);
        if (FleetVariant)
        {
            const FVector Local=(P-Shape.Bounds.GetCenter())/Shape.Bounds.GetExtent();
            P=FVector(Local.X*ShadyportDriving::HalfLength,Local.Y*ShadyportDriving::HalfWidth,59.+Local.Z*48.);
        }
        else P.Z=ShadyportFleetHeight::Restore(0,P.Z+ShadyportFleetHeight::GTBase)-ShadyportFleetHeight::GTBase;
        if (RegisterModuleHit(ShadyportDriving::ModuleAt(P.X,P.Y,P.Z))) return;
    }
    ForceNetUpdate();
}

void AShadyportCar::OnRep_Pits() { PitsDirty=true; }

void AShadyportCar::RefreshPits(bool Rebuild)
{
    PitsDirty=false;
    if (Rebuild)
    {
        if (Pitting) Pitting->Clear();
        DisplayedPits=0;
    }
    if (Pits.IsEmpty()) return;
    PreparePanels();
    if (!Pitting) Pitting=MakeShared<FShadyportPitting>();
    for (;DisplayedPits<Pits.Num();++DisplayedPits)
    {
        const uint64 Address=Pits[DisplayedPits];
        const int32 Part=PitPart(Address,FleetVariant);
        auto* Piece=ContactPart(Part);
        if (!Piece || !Panels || !Panels->HasSource(Part)) continue;
        const auto& Faces=Panels->Source(Part).Faces;
        if (!Faces.IsValidIndex(PitFace(Address))) continue;
        FVector N;
        if (PanelTyre(Part)==ShadyportTyres::State::Rim && Panels->Source(Part).Tyre->Gone[PitFace(Address)]) continue;
        const FVector P=Barycentre(Panels->Vertices(Part),Faces[PitFace(Address)],Address,N);
        const bool Glass=Panels->Glass(Part,PitFace(Address));
        if (BrokenPanes & Panels->Source(Part).Pane(PitFace(Address))) continue;
        Pitting->Add(*Piece,P,N,Glass,int32(Address>>(FleetVariant==UrusVariant ? 49 : 48)));
    }
}

void ShadyportContact::Resolve(UWorld* World,const FVector& Start,const FVector& End,
                          FCollisionQueryParams Params,FHitResult& Hit,uint8& Kind,uint64& Address,bool AudioDetail,double SecondsAgo)
{
    // Compare the vehicle-specific contact with scenery, using the nearest hit.
    TArray<AShadyportCar*,TInlineAllocator<8>> Vehicles;
    for (TActorIterator<AShadyportCar> It(World);It;++It)
    {
        if (!It->GetActorEnableCollision() || It->IsHidden()) continue;
        if (Params.GetIgnoredSourceObjects().Contains(It->GetUniqueID())) continue;
        Vehicles.Add(*It);
        Params.AddIgnoredActor(*It);
    }
    World->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Params);
    Kind=Surface(Hit,AudioDetail);
    if (Hit.bBlockingHit) Dress(World,Hit,Kind,AudioDetail);
    for (auto* Vehicle:Vehicles)
    {
        if (SecondsAgo<=0.)
        {
            Vehicle->PanelContact(Start,End,Hit,Address,Kind);
            continue;
        }
        // Move the ray into the current chassis frame, preserving the world occlusion limit.
        const auto Past=ShadyportRewind::Chassis(Vehicle,SecondsAgo);
        const auto Now=Vehicle->GetActorTransform();
        const FQuat Rotation=Now.GetRotation()*Past.GetRotation().Inverse();
        auto Map=[&](FVector Point) { return Now.GetLocation()+Rotation.RotateVector(Point-Past.GetLocation()); };
        FHitResult Candidate=Hit;
        if (Hit.bBlockingHit) Candidate.ImpactPoint=Map(Hit.ImpactPoint);
        if (!Vehicle->PanelContact(Map(Start),Map(End),Candidate,Address,Kind)) continue;
        Hit=Candidate;
        Hit.TraceStart=Start;
        Hit.TraceEnd=End;
        Hit.Location=Hit.ImpactPoint=Past.GetLocation()+Rotation.UnrotateVector(Candidate.ImpactPoint-Now.GetLocation());
        Hit.Normal=Hit.ImpactNormal=Rotation.UnrotateVector(Candidate.ImpactNormal);
        Hit.Distance=FVector::Distance(Start,Hit.ImpactPoint);
    }
}
