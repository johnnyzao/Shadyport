#include "ShadyportCar.h"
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
    int32 PitPart(uint64 Anchor) { return (Anchor>>45)&7; }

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
    TSharedPtr<FShadyportPanelSource> Shapes[8];
    uint8 Broken=0;
    bool Fleet=false;
    const FShadyportPanelSource& Source(int32 Part) const
    {
        return *Shapes[Fleet ? Part : FMath::Min(WheelPart,Part)];
    }
    bool Glass(int32 Part,int32 Face) const
    {
        return (!Fleet && Part==WindowPart) || Source(Part).Glazing[Face];
    }
    TArray<FVector3f> Bent[2];
    uint32 Damage=0;
    uint64 Folds=0;

    const TArray<FVector3f>& Vertices(int32 Part) const
    {
        if (Part<2 && !Bent[Part].IsEmpty()) return Bent[Part];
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
    const int32 Part=PitPart(Anchor);
    if (!Panels->Fleet) return Part==WindowPart;
    if (!Panels->Shapes[Part]) return false;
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
    if (Sources.IsEmpty()) return;
    Panels=MakeShared<FShadyportPanelGeometry>();
    Panels->Fleet=true;
    for (int32 I=0;I<Sources.Num();++I) Panels->Shapes[I]=Sources[I];
}

void AShadyportCar::UpdateFleetDamage()
{
    if (!Panels || !Panels->Fleet || FleetParts.IsEmpty() ||
        (Panels->Damage==Crumple && Panels->Folds==SideFolds && Panels->Broken==BrokenPanes)) return;
    const uint8 Changed=Panels->Broken^BrokenPanes;
    Panels->Broken=BrokenPanes;
    if (Changed && FleetOriginal)
        for (auto& Part:FleetParts) ShadyportFleetMeshes::ShowPanes(*Part,BrokenPanes);
    if (Panels->Damage==Crumple && Panels->Folds==SideFolds) return;
    Panels->Damage=Crumple;
    Panels->Folds=SideFolds;
    auto& Points=Panels->Bent[0];
    Points.Reset();
    UStaticMesh* Mesh=FleetOriginal;
    if (Crumple || SideFolds)
    {
        const auto& Source=static_cast<const ShadyportFleetMeshes::FGeometry&>(Panels->Source(0));
        Points=Source.Points;
        FShadyportDents::Bend(Points,Source.Bounds,Crumple,SideFolds);
        if (FleetOriginal)
            Mesh=ShadyportFleetMeshes::Build(Source,Points);
    }
    if (Mesh)
    {
        FleetParts[0]->SetStaticMesh(Mesh);
        ShadyportFleetMeshes::ShowPanes(*FleetParts[0],BrokenPanes);
    }
}

void AShadyportCar::PreparePanels()
{
    if (FleetVariant) { UpdateFleetDamage(); return; }
    if (!Panels)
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
            PitPart(Anchor)==Part && Source.Pane(PitFace(Anchor))==Bit;
    }
    return false;
}
#endif

ShadyportTyres::State AShadyportCar::PanelTyre(int32 Part) const
{
    if (!TyreHits || !Panels || !Panels->Source(Part).Tyre) return ShadyportTyres::State::Sound;
    return TyreState(TyreIndex(ContactPart(Part)));
}

UStaticMesh* AShadyportCar::WornWheel(int32 Wheel) const
{
    if (TyreState(Wheel)==ShadyportTyres::State::Sound) return nullptr;
    if (!FleetVariant) return OriginalWheel ? ShadyportTyreMeshes::GT(*OriginalWheel,*GTSource(WheelPart,OriginalWheel)) : nullptr;
    const int32 Part=FleetParts.IndexOfByKey(FleetWheels[Wheel]);
    return Panels && Part!=INDEX_NONE
        ? ShadyportTyreMeshes::Fleet(static_cast<const ShadyportFleetMeshes::FGeometry&>(Panels->Source(Part))) : nullptr;
}

float AShadyportCar::WheelRim(int32 Wheel)
{
    if (!FleetVariant && OriginalWheel)
        if (const auto& Tyre=GTSource(WheelPart,OriginalWheel)->Tyre) return Tyre->Rim;
    const int32 Part=FleetVariant ? FleetParts.IndexOfByKey(FleetWheels[Wheel]) : INDEX_NONE;
    if (Panels && Part!=INDEX_NONE && Panels->Source(Part).Tyre) return Panels->Source(Part).Tyre->Rim;
    return float(WheelHub(Wheel).Z+14.)*.75f;
}

bool AShadyportCar::PanelContact(const FVector& Start,const FVector& End,FHitResult& Hit,uint64& Anchor,uint8& Kind)
{
    const FVector Ray=End-Start;
    if (Ray.IsNearlyZero()) return false;
    double Best=Hit.bBlockingHit ? Ray.Dot(Hit.ImpactPoint-Start)/Ray.SizeSquared() : 1.;
    if (!FleetVariant && (!OriginalBody || !Lid || Wheels.IsEmpty() ||
        !FMath::LineBoxIntersection(Body->Bounds.GetBox().ExpandBy(130.),Start,Start+Ray*Best,Ray*Best))) return false;
    PreparePanels();
    int32 Closest=INDEX_NONE;
    // Seats and trim do not stop a shot that came in through an open window.
    // They are kept apart until the nearest open pane on the ray is known.
    double Opening=2.,Soft=2.;
    int32 SoftPart=INDEX_NONE;
    uint64 SoftAnchor=0;
    const int32 Count=FleetVariant ? FleetParts.Num() : WheelPart+Wheels.Num();
    for (int32 Part=0;Part<Count;++Part)
    {
        const FTransform& Pose=ContactPart(Part)->GetComponentTransform();
        const auto& Shape=Panels->Source(Part);
        if (Shape.Faces.IsEmpty()) continue;
        const FVector Local=Pose.InverseTransformPosition(Start),Delta=Pose.InverseTransformVector(Ray);
        const auto Tyre=PanelTyre(Part);
        const auto Bounds=Shape.Bounds.ExpandBy(Part<2 && (Crumple || SideFolds) ? 120. : .05);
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
    const int32 Part=PitPart(Anchor);
    const auto* Piece=ContactPart(Part);
    if (!Piece || !Panels) return false;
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
    if (!HasAuthority() || bBurnt || !Panels || !ContactPart(PitPart(Anchor))) return false;
    const uint8 Bit=Panels->Source(PitPart(Anchor)).Pane(PitFace(Anchor));
    if (!Bit || (BrokenPanes&Bit)) return false;
    BrokenPanes|=Bit;
    GlassBurst(Anchor);
    ForceNetUpdate();
    return true;
}

void AShadyportCar::GlassBurst_Implementation(uint64 Anchor)
{
    if (GetNetMode()==NM_DedicatedServer || !FApp::CanEverRender() || IsHidden()) return;
    const int32 Part=PitPart(Anchor), Face=PitFace(Anchor);
    if (FleetVariant && !FleetParts.IsValidIndex(Part)) return;
    PreparePanels();
    auto* Piece=ContactPart(Part);
    if (!Piece || !Panels || !Panels->Shapes[Part]) return;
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
    const int32 Part=PitPart(Anchor);
    if (!Panels || !ContactPart(Part)) return;
    const auto& Shape=Panels->Source(Part);
    if (!Shape.Faces.IsValidIndex(PitFace(Anchor))) return;
    BreakPane(Anchor);
    if (Pits.Num()==PitLimit)
    {
        Pits.RemoveAt(0,1,EAllowShrinking::No);
        PitsDirty=true;
    }
    Pits.Add(Anchor|(uint64(++Stamp)<<48));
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
        const int32 Part=PitPart(Address);
        auto* Piece=ContactPart(Part);
        if (!Piece) continue;
        const auto& Faces=Panels->Source(Part).Faces;
        if (!Faces.IsValidIndex(PitFace(Address))) continue;
        FVector N;
        if (PanelTyre(Part)==ShadyportTyres::State::Rim && Panels->Source(Part).Tyre->Gone[PitFace(Address)]) continue;
        const FVector P=Barycentre(Panels->Vertices(Part),Faces[PitFace(Address)],Address,N);
        const bool Glass=Panels->Glass(Part,PitFace(Address));
        if (BrokenPanes & Panels->Source(Part).Pane(PitFace(Address))) continue;
        Pitting->Add(*Piece,P,N,Glass,int32(Address>>48));
    }
}

void ShadyportContact::Resolve(UWorld* World,const FVector& Start,const FVector& End,
                          FCollisionQueryParams Params,FHitResult& Hit,uint8& Kind,uint64& Address,bool AudioDetail)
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
    for (auto* Vehicle:Vehicles) Vehicle->PanelContact(Start,End,Hit,Address,Kind);
}
