#include "ShadyportPitting.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "Math/RotationMatrix.h"
#include "MeshDescription.h"
#include "Misc/App.h"
#include "StaticMeshAttributes.h"

namespace
{
    constexpr int32 MaxPittingMarks = 64;

    // Both meshes are authored in centimetres, with their visible face along local +Z.
    class FPittingMesh
    {
    public:
        FPittingMesh() : Attributes(Description)
        {
            Attributes.Register();
            Attributes.GetVertexInstanceUVs().SetNumChannels(1);
        }

        FPolygonGroupID AddFinish(const TCHAR* Key)
        {
            const FName Slot(Key);
            const FString Path = FString::Printf(TEXT("/Game/Shadyport/Art/Barro/M_%s.M_%s"), Key, Key);
            auto& Material = Materials.Emplace_GetRef(LoadObject<UMaterialInterface>(nullptr, *Path), Slot);
            Material.UVChannelData = FMeshUVChannelInfo(100.f);
            const FPolygonGroupID Group = Description.CreatePolygonGroup();
            Attributes.GetPolygonGroupMaterialSlotNames()[Group] = Slot;
            return Group;
        }

        void Triangle(FPolygonGroupID Finish, const FVector& A, const FVector& B, const FVector& C)
        {
            const FVector Normal = FVector::CrossProduct(B - A, C - A).GetSafeNormal();
            if (Normal.IsNearlyZero()) return;
            const FVector Tangent = (B - A).GetSafeNormal();
            // Unreal's mesh description computes its face normal from the reversed edge cross product.
            const FVector Points[] = { A, C, B };
            FVertexInstanceID Corners[3];
            for (int32 Index = 0; Index < 3; ++Index)
            {
                const FVector& Point = Points[Index];
                const FVertexID Vertex = Description.CreateVertex();
                Attributes.GetVertexPositions()[Vertex] = FVector3f(Point);
                const FVertexInstanceID Corner = Description.CreateVertexInstance(Vertex);
                Corners[Index] = Corner;
                Attributes.GetVertexInstanceNormals()[Corner] = FVector3f(Normal);
                Attributes.GetVertexInstanceTangents()[Corner] = FVector3f(Tangent);
                Attributes.GetVertexInstanceBinormalSigns()[Corner] = 1.f;
                Attributes.GetVertexInstanceColors()[Corner] = FVector4f(1, 1, 1, 1);
                Attributes.GetVertexInstanceUVs().Set(Corner, 0, FVector2f(Point.X * .01, Point.Y * .01));
            }
            Description.CreateTriangle(Finish, Corners);
        }

        void Crack(FPolygonGroupID Finish, const FVector& Start, const FVector& End, double StartWidth, double EndWidth)
        {
            const FVector Side = FVector::CrossProduct(FVector::UpVector, End - Start).GetSafeNormal();
            const FVector A = Start - Side * (StartWidth * .5);
            const FVector B = End - Side * (EndWidth * .5);
            const FVector C = End + Side * (EndWidth * .5);
            const FVector D = Start + Side * (StartWidth * .5);
            Triangle(Finish, A, B, D);
            if (EndWidth > 0) Triangle(Finish, D, B, C);
        }

        UStaticMesh* Build()
        {
            auto* Mesh = NewObject<UStaticMesh>(GetTransientPackage(), NAME_None, RF_Transient);
            Mesh->GetStaticMaterials() = MoveTemp(Materials);

            UStaticMesh::FBuildMeshDescriptionsParams Params;
            Params.bMarkPackageDirty = false;
            Params.bCommitMeshDescription = false;
            Params.bFastBuild = true;
            return Mesh->BuildFromMeshDescriptions({ &Description }, Params) ? Mesh : nullptr;
        }

    private:
        FMeshDescription Description;
        FStaticMeshAttributes Attributes;
        TArray<FStaticMaterial> Materials;
    };

    void MakePaintChip(FPittingMesh& Mesh)
    {
        const FPolygonGroupID Cavity = Mesh.AddFinish(TEXT("ink"));
        const FPolygonGroupID Primer = Mesh.AddFinish(TEXT("shale"));
        const FPolygonGroupID ExposedEdge = Mesh.AddFinish(TEXT("far"));

        constexpr int32 Points = 11;
        FRandomStream Shape(8123);
        FVector Inner[Points];
        FVector Lip[Points];
        FVector Outer[Points];
        for (int32 Index = 0; Index < Points; ++Index)
        {
            const double Angle = (2 * PI / Points) * Index + Shape.FRandRange(-.13f, .13f);
            const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle) * .83, 0);
            const double Radius = Shape.FRandRange(1.05f, 1.65f);
            Inner[Index] = Direction * (Radius * .65) + FVector(0, 0, .12);
            Lip[Index] = Direction * (Radius * Shape.FRandRange(.82f, .92f)) + FVector(0, 0, .32);
            Outer[Index] = Direction * Radius + FVector(0, 0, .11);
        }

        const FVector Floor(.09, -.12, .09);
        for (int32 Index = 0; Index < Points; ++Index)
        {
            const int32 Next = (Index + 1) % Points;
            Mesh.Triangle(Cavity, Floor, Inner[Index], Inner[Next]);
            const FPolygonGroupID Wall = Index < 4 || Index == 8 ? ExposedEdge : Cavity;
            Mesh.Triangle(Wall, Inner[Index], Lip[Index], Inner[Next]);
            Mesh.Triangle(Wall, Inner[Next], Lip[Index], Lip[Next]);
            Mesh.Triangle(Primer, Lip[Index], Outer[Index], Lip[Next]);
            Mesh.Triangle(Primer, Lip[Next], Outer[Index], Outer[Next]);
        }
    }

    void MakeGlassStar(FPittingMesh& Mesh)
    {
        const FPolygonGroupID Frost = Mesh.AddFinish(TEXT("sky"));
        const FPolygonGroupID Hairline = Mesh.AddFinish(TEXT("far"));
        const FVector Centre(0, 0, .30);
        const FVector HairlineDepth(0, 0, -.04);
        FRandomStream Shape(45091);
        constexpr double Angles[] = { .18, 1.48, 2.21, 3.45, 4.12, 5.57 };
        constexpr double Lengths[] = { 7.0, 3.6, 5.3, 6.1, 3.1, 5.6 };
        FVector Forks[UE_ARRAY_COUNT(Angles)];
        for (int32 Index = 0; Index < UE_ARRAY_COUNT(Angles); ++Index)
        {
            const FVector Axis(FMath::Cos(Angles[Index]), FMath::Sin(Angles[Index]), 0);
            const FVector Side(-Axis.Y, Axis.X, 0);
            const double Length = Lengths[Index];
            const FVector Near = Centre + Axis * (.32 * Length) + Side * Shape.FRandRange(-.52f, .52f);
            const FVector Bend = Centre + Axis * (.64 * Length) + Side * Shape.FRandRange(-.70f, .70f);
            const FVector Tip = Centre + Axis * Length + Side * Shape.FRandRange(-.90f, .90f);
            Mesh.Crack(Frost, Centre, Near, .29, .20);
            Mesh.Crack(Frost, Near, Bend, .22, .14);
            Mesh.Crack(Hairline, Bend + HairlineDepth, Tip + HairlineDepth, .16, 0);
            Forks[Index] = Near + HairlineDepth;

            if (Index % 2 == 0)
            {
                const double Drift = Index == 2 ? -1. : 1.;
                const FVector Branch = Near + Axis * (Length * .26) + Side * (Drift * Length * .20);
                Mesh.Crack(Hairline, Forks[Index], Branch + HairlineDepth, .18, 0);
            }
        }

        // A couple of short breaks between neighbouring rays keep the star from reading as a symbol.
        const FVector UpperBreak = Centre + HairlineDepth + FVector(.77, .98, 0);
        const FVector LowerBreak = Centre + HairlineDepth + FVector(-.84, -.83, 0);
        Mesh.Crack(Hairline, Forks[0], UpperBreak, .14, .12);
        Mesh.Crack(Hairline, UpperBreak, Forks[1], .12, .10);
        Mesh.Crack(Hairline, Forks[3], LowerBreak, .14, .10);
        Mesh.Crack(Hairline, LowerBreak, Forks[4], .10, 0);
        Mesh.Triangle(Frost, Centre + FVector(-.53, -.16, .01), Centre + FVector(.34, -.38, .01),
                      Centre + FVector(.25, .48, .01));
    }

    UStaticMesh* PittingMesh(bool Glass)
    {
        static TWeakObjectPtr<UStaticMesh> Cache[2];
        auto& Entry = Cache[Glass ? 1 : 0];
        if (UStaticMesh* Mesh = Entry.Get()) return Mesh;
        FPittingMesh Geometry;
        if (Glass) MakeGlassStar(Geometry);
        else MakePaintChip(Geometry);
        UStaticMesh* Mesh = Geometry.Build();
        Entry = Mesh;
        return Mesh;
    }
}

UStaticMesh* FShadyportPitting::CrackMesh() { return PittingMesh(true); }

void FShadyportPitting::Clear()
{
    for (const auto& Batch : Batches)
        if (auto* Mesh = Batch.Get(); Mesh && Mesh->GetInstanceCount() > 0)
            Mesh->ClearInstances();
    Batches.RemoveAll([](const auto& Batch) { return !Batch.IsValid(); });
    MarkCount = 0;
}

void FShadyportPitting::Add(USceneComponent& Parent, const FVector& LocalPoint, const FVector& LocalNormal, bool Glass, int32 Seed)
{
    AActor* Owner = Parent.GetOwner();
    if (MarkCount >= MaxPittingMarks || !FApp::CanEverRender() || !Owner || Owner->GetNetMode() == NM_DedicatedServer ||
        !Parent.IsRegistered() || Parent.IsBeingDestroyed() || LocalPoint.ContainsNaN() || LocalNormal.ContainsNaN()) return;

    // The boot lid uses a flattened cube. Follow its motion without flattening the mark.
    const FVector ParentScale = Parent.GetComponentScale();
    const FVector Normal = (LocalNormal * FTransform::GetSafeScaleReciprocal(ParentScale)).GetSafeNormal();
    if (Normal.IsNearlyZero()) return;
    UStaticMesh* Shape = PittingMesh(Glass);
    if (!Shape) return;

    UInstancedStaticMeshComponent* Batch = nullptr;
    for (const auto& Entry : Batches)
    {
        auto* Candidate = Entry.Get();
        if (Candidate && Candidate->GetAttachParent() == &Parent && Candidate->GetStaticMesh() == Shape)
        {
            Batch = Candidate;
            break;
        }
    }
    if (!Batch)
    {
        Batch = NewObject<UInstancedStaticMeshComponent>(Owner, NAME_None, RF_Transient);
        Batch->SetupAttachment(&Parent);
        Batch->SetAbsolute(false, false, true);
        Batch->SetMobility(EComponentMobility::Movable);
        Batch->SetStaticMesh(Shape);
        Batch->SetCollisionProfileName(TEXT("NoCollision"));
        Batch->SetGenerateOverlapEvents(false);
        Batch->SetCanEverAffectNavigation(false);
        Batch->SetCastShadow(false);
        Batch->SetReceivesDecals(false);
        Batch->SetCullDistances(0, 1800);
        Batch->RegisterComponent();
        Batches.Add(Batch);
    }

    FRandomStream Variation(Seed);
    const FQuat Rotation = FRotationMatrix::MakeFromZ(Normal).ToQuat() *
        FQuat(FVector::UpVector, Variation.FRandRange(0.f, 2.f * PI));
    const FVector Scale(Variation.FRandRange(.82f, 1.17f), Variation.FRandRange(.78f, 1.12f), 1.);
    const FVector Position = LocalPoint * ParentScale + Normal * (MarkCount * .0015);
    if (Batch->AddInstance(FTransform(Rotation, Position, Scale)) != INDEX_NONE) ++MarkCount;
}
