#include "ShadyportPassengerPose.h"
// Fit the existing fleet upholstery and instruments to the GT's lower
// driving position. Add them to the shared rest mesh so panel contacts,
// deformations and rendered geometry all see the same cabin.
namespace MareCabin
{
    void Install(FMeshDescription& Mesh)
    {
        TArray<ShadyportFleetMeshes::FPart> Parts;
        if (!ShadyportFleetMeshes::Load(TEXT("bica"),TEXT("foam"),Parts)) return;
        const auto& Donor=*Parts[0].Geometry;
        FStaticMeshAttributes Attr(Mesh);
        TMap<FName,FPolygonGroupID> Groups;
        const auto AddTriangle=[&](FName Finish,const FVector3f* Points,const FVector3f* Normals)
        {
            FPolygonGroupID* Group=Groups.Find(Finish);
            if (!Group)
            {
                Group=&Groups.Add(Finish,Mesh.CreatePolygonGroup());
                Attr.GetPolygonGroupMaterialSlotNames()[*Group]=FName(*FString::Printf(TEXT("GT_%s"),*Finish.ToString()));
            }
            FVertexInstanceID Corners[3];
            for (int32 I=0;I<3;++I)
            {
                const auto V=Mesh.CreateVertex();
                Attr.GetVertexPositions()[V]=Points[I];
                const auto C=Mesh.CreateVertexInstance(V);
                Corners[I]=C;
                const auto N=Normals[I].GetSafeNormal();
                const auto Axis=FMath::Abs(N.Z)>.9f ? FVector3f(1,0,0) : FVector3f(0,0,1);
                Attr.GetVertexInstanceNormals()[C]=N;
                Attr.GetVertexInstanceTangents()[C]=FVector3f::CrossProduct(Axis,N).GetSafeNormal();
                Attr.GetVertexInstanceBinormalSigns()[C]=1.f;
                Attr.GetVertexInstanceColors()[C]=FVector4f(1,1,1,1);
                Attr.GetVertexInstanceUVs().Set(C,0,FVector2f(.5f,.5f));
            }
            Mesh.CreateTriangle(*Group,Corners);
        };
        // Continue the headlining around the far-side pillars, whose
        // exterior faces are culled when looking through the opposite pane.
        const int32 Exterior=Mesh.Triangles().GetArraySize();
        for (int32 I=0;I<Exterior;++I)
        {
            const FTriangleID Face(I);
            if (!Mesh.Triangles().IsValid(Face)) continue;
            const auto V=Mesh.GetTriangleVertexInstances(Face);
            FVector3f P[3],N[3];
            FVector2f UV=FVector2f::ZeroVector;
            for (int32 J=0;J<3;++J)
            {
                const auto C=V[2-J];
                P[J]=Attr.GetVertexPositions()[Mesh.GetVertexInstanceVertex(C)];
                N[J]=-Attr.GetVertexInstanceNormals()[C];
                UV+=Attr.GetVertexInstanceUVs().Get(C,0);
            }
            const auto Mid=(P[0]+P[1]+P[2])/3.f;
            if (Mid.Z<79.f || Mid.X<-141.f || Mid.X>88.f || FMath::Abs(Mid.Y)>78.f ||
                FShadyportDents::GTPane(Mid,UV/3.f)) continue;
            AddTriangle(TEXT("rubber"),P,N);
        }
        // Inside faces cover the wheel wells and the underside of the rear deck.
        const auto Lining=[&](FVector3f A,FVector3f B,FVector3f C,FVector3f D)
        {
            for (const auto& Tri:{FIntVector(0,1,2),FIntVector(0,2,3)})
            {
                const FVector3f V[]={A,B,C,D};
                const FVector3f P[]={V[Tri.X],V[Tri.Y],V[Tri.Z]};
                const auto N=FVector3f::CrossProduct(P[2]-P[0],P[1]-P[0]).GetSafeNormal();
                const FVector3f Normals[]={N,N,N};
                AddTriangle(TEXT("rubber"),P,Normals);
            }
        };
        Lining({-119,-65,3},{-119,65,3},{76,65,3},{76,-65,3});
        Lining({-119,-65,3},{-115,-63,83},{-115,63,83},{-119,65,3});
        Lining({76,-65,3},{76,65,3},{68,65,74},{68,-65,74});
        for (float Side:{-1.f,1.f})
        {
            const FVector3f A(-119,65*Side,3),B(76,65*Side,3),C(68,65*Side,74),D(-115,63*Side,83);
            if (Side<0) Lining(A,B,C,D); else Lining(D,C,B,A);
        }
        int32 Index=0;
        for (const auto& Section:Donor.Sections)
        {
            const FName Slot=Section.Slot;
            const bool Cloth=Slot=="fabric" || Slot=="bluecloth";
            const bool Metal=Slot=="rotor" || Slot=="disc";
            const bool Detail=Slot=="thread" || Slot=="brake" || Slot=="wood" || Slot=="plate";
            const int32 Begin=Index;
            for (;Index<Section.End;Index+=3)
            {
                if (!Cloth && !Metal && !Detail) continue;
                if (ShadyportFleetMeshes::WheelFace(0,Slot,(Index-Begin)/3)) continue;
                const auto* V=Donor.Points.GetData()+Index;
                const auto Centre=(V[0]+V[1]+V[2])/3.f;
                // Exclude the compact's roof lining, outer trim and rear bench.
                const bool RearPad=Slot=="fabric" && Centre.X<-50.f && FMath::Abs(Centre.Y)<15.f && (Index-Begin)>=3120*3;
                if (Centre.Z>131.f || Centre.Z<60.f || (Centre.X<-38.f && !RearPad) ||
                    Centre.X>70.f || FMath::Abs(Centre.Y)>65.f) continue;
                if (Slot=="bluecloth" && FMath::Abs(Centre.Y)>60.f && Centre.X<20.f) continue;
                // Retain whole cushions, including their seams and headrest posts.
                const bool Seat=Slot=="fabric" ? (Index-Begin)<3300*3 :
                    Slot=="bluecloth" ? Centre.X<20.f : Centre.X<0.f;
                if (Slot=="fabric" && (Index-Begin)<240*3) continue;
                const FVector3f Scale(1.f,1.02f,.90f);
                FVector3f P[3],N[3];
                for (int32 I=0;I<3;++I)
                {
                    P[I]=V[I]*Scale+FVector3f(RearPad ? -11.f : Seat ? -19.f : 10.f,0,-13.f);
                    const int32 Face=(Index-Begin)/3;
                    const bool PassengerSeat=(Slot=="fabric" && Face>=1740 && Face<2400) ||
                        (Slot=="bluecloth" && Face>=480 && Face<660) ||
                        (Slot=="thread" && Face>=240 && Face<360) || (Slot=="rotor" && Face>=444 && Face<516);
                    const bool DriverSeat=(Slot=="fabric" && Face>=240 && Face<900) ||
                        (Slot=="bluecloth" && Face>=60 && Face<240) ||
                        (Slot=="thread" && Face<120) || (Slot=="rotor" && Face>=120 && Face<192);
                    if (DriverSeat || PassengerSeat)
                    {
                        const bool Pan=(Slot=="fabric" && Face<(PassengerSeat ? 1800 : 300)) || (Slot=="bluecloth" && Face<(PassengerSeat ? 540 : 120));
                        P[I].X=V[I].X-(Pan ? 9.f : 29.f+4.f*FMath::SmoothStep(76.f,90.f,V[I].Z));
                        P[I].Z=float(ShadyportFleetHeight::Restore(0,26.5+(V[I].Z-76.)*(Pan ? 1. : 1.84))-14.);
                    }
                    if (PassengerSeat) P[I].X+=float(ShadyportPassengerPose::FrontSlide(0));
                    if (RearPad)
                    {
                        constexpr auto Rear=ShadyportPassengerPose::Fit(0,2);
                        P[I].X=V[I].X+float(Rear.X+(Face<3180 ? 84. : 74.));
                        P[I].Y+=float(Rear.Y);
                        P[I].Z=float(ShadyportFleetHeight::Restore(0,ShadyportPassengerPose::RearTop(0)+V[I].Z-ShadyportPassengerPose::DonorPanTop)-14.);
                    }
                    N[I]=(Donor.Normals[Index+I]/Scale).GetSafeNormal();
                }
                const FName Colour=Slot=="thread" ? TEXT("sea") : Slot=="brake" ? TEXT("red") :
                    Slot=="plate" ? TEXT("foam") : Metal ? TEXT("steel") :
                    Slot=="bluecloth" ? TEXT("slate") : TEXT("rubber");
                AddTriangle(Colour,P,N);
            }
        }
    }
}
