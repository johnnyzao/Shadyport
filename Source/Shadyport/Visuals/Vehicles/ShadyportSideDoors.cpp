#include "ShadyportSideDoors.h"
#include "ShadyportFleetHeight.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "StaticMeshResources.h"

namespace ShadyportDoorGeometry
{
    using namespace UE::Geometry;
    // FVC centimetres: hinge X, centre pillar, rear edge, inner limit,
    // sill, belt, roof seal, nominal skin radius and return thickness.
    struct FFit { double Front,Post,Rear,Inner,Low,Belt,High,Width,Depth; };
    constexpr FFit Fits[]={
        {},
        {75,-61,0,64.5,29,94.5,133,78,8.8},
        {104,8.5,0,68,42,118,168,87,10.2},
        {159,54,-45,86.5,103,193.5,257,114,12.4},
        {103,-26,-117.3,68.6,35,122.5,157,100,10.9},
        {112.5,-17.5,-139.5,68.2,31,111.5,149,100,10.6},
        {71,-54,0,59,52.25,88.65,124.25,97,9.9}
    };
    struct FCorner { FVector P,N; FVector2f UV; };
    using FPolygon=TArray<FCorner,TInlineAllocator<12>>;
    struct FSurface
    {
        FDynamicMesh3 Mesh;
        FVector Origin=FVector::ZeroVector;
        FSurface()
        {
            Mesh.EnableAttributes();
            Mesh.Attributes()->EnableMaterialID();
            Mesh.Attributes()->SetNumNormalLayers(1);
            Mesh.Attributes()->SetNumUVLayers(1);
        }
        void Face(const FCorner& A,const FCorner& B,const FCorner& C,int32 Material)
        {
            if (((B.P-A.P)^(C.P-A.P)).SizeSquared()<1.e-10) return;
            const int32 V=Mesh.AppendVertex(A.P-Origin);
            Mesh.AppendVertex(B.P-Origin);
            Mesh.AppendVertex(C.P-Origin);
            const int32 T=Mesh.AppendTriangle(V,V+1,V+2);
            if (T<0) return;
            auto* Attr=Mesh.Attributes();
            Attr->GetMaterialID()->SetValue(T,Material);
            auto* Normals=Attr->PrimaryNormals();
            auto* UVs=Attr->PrimaryUV();
            FIndex3i N,U;
            int32 I=0;
            for (const FCorner* Point : {&A,&B,&C})
            {
                N[I]=Normals->AppendElement(FVector3f(Point->N));
                U[I]=UVs->AppendElement(Point->UV);
                ++I;
            }
            Normals->SetTriangle(T,N);
            UVs->SetTriangle(T,U);
        }
        void Fan(const FPolygon& P,int32 M)
        {
            for(int32 I=2;I<P.Num();++I) Face(P[0],P[I-1],P[I],M);
        }
        void Strip(FVector A,FVector B,FVector C,FVector D,int32 M)
        {
            const FVector Normal=((C-A)^(B-A)).GetSafeNormal();
            const auto Corner=[](FVector P,FVector N){return FCorner{P,N,FVector2f::ZeroVector};};
            Face(Corner(A,Normal),Corner(B,Normal),Corner(C,Normal),M);
            Face(Corner(A,Normal),Corner(C,Normal),Corner(D,Normal),M);
            Face(Corner(C,-Normal),Corner(B,-Normal),Corner(A,-Normal),M);
            Face(Corner(D,-Normal),Corner(C,-Normal),Corner(A,-Normal),M);
        }
    };
    struct FCut
    {
        FFit Fit{};
        bool ApexRear=false,Compact=false,Sedan=false,GT=false;
        int32 SkinMaterial=INDEX_NONE;
        int32 Sign=1;
        double Front=0,Back=0,Low=0,High=0,Belt=0,Slope=0,Inset=0;
        TArray<FPlane,TInlineAllocator<6>> Planes;
        FSurface Moving;
        static constexpr int32 Steps=64;
        double Skin[2][Steps+1]{};
        struct FEdge { FVector A,B; int32 End; };
        TArray<FEdge> Cuts;
        TArray<TPair<FVector,FVector>> WindowEdges;
        void WindowFace(const FCorner& A,const FCorner& B,const FCorner& C,int32 Material)
        {
            Moving.Face(A,B,C,Material);
            // Cancel shared pane edges. This leaves just the perimeter, even
            // if the renderer has reordered the original triangle fan.
            const FVector Points[]={A.P,B.P,C.P};
            for(int32 I=0;I<3;I++)
            {
                const FVector P=Points[I],Q=Points[(I+1)%3];
                const int32 Match=WindowEdges.IndexOfByPredicate([&](const auto& Edge)
                {
                    return (Edge.Key.Equals(P,.01) && Edge.Value.Equals(Q,.01)) ||
                           (Edge.Key.Equals(Q,.01) && Edge.Value.Equals(P,.01));
                });
                if(Match==INDEX_NONE) WindowEdges.Emplace(P,Q);
                else WindowEdges.RemoveAtSwap(Match);
            }
        }
        void RearGlass(const FCorner& A,const FCorner& B,const FCorner& C,int32 Material,FSurface& Fixed)
        {
            // The quarter glass shares the last triangle strip with the door.
            FPolygon Pane,Quarter;
            const FCorner Points[]={A,B,C};
            for(int32 I=0;I<3;++I)
            {
                const auto& P=Points[I];
                const auto& Q=Points[(I+1)%3];
                (P.P.X>=Back ? Pane : Quarter).Add(P);
                if((P.P.X>=Back)==(Q.P.X>=Back)) continue;
                const double T=(Back-P.P.X)/(Q.P.X-P.P.X);
                const FCorner Cut{FMath::Lerp(P.P,Q.P,T),FMath::Lerp(P.N,Q.N,T).GetSafeNormal(),
                    FMath::Lerp(P.UV,Q.UV,float(T))};
                Pane.Add(Cut);
                Quarter.Add(Cut);
            }
            Fixed.Fan(Quarter,Material);
            for(int32 I=2;I<Pane.Num();++I) WindowFace(Pane[0],Pane[I-1],Pane[I],Material);
        }
        double Limit(double Z) const { return FMath::Max(Back,Back+Inset-Slope*(Z-Low)); }
        void Set(int32 Model,int32 Seat)
        {
            Fit=Fits[Model];
            const bool Rear=Seat>=2;
            ApexRear=Model==4 && Rear;
            Compact=Model==1;
            Sedan=Model==5;
            GT=Model==6;
            Sign=Seat%2 ? 1 : -1;
            Front=Rear ? Fit.Post-2.5 : Fit.Front;
            Back=Rear ? Fit.Rear : Fit.Post;
            auto Height=[Model](double H){return ShadyportFleetHeight::Raise(Model,H)-14.;};
            Low=Height(Fit.Low); Belt=Height(Fit.Belt); High=Height(Fit.High);
            Planes.Add(FPlane(0,Sign,0,Fit.Inner));
            Planes.Add(FPlane(-1,0,0,-Front));
            Planes.Add(FPlane(1,0,0,Back));
            Planes.Add(FPlane(0,0,1,Low));
            // Only cut the lower door out of the body. Upper pillars and
            // roof lining stay fixed, and each side pane owns its frame.
            // The Apex sill rises from 120 cm at the mirror to 128 cm
            // beside the rear quarter glass. Follow that line on both doors.
            if(Model==4)
                Planes.Add(FPlane(-.043*ShadyportFleetHeight::Stretch(Model),0,-1,-Height(124.5)));
            else
            {
                const double Lip=Model==6 ? 8. : Model==1 ? 6. : 4.;
                Planes.Add(FPlane(0,0,-1,-FMath::Min(High,Belt+Lip)));
            }
            if (Rear && (Model==4 || Model==5))
            {
                Slope=(Model==4 ? .746 : .56)/ShadyportFleetHeight::Stretch(Model);
                Inset=Model==4 ? 59.5 : 35.;
                Planes.Add(FPlane(1,0,Slope,Back+Inset+Slope*Low));
            }
            // The compact's hinge is recessed beneath the mirror foot.
            // Pivoting about the widest rib opens a wedge at the fender.
            Moving.Origin=FVector(Front,Sign*(Compact ? 69.5 : Fit.Width),0);
        }
        void Sample(const FPolygon& Poly)
        {
            for(int32 I=0;I<Poly.Num();I++)
            {
                const FVector A=Poly[I].P,B=Poly[(I+1)%Poly.Num()].P;
                const int32 E=FMath::Abs(A.X-Front)<.01 && FMath::Abs(B.X-Front)<.01 ? 0 : 1;
                if(E && (FMath::Abs(A.X-Limit(A.Z))>.01 || FMath::Abs(B.X-Limit(B.Z))>.01)) continue;
                if(FMath::Abs(B.Z-A.Z)<.0001) continue;
                if(FMath::Min(A.Z,B.Z)<Belt && FMath::Max(Sign*A.Y,Sign*B.Y)>Fit.Inner+3)
                    Cuts.Add({A,B,E});
                for(int32 J=0;J<=Steps;J++)
                {
                    const double Z=Low+(Belt-Low)*J/Steps;
                    const double U=(Z-A.Z)/(B.Z-A.Z);
                    if(U<0 || U>1) continue;
                    const double W=Sign*FMath::Lerp(A.Y,B.Y,U);
                    if(W>Fit.Inner+3 && W<Fit.Width+15) Skin[E][J]=FMath::Max(Skin[E][J],W);
                }
            }
        }
        // Split only crossing edges. Rejected polygons are disjoint portions
        // of the same original face and retain its UVs and shading.
        bool Partition(const FCorner& A,const FCorner& B,const FCorner& C,int32 Mat,FSurface& Fixed,bool Paint,bool Card)
        {
            // Cabin trim sits inboard of the steel skin. Keep the same
            // hinge/post and arch cuts but include the full depth of the card.
            const auto Active=MakeArrayView(Planes).RightChop(Card ? 1 : 0);
            for(const FPlane& P:Active)
                if(P.PlaneDot(A.P)<0 && P.PlaneDot(B.P)<0 && P.PlaneDot(C.P)<0) return false;
            FPolygon In={A,B,C};
            for(const FPlane& P:Active)
            {
                FPolygon Keep,Outside;
                for(int32 I=0;I<In.Num();I++)
                {
                    const auto& X=In[I]; const auto& Y=In[(I+1)%In.Num()];
                    const double DX=P.PlaneDot(X.P),DY=P.PlaneDot(Y.P);
                    (DX>=0 ? Keep : Outside).Add(X);
                    if((DX>=0)==(DY>=0)) continue;
                    const double T=DX/(DX-DY);
                    const FCorner Hit{FMath::Lerp(X.P,Y.P,T),FMath::Lerp(X.N,Y.N,T).GetSafeNormal(),
                        FMath::Lerp(X.UV,Y.UV,float(T))};
                    Keep.Add(Hit);Outside.Add(Hit);
                }
                Fixed.Fan(Outside,Mat);
                In=MoveTemp(Keep);
                if(In.Num()<3) return true;
            }
            if(Paint)
            {
                SkinMaterial=Mat;
                Sample(In);
            }
            // Close the exposed ends of clipped mouldings. A horizontal
            // strip also needs a cap, even if it has no vertical extent.
            if(!Paint && !GT)
                for(int32 I=0;I<In.Num();++I)
                {
                    const FVector P=In[I].P,Q=In[(I+1)%In.Num()].P;
                    if(!((FMath::Abs(P.X-Front)<.01 && FMath::Abs(Q.X-Front)<.01) ||
                        (FMath::Abs(P.X-Limit(P.Z))<.01 && FMath::Abs(Q.X-Limit(Q.Z))<.01))) continue;
                    const double Depth=Fit.Width-Fit.Depth;
                    const auto Seat=[&](FVector V)
                    {
                        V.Y=Sign*FMath::Clamp(Depth,Sign*V.Y-10.,Sign*V.Y+10.);
                        return V;
                    };
                    Moving.Strip(P,Q,Seat(Q),Seat(P),Mat);
                }
            // Replace the deep original GT card with the fitted inner skin.
            if(!(GT && Card && Mat==OriginalCard)) Moving.Fan(In,Mat);
            return true;
        }
        int32 OriginalCard=INDEX_NONE;
        void Finish(FSurface& Fixed,int32 Rubber,int32 Trim)
        {
            for(const auto& Edge:WindowEdges)
            {
                const FVector A=Edge.Key,B=Edge.Value;
                if(FMath::Max(A.Z,B.Z)<Belt+10. && FMath::Abs(A.X-B.X)>.01 &&
                    FMath::Abs(A.Z-B.Z)<.55*FMath::Abs(A.X-B.X))
                {
                    // Wrap the lower seal over the stamped shoulder, then
                    // return to the liner so the joint is closed from inside.
                    const FVector Out(0,Sign*2.7,-1.7);
                    const FVector Down(0,Sign*6.,-8.);
                    const FVector In(0,-Sign*2.,-9.);
                    Moving.Strip(A,B,B+Out,A+Out,Rubber);
                    Moving.Strip(A+Out,B+Out,B+Down,A+Down,Rubber);
                    Moving.Strip(A+Down,B+Down,B+In,A+In,Rubber);
                    Moving.Strip(A+In,B+In,B,A,Rubber);
                    for(const FVector& P : {A,B})
                        if(FMath::Abs(P.X-Back)<.01 || FMath::Abs(P.X-Front)<7.)
                            Moving.Strip(P,P+Out,P+Down,P+In,Rubber);
                }
                const FVector Along=(B-A).GetSafeNormal();
                const double Radius=FMath::Clamp(Fit.Depth*.14,1.1,1.65);
                const FVector Radial=(Along^FVector::RightVector).GetSafeNormal()*Radius;
                const FVector Sideways=FVector::RightVector*1.05;
                const FVector Ring[]={Radial+Sideways,Sideways-Radial,-Radial-Sideways,Radial-Sideways};
                const FVector Start=A-Along*.55,End=B+Along*.55;
                Moving.Strip(Start+Ring[0],Start+Ring[1],Start+Ring[2],Start+Ring[3],Rubber);
                Moving.Strip(End+Ring[0],End+Ring[1],End+Ring[2],End+Ring[3],Rubber);
                for(int32 I=0;I<4;++I)
                {
                    const FVector P=Ring[I],Q=Ring[(I+1)%4];
                    Moving.Strip(Start+P,End+P,End+Q,Start+Q,Rubber);
                }
            }
            for(auto& Edge:Skin)
            {
                for(int32 I=0;I<=Steps;I++) if(Edge[I]==0)
                {
                    int32 L=I-1,R=I+1;
                    while(R<=Steps && Edge[R]==0) ++R;
                    Edge[I]=R<=Steps ? (L>=0 ? FMath::Lerp(Edge[L],Edge[R],1./(R-L)) : Edge[R])
                                     : (L>=0 ? Edge[L] : Fit.Width);
                }
                // A wheel flare or a narrow stamped ridge can cross one or
                // two samples. Do not copy its spike across the whole lining.
                double Raw[Steps+1];
                FMemory::Memcpy(Raw,Edge,sizeof(Raw));
                for(int32 I=0;I<=Steps;I++)
                {
                    double Window[7];
                    for(int32 J=0;J<7;J++)
                        Window[J]=Raw[FMath::Clamp(I+J-3,0,Steps)];
                    for(int32 J=1;J<7;J++)
                        for(int32 K=J;K>0 && Window[K]<Window[K-1];--K) Swap(Window[K],Window[K-1]);
                    Edge[I]=FMath::Clamp(Window[3],Fit.Width-10.,Fit.Width+8.);
                }
                const double Delta=.55*(Belt-Low)/Steps;
                for(int32 I=1;I<=Steps;I++)
                    Edge[I]=FMath::Clamp(Edge[I],Edge[I-1]-Delta,Edge[I-1]+Delta);
                for(int32 I=Steps-1;I>=0;--I)
                    Edge[I]=FMath::Clamp(Edge[I],Edge[I+1]-Delta,Edge[I+1]+Delta);
                // Tuck the return inside the narrowing shoulder. The lower
                // body radius would poke through the paint at the waist.
                if(ApexRear || Compact || Sedan || GT)
                    for(int32 I=0;I<=Steps;++I)
                    {
                        const double Below=(Belt-Low)*(Steps-I)/Steps;
                        const double Radius=ApexRear ? 88. : Sedan ? 90. : GT ? 81. : 71.;
                        Edge[I]=FMath::Min(Edge[I],Radius+Below*.85);
                    }
            }
            const int32 Hinge=Compact && SkinMaterial!=INDEX_NONE ? SkinMaterial : Rubber;
            // Bridge each original cut edge to the softened profile. The
            // outside follows the exact triangles, even across a pressed rib.
            for(const FEdge& Cut:Cuts)
            {
                FVector A=Cut.A,B=Cut.B;
                if(A.Z>B.Z) Swap(A,B);
                if(A.Z>=Belt || B.Z<=Low) continue;
                auto Join=[&](FVector P)
                {
                    const double Row=FMath::Clamp((P.Z-Low)*Steps/(Belt-Low),0.,double(Steps));
                    const int32 I=FMath::Min(Steps-1,FMath::FloorToInt(Row));
                    const double* Edge=Skin[Cut.End];
                    P.Y=Sign*(FMath::Lerp(Edge[I],Edge[I+1],Row-I)-.15);
                    return P;
                };
                FVector Start=A;
                const int32 First=FMath::FloorToInt((A.Z-Low)*Steps/(Belt-Low))+1;
                for(int32 J=First;J<=Steps+1;J++)
                {
                    const double Z=FMath::Min3(B.Z,Belt,Low+(Belt-Low)*J/Steps);
                    const FVector End=FMath::Lerp(A,B,(Z-A.Z)/(B.Z-A.Z));
                    if(Sign*Start.Y>Fit.Width-12. && Sign*End.Y>Fit.Width-12.)
                        Moving.Strip(Start,End,Join(End),Join(Start),Cut.End==0 ? Hinge : Rubber);
                    if(Z>=B.Z || Z>=Belt) break;
                    Start=End;
                }
            }
            auto Point=[this](double U,int32 Row,double Depth)
            {
                const double Z=Low+(Belt-Low)*Row/Steps;
                const double W=FMath::Lerp(Skin[0][Row],Skin[1][Row],U);
                return FVector(FMath::Lerp(Front,Limit(Z),U),Sign*(W-Depth),Z);
            };
            // A rounded return on each edge. The liner and the skin follow
            // the same sampled perimeter, including the rear wheel arch.
            auto Return=[&](FVector A,FVector B,FVector Toward)
            {
                FVector LastA=A,LastB=B;
                for(int32 I=0;I<=4;++I)
                {
                    const double Angle=I*UE_DOUBLE_PI/8.;
                    const FVector Shift=FVector(0,-Sign*(Fit.Depth-1.2+1.2*FMath::Sin(Angle)),0)
                        +Toward*(1.2*(1.-FMath::Cos(Angle)));
                    Moving.Strip(LastA,LastB,B+Shift,A+Shift,Toward.X<0 ? Hinge : Rubber);
                    LastA=A+Shift;LastB=B+Shift;
                }
            };
            for(int32 I=0;I<Steps;I++)
            {
                for(int32 Side=0;Side<2;Side++)
                {
                    Return(Point(Side,I,0),Point(Side,I+1,0),FVector(Side?1:-1,0,0));
                    // The fixed reveal must span the inner trim as well as
                    // the outer stamping, particularly behind the wheel arch.
                    const auto Jamb=[&](int32 Row)
                    {
                        FVector P=Point(Side,Row,.6);
                        P.X+=Side ? -.12 : .12;
                        return P;
                    };
                    const FVector A=Jamb(I),B=Jamb(I+1);
                    FVector C=B,D=A;
                    C.Y=D.Y=Sign*(GT ? 72. : Fit.Inner-1.);
                    Fixed.Strip(A,B,C,D,Rubber);
                }
                for(int32 Row : {0,Steps})
                    Return(Point(double(I)/Steps,Row,0),Point(double(I+1)/Steps,Row,0),FVector(0,0,Row?-1:1));
            }
            const FVector SillA=Point(0,0,.7),SillB=Point(1,0,.7);
            FVector SillC=SillB,SillD=SillA;
            SillC.Y=SillD.Y=Sign*(Fit.Inner-1.);
            Fixed.Strip(SillA,SillB,SillC,SillD,Rubber);
            // Return the upholstery under the window rail, including the
            // cut ends of the armrest carrier on both sides.
            const double Inner=GT ? 73. : Fit.Inner-1.;
            auto Rail=[&](double X,double Z)
            {
                if(GT) X=FMath::Clamp(X,Back+5.,Front-3.);
                return FVector(X,Sign*Inner,Z);
            };
            const double Base=GT ? Low+.25 : Belt-9.;
            const double Top=Belt+.25;
            const FVector A=Rail(Front,Base),B=Rail(Back,Base),C=Rail(Back,Top),D=Rail(Front,Top);
            Moving.Strip(A,B,C,D,GT && OriginalCard!=INDEX_NONE ? OriginalCard : Rubber);
            const FVector E=Point(0,Steps,Fit.Depth-1.),F=Point(1,Steps,Fit.Depth-1.);
            Moving.Strip(D,C,F,E,Rubber);
            FVector G=E,H=F;
            G.Z=H.Z=Base;
            if(!GT)
            {
                Moving.Strip(A,D,E,G,Rubber);
                Moving.Strip(B,C,F,H,Rubber);
                Moving.Strip(A,B,H,G,Rubber);
            }
            else
            {
                // Follow the curvature of the GT instead of ending the
                // inner panel in a flat vertical fin at the latch.
                for(int32 I=0;I<Steps;++I)
                {
                    for(int32 End=0;End<2;++End)
                    {
                        const FVector P=Point(End,I,Fit.Depth-1.);
                        const FVector Q=Point(End,I+1,Fit.Depth-1.);
                        const double X=End ? B.X : A.X;
                        Moving.Strip(P,Q,Rail(X,Q.Z),Rail(X,P.Z),Rubber);
                    }
                }
                Moving.Strip(A,B,Point(1,0,Fit.Depth-1.),Point(0,0,Fit.Depth-1.),Rubber);
            }
            auto Liner=[&](double U,int32 I)
            {
                const double V=double(I)/Steps;
                const double Border=FMath::Min(FMath::Min(U,1.-U)*(Front-Back),FMath::Min(V,1.-V)*(Belt-Low));
                const double Blend=FMath::SmoothStep(0.,2.5,Border);
                const double Arm=FMath::SmoothStep(.13,.21,U)*(1.-FMath::SmoothStep(.78,.86,U))*
                    FMath::SmoothStep(.57,.62,V)*(1.-FMath::SmoothStep(.66,.7,V));
                const double Pocket=FMath::SmoothStep(.05,.12,U)*(1.-FMath::SmoothStep(.83,.91,U))*
                    FMath::SmoothStep(.05,.1,V)*(1.-FMath::SmoothStep(.18,.22,V));
                return Point(U,I,Fit.Depth-.6+Blend*(.8+3.5*Arm+1.6*Pocket));
            };
            constexpr int32 Cols=24;
            for(int32 I=0;I<Steps;I++) for(int32 J=0;J<Cols;J++)
            {
                const double U=double(J)/Cols,V=double(J+1)/Cols;
                const int32 Slot=I>Steps*2/3 && I<Steps-4 && J>0 && J<Cols-1 ? Trim : Rubber;
                Moving.Strip(Liner(U,I),Liner(V,I),Liner(V,I+1),Liner(U,I+1),Slot);
            }
        }
    };

    // Long sill and roof triangles can span a pillar or the car centre.
    // Divide those faces on the seat boundaries before choosing a leaf.
    static void Route(FCut* Doors,int32 Count,FSurface& Fixed,const FCorner& A,const FCorner& B,const FCorner& C,
                      int32 Material,bool Paint,bool Card=false,int32 Axis=0)
    {
        const double Post=Doors[0].Back-1.25;
        const int32 Axes=Count==4 ? 2 : 1;
        for(;Axis<Axes;Axis++)
        {
            const auto Distance=[&](const FCorner& V){ return Axis==0 ? V.P.Y : V.P.X-Post; };
            const double DA=Distance(A),DB=Distance(B),DC=Distance(C);
            if(FMath::Min3(DA,DB,DC)>=0 || FMath::Max3(DA,DB,DC)<=0) continue;
            FPolygon Halves[2];
            const FCorner* Corners[]={&A,&B,&C};
            for(int32 I=0;I<3;I++)
            {
                const FCorner& X=*Corners[I];
                const FCorner& Y=*Corners[(I+1)%3];
                const double DX=Distance(X),DY=Distance(Y);
                Halves[DX>=0 ? 1 : 0].Add(X);
                if((DX>=0)==(DY>=0)) continue;
                const double T=DX/(DX-DY);
                const FCorner Intersection{FMath::Lerp(X.P,Y.P,T),FMath::Lerp(X.N,Y.N,T).GetSafeNormal(),
                    FMath::Lerp(X.UV,Y.UV,float(T))};
                for(auto& Half:Halves) Half.Add(Intersection);
            }
            for(const auto& Half:Halves)
                for(int32 J=2;J<Half.Num();++J)
                    Route(Doors,Count,Fixed,Half[0],Half[J-1],Half[J],Material,Paint,Card,Axis+1);
            return;
        }
        const int32 Side=A.P.Y+B.P.Y+C.P.Y>0 ? 1 : 0;
        const int32 Row=Count==4 && A.P.X+B.P.X+C.P.X<3.*Post ? 2 : 0;
        if(!Doors[Side+Row].Partition(A,B,C,Material,Fixed,Paint,Card)) Fixed.Face(A,B,C,Material);
    }
}

bool FShadyportSideDoors::Build(int32 Variant,UStaticMeshComponent& Body,const TArray<TObjectPtr<UStaticMeshComponent>>& FleetParts)
{
    using namespace ShadyportDoorGeometry;
    if(Variant<1 || Variant>6 || FleetParts.IsEmpty()) return false;
    const int32 Count=Fits[Variant].Rear!=0 ? 4 : 2;
    FCut Doors[4];
    int32 MirrorFaces[2]={};
    for(int32 I=0;I<Count;I++) Doors[I].Set(Variant,I);
    FSurface Fixed;
    TArray<UMaterialInterface*> Materials;
    for(int32 Part=0;Part<FleetParts.Num();Part++)
    {
        if(Part!=0 && !(Variant==5 && Part==1) && !(Variant==6 && Part==7)) continue;
        UStaticMeshComponent* Source=FleetParts[Part].Get();
        UStaticMesh* Asset=Source ? Source->GetStaticMesh().Get() : nullptr;
        const auto* Render=Asset ? Asset->GetRenderData() : nullptr;
        if(!Render || Render->LODResources.IsEmpty()) return false;
        const auto& LOD=Render->LODResources[0];
        const auto& Position=LOD.VertexBuffers.PositionVertexBuffer;
        const auto& Vertex=LOD.VertexBuffers.StaticMeshVertexBuffer;
        if(!Position.GetAllowCPUAccess() || !Position.GetNumVertices() ||
           !Vertex.GetAllowCPUAccess() || !LOD.IndexBuffer.GetAllowCPUAccess()) return false;
        const auto Indices=LOD.IndexBuffer.GetArrayView();
        if(!Indices.Num()) return false;
        const int32 Base=Materials.Num();
        FSource& Entry=Originals.AddDefaulted_GetRef();
        Entry.Component=Source;Entry.Mesh=Asset;Entry.MaterialBase=Base;Entry.WasVisible=Source->IsVisible();
        for(int32 M=0;M<Source->GetNumMaterials();M++) Materials.Add(Source->GetMaterial(M));
        const FVector Offset=Source->GetRelativeLocation();
        const auto Corner=[&](uint32 I)
        {
            const auto Normal=Vertex.VertexTangentZ(I);
            return FCorner{FVector(Position.VertexPosition(I))+Offset,FVector(Normal.X,Normal.Y,Normal.Z),Vertex.GetVertexUV(I,0)};
        };
        for(const auto& Section:LOD.Sections)
        {
            const int32 Slot=Section.MaterialIndex;
            if(!Asset->GetStaticMaterials().IsValidIndex(Slot)) return false;
            const FName Name=Asset->GetStaticMaterials()[Slot].MaterialSlotName;
            const bool Glass=Name.GetPlainNameString()==TEXT("CabinGlass");
            const int32 Pane=Glass ? Name.GetNumber() : 0;
            const bool FrontPane=Pane==4 || Pane==8;
            const bool RearPane=Count==4 && (Pane==16 || Pane==32);
            const bool Paint=Name=="paint" || Name=="Bay12d7bd";
            const bool Interior=Name=="fabric" || Name=="leather" || Name=="thread" || Name=="bluecloth" || Name=="saddle";
            // GT carbon trim overlaps the mirror foot. Follow shared positions
            // from the foot and housing instead of cutting the window seal.
            TSet<FVector> MirrorCarbon;
            if(Variant==6 && Part==0 && Name=="carbon")
            {
                TMultiMap<FVector,FVector> Links;
                TArray<FVector> Pending;
                for(uint32 F=0;F<Section.NumTriangles;++F)
                {
                    const uint32 K=Section.FirstIndex+3*F;
                    const FVector P[]={Corner(Indices[K]).P,Corner(Indices[K+1]).P,Corner(Indices[K+2]).P};
                    const auto Near=[](const FVector& V){return V.X>34 && V.X<61 &&
                        FMath::Abs(V.Y)>73 && FMath::Abs(V.Y)<119 && V.Z>72 && V.Z<99;};
                    if(!Near(P[0]) || !Near(P[1]) || !Near(P[2])) continue;
                    for(int32 J=0;J<3;++J)
                    {
                        Links.Add(P[J],P[(J+1)%3]);
                        if(FMath::Abs(P[J].Y)>87 || P[J].Z<75) Pending.Add(P[J]);
                    }
                }
                while(!Pending.IsEmpty())
                {
                    const FVector P=Pending.Pop(EAllowShrinking::No);
                    if(MirrorCarbon.Contains(P)) continue;
                    MirrorCarbon.Add(P);
                    for(auto It=Links.CreateConstKeyIterator(P);It;++It) Pending.Add(It.Value());
                }
            }
            for(uint32 F=0;F<Section.NumTriangles;F++)
            {
                const uint32 K=Section.FirstIndex+3*F;
                const auto A=Corner(Indices[K]),B=Corner(Indices[K+1]),C=Corner(Indices[K+2]);
                const FVector Mid=(A.P+B.P+C.P)/3.;
                const double Width=FMath::Abs(Mid.Y);
                if(Glass)
                {
                    if((Variant==4 || Variant==5) && RearPane)
                        Doors[Mid.Y>0 ? 3 : 2].RearGlass(A,B,C,Base+Slot,Fixed);
                    else if(Variant==6 && FrontPane)
                        Doors[Mid.Y>0 ? 1 : 0].RearGlass(A,B,C,Base+Slot,Fixed);
                    else if(FrontPane || RearPane)
                        Doors[(RearPane ? 2 : 0)+(Mid.Y>0 ? 1 : 0)].WindowFace(A,B,C,Base+Slot);
                    else Fixed.Face(A,B,C,Base+Slot);
                    continue;
                }
                // Identify the authored pads by their full vertex bounds,
                // not their centre: a seat bolster can share the same fabric.
                const double Side=Mid.Y>0 ? 1. : -1.;
                const double MinY=FMath::Min3(A.P.Y*Side,B.P.Y*Side,C.P.Y*Side);
                const double MaxY=FMath::Max3(A.P.Y*Side,B.P.Y*Side,C.P.Y*Side);
                const double MinZ=FMath::Min3(A.P.Z,B.P.Z,C.P.Z);
                const double MaxZ=FMath::Max3(A.P.Z,B.P.Z,C.P.Z);
                // Select complete triangles in the authored mirror bounds,
                // including the stalk, reflective insert and indicator. Some
                // feet cross both the belt cut and the hinge (notably Wharf).
                const auto InMirror=[&](double X0,double X1,double Y0,double Y1,double Z0,double Z1)
                {
                    return MinY>=Y0 && MaxY<=Y1 &&
                        FMath::Min3(A.P.X,B.P.X,C.P.X)>=X0 && FMath::Max3(A.P.X,B.P.X,C.P.X)<=X1 &&
                        MinZ>=ShadyportFleetHeight::Raise(Variant,Z0)-14. &&
                        MaxZ<=ShadyportFleetHeight::Raise(Variant,Z1)-14.;
                };
                const bool Mirror=Part==0 ? (
                    (Variant==1 && Name=="armor" && InMirror(45,63,69,91,93,107)) ||
                    (Variant==2 && (Name=="armor" || Name=="glass" || Name=="lamp") &&
                        InMirror(102,121,76,107,119,146)) ||
                    (Variant==3 && InMirror(131,161,Name=="gasket" ? 132 : 108,157,190,237)) ||
                    (Variant==4 && (Name=="armor" || Name=="rim" || Name=="disc" || Name=="lamp") &&
                        InMirror(71,88,85,120,116,133)) ||
                    (Variant==6 && Name=="carbon" && MirrorCarbon.Contains(A.P)) ||
                    (Variant==6 && (Name=="void" || Name=="aluminium" || Name=="lamp") &&
                        InMirror(34,59,75,118,91,112))) :
                    (Variant==5 && Part==1 && (Name=="gasket" || Name=="rim" || Name=="mirror" || Name=="mark") &&
                        InMirror(72,95,86,121,105,126));
                if(Mirror)
                {
                    const int32 Leaf=Mid.Y>0 ? 1 : 0;
                    ++MirrorFaces[Leaf];
                    Doors[Leaf].Moving.Face(A,B,C,Base+Slot);
                    continue;
                }
                auto Pad=[&](double Y,double Z0,double Z1)
                {
                    return MinY>=Y && MinZ>=ShadyportFleetHeight::Raise(Variant,Z0)-14. &&
                        MaxZ<=ShadyportFleetHeight::Raise(Variant,Z1)-14.;
                };
                // The slatted outlet straddles the original inner cut. Its
                // housing and blades must travel together, even at the dash.
                if((Variant==4 || Variant==5) && (Name=="void" || Name=="rotor") &&
                    Mid.X>36 && Mid.X<52 && MinY>60 && MaxY<69 && Pad(60,99,124))
                {
                    Doors[Mid.Y>0 ? 1 : 0].Moving.Face(A,B,C,Base+Slot);
                    continue;
                }
                const bool Arm=(Name=="fabric" && (
                    (Variant==1 && Pad(54,76,82)) || (Variant==2 && Pad(63,95,102)) ||
                    (Variant==4 && Pad(61,95,102)) || (Variant==5 && Pad(61,86,92)) ||
                    (Variant==6 && Pad(55,61,69)))) ||
                    (Variant==3 && Name=="leather" && Pad(80,162,171));
                const bool Band=(Name=="bluecloth" && MinY>59) ||
                    (Variant==3 && Name=="saddle" && Pad(90,182,187)) ||
                    (Variant==2 && Name=="canvas" && Pad(71,110,114));
                const bool Handle=Name=="rotor" && ((Variant==1 && Pad(60,85,88)) ||
                    (Variant==2 && Pad(70,106,110)) || (Variant==5 && Pad(68,96,99)) ||
                    (Variant==4 && Pad(68,106,109)));
                // CabinRoof duplicates the original exterior for backface
                // shading. Below the glass the new lining replaces it.
                if(Name=="CabinRoof" && MinY>Fits[Variant].Inner-4. &&
                   MaxZ<Doors[0].Belt+6. && Mid.X<Fits[Variant].Front &&
                   Mid.X>(Count==4 ? Fits[Variant].Rear : Fits[Variant].Post)) continue;
                const bool InnerShell=(Variant==1 && Name=="armor" && MinY>62 && MaxY<70.5) ||
                    (Variant==2 && Name=="paint" && MinY>65 && MinZ>Doors[0].Belt-12.);
                // The cabin floor spans both sides of the Regent and the
                // Apex. Cutting it into the leaves leaves long triangular tips.
                if((Variant==5 || Variant==4) && Name=="void" && MaxY<81. &&
                   MinZ>Doors[0].Low && MaxZ<Doors[0].Belt-30.)
                {
                    Fixed.Face(A,B,C,Base+Slot);
                    continue;
                }
                if(Variant==6 && Part==7 && Name=="leather" && MinY>62 && MaxY<74)
                {
                    Doors[0].OriginalCard=Doors[1].OriginalCard=Base+Slot;
                    auto AtSill=[&](FCorner V)
                    {
                        V.P.Z=FMath::Max(V.P.Z,Doors[0].Low);
                        return V;
                    };
                    Route(Doors,Count,Fixed,AtSill(A),AtSill(B),AtSill(C),Base+Slot,false,true);
                    continue;
                }
                if(Variant==6 && (Arm || (Part==7 && Name=="aluminium" && MinY>59 && MaxY<63 && MinZ>60 && MaxZ<65)))
                {
                    // Seat the original pad and latch on the fitted card.
                    const FVector Shift(0,Side*11.1,Arm ? 5. : 3.);
                    auto Raise=[&](FCorner V){V.P+=Shift;return V;};
                    Route(Doors,Count,Fixed,Raise(A),Raise(B),Raise(C),Base+Slot,false,true);
                    continue;
                }
                if(Arm || Band || InnerShell || Handle)
                {
                    Route(Doors,Count,Fixed,A,B,C,Base+Slot,false,true);
                    continue;
                }
                if(Variant==1)
                {
                    const double Z=Mid.Z+14.;
                    if(Mid.X>44 && Mid.X<63 && Width>70 && Z>ShadyportFleetHeight::Raise(1,92.) &&
                        Z<ShadyportFleetHeight::Raise(1,108.) && Name=="CabinRoof") continue;
                    if((Name=="CabinRoof" && MinZ>Doors[0].Belt+4.) || (Mid.X>55 && Z>ShadyportFleetHeight::Raise(1,94.) &&
                        (Name=="paint" || Name=="gasket")))
                    {
                        Fixed.Face(A,B,C,Base+Slot);
                        continue;
                    }
                    if(Name=="disc" && Z<36.) continue;
                }
                // The GT has a second, decorative closed-door outline baked
                // into the body. It crosses the sill and window if left on.
                if(Variant==6 && Part==0 && Paint && MinY>60 && MaxY<80 &&
                   FMath::Min3(A.P.X,B.P.X,C.P.X)<-75 && FMath::Max3(A.P.X,B.P.X,C.P.X)>-54 &&
                   MinZ>79 && MaxZ>99) continue;
                if(Variant==6 && Part==0 && Mid.X>-59 && Mid.X<74 &&
                   ((Name=="void" && Width>77 && Mid.Z>16 && Mid.Z<82) ||
                    (Name=="carbon" && Width>74 && Width<90 && Mid.Z>75 && Mid.Z<81))) continue;
                const bool Flare=Variant==4 && Mid.X<-55 && Width>106. &&
                    Mid.Z<Doors[2].Belt-12. && (Name=="armor" || Name=="rim" || Name=="void");
                if(Interior || Flare) Fixed.Face(A,B,C,Base+Slot);
                else Route(Doors,Count,Fixed,A,B,C,Base+Slot,Paint);
            }
        }
    }
    if(FParse::Param(FCommandLine::Get(),TEXT("DoorAudit")))
        UE_LOG(LogTemp,Display,TEXT("DOOR_MIRRORS model=%d left=%d right=%d"),Variant,MirrorFaces[0],MirrorFaces[1]);
    const int32 Rubber=Materials.Add(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_rubber.M_rubber")));
    const int32 Trim=Materials.Add(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_slate.M_slate")));
    auto Spawn=[&](FSurface& Surface)
    {
        auto* Piece=NewObject<UDynamicMeshComponent>(Body.GetOwner(),NAME_None,RF_Transient);
        Piece->SetupAttachment(&Body);
        Piece->SetRelativeLocation(Surface.Origin);
        Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Piece->SetGenerateOverlapEvents(false);
        Piece->SetCanEverAffectNavigation(false);
        Piece->SetDeferredCollisionUpdatesEnabled(true,false);
        for(int32 I=0;I<Materials.Num();++I) Piece->SetMaterial(I,Materials[I]);
        Piece->SetMesh(MoveTemp(Surface.Mesh));
        Piece->SetVisibility(false);
        Piece->RegisterComponent();
        return Piece;
    };
    for(int32 I=0;I<Count;I++) if(!Doors[I].Moving.Mesh.TriangleCount()) return false;
    for(int32 I=0;I<Count;I++) Doors[I].Finish(Fixed,Rubber,Trim);
    Shell=Spawn(Fixed);
    for(int32 I=0;I<Count;I++)
    {
        Leaves[I]=Spawn(Doors[I].Moving);
    }
    Model=Variant;
    return true;
}

void FShadyportSideDoors::Reset()
{
    if(Mask) for(const FSource& Source:Originals)
        if(auto* C=Source.Component.Get()) C->SetVisibility(Source.WasVisible);
    Originals.Reset();
    if(auto* C=Shell.Get()) C->DestroyComponent();
    Shell.Reset();
    for(auto& Leaf:Leaves)
    {
        if(auto* C=Leaf.Get()) C->DestroyComponent();
        Leaf.Reset();
    }
    Mask=0;
    Model=INDEX_NONE;
}

void FShadyportSideDoors::Update(int32 Variant,const float* Degrees,UStaticMeshComponent* Body,
    UStaticMeshComponent*,const TArray<TObjectPtr<UStaticMeshComponent>>& FleetParts)
{
    if(!Body || !Degrees || Variant<1 || Variant>7){Reset();return;}
    if(Variant==7)
    {
        // Authored scissor leaves are already split at the A pillars.
        // Keep the original outward cant proportional to the lift.
        if(Model!=Variant) Reset();
        Mask=0;
        if(FleetParts.Num()!=8) return;
        Model=Variant;
        for(int32 I=0;I<2;++I)
        {
            const double Lift=FMath::Clamp(Degrees[I],0.f,30.f);
            FleetParts[6+I]->SetRelativeRotation(FRotator(-Lift,(I ? -1. : 1.)*Lift*12./56.,0));
            if(Lift>.01) Mask|=1<<I;
        }
        return;
    }
    if(Model!=Variant || !Shell.IsValid()) Reset();
    for(int32 I=0;I<Originals.Num();++I)
    {
        auto* C=Originals[I].Component.Get();
        if(!C || C->GetStaticMesh().Get()!=Originals[I].Mesh.Get()){Reset();break;}
    }
    int32 Next=0;
    for(int32 I=0;I<4;I++) if(Degrees[I]>.01f && (I<2 || (Variant>=3 && Variant<=5))) Next|=1<<I;
    if(!Next && !Mask) return;
    if(!Shell.IsValid() && !Build(Variant,*Body,FleetParts)){Reset();return;}
    const bool Active=Next!=0;
    if(Active!=(Mask!=0))
    {
        Shell->SetVisibility(Active);
        for(auto& Leaf:Leaves) if(auto* C=Leaf.Get()) C->SetVisibility(Active);
        for(const FSource& Source:Originals) if(auto* C=Source.Component.Get()) C->SetVisibility(!Active && Source.WasVisible);
    }
    for(int32 I=0;I<4;I++) if(auto* C=Leaves[I].Get())
        C->SetRelativeRotation(FRotator(0,(I%2 ? -1. : 1.)*FMath::Clamp(Degrees[I],0.f,30.f),0));
    Mask=Next;
}
