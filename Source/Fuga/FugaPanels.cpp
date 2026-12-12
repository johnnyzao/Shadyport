#include "FugaCar.h"
#include "FugaContact.h"
#include "FugaDents.h"
#include "FugaPitting.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace
{
    // One stable triangle address on the original GT, even after rebuilding a
    // fold. 16 bits for the triangle, 2 x 14 barycentric, face sign, 3 part,
    // 16 sequence. Only the server selects the contact.
    constexpr int32 PitLimit=64;
    constexpr uint64 WeightMask=16383;
    constexpr uint64 FlipBit=1ull<<44;
    constexpr int32 ShellPart=0,WindowPart=1,LidPart=2,WheelPart=3;
    int32 PitPart(uint64 Anchor) { return (Anchor>>45)&7; }

    struct FGTGeometry
    {
        TWeakObjectPtr<UStaticMesh> Source;
        TArray<FVector3f> Points;
        TArray<FIntVector> Faces;
        TBitArray<> Glazing;
        FBox Bounds{ForceInit};

        void Load(UStaticMesh* Mesh)
        {
            if (!Mesh) return;
            Source=Mesh;
            Bounds=Mesh->GetBoundingBox();
            const auto* Rest=FFugaDents::RestMesh(*Mesh);
            if (!Rest || Rest->Triangles().Num()>65535)
            {
                UE_LOG(LogTemp,Warning,TEXT("FUGA_GT no usable panel geometry %s"),*Mesh->GetName());
                return;
            }
            const auto P=Rest->GetVertexPositions();
            Points.SetNum(Rest->Vertices().GetArraySize());
            for (auto V:Rest->Vertices().GetElementIDs()) Points[V.GetValue()]=P[V];
            Faces.Reserve(Rest->Triangles().Num());
            Glazing.Init(false,Rest->Triangles().Num());
            const bool Shell=Mesh->GetFName()==TEXT("SM_SportsCar");
            FStaticMeshConstAttributes Attributes(*Rest);
            const auto UV=Attributes.GetVertexInstanceUVs();
            for (auto T:Rest->Triangles().GetElementIDs())
            {
                const auto V=Rest->GetTriangleVertices(T);
                const int32 Index=Faces.Emplace(V[0].GetValue(),V[1].GetValue(),V[2].GetValue());
                if (!Shell) continue;
                // The four tinted panes occupy separate UV islands in the GT
                // paint atlas. The surrounding seals, roof and pillars belong
                // to different islands. The small lenses are a separate part.
                const auto F=Faces[Index];
                if (Points[F.X].Z+Points[F.Y].Z+Points[F.Z].Z<3.f*76.f) continue;
                const auto Corners=Rest->GetTriangleVertexInstances(T);
                const auto Mid=(UV.Get(Corners[0],0)+UV.Get(Corners[1],0)+UV.Get(Corners[2],0))/3.f;
                const bool Windows=Mid.X>.008f && Mid.X<.089f && Mid.Y>.005f && Mid.Y<.155f;
                const bool Front=Mid.X>.091f && Mid.X<.22f && Mid.Y>.005f && Mid.Y<.094f;
                const bool Rear=Mid.X>.23f && Mid.X<.315f && Mid.Y>.021f && Mid.Y<.086f;
                Glazing[Index]=Windows || Front || Rear;
            }
            UE_LOG(LogTemp,Verbose,TEXT("FUGA_GT mesh=%s triangles=%d"),*Mesh->GetName(),Faces.Num());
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
        return A+(AB*double((Anchor>>16)&WeightMask)+AC*double((Anchor>>30)&WeightMask))/double(WeightMask);
    }
}

struct FFugaPanelGeometry
{
    TSharedPtr<FGTGeometry> Shapes[4];
    TArray<FVector3f> Bent[2];
    uint32 Damage=0;
    uint64 Folds=0;

    const TArray<FVector3f>& Vertices(int32 Part) const
    {
        if (Part<2 && !Bent[Part].IsEmpty()) return Bent[Part];
        return Shapes[FMath::Min(WheelPart,Part)]->Points;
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
            FFugaDents::Bend(Bent[I],Body,Packed,Side);
        }
    }
};

UStaticMeshComponent* AFugaCar::ContactPart(int32 Part) const
{
    if (Part==ShellPart) return Body;
    if (Part==WindowPart) return Lenses;
    if (Part==LidPart) return Lid;
    return Wheels.IsValidIndex(Part-WheelPart) ? Wheels[Part-WheelPart].Get() : nullptr;
}

void AFugaCar::PreparePanels()
{
    if (!Panels)
    {
        Panels=MakeShared<FFugaPanelGeometry>();
        Panels->Shapes[0]=GTSource(0,OriginalBody);
        Panels->Shapes[1]=GTSource(1,OriginalGlass);
        Panels->Shapes[2]=GTSource(2,Lid->GetStaticMesh());
        Panels->Shapes[3]=GTSource(3,Wheels[0]->GetStaticMesh());
    }
    if (OriginalBody) Panels->Update(*OriginalBody,Crumple,SideFolds);
}

bool AFugaCar::PanelContact(const FVector& Start,const FVector& End,FHitResult& Hit,uint64& Anchor,uint8& Kind)
{
    if (!OriginalBody || !Lid || Wheels.IsEmpty()) return false;
    const FVector Ray=End-Start;
    if (Ray.IsNearlyZero()) return false;
    double Best=Hit.bBlockingHit ? Ray.Dot(Hit.ImpactPoint-Start)/Ray.SizeSquared() : 1.;
    if (!FMath::LineBoxIntersection(Body->Bounds.GetBox().ExpandBy(130.),Start,Start+Ray*Best,Ray*Best)) return false;
    PreparePanels();
    int32 Closest=INDEX_NONE;
    for (int32 Part=0;Part<WheelPart+Wheels.Num();++Part)
    {
        const FTransform& Pose=ContactPart(Part)->GetComponentTransform();
        const auto& Shape=*Panels->Shapes[FMath::Min(WheelPart,Part)];
        if (Shape.Faces.IsEmpty()) continue;
        const FVector Local=Pose.InverseTransformPosition(Start),Delta=Pose.InverseTransformVector(Ray);
        const auto Bounds=Shape.Bounds.ExpandBy(Part<2 && Crumple ? 45. : .05);
        if (!FMath::LineBoxIntersection(Bounds,Local,Local+Delta*Best,Delta*Best)) continue;
        const auto& Points=Panels->Vertices(Part);
        const FVector3f D(Delta),O(Local);
        for (int32 I=0;I<Shape.Faces.Num();++I)
        {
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
            Best=T;
            Closest=Part;
            Anchor=uint64(I)|(uint64(FMath::RoundToInt(U*float(WeightMask)))<<16)
                 |(uint64(FMath::RoundToInt(V*float(WeightMask)))<<30)|(Det<0 ? FlipBit : 0)|(uint64(Part)<<45);
        }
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
    Kind=Glass ? FugaContact::Glass : FugaContact::Metal;
    return true;
}

bool AFugaCar::ReadPit(uint64 Anchor,FVector& Point,FVector& Normal,bool& Glass) const
{
    const int32 Part=PitPart(Anchor);
    const auto* Piece=ContactPart(Part);
    if (!Piece || !Panels) return false;
    const auto& Faces=Panels->Shapes[FMath::Min(WheelPart,Part)]->Faces;
    if (!Faces.IsValidIndex(uint16(Anchor))) return false;
    const auto& Pose=Piece->GetComponentTransform();
    Point=Pose.TransformPosition(Barycentre(Panels->Vertices(Part),Faces[uint16(Anchor)],Anchor,Normal));
    Normal=Pose.TransformVectorNoScale(Normal);
    Glass=Part==WindowPart || (Part==ShellPart && Panels->Shapes[0]->Glazing[uint16(Anchor)]);
    return !Normal.IsNearlyZero();
}

void AFugaCar::RegisterPulse(uint64 Anchor,bool CountDamage)
{
    if (!HasAuthority() || bBurnt || !Panels) return;
    const int32 Part=PitPart(Anchor);
    const auto& Shape=*Panels->Shapes[FMath::Min(WheelPart,Part)];
    if (!Shape.Faces.IsValidIndex(uint16(Anchor))) return;
    if (Pits.Num()==PitLimit)
    {
        Pits.RemoveAt(0,1,EAllowShrinking::No);
        PitsDirty=true;
    }
    Pits.Add(Anchor|(uint64(++Stamp)<<48));
    if (Part==ShellPart && !Shape.Glazing[uint16(Anchor)] && CountDamage)
    {
        FVector N;
        const FVector P=Barycentre(Shape.Points,Shape.Faces[uint16(Anchor)],Anchor,N);
        const auto Zone=FugaDriving::ModuleAt(P.X,P.Y,P.Z);
        if (Zone!=FugaDriving::Module::None)
        {
            if (Zone==FugaDriving::Module::Motor) ++MotorHits;
            else ++ReserveHits;
            ApplyIntegrity(FugaDriving::Remaining(Integrity,CriticalCount()),CriticalCount()>=FugaDriving::CriticalLimit);
            return;
        }
    }
    ForceNetUpdate();
}

void AFugaCar::OnRep_Pits() { PitsDirty=true; }

void AFugaCar::RefreshPits(bool Rebuild)
{
    PitsDirty=false;
    if (Rebuild)
    {
        if (Pitting) Pitting->Clear();
        DisplayedPits=0;
    }
    if (Pits.IsEmpty()) return;
    PreparePanels();
    if (!Pitting) Pitting=MakeShared<FFugaPitting>();
    for (;DisplayedPits<Pits.Num();++DisplayedPits)
    {
        const uint64 Address=Pits[DisplayedPits];
        const int32 Part=PitPart(Address);
        auto* Piece=ContactPart(Part);
        if (!Piece) continue;
        const auto& Faces=Panels->Shapes[FMath::Min(WheelPart,Part)]->Faces;
        if (!Faces.IsValidIndex(uint16(Address))) continue;
        FVector N;
        const FVector P=Barycentre(Panels->Vertices(Part),Faces[uint16(Address)],Address,N);
        const bool Glass=Part==WindowPart || (Part==ShellPart && Panels->Shapes[0]->Glazing[uint16(Address)]);
        Pitting->Add(*Piece,P,N,Glass,int32(Address>>48));
    }
}

void FugaContact::Resolve(UWorld* World,const FVector& Start,const FVector& End,
                          FCollisionQueryParams Params,FHitResult& Hit,uint8& Kind,uint64& Address)
{
    // The chassis belongs to vehicle/vehicle and vehicle/world sweeps only.
    // The first real face wins, including scenery that occludes a parked GT.
    TArray<AFugaCar*,TInlineAllocator<8>> Vehicles;
    for (TActorIterator<AFugaCar> It(World);It;++It)
    {
        if (!It->GetActorEnableCollision() || It->IsHidden()) continue;
        Vehicles.Add(*It);
        Params.AddIgnoredActor(*It);
    }
    World->LineTraceSingleByChannel(Hit,Start,End,ECC_Visibility,Params);
    Kind=Surface(Hit);
    if (Hit.bBlockingHit) Dress(World,Hit,Kind);
    for (auto* Vehicle:Vehicles) Vehicle->PanelContact(Start,End,Hit,Address,Kind);
}
