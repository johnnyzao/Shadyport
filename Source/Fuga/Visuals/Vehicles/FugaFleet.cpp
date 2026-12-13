#include "FugaFleet.h"

#include "Components/StaticMeshComponent.h"
#include "Containers/StaticArray.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "StaticMeshAttributes.h"

namespace
{
    enum class EVehicleForm : uint8 { Wedge, Track, Jeep, Pickup, Sedan, Coupe, Touring };
    enum EFinish : uint8 { Paint, Rubber, Trim, Alloy, Glass, White, Red, Amber, Foam, FinishCount };

    struct FSection
    {
        double X, Shoulder, Crown;
    };

    struct FCoachwork
    {
        EVehicleForm Form;
        const TCHAR* Colour;
        double RearAxle, FrontAxle, Tyre, Tread, Sill;
        double RearGlass, RearRoof, FrontRoof, FrontGlass;
        FSection Sections[8];
    };

    // Longitudinal stations run from the rear bumper to the nose. Values are fractions of the envelope.
    const FCoachwork Coachwork[] = {
        {EVehicleForm::Wedge,TEXT("coral"),-.325,.309,33,30,16,-.37,-.185,.015,.235,
            {{-.50,.81,.56},{-.46,.91,.65},{-.32,.997,.72},{-.14,.94,.71},{.12,.88,.69},{.31,.974,.66},{.46,.90,.53},{.50,.80,.42}}},
        {EVehicleForm::Track,TEXT("lime"),-.307,.306,34,32,14,-.33,-.148,.06,.265,
            {{-.50,.84,.59},{-.46,.92,.66},{-.31,.997,.71},{-.12,.92,.64},{.14,.86,.61},{.31,.981,.65},{.46,.89,.53},{.50,.72,.44}}},
        {EVehicleForm::Jeep,TEXT("ochre"),-.303,.304,43,32,34,-.43,-.424,.076,.133,
            {{-.50,.78,.648},{-.45,.85,.67},{-.30,.985,.69},{-.11,.84,.69},{.10,.81,.69},{.30,.985,.65},{.47,.85,.635},{.50,.77,.625}}},
        {EVehicleForm::Pickup,TEXT("blue"),-.320,.320,40,30,29,-.13,-.111,.083,.194,
            {{-.50,.86,.54},{-.46,.94,.55},{-.32,.997,.55},{-.13,.94,.59},{.08,.94,.66},{.32,.995,.70},{.46,.935,.68},{.50,.83,.635}}},
        {EVehicleForm::Sedan,TEXT("sea"),-.303,.318,34,26,19,-.37,-.225,.057,.245,
            {{-.50,.78,.60},{-.46,.91,.67},{-.30,.966,.66},{-.13,.946,.65},{.11,.94,.65},{.32,.976,.62},{.47,.89,.57},{.50,.78,.51}}},
        {EVehicleForm::Coupe,TEXT("red"),-.303,.315,37,29,25,-.425,-.187,.084,.234,
            {{-.50,.83,.61},{-.46,.94,.68},{-.30,.997,.71},{-.12,.95,.69},{.09,.94,.67},{.31,.988,.71},{.47,.93,.67},{.50,.85,.59}}},
        {EVehicleForm::Touring,TEXT("mint"),-.308,.327,39,29,26,-.458,-.39,.093,.233,
            {{-.50,.90,.63},{-.46,.958,.67},{-.31,.997,.68},{-.13,.958,.685},{.10,.951,.69},{.32,.987,.73},{.47,.946,.69},{.50,.89,.64}}},
    };

    class FFleetMesh
    {
    public:
        FFleetMesh(const FugaFleet::FVehicle& InSize,const TCHAR* Colour)
            : Size(InSize), Fields(Description)
        {
            Fields.Register();
            Fields.GetVertexInstanceUVs().SetNumChannels(1);
            const TCHAR* Colours[] = {Colour,TEXT("rubber"),TEXT("slate"),TEXT("steel"),TEXT("pane"),
                TEXT("light"),TEXT("red"),TEXT("amber"),TEXT("foam")};
            for (int32 I=0;I<FinishCount;++I)
            {
                const FString Path=FString::Printf(TEXT("/Game/Fuga/Art/Palette/M_%s.M_%s"),Colours[I],Colours[I]);
                Materials[I]=LoadObject<UMaterialInterface>(nullptr,*Path);
                Slots[I]=FName(*FString::Printf(TEXT("FleetSurface%d"),I));
                Groups[I]=FPolygonGroupID(INDEX_NONE);
            }
        }

        void Triangle(EFinish Finish,FVector A,FVector B,FVector C,FVector NA,FVector NB,FVector NC)
        {
            auto Bounds=[this](FVector P)
            {
                return FVector(FMath::Clamp(P.X,-Size.Length*.5,Size.Length*.5),
                    FMath::Clamp(P.Y,-Size.Width*.5,Size.Width*.5),FMath::Clamp(P.Z,0.,Size.Height));
            };
            A=Bounds(A);
            B=Bounds(B);
            C=Bounds(C);
            const FVector Normal=FVector::CrossProduct(C-A,B-A);
            if (Normal.SizeSquared()<0.000001) return;
            if (FVector::DotProduct(Normal,NA+NB+NC)<0.)
            {
                Swap(B,C);
                Swap(NB,NC);
            }
            if (Groups[Finish]==FPolygonGroupID(INDEX_NONE))
            {
                Groups[Finish]=Description.CreatePolygonGroup();
                Fields.GetPolygonGroupMaterialSlotNames()[Groups[Finish]]=Slots[Finish];
            }
            const FVector Points[]={A,B,C};
            const FVector Normals[]={NA,NB,NC};
            FVertexInstanceID Corners[3];
            for (int32 I=0;I<3;++I)
            {
                const FVertexID Vertex=Description.CreateVertex();
                Fields.GetVertexPositions()[Vertex]=FVector3f(Points[I]);
                const FVertexInstanceID Corner=Description.CreateVertexInstance(Vertex);
                Corners[I]=Corner;
                const FVector N=Normals[I].GetSafeNormal();
                const FVector Ref=FMath::Abs(N.Z)>.9 ? FVector::ForwardVector : FVector::UpVector;
                Fields.GetVertexInstanceNormals()[Corner]=FVector3f(N);
                Fields.GetVertexInstanceTangents()[Corner]=FVector3f(FVector::CrossProduct(Ref,N).GetSafeNormal());
                Fields.GetVertexInstanceBinormalSigns()[Corner]=1;
                Fields.GetVertexInstanceColors()[Corner]=FVector4f(1,1,1,1);
                Fields.GetVertexInstanceUVs().Set(Corner,0,FVector2f(Points[I].X*.01,Points[I].Y*.008+Points[I].Z*.006));
            }
            Description.CreateTriangle(Groups[Finish],Corners);
        }

        void Panel(EFinish Finish,FVector A,FVector B,FVector C,FVector D,FVector Facing)
        {
            auto Normal=[Facing](FVector U,FVector V)
            {
                FVector N=FVector::CrossProduct(U,V).GetSafeNormal();
                return FVector::DotProduct(N,Facing)<0 ? -N : N;
            };
            const FVector First=Normal(B-A,C-A), Second=Normal(C-A,D-A);
            Triangle(Finish,A,B,C,First,First,First);
            Triangle(Finish,A,C,D,Second,Second,Second);
        }

        void Box(EFinish Finish,FVector Center,FVector Extents,FRotator Angle={})
        {
            const FVector X=Angle.RotateVector(FVector(Extents.X*.5,0,0));
            const FVector Y=Angle.RotateVector(FVector(0,Extents.Y*.5,0));
            const FVector Z=Angle.RotateVector(FVector(0,0,Extents.Z*.5));
            for (double S : {-1.,1.})
            {
                Panel(Finish,Center+S*X-Y-Z,Center+S*X+Y-Z,Center+S*X+Y+Z,Center+S*X-Y+Z,S*X);
                Panel(Finish,Center+S*Y-X-Z,Center+S*Y+X-Z,Center+S*Y+X+Z,Center+S*Y-X+Z,S*Y);
                Panel(Finish,Center+S*Z-X-Y,Center+S*Z+X-Y,Center+S*Z+X+Y,Center+S*Z-X+Y,S*Z);
            }
        }

        void Bar(EFinish Finish,FVector A,FVector B,double Width,double Depth)
        {
            Box(Finish,(A+B)*.5,{FVector::Distance(A,B),Width,Depth},(B-A).Rotation());
        }

        UStaticMesh* MakeMesh()
        {
            auto* Mesh=NewObject<UStaticMesh>(GetTransientPackage(),NAME_None,RF_Transient);
            // The fast build renders sections in the order their groups were created.
            for (int32 Group=0;Group<Description.PolygonGroups().Num();++Group)
                for (int32 I=0;I<FinishCount;++I)
                    if (Groups[I]==FPolygonGroupID(Group))
                    {
                        // The runtime fast build skips the editor's UV density calculation.
                        // Both axes of the projected channel use one UV unit per metre.
                        auto& Section=Mesh->GetStaticMaterials().Emplace_GetRef(Materials[I],Slots[I]);
                        Section.UVChannelData=FMeshUVChannelInfo(100.f);
                    }
            UStaticMesh::FBuildMeshDescriptionsParams Params;
            Params.bMarkPackageDirty=false;
            Params.bCommitMeshDescription=false;
            Params.bFastBuild=true;
            Params.bAllowCpuAccess=true;
            return Mesh->BuildFromMeshDescriptions({&Description},Params) ? Mesh : nullptr;
        }

    private:
        const FugaFleet::FVehicle& Size;
        FMeshDescription Description;
        FStaticMeshAttributes Fields;
        FPolygonGroupID Groups[FinishCount];
        FName Slots[FinishCount];
        UMaterialInterface* Materials[FinishCount]{};
    };

    FSection Profile(const FCoachwork& Shape,double X)
    {
        for (int32 I=1;I<UE_ARRAY_COUNT(Shape.Sections);++I)
        {
            const FSection A=Shape.Sections[I-1], B=Shape.Sections[I];
            if (X>B.X) continue;
            const double T=FMath::Clamp((X-A.X)/(B.X-A.X),0.,1.);
            return {X,FMath::Lerp(A.Shoulder,B.Shoulder,T),FMath::Lerp(A.Crown,B.Crown,T)};
        }
        return Shape.Sections[UE_ARRAY_COUNT(Shape.Sections)-1];
    }

    FVector SideAt(const FugaFleet::FVehicle& V,const FCoachwork& S,double X,double Fraction,double Sign)
    {
        const FSection P=Profile(S,X);
        const double Top=P.Crown*V.Height;
        const double Z=FMath::Lerp(S.Sill,Top,Fraction);
        return {X*V.Length,Sign*(P.Shoulder*V.Width*.5*FMath::Lerp(.955,1.,Fraction)+.6),Z};
    }

    void Body(FFleetMesh& Mesh,const FugaFleet::FVehicle& V,const FCoachwork& S)
    {
        constexpr int32 Faces=12;
        const double HalfWidth=V.Width*.5;
        const double Arch=S.Tyre+4.;
        TArray<double> Stations;
        for (int32 I=0;I<=80;++I) Stations.Add(-.5+I/80.);
        for (const FSection& P : S.Sections) Stations.AddUnique(P.X);
        for (double Axle : {S.RearAxle,S.FrontAxle})
            for (int32 I=0;I<=18;++I) Stations.AddUnique(Axle+Arch*FMath::Cos(PI*I/18.)/V.Length);
        Stations.Sort();
        TArray<TStaticArray<FVector,Faces>> Rings;
        for (double X : Stations)
        {
            const FSection ProfileAt=Profile(S,X);
            const double Pos=X*(V.Length-4.);
            const double Z=ProfileAt.Crown*V.Height;
            const double W=ProfileAt.Shoulder*HalfWidth;
            double Low=S.Sill;
            for (double Axle : {S.RearAxle,S.FrontAxle})
            {
                const double Delta=Pos-Axle*V.Length;
                if (FMath::Abs(Delta)<Arch)
                    Low=FMath::Max(Low,S.Tyre+FMath::Sqrt(Arch*Arch-Delta*Delta));
            }
            Low=FMath::Min(Low,Z-7.);
            const double Shoulder=FMath::Max(Low+3.,Z-8.);
            const double Bead=FMath::Lerp(Low,Shoulder,.77);
            Rings.Emplace(FVector(Pos,0,Z),FVector(Pos,W*.58,Z-1.6),FVector(Pos,W*.89,Z-3.8),
                FVector(Pos,W*.988,Shoulder),FVector(Pos,W,Bead),FVector(Pos,W*.941,Low),
                FVector(Pos,0,Low-1.),FVector(Pos,-W*.941,Low),FVector(Pos,-W,Bead),
                FVector(Pos,-W*.988,Shoulder),FVector(Pos,-W*.89,Z-3.8),FVector(Pos,-W*.58,Z-1.6));
        }
        auto Normal=[&Rings](int32 I,int32 J)
        {
            const FVector X=Rings[FMath::Min(I+1,Rings.Num()-1)][J]-Rings[FMath::Max(I-1,0)][J];
            const FVector YZ=Rings[I][(J+1)%Faces]-Rings[I][(J+Faces-1)%Faces];
            return FVector::CrossProduct(X,YZ).GetSafeNormal();
        };
        for (int32 I=0;I+1<Rings.Num();++I)
            for (int32 J=0;J<Faces;++J)
            {
                const int32 K=(J+1)%Faces;
                const EFinish Finish=(J==5 || J==6) ? Rubber : Paint;
                const FVector A=Rings[I][J], B=Rings[I+1][J], C=Rings[I+1][K], D=Rings[I][K];
                Mesh.Triangle(Finish,A,B,C,Normal(I,J),Normal(I+1,J),Normal(I+1,K));
                Mesh.Triangle(Finish,A,C,D,Normal(I,J),Normal(I+1,K),Normal(I,K));
            }
        for (int32 I : {0,Rings.Num()-1})
        {
            const FVector N=I ? FVector::ForwardVector : -FVector::ForwardVector;
            const FVector Center=(Rings[I][0]+Rings[I][6])*.5;
            for (int32 J=0;J<Faces;++J)
                Mesh.Triangle(Paint,Center,Rings[I][J],Rings[I][(J+1)%Faces],N,N,N);
        }
        Mesh.Box(Rubber,{0,0,S.Sill+2},{V.Length*.86,V.Width*.61,8});
    }

    void Cabin(FFleetMesh& Mesh,const FugaFleet::FVehicle& V,const FCoachwork& S)
    {
        const bool bBox=S.Form==EVehicleForm::Jeep || S.Form==EVehicleForm::Touring || S.Form==EVehicleForm::Pickup;
        const auto Base=[&](double X)
        {
            const FSection P=Profile(S,X);
            return FVector(X*V.Length,P.Shoulder*V.Width*(bBox ? .444 : .425),P.Crown*V.Height-4.2);
        };
        const FVector RearBase=Base(S.RearGlass), FrontBase=Base(S.FrontGlass);
        const FVector RearRoof(S.RearRoof*V.Length,V.Width*(bBox ? .381 : .301),V.Height-4.5);
        const FVector FrontRoof(S.FrontRoof*V.Length,V.Width*(bBox ? .36 : .32),V.Height-4.5);
        const auto Flip=[](FVector P,double Sign) { return FVector(P.X,Sign*P.Y,P.Z); };
        const auto RoofEnd=[](FVector P) { return FVector(P.X,P.Y*.51,P.Z+4.); };
        const FVector R=RoofEnd(RearRoof), F=RoofEnd(FrontRoof);
        for (double Sign : {-1.,1.})
        {
            const EFinish RoofColour=S.Form==EVehicleForm::Jeep ? Trim : Paint;
            Mesh.Panel(RoofColour,Flip(RearRoof,Sign),Flip(FrontRoof,Sign),Flip(F,Sign),Flip(R,Sign),FVector::UpVector);
            Mesh.Panel(RoofColour,Flip(R,Sign),Flip(F,Sign),{F.X,0,V.Height},{R.X,0,V.Height},FVector::UpVector);
            const FVector Side(0,Sign,0);
            const FVector A=Flip(RearBase,Sign), B=Flip(FrontBase,Sign);
            const FVector C=Flip(FrontRoof,Sign), D=Flip(RearRoof,Sign);
            const auto Surface=[&](double U,double H)
            {
                // The corner pillars lean along the long screen rakes on each model.
                const double RearOffset=FMath::Max(0.,D.X-A.X), FrontOffset=FMath::Max(0.,B.X-C.X);
                const double Span=B.X-A.X;
                const FVector Bottom=Flip(Base(FMath::Lerp(S.RearGlass,S.FrontGlass,U)),Sign);
                const double TopT=FMath::Clamp((U*Span-RearOffset)/(Span-RearOffset-FrontOffset),0.,1.);
                const FVector Top=FMath::Lerp(D,C,TopT);
                return FMath::Lerp(Bottom,Top,H);
            };
            TArray<double> Columns={0.,.042,.965,1.};
            if (S.Form==EVehicleForm::Wedge || S.Form==EVehicleForm::Track)
                Columns.Append({.287,.336});
            else if (S.Form==EVehicleForm::Touring || S.Form==EVehicleForm::Jeep)
                Columns.Append({.25,.285,.58,.61});
            else
                Columns.Append({.50,.546});
            Columns.Sort();
            for (int32 I=0;I+1<Columns.Num();++I)
            {
                const double U=Columns[I], W=Columns[I+1];
                Mesh.Panel(Trim,Surface(U,0),Surface(W,0),Surface(W,.10),Surface(U,.10),Side);
                const EFinish Pillar=(I==0 || I%2==0) ? Trim : Glass;
                Mesh.Panel(Pillar,Surface(U,.10),Surface(W,.10),Surface(W,.91),Surface(U,.91),Side);
                Mesh.Panel(Paint,Surface(U,.91),Surface(W,.91),Surface(W,1.),Surface(U,1.),Side);
            }
        }
        for (bool bFront : {false,true})
        {
            const FVector Bottom=bFront ? FrontBase : RearBase;
            const FVector Top=bFront ? FrontRoof : RearRoof;
            const FVector Nose(bFront ? 1. : -1.,0,.45);
            const auto At=[&](double X,double Y)
            {
                FVector Point=FMath::Lerp(Bottom,Top,X);
                Point.Y*=Y;
                Point.Z+=X*4.*(1.-FMath::Square(Y));
                return Point;
            };
            for (double Sign : {-1.,1.})
            {
                for (int32 I=0;I<4;++I)
                {
                    const double U=.91*I/4.*Sign, W=.91*(I+1)/4.*Sign;
                    Mesh.Panel(Glass,At(.075,U),At(.075,W),At(.943,W),At(.943,U),Nose);
                    Mesh.Panel(Paint,At(.943,U),At(.943,W),At(1.,W),At(1.,U),Nose);
                    Mesh.Panel(Trim,At(0,U),At(0,W),At(.075,W),At(.075,U),Nose);
                }
                Mesh.Panel(Paint,At(0,.91*Sign),At(0,Sign),At(1.,Sign),At(1.,.91*Sign),Nose);
            }
        }
    }

    struct FRadial { double Radius,Axial; };

    void Revolve(FFleetMesh& Mesh,EFinish Finish,FVector Center,double Side,TArrayView<const FRadial> Profile,int32 Count)
    {
        for (int32 I=0;I+1<Profile.Num();++I)
        {
            const FRadial A=Profile[I], B=Profile[I+1];
            const auto NormalAt=[&](int32 J,int32 K)
            {
                const FRadial Prev=Profile[FMath::Max(J-1,0)], Next=Profile[FMath::Min(J+1,Profile.Num()-1)];
                const double T=2.*PI*K/Count;
                return FVector(FMath::Cos(T)*(Next.Axial-Prev.Axial),Side*(Prev.Radius-Next.Radius),
                    FMath::Sin(T)*(Next.Axial-Prev.Axial)).GetSafeNormal();
            };
            const auto Point=[&](FRadial R,int32 K)
            {
                const double T=2.*PI*K/Count;
                return Center+FVector(R.Radius*FMath::Cos(T),Side*R.Axial,R.Radius*FMath::Sin(T));
            };
            for (int32 J=0;J<Count;++J)
            {
                const FVector P=Point(A,J), Q=Point(A,J+1), R=Point(B,J+1), T=Point(B,J);
                Mesh.Triangle(Finish,P,Q,R,NormalAt(I,J),NormalAt(I,J+1),NormalAt(I+1,J+1));
                Mesh.Triangle(Finish,P,R,T,NormalAt(I,J),NormalAt(I+1,J+1),NormalAt(I+1,J));
            }
        }
    }

    void Wheel(FFleetMesh& Mesh,const FugaFleet::FVehicle& V,const FCoachwork& S,double Axle,double Sign)
    {
        const bool bOffRoad=S.Form==EVehicleForm::Jeep || S.Form==EVehicleForm::Pickup;
        const double R=S.Tyre;
        const double O=S.Tread*.5;
        const double Rim=R*(bOffRoad ? .59 : .75);
        const FVector Center(Axle*V.Length,Sign*(V.Width*.5-O-.95),R);
        const FRadial RubberProfile[]={{Rim,-O+2},{R*.79,-O+.15},{R*.91,-O+.5},{R*.975,-O+3.4},{R,-O+6},
            {R,O-6},{R*.975,O-3.4},{R*.91,O-.5},{R*.79,O},{Rim,O-1}};
        Revolve(Mesh,Rubber,Center,Sign,RubberProfile,48);
        const FRadial InnerBarrel[]={{0.,-O+2},{Rim,-O+2}};
        Revolve(Mesh,Trim,Center,Sign,InnerBarrel,48);
        const FRadial RimProfile[]={{0.,O-5},{Rim*.75,O-5},{Rim*.88,O-4},{Rim*.93,O-1},{Rim,O-.4},{Rim*1.04,O-1},{Rim*1.045,O-3}};
        // The rim face is reached from the inner dish in order to face the exterior.
        FRadial OuterRim[UE_ARRAY_COUNT(RimProfile)];
        for (int32 I=0;I<UE_ARRAY_COUNT(RimProfile);++I) OuterRim[I]=RimProfile[UE_ARRAY_COUNT(RimProfile)-1-I];
        Revolve(Mesh,Alloy,Center,Sign,OuterRim,48);
        const FRadial Rotor[]={{Rim*.70,O-3.8},{0.,O-3.8}};
        Revolve(Mesh,Trim,Center,Sign,Rotor,40);
        const FRadial Hub[]={{Rim*.26,O-2.7},{Rim*.24,O+.32},{Rim*.19,O+.54},{0.,O+.54}};
        Revolve(Mesh,Alloy,Center,Sign,Hub,32);
        const int32 Spokes=(S.Form==EVehicleForm::Track || S.Form==EVehicleForm::Touring) ? 10 : bOffRoad ? 6 : 5;
        for (int32 I=0;I<Spokes;++I)
        {
            const double T=2.*PI*I/Spokes+.17;
            const FVector Dir(FMath::Cos(T),0,FMath::Sin(T)), Across(-Dir.Z,0,Dir.X);
            const FVector Low=Center+Rim*.23*Dir+FVector(0,Sign*(O-.2),0);
            const FVector High=Center+Rim*.92*Dir+FVector(0,Sign*(O-1.6),0);
            Mesh.Panel(Alloy,Low-Across*Rim*.087,High-Across*Rim*.033,High+Across*Rim*.12,
                Low+Across*Rim*.087,FVector(0,Sign,0));
        }
        for (int32 I=0;I<5;++I)
        {
            const double T=2.*PI*I/5.;
            Mesh.Box(Trim,Center+FVector(Rim*.12*FMath::Cos(T),Sign*(O+.59),Rim*.12*FMath::Sin(T)),{1.7,.45,1.7});
        }
        if (bOffRoad)
            for (int32 I=0;I<32;++I)
            {
                const double T=360.*I/32.;
                const FRotator Rotation(T,0,0);
                const double Stagger=I%2 ? 1. : -1.;
                const FVector Lug=Center+Rotation.RotateVector(FVector(0,0,R-.9));
                Mesh.Box(Trim,Lug+FVector(0,Stagger*O*.38,0),{4.,O*1.01,1.75},Rotation);
            }
    }


    void Fascia(FFleetMesh& Mesh,const FugaFleet::FVehicle& V,const FCoachwork& S)
    {
        const bool bSport=S.Form==EVehicleForm::Wedge || S.Form==EVehicleForm::Track;
        const bool bUtility=S.Form==EVehicleForm::Jeep || S.Form==EVehicleForm::Pickup;
        const double W=V.Width;
        const double F=V.Length*.5;
        const double D=V.Height;
        const double Nose=Profile(S,.50).Crown*D;
        const double Tail=Profile(S,-.50).Crown*D;
        const double Z=Nose-(bSport ? 15. : 21.);
        const FVector Front(1,0,0), Back(-1,0,0);
        auto Plate=[&](EFinish M,double X,double Outer,double Inner,double Height,double Thickness,double Slope,FVector Normal)
        {
            Mesh.Panel(M,{X,Inner,Height},{X,Outer,Height+Slope},
                {X,Outer,Height+Slope+Thickness},{X,Inner,Height+Thickness},Normal);
        };
        for (double Sign : {-1.,1.})
        {
            const double Width=Sign*W;
            const double Outside=Width*(bSport ? .349 : .387);
            const double Inside=Width*(bUtility ? .264 : .239);
            const double Slope=bUtility ? 1. : bSport ? 5. : 3.8;
            Plate(Trim,F-1.10,Outside,Inside,Z+4.,11.5,Slope,Front);
            Plate(White,F-.38,Outside-Sign*2.,Inside+Sign*2.,Z+7.,bUtility ? 4.8 : 3.1,Slope,Front);
            Plate(Amber,F-.28,Outside-Sign*2.,Outside-Sign*7.,Z+3.1,2.1,Slope,Front);
            if (S.Form==EVehicleForm::Touring || S.Form==EVehicleForm::Pickup)
                Plate(White,F-.27,Outside-Sign*1.1,Inside+Sign*2.9,Z+15.2,1.9,Slope,Front);
            if (S.Form==EVehicleForm::Jeep)
            {
                // The lamp axis is X. The radial wheel helper uses Y, so form a small lens directly.
                const FVector Center(F-.25,Width*.31,Nose-11.);
                for (int32 I=0;I<24;++I)
                {
                    const double A=2.*PI*I/24., B=2.*PI*(I+1)/24.;
                    const double Radius=6.7;
                    Mesh.Triangle(White,Center,Center+FVector(0,Radius*FMath::Cos(A),Radius*FMath::Sin(A)),
                        Center+FVector(0,Radius*FMath::Cos(B),Radius*FMath::Sin(B)),Front,Front,Front);
                }
            }
            const double TailZ=Tail-(bUtility ? 25. : 14.);
            const double OuterTail=Width*(bSport ? .355 : .40);
            const double InnerTail=Width*(bUtility ? .327 : .172);
            Plate(Trim,-F+1.25,OuterTail,InnerTail,TailZ-1.,bUtility ? 19. : 9.,0.,Back);
            Plate(Red,-F+.36,OuterTail-Sign*1.3,InnerTail+Sign*1.3,TailZ+1.,bUtility ? 15.1 : 3.6,0.,Back);
            Plate(Amber,-F+.24,OuterTail-Sign*1.8,bUtility ? InnerTail+Sign*1.5 : OuterTail-Sign*11.,
                TailZ-1.,2.2,0.,Back);
            if (!bUtility)
                Plate(Red,-F+.23,Width*.28,Width*.345,TailZ+6.6,1.5,0.,Back);
            if (bSport || S.Form==EVehicleForm::Sedan || S.Form==EVehicleForm::Coupe)
            {
                const double Pipe=Width*(bSport ? .25 : .31);
                Mesh.Box(Alloy,{-F+1.5,Pipe,S.Sill+7},{2.5,15,7});
                Mesh.Box(Rubber,{-F+.18,Pipe,S.Sill+7},{.3,11,4.2});
            }
        }
        const double GrilleHalf=W*(bSport ? .24 : bUtility ? .23 : .227);
        const double GrilleTop=bSport ? Z-1. : Nose-6.5;
        const double GrilleFloor=bSport ? S.Sill+5. : S.Sill+13.5;
        Mesh.Panel(Rubber,{F-1.22,-GrilleHalf*.83,GrilleFloor},{F-1.22,GrilleHalf*.83,GrilleFloor},
            {F-1.22,GrilleHalf,GrilleTop},{F-1.22,-GrilleHalf,GrilleTop},Front);
        if (S.Form==EVehicleForm::Touring || S.Form==EVehicleForm::Coupe || S.Form==EVehicleForm::Jeep)
        {
            const int32 Count=S.Form==EVehicleForm::Jeep ? 7 : S.Form==EVehicleForm::Touring ? 15 : 11;
            for (int32 I=0;I<Count;++I)
            {
                const double Y=GrilleHalf*1.58*(I+.5)/Count-GrilleHalf*.79;
                Mesh.Box(I==Count/2 && S.Form!=EVehicleForm::Jeep ? Paint : Alloy,
                    {F-.85,Y,(GrilleTop+GrilleFloor)*.5},{.6,S.Form==EVehicleForm::Jeep ? 2.8 : 1.55,GrilleTop-GrilleFloor-2.});
            }
        }
        else
        {
            const int32 Strips=bSport ? 3 : S.Form==EVehicleForm::Pickup ? 5 : 6;
            for (int32 I=1;I<=Strips;++I)
                Mesh.Box(I==2 && !bSport ? Alloy : Trim,{F-.8,0,FMath::Lerp(GrilleFloor,GrilleTop,I/(Strips+1.))},
                    {.6,GrilleHalf*1.64,bSport ? .75 : 1.1});
        }
        if (bSport || bUtility)
            Mesh.Box(bUtility ? Alloy : Trim,{F-3.,0,S.Sill+1.8},{6,W*(bUtility ? .67 : .76),3.6});
        Mesh.Box(Trim,{-F+1.1,0,Tail-19.},{1.4,W*.22,10});
        Mesh.Box(Foam,{-F+.18,0,Tail-19.},{.3,W*.17,5.7});
    }

    void TrimDetails(FFleetMesh& Mesh,const FugaFleet::FVehicle& V,const FCoachwork& S)
    {
        const bool bSport=S.Form==EVehicleForm::Wedge || S.Form==EVehicleForm::Track;
        const bool bUtility=S.Form==EVehicleForm::Jeep || S.Form==EVehicleForm::Pickup;
        for (double Sign : {-1.,1.})
        {
            const double Side=V.Width*.5*Sign;
            const FVector SideNormal(0,Sign,0);
            const FVector Mirror=SideAt(V,S,S.FrontGlass-.04,1.,Sign)+FVector(0,Sign*6.,8.);
            Mesh.Bar(Trim,Mirror-FVector(3,Sign*17.,12.),Mirror,4.,3.6);
            Mesh.Box(Paint,Mirror,{16,13,7},FRotator(-5,Sign*11,0));
            Mesh.Box(Alloy,Mirror-FVector(7.5,0,0),{1.3,9.7,4.7},FRotator(-5,Sign*11,0));
            const double Rear=S.RearAxle+(S.Tyre+10.)/V.Length;
            const double Front=S.FrontAxle-(S.Tyre+10.)/V.Length;
            Mesh.Bar(Trim,SideAt(V,S,Rear,.10,Sign),SideAt(V,S,Front,.10,Sign),bUtility ? 7. : 2.5,bUtility ? 6. : 3.6);
            const auto PlaceHandle=[&](double X)
            {
                const FVector At=SideAt(V,S,X,.77,Sign);
                Mesh.Box(Trim,At,{12.,1.8,2.1});
            };
            if (!bSport) PlaceHandle(-.143);
            PlaceHandle(bSport ? -.02 : .082);
            const auto PanelLine=[&](double X)
            {
                const FVector Top=SideAt(V,S,X,.93,Sign), Bottom=SideAt(V,S,X-.011,.17,Sign);
                Mesh.Bar(Trim,Top,Bottom,.83,.66);
            };
            if (!bSport) PanelLine(-.03);
            PanelLine(Front-.013);
            if (bSport)
            {
                const double X=S.Form==EVehicleForm::Track ? -.153 : -.20;
                const FVector A=SideAt(V,S,X-.021,.44,Sign), B=SideAt(V,S,X+.125,.63,Sign);
                const FVector C=SideAt(V,S,X+.098,.34,Sign), D=SideAt(V,S,X-.012,.30,Sign);
                Mesh.Panel(Trim,A+SideNormal,B+SideNormal,C+SideNormal,D+SideNormal,SideNormal);
            }
            if (bUtility || S.Form==EVehicleForm::Touring)
            {
                for (double Axle : {S.RearAxle,S.FrontAxle})
                {
                    const double Radius=S.Tyre+4.5;
                    const auto ArchAt=[&](double Angle,double Shift)
                    {
                        const double X=Axle+(Radius+Shift)*FMath::Cos(Angle)/V.Length;
                        const FSection P=Profile(S,X);
                        return FVector(X*V.Length,Sign*(P.Shoulder*V.Width*.5+.4),S.Tyre+(Radius+Shift)*FMath::Sin(Angle));
                    };
                    for (int32 I=0;I<19;++I)
                    {
                        const double A=PI*I/19., B=PI*(I+1)/19.;
                        Mesh.Panel(Trim,ArchAt(A,0),ArchAt(B,0),ArchAt(B,3.8),ArchAt(A,3.8),SideNormal);
                    }
                }
            }
            if (S.Form==EVehicleForm::Touring || S.Form==EVehicleForm::Jeep)
            {
                const double RoofY=Side*.615;
                Mesh.Bar(Alloy,{(S.RearRoof+.036)*V.Length,RoofY,V.Height-2.},{(S.FrontRoof-.027)*V.Length,RoofY,V.Height-2.},3,2.9);
                for (double X : {S.RearRoof+.04,S.FrontRoof-.031})
                    Mesh.Box(Trim,{X*V.Length,RoofY,V.Height-4.8},{8,6,5});
            }
        }
        if (S.Form==EVehicleForm::Pickup)
        {
            const double X=-V.Length*.315, Width=V.Width;
            const double Z=V.Height*.56;
            // Low, ribbed liner between separate rails leaves the bed open to view.
            Mesh.Box(Trim,{X,0,Z},{V.Length*.324,Width*.73,2.4});
            for (int32 I=-5;I<=5;++I)
                Mesh.Box(Rubber,{X,I*Width*.059,Z+1.6},{V.Length*.303,2.4,1.3});
            for (double Sign : {-1.,1.})
            {
                Mesh.Box(Paint,{X,Sign*Width*.359,Z+16.3},{V.Length*.338,Width*.098,30});
                Mesh.Box(Trim,{X,Sign*Width*.36,Z+31.7},{V.Length*.336,Width*.096,2.5});
                Mesh.Box(Trim,{X,Sign*Width*.31,Z+7.7},{46,12,16});
            }
            Mesh.Box(Paint,{-V.Length*.481,0,Z+15.1},{15,Width*.72,25});
            Mesh.Box(Trim,{-V.Length*.481,0,Z+28.6},{16,Width*.72,3});
            Mesh.Box(Paint,{-V.Length*.148,0,Z+13.3},{12,Width*.72,24});
        }
        if (bSport)
        {
            const double WingX=-V.Length*.402;
            const double Deck=Profile(S,-.40).Crown*V.Height;
            if (S.Form==EVehicleForm::Track)
            {
                for (double Sign : {-1.,1.})
                {
                    Mesh.Bar(Trim,{WingX+7.,Sign*V.Width*.29,Deck-2.},{WingX-3.,Sign*V.Width*.29,Deck+27.},4.6,8.6);
                    Mesh.Box(Paint,{WingX-3.,Sign*V.Width*.439,Deck+26.},{26,2.6,13},FRotator(7,0,0));
                }
                Mesh.Box(Trim,{WingX-3.,0,Deck+28.},{25,V.Width*.875,4.1},FRotator(7,0,0));
            }
            else Mesh.Box(Paint,{WingX-18.,0,Deck+1.6},{18,V.Width*.76,4},FRotator(12,0,0));
            for (double Sign : {-1.,1.})
            {
                const double X=V.Length*.321, Y=Sign*V.Width*.233;
                const double Z=Profile(S,.321).Crown*V.Height-1.2;
                Mesh.Box(Trim,{X,Y,Z},{27,9,1.6},FRotator(-8,Sign*7,0));
                for (int32 I=-1;I<=1;++I)
                    Mesh.Box(Alloy,{X+I*6.,Y,Z+1.1},{1.1,8.5,.9},FRotator(-8,Sign*7,0));
            }
        }
    }
}

const TArray<FugaFleet::FVehicle>& FugaFleet::Catalog()
{
    static const TArray<FVehicle> Vehicles={
        {TEXT("Faísca"),TEXT("Supercarro / V12"),TEXT("Estrada do Cabo"),461,197,116},
        {TEXT("Vértice"),TEXT("Supercarro / Pista"),TEXT("Circuito da Enseada"),472,202,119},
        {TEXT("Cabra-Montez"),TEXT("Jipe / 4×4"),TEXT("Serra do Farol"),442,192,191},
        {TEXT("Estiva"),TEXT("Pickup / Cabine dupla"),TEXT("Docas da Baía"),555,207,184},
        {TEXT("Linha d’Água"),TEXT("Berlina / Executivo"),TEXT("Avenida Marginal"),487,188,144},
        {TEXT("Alísio"),TEXT("SUV coupé / GT"),TEXT("Estrada da Cornija"),499,201,170},
        {TEXT("Quebra-Mar"),TEXT("SUV grande / Sete lugares"),TEXT("Porto da Enseada"),522,202,183},
    };
    return Vehicles;
}

void FugaFleet::Build(AActor* Owner,int32 Index)
{
    const TArray<FVehicle>& Vehicles=Catalog();
    if (!IsValid(Owner) || !Owner->GetRootComponent() || !Vehicles.IsValidIndex(Index)) return;
    static TWeakObjectPtr<UStaticMesh> Cache[UE_ARRAY_COUNT(Coachwork)];
    UStaticMesh* Asset=Cache[Index].Get();
    if (!Asset)
    {
        const FVehicle& V=Vehicles[Index];
        const FCoachwork& S=Coachwork[Index];
        FFleetMesh Model(V,S.Colour);
        Body(Model,V,S);
        Cabin(Model,V,S);
        for (double Sign : {-1.,1.})
            for (double Axle : {S.RearAxle,S.FrontAxle}) Wheel(Model,V,S,Axle,Sign);
        Fascia(Model,V,S);
        TrimDetails(Model,V,S);
        Asset=Model.MakeMesh();
        if (!Asset) return;
        Cache[Index]=Asset;
    }
    auto* Component=NewObject<UStaticMeshComponent>(Owner);
    Component->SetupAttachment(Owner->GetRootComponent());
    Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Component->SetStaticMesh(Asset);
    Owner->AddInstanceComponent(Component);
    Component->RegisterComponent();
}

