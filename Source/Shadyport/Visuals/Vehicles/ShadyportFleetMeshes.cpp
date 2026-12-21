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
        if (Slot==TEXT("rim") || Slot==TEXT("mark") || Slot==TEXT("aluminium") || Slot==TEXT("disc") || Slot==TEXT("rotor"))
            return TEXT("steel");
        if (Slot==TEXT("ply") || Slot==TEXT("wood") || Slot==TEXT("saddle")) return TEXT("timber");
        if (Slot==TEXT("liner") || Slot==TEXT("thread")) return TEXT("foam");
        if (Slot==TEXT("CabinSeal") || Slot==TEXT("CabinRoof") || Slot==TEXT("rubber") || Slot==TEXT("void") || Slot==TEXT("gasket") || Slot==TEXT("onyx")) return TEXT("rubber");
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

    // Midpoints of the seals between the glass islands in each FVC, in cm.
    // Apex shares the glass slot with its headlamps. Other cars use
    // "window" for the cabin and "glass" for lenses, mirrors or roof trim.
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
            if (Model=="urus") return P.X < -100.f ? (P.Y<0 ? 64 : 128) : 1;
        }
        const bool SUV=Model=="apex";
        if (SUV ? (Slot!="glass" || P.Z<110.f) : Slot!="window") return 0;
        if (Model=="tide")
        {
            // The Tidal's side windows taper inwards towards the roof.
            // Follow the sloping seals in the unraised, floor-relative FVC.
            if (P.X < -90.f) return 2;
            // The body origin is 13.25 cm above the road, stored in the FVC part offset.
            if (FMath::Abs(P.Y)+.5f*(P.Z+13.25f) < 116.4f) return 1;
            return P.Y<0.f ? 4 : 8;
        }
        const float Edge=Model=="bica" ? 60.f : Model=="wharf" ? 69.f :
                         Model=="thunder" ? 87.f : SUV ? 73.5f : 74.f;
        if (FMath::Abs(P.Y)<Edge) return P.X>0.f ? 1 : 2;
        const uint8 Side=P.Y<0.f ? 4 : 8;
        if (SUV && P.X<-125.f) return Side<<4;
        if ((SUV && P.X<-28.f) || (Model=="thunder" && P.X<54.5f) ||
            (Model=="bica" && P.X<-65.f)) return Side<<2;
        return Side;
    }

    // Fold the painted belt-line deck into the footwell before height scaling.
    // Use body coordinates (cm) so adjacent faces share the same displacement
    // even when panel cuts change the triangle order. Leave both pillars intact.
    bool RecessApexDeck(FVector3f* P,FVector3f* N)
    {
        bool Changed=false;
        for (int32 I=0;I<3;++I)
        {
            auto& V=P[I];
            const float Y=FMath::Abs(V.Y);
            if (V.X>100.f || V.X<-210.f || Y>80.f || V.Z<115.f || V.Z>131.f) continue;
            V.Z=Y>69.f ? 110.f : 59.f;
            Changed=true;
        }
        if (!Changed) return false;
        // The FVC winding is corrected before this edit.
        N[0]=N[1]=N[2]=FVector3f::CrossProduct(P[2]-P[0],P[1]-P[0]).GetSafeNormal();
        return true;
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

    // The Regent exporter appends its interior after exterior details in
    // each Trim slot. Select only these ranges, leaving out the wipers and
    // fitting the liner below the SUV roof. Also used for server queries.
    bool FitApexCabin(ShadyportFleetMeshes::FGeometry& Body)
    {
        TArray<ShadyportFleetMeshes::FPart> Parts;
        if (!ShadyportFleetMeshes::Load(TEXT("regent"),TEXT("foam"),Parts)) return false;
        const auto* Trim=Parts.FindByPredicate([](const auto& Part){return Part.Name=="Trim";});
        if (!Trim) return false;
        const auto& Source=*Trim->Geometry;
        // The exterior roof and pillars are single-sided. Line the same
        // contours on the inside, without adding any faces to a window.
        const int32 Exterior=Body.Faces.Num();
        for (int32 Face=0;Face<Exterior;++Face)
        {
            const int32 I=3*Face;
            if (Body.Glazing[Face]) continue;
            const auto Mid=(Body.Points[I]+Body.Points[I+1]+Body.Points[I+2])/3.f;
            if (Mid.Z<117.f || Mid.X>110.f || Mid.X<-221.f || FMath::Abs(Mid.Y)>94.f) continue;
            const FVector3f P[]={Body.Points[I],Body.Points[I+2],Body.Points[I+1]};
            const FVector3f N[]={-Body.Normals[I],-Body.Normals[I+2],-Body.Normals[I+1]};
            if (!AppendFace(Body,P,N,false,0)) return false;
        }
        Body.Sections.Add({FName(TEXT("CabinRoof")),Body.Points.Num()});
        struct FTrimRange { FName Slot; int32 TailFaces; };
        const FTrimRange Ranges[]={
            {"void",852},{"fabric",4504},{"gasket",1492},{"armor",792},{"bluecloth",900},
            {"rotor",2708},{"thread",816},{"brake",300},{"wood",132},{"disc",548},
            {"plate",1116},{"rim",190},{"leather",166},{"screen",60},{"lamp",140},
            {"mark",600},{"glass",60}
        };
        for (const auto& Range:Ranges)
        {
            const auto* Section=Source.Sections.FindByPredicate(
                [&Range](const auto& S){return S.Slot==Range.Slot;});
            if (!Section) return false;
            const int32 First=Section->End-3*Range.TailFaces;
            if (First<0) return false;
            for (int32 Face=0;Face<Range.TailFaces;++Face)
            {
                if (Range.Slot=="gasket" && Face>=1380) continue;
                const bool Headliner=Range.Slot=="fabric" && Face>=60 && Face<120;
                const int32 Index=First+Face*3;
                FVector3f P[3];
                for (int32 I=0;I<3;++I)
                {
                    P[I]=Source.Points[Index+I];
                    // Align the headrests behind the SUV's seated occupants,
                    // keeping the dashboard just under the windscreen.
                    P[I].X+=FMath::Clamp((95.f-P[I].X)*.12f,0.f,12.f);
                    if (Headliner)
                    {
                        P[I].Z=154.f+(P[I].Z-145.f)*3.2f;
                        P[I].X+=9.f;
                    }
                    else
                    {
                        // Set instruments below the forward sight line while
                        // keeping the rear-view mirror up at the header.
                        const float Dash=P[I].Z<132.f ? FMath::Clamp((P[I].X-48.f)/25.f,0.f,1.f) : 0.f;
                        P[I].Z+=10.f-13.f*Dash;
                    }
                }
                if (!AppendFace(Body,P,Source.Normals.GetData()+Index,false,0)) return false;
            }
            Body.Sections.Add({Range.Slot,Body.Points.Num()});
        }
        return true;
    }

    // Each side of the Regent arrives as a single triangle fan. Its B
    // pillar runs from X=-25.5 at the sill to -27.9 at the roof (FVC cm).
    // Split at the centre of the trim, sharing the same intersections on
    // both sides so a broken pane never leaves a sliver on its neighbour.
    bool SplitRegentSide(ShadyportFleetMeshes::FGeometry& Geometry,const FVector3f* P,
                          const FVector3f* N,uint8 Side)
    {
        float Distance[3];
        for (int32 I=0;I<3;++I)
            Distance[I]=P[I].X+25.5f+(P[I].Z-110.3f)*(2.4f/36.8f);
        for (int32 Rear=0;Rear<2;++Rear)
        {
            FVector3f V[4],Normals[4];
            int32 Count=0;
            for (int32 I=0;I<3;++I)
            {
                const int32 J=(I+1)%3;
                if (Rear ? Distance[I]<=0.f : Distance[I]>=0.f)
                {
                    V[Count]=P[I];
                    Normals[Count++]=N[I];
                }
                if (Distance[I]*Distance[J]>=0.f) continue;
                const int32 A=Distance[I]<0.f ? I : J, B=A==I ? J : I;
                const float T=Distance[A]/(Distance[A]-Distance[B]);
                V[Count]=FMath::Lerp(P[A],P[B],T);
                Normals[Count++]=FMath::Lerp(N[A],N[B],T).GetSafeNormal();
            }
            for (int32 I=2;I<Count;++I)
            {
                const FVector3f Corners[]={V[0],V[I-1],V[I]};
                const FVector3f Directions[]={Normals[0],Normals[I-1],Normals[I]};
                if (!AppendFace(Geometry,Corners,Directions,true,Rear ? uint8(Side<<2) : Side)) return false;
            }
        }
        return true;
    }

    // Authored face ranges within each Trim material, before degenerate faces
    // are removed. The GT exporter puts the steering assembly on the right.
    FVector3f GarageGTOffset(FName Slot,uint32 Face,uint32 Total)
    {
        if ((Slot=="Bay12d7bd" && Total==280 && Face>=188) ||
            (Slot=="leather" && Total==6340 && Face>=4700) ||
            (Slot=="alloy" && Total==4556 && Face>=4188) ||
            (Slot=="aluminium" && Total==2064 && Face>=560) ||
            (Slot=="carbon" && Total==3228 && Face>=2760) ||
            (Slot=="caliper" && Total==1740 && Face>=1648))
            return FVector3f(0,-68,7.9f);
        if ((Slot=="fabric" && Face>=752 && Face<1128) ||
            (Slot=="leather" && Face>=2632 && Face<4136) ||
            (Slot=="carbon" && Face>=1192 && Face<2384) ||
            (Slot=="void" && Face>=656 && Face<1032) ||
            (Slot=="aluminium" && Face>=468 && Face<560) ||
            (Slot=="fabric" && Face>=188 && Face<564) ||
            (Slot=="carbon" && Face<1192) || (Slot=="leather" && Face>=940 && Face<2444) ||
            (Slot=="brake" && Face<408) || (Slot=="caliper" && Face<824) ||
            (Slot=="void" && Face>=188 && Face<656) || (Slot=="aluminium" && Face>=188 && Face<280))
            return FVector3f(-7,0,-7);
        return FVector3f::ZeroVector;
    }

    // Keep the seat pan under the pelvis and the lumbar pad behind it.
    // These landmarks are measured on the upholstery, not on the chassis
    // boxes. The driver has a separate seat from the front passenger.
    void FitCabinSeats(int32 Model,ShadyportFleetMeshes::FGeometry& Mesh,double Base)
    {
        struct FSeat
        {
            int32 Cushion,BaseFace,Posts;
            double PanX,PanZ,PadX,HeadZ;
        };
        static constexpr FSeat Seats[]={
            {},{240,552,120,-6,76,-15,121},{120,1936,60,43,94,33,152},
            {180,3344,3520,84,162,72,236},{240,60,120,5,96,-6,143},{240,19852,120,-7,86,-18,133}
        };
        const auto& S=Seats[Model];
        const auto Fit=ShadyportDrivingPose::Fit(Model);
        // Sport 04 puts the pelvis 7 cm ahead of the face and 72.7 cm below it.
        const double Pan=Fit.Z-ShadyportDrivingPose::Cushion(Model);
        const double ScaleZ=(Fit.Z+ShadyportDrivingPose::TorsoDrop(Model)+70.-Pan)/(S.HeadZ-S.PanZ);
        int32 Start=0;
        bool Cabin=Model!=4;
        for (const auto& Section:Mesh.Sections)
        {
            const FName Slot=Section.Slot;
            if (Slot=="CabinRoof") Cabin=true;
            int32 First=0,Count=0;
            if (Slot==(Model==3 ? TEXT("leather") : TEXT("fabric"))) { First=S.Cushion; Count=660; }
            else if (Slot==(Model==2 ? TEXT("canvas") : Model==3 ? TEXT("saddle") : TEXT("bluecloth"))) { First=60; Count=180; }
            else if (Slot=="thread") Count=120;
            else if (Slot=="rotor") { First=S.Posts; Count=72; }
            else if (Slot=="gasket") { First=S.BaseFace; Count=60; }
            // Matching sections in the right bucket and the rear bench.
            const bool Cloth=Slot=="fabric" || Slot=="leather";
            const int32 Right=Cloth ? (Model==2 ? 900 : Model==3 ? 1680 : 1740) :
                Slot=="rotor" ? (Model==2 ? 252 : Model==3 ? 3844 : 444) :
                Slot=="gasket" ? S.BaseFace+(Model==2 ? 216 : 336) :
                Slot=="thread" ? (Model==2 ? 120 : 240) : (Model==2 ? 300 : 480);
            for (const int32 Begin:{First,Right})
            {
                const int32 Corner=Start+Begin*3;
                if (!Cabin || !Count || Corner+Count*3>Section.End ||
                    (Begin==First ? Mesh.Points[Corner].Y>=0 : Mesh.Points[Corner].Y<=0)) continue;
                for (int32 J=0;J<Count*3;++J)
                {
                    auto& P=Mesh.Points[Corner+J];
                    auto& N=Mesh.Normals[Corner+J];
                    const bool Cushion=Slot=="gasket" || (J<180 && Slot!="rotor" && Slot!="thread");
                    const double Shift=Cushion ? Fit.X+11.-S.PanX : Fit.X-18.-4.*FMath::SmoothStep(0.,24.,double(P.Z)-S.PanZ)-S.PadX;
                    P.X+=float(Shift-Base+(Begin==Right ? ShadyportPassengerPose::FrontSlide(Model) : 0.));
                    const double Scale=Cushion ? 1. : ScaleZ;
                    P.Z=float(ShadyportFleetHeight::Restore(Model,Pan+(P.Z-S.PanZ)*Scale));
                    const double Stretch=P.Z>ShadyportFleetHeight::Profiles[Model].Start ? ShadyportFleetHeight::Stretch(Model) : 1.;
                    N.Z*=float(Stretch/Scale);
                    N.Normalize();
                }
            }
            // The right rear seat follows the right front set in the
            // upholstery sections. Keep its inserts, posts and seams together.
            if (Cabin && Count && Model!=2)
            {
                const int32 RearStart=Start+3*(Right+Count+(Slot=="gasket" ? 60 : 0));
                if (RearStart+3*Count<=Section.End && Mesh.Points[RearStart].Y>0)
                {
                    const auto Rear=ShadyportPassengerPose::Fit(Model,2);
                    const double PanX=Model==1 ? -74. : Model==3 ? -4. : Model==4 ? -79. : -91.;
                    const double Top=ShadyportPassengerPose::RearTop(Model);
                    for (int32 J=0;J<Count*3;++J)
                    {
                        auto& P=Mesh.Points[RearStart+J];
                        P.X+=float(Rear.X+8.-PanX-Base);
                        P.Z=float(ShadyportFleetHeight::Restore(Model,Top+P.Z-S.PanZ));
                    }
                }
            }
            Start=Section.End;
        }
    }

    // The van and the garage GT ship without a rear cushion. Reuse
    // the two stitched panels from the Bica, preserving the original trim.
    bool AddRearSeat(int32 Model,ShadyportFleetMeshes::FGeometry& Mesh,const FVector& Offset)
    {
        TArray<ShadyportFleetMeshes::FPart> Parts;
        if (!ShadyportFleetMeshes::Load(TEXT("bica"),TEXT("foam"),Parts)) return false;
        const auto& Donor=*Parts[0].Geometry;
        int32 Begin=0;
        for (const auto& Section:Donor.Sections)
        {
            if (Section.Slot=="fabric" && Begin+3240*3<=Section.End)
            {
                const auto Rear=ShadyportPassengerPose::Fit(Model,2);
                const double Top=ShadyportPassengerPose::RearTop(Model);
                for (int32 Face=3120;Face<3240;++Face)
                {
                    const int32 Index=Begin+Face*3;
                    FVector3f P[3];
                    for (int32 J=0;J<3;++J)
                    {
                        P[J]=Donor.Points[Index+J];
                        P[J].Y+=float(Rear.Y-Offset.Y);
                        P[J].X+=float(Rear.X+(Face<3180 ? 84. : 74.)-Offset.X);
                        P[J].Z=float(ShadyportFleetHeight::Restore(Model,Top+P[J].Z-ShadyportPassengerPose::DonorPanTop)-Offset.Z);
                    }
                    if (!AppendFace(Mesh,P,Donor.Normals.GetData()+Index,false,0)) return false;
                    Mesh.Upholstery.Add(true);
                }
                Mesh.Sections.Add({FName(TEXT("fabric")),Mesh.Points.Num()});
                return true;
            }
            Begin=Section.End;
        }
        return false;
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

    bool ReadGeometry(bool GarageTrim,FName Model,bool HasUV,FMemoryReader& Reader,ShadyportFleetMeshes::FGeometry& Geometry,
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
            const bool Deck=Geometry.BodyModel=="apex" && Slot=="paint";
            TArray<FVector3f> Lining,LiningNormals;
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
                bool Moving=Geometry.BodyModel=="urus" && Slot=="Bay272A30";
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
                if (GarageTrim)
                {
                    const auto Shift=GarageGTOffset(Slot,Index/3,Count/3);
                    Moving=Shift.Y!=0 && !(Slot=="carbon" && Index/3<2852);
                    for (auto& V:Position)
                    {
                        // Set the rear bulkhead and its two braces behind the
                        // centre seat. Shorten the parcel shelf in the same frame.
                        const int32 Face=Index/3;
                        if ((Slot=="leather" && Face>=376 && Face<564) ||
                            (Slot=="alloy" && ((Face>=452 && Face<544) || (Face>=620 && Face<712))))
                            V.X-=58.f;
                        if (Slot=="leather" && Face>=564 && Face<752)
                            V.X=-132.f+(V.X+122.f)*.14f;
                        if (Shift.X<0 && V.Y>0) V.X+=float(ShadyportPassengerPose::FrontSlide(6));
                        V+=Shift;
                        if (Shift.X<0)
                        {
                            V.X-=13.f*FMath::SmoothStep(29.f,52.f,V.Z);
                            V.Z-=8.f*(1.f-FMath::SmoothStep(33.f,74.f,V.Z));
                        }
                    }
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
                if (Deck && RecessApexDeck(Position,Normal))
                {
                    Lining.Append(Position,3);
                    LiningNormals.Append(Normal,3);
                    continue;
                }
                const uint8 Pane=Model=="Hatch" && Glass ? 2 :
                    Glass ? FleetPane(Model,Slot,(Position[0]+Position[1]+Position[2])/3.f) : 0;
                if (Model=="regent" && (Pane==4 || Pane==8))
                {
                    if (!SplitRegentSide(Geometry,Position,Normal,Pane)) return false;
                }
                else if (!AppendFace(Geometry,Position,Normal,Glass,Pane)) return false;
            }
            if (Geometry.Steering && MovingStart!=Geometry.Steering->Points.Num())
                Geometry.Steering->Sections.Add({Slot,Geometry.Steering->Points.Num()});
            Geometry.Sections.Add({Slot,Geometry.Points.Num()});
            if (!Lining.IsEmpty())
            {
                for (int32 I=0;I<Lining.Num();I+=3)
                    if (!AppendFace(Geometry,Lining.GetData()+I,LiningNormals.GetData()+I,false,0)) return false;
                Geometry.Sections.Add({FName(TEXT("CabinLining")),Geometry.Points.Num()});
            }
        }
        // Bridge the upper side seals to the headliner along the window contour.
        if (Geometry.BodyModel=="regent")
        {
            const int32 End=Geometry.Points.Num();
            for (int32 I=0;I<End;I+=3)
            {
                if (!(Geometry.Pane(I/3)&0x3c)) continue;
                for (int32 J=0;J<3;++J)
                {
                    FVector3f A=Geometry.Points[I+J], B=Geometry.Points[I+(J+1)%3];
                    if (FMath::Min(A.Z,B.Z)<138.f || FMath::Abs(A.X-B.X)<.01f) continue;
                    const float Side=A.Y>0.f ? 1.f : -1.f;
                    if ((B.X-A.X)*Side<0.f) Swap(A,B);
                    const FVector3f Rise(0,-6.f*Side,5.f);
                    const FVector3f N=FVector3f::CrossProduct(B-A,Rise).GetSafeNormal();
                    const FVector3f Normals[]={N,N,N};
                    const FVector3f Lower[]={A,A+Rise,B};
                    const FVector3f Upper[]={B,A+Rise,B+Rise};
                    if (!AppendFace(Geometry,Lower,Normals,false,0) ||
                        !AppendFace(Geometry,Upper,Normals,false,0)) return false;
                }
            }
            if (Geometry.Points.Num()>End)
                Geometry.Sections.Add({FName(TEXT("CabinSeal")),Geometry.Points.Num()});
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

    // Only CPU data crosses threads. Resolve materials and create UObjects in Build.
    void PrepareLayout(const ShadyportFleetMeshes::FGeometry& Geometry,const TArray<FVector3f>& Points,FPreparedPart& Result)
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
        int32 Index=0;
        for (const auto& Section:Geometry.Sections)
        {
            const FName Slot=Section.Slot;
            FPolygonGroupID Solid=FPolygonGroupID(INDEX_NONE);

            for (;Index<Section.End;Index+=3)
            {
                const uint8 Pane=Geometry.Pane(Index/3);
                auto& Group=Pane ? Windows.FindOrAdd(Pane,FPolygonGroupID(INDEX_NONE)) : Solid;
                if (Group==FPolygonGroupID(INDEX_NONE))
                {
                    const FName Name=Pane ? PaneSlot(Pane) : Slot;
                    Group=Description.CreatePolygonGroup();
                    Fields.GetPolygonGroupMaterialSlotNames()[Group]=Name;
                    Result.Slots.Add({Name,Slot,Pane,Index});
                }
                const auto* Position=Points.GetData()+Index;
                const auto* Normal=Geometry.Normals.GetData()+Index;
                const auto* UV=Geometry.UVs.IsValidIndex(Index+2) ? Geometry.UVs.GetData()+Index : nullptr;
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
                    Fields.GetVertexInstanceColors()[Corners[I]]=FVector4f(1,1,1,1);
                    Fields.GetVertexInstanceUVs().Set(Corners[I],0,UV ? UV[I] : FVector2f(Position[I].X*.01f,(Position[I].Y+Position[I].Z)*.01f));
                }
                Description.CreateTriangle(Group,Corners);
            }
        }
        // Keep the liner out of the panel index and share positions for dents.
        const bool Sedan=Geometry.BodyModel=="regent";
        const bool Compact=Geometry.BodyModel=="bica";
        const bool Van=Geometry.BodyModel=="wharf";
        const bool Truck=Geometry.BodyModel=="thunder";
        if (Sedan || Compact || Van || Truck)
        {
            const FName Name(TEXT("CabinRoof"));
            const auto Inner=Description.CreatePolygonGroup();
            Fields.GetPolygonGroupMaterialSlotNames()[Inner]=Name;
            Result.Slots.Add({Name,TEXT("rubber"),0,INDEX_NONE});
            // Raised body coordinates in cm. Keep the liner inside the cabin
            // and exclude window panes, mirrors, cargo and wheel assemblies.
            const FVector3f Min=Compact ? FVector3f(-171,-76,75) :
                                Van ? FVector3f(-18,-92,95) :
                                Truck ? FVector3f(-85,-117,170) : FVector3f(-200,-104,55);
            const FVector3f Max=Compact ? FVector3f(64,76,160) :
                                Van ? FVector3f(143,92,230) :
                                Truck ? FVector3f(191,117,302) : FVector3f(110,104,190);
            int32 SectionIndex=0;
            for (int32 I=0;I<Geometry.Points.Num();I+=3)
            {
                while (I>=Geometry.Sections[SectionIndex].End) ++SectionIndex;
                const FName Slot=Geometry.Sections[SectionIndex].Slot;
                const bool Trim=Slot=="gasket" || (Sedan ? Slot=="glass" || Slot=="mark" : Slot=="armor");
                if (!Trim && Slot!="paint") continue;
                const auto* P=Geometry.Points.GetData()+I;
                const auto Mid=(P[0]+P[1]+P[2])/3.f;
                if (Sedan && Trim && Mid.Z<145.f) continue;
                if (Mid.X<Min.X || Mid.X>Max.X || Mid.Y<Min.Y || Mid.Y>Max.Y || Mid.Z<Min.Z || Mid.Z>Max.Z) continue;
                FVertexInstanceID Back[3];
                for (int32 J=0;J<3;++J)
                {
                    const FVertexInstanceID Front(I+J);
                    const auto B=Description.CreateVertexInstance(FVertexID(I+J));
                    Back[2-J]=B;
                    Fields.GetVertexInstanceNormals()[B]=-Fields.GetVertexInstanceNormals()[Front];
                    Fields.GetVertexInstanceTangents()[B]=Fields.GetVertexInstanceTangents()[Front];
                    Fields.GetVertexInstanceBinormalSigns()[B]=-1.f;
                    Fields.GetVertexInstanceColors()[B]=FVector4f(1,1,1,1);
                    Fields.GetVertexInstanceUVs().Set(B,0,Fields.GetVertexInstanceUVs().Get(Front,0));
                }
                Description.CreateTriangle(Inner,Back);
            }
        }
    }

    void PrepareIntact(const ShadyportFleetMeshes::FGeometry& Geometry,FPreparedPart& Prepared)
    {
        PrepareLayout(Geometry,Geometry.Points,Prepared);
        for (const auto& Level:Geometry.LowerLODs)
        {
            FPreparedPart Lower;
            PrepareLayout(*Level,Level->Points,Lower);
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
            if (Slot.ToString().StartsWith(TEXT("Lab")))
            {
                const FString Asset=TEXT("/Game/Shadyport/Art/UrusLab/M_")+Slot.ToString();
                Surface=LoadObject<UMaterialInterface>(nullptr,*Asset);
                if (!Surface) return nullptr;
                UE_LOG(LogTemp,Display,TEXT("URUS_LAB surface=%s"),*Surface->GetName());
            }
            else if (Index!=INDEX_NONE && Geometry.UVs.IsValidIndex(Index) && !Pane && Geometry.UVs[Index].X>=0.f)
            {
                Surface=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Lambo/Bodywork/QuarterGlass/M_Lambo.M_Lambo"));
                if (!Surface) return nullptr;
            }
            else if (Slot.ToString().StartsWith(TEXT("Bay")) && Slot.ToString().Len()==9)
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
        return Mesh->BuildFromMeshDescriptions(Levels,Params);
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
    FString FileSlug(Slug);
#if !UE_BUILD_SHIPPING
    // Process-wide opt-in. The normal garage, saved vehicle ID and damage rig stay unchanged.
    if (FileSlug.RemoveFromStart(TEXT("urus")) && FParse::Param(FCommandLine::Get(),TEXT("UrusLab")))
    {
        FileSlug=TEXT("UrusLab/lab")+FileSlug;
        UE_LOG(LogTemp,Display,TEXT("URUS_LAB geometry=%s"),*FileSlug);
    }
    else FileSlug=Slug;
#endif
    const auto Path=FPaths::ProjectContentDir()/TEXT("Shadyport/Fleet")/(FileSlug+TEXT(".fvc"));
    if (!FFileHelper::LoadFileToArray(Bytes,*Path) || Bytes.Num()<8) return false;
    const bool HasUV=FMemory::Memcmp(Bytes.GetData(),"FVC2",4)==0;
    if (!HasUV && FMemory::Memcmp(Bytes.GetData(),"FVC1",4)!=0) return false;
    FString Base(Slug);
    const bool Reduced=Base.RemoveFromEnd(TEXT("LOD1")) || Base.RemoveFromEnd(TEXT("LOD2"));
    const bool Urus=Base==TEXT("urus") || Base==TEXT("urusBay");
    if (Reduced && !Urus) return false;
    if (Urus && !HasUV) return false;
    if (HasUV && !Urus && FName(Slug)!="lambo" && FName(Slug)!="lamboBay") return false;
    FMemoryReader Reader(Bytes,true);
    Reader.Seek(4);
    uint32 Count=0;
    Reader << Count;
    const bool Bike=FName(Slug)=="wind" || FName(Slug)=="spark";
    if (Urus ? Count!=(Base==TEXT("urus") ? 11u : 5u) : (Bike ? (Count<3 || Count>5) : Count<5) || Count>(FString(Slug).EndsWith(TEXT("Bay")) ? 9u : 8u)) return false;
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
        const bool SideDoor=Part.Name=="Door-1" || Part.Name=="Door1" || (Urus && I>=6 && I<=9);
        const FName Model=SideDoor ? Part.Name : Part.Name=="Boot" ? FName(TEXT("Hatch")) : FName(*Base);
        if (!ReadGeometry(FName(Slug)=="tide" && Part.Name=="Trim",Model,HasUV,Reader,*Part.Geometry,Mirrors)) return false;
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
    if (FName(Slug)=="apex" && !FitApexCabin(*Loaded[0].Geometry)) return false;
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
    if (Urus && !Reduced)
    {
        for (const TCHAR* Suffix:{TEXT("LOD1"),TEXT("LOD2")})
        {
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

bool ShadyportFleetMeshes::WheelFace(int32 Model,FName Slot,int32 Face)
{
    // Face runs in the unscaled FVC sections. The two donor cabins share
    // the same rim as their source. Keep the column fixed to the dashboard.
    if (Model<0 || Model>5) return false;
    if (Model==0) Model=1;
    const auto In=[Face](int32 Start,int32 Count){return Face>=Start && Face<Start+Count;};
    if (Slot==(Model==3 ? TEXT("leather") : TEXT("fabric")))
        return In(Model==1 ? 3480 : Model==2 ? 1800 : 3420,1084);
    if (Slot=="gasket")
    {
        constexpr int32 Spokes[]={0,1656,2800,0,1164,20956};
        return Model!=3 && In(Spokes[Model],Model==2 ? 24 : 36);
    }
    if (Slot=="rotor") return In(Model==2 ? 2292 : Model==3 ? 6016 : 2616,Model==3 ? 488 : 92);
    if (Slot=="void")
    {
        constexpr int32 Emblem[]={0,882,2192,4850,672,1736};
        return In(Emblem[Model],Model==3 ? 300 : 180);
    }
    if (Model!=4 && Model!=5) return false;
    return (Slot=="rim" && In(Model==4 ? 70 : 1170,120)) ||
           (Slot=="mark" && In(Model==4 ? 240 : 1696,360));
}

namespace
{
    using FWheelGeometry=ShadyportFleetMeshes::FGeometry;

    // Rebuild both index lists once at load time. Deformation, panel hits
    // and the renderer must all use the same stationary face ordering.
    TSharedPtr<FWheelGeometry> SplitWheel(int32 Model,FWheelGeometry& Source)
    {
        auto Wheel=MakeShared<FWheelGeometry>();
        FWheelGeometry Fixed;
        Fixed.Paint=Wheel->Paint=Source.Paint;
        Fixed.BodyModel=Source.BodyModel;
        int32 Start=0;
        bool Cabin=Model!=4;
        for (const auto& Section:Source.Sections)
        {
            if (Section.Slot=="CabinRoof") Cabin=true;
            const int32 Before=Wheel->Points.Num(), Stationary=Fixed.Points.Num();
            for (int32 I=Start;I<Section.End;I+=3)
            {
                const bool Moving=Cabin && ShadyportFleetMeshes::WheelFace(Model,Section.Slot,(I-Start)/3);
                if (!Moving && !Model) continue;
                auto& Out=Moving ? *Wheel : Fixed;
                AppendFace(Out,Source.Points.GetData()+I,Source.Normals.GetData()+I,Source.Glazing[I/3],Source.Pane(I/3));
                if (Source.UVs.IsValidIndex(I+2)) Out.UVs.Append(Source.UVs.GetData()+I,3);
                Out.Upholstery.Add(Source.Upholstery[I/3]);
            }
            if (Wheel->Points.Num()!=Before) Wheel->Sections.Add({Section.Slot,Wheel->Points.Num()});
            if (Fixed.Points.Num()!=Stationary) Fixed.Sections.Add({Section.Slot,Fixed.Points.Num()});
            Start=Section.End;
        }
        if (Model) Source=MoveTemp(Fixed);
        return Wheel;
    }
}

UStaticMesh* ShadyportFleetMeshes::BuildSteering(int32 Variant,const TArray<FPart>& Parts)
{
    if (!ShadyportDrivingPose::HasProfile(Variant) || ShadyportDrivingPose::IsRider(Variant)) return nullptr;
    static TWeakObjectPtr<UStaticMesh> Cache[UE_ARRAY_COUNT(ShadyportDrivingPose::Profiles)];
    if (Cache[Variant].IsValid()) return Cache[Variant].Get();
    TSharedPtr<FGeometry> Wheel;
    if (!Variant)
    {
        TArray<FPart> Donor;
        if (!Load(TEXT("bica"),TEXT("foam"),Donor)) return nullptr;
        Wheel=SplitWheel(0,*Donor[0].Geometry);
    }
    else for (const auto& Part:Parts)
        if (Part.Geometry->Steering) { Wheel=Part.Geometry->Steering; break; }
    if (!Wheel || Wheel->Points.IsEmpty()) return nullptr;

    // Preserve the circular rim instead of stretching it with the roof.
    // Re-centre around the actual steering shaft, in unraised FVC space.
    static const FVector3f Centres[]={
        {11.62f,-33.12f,95.29f},{11.62f,-33.12f,95.29f},{63.64f,-38.71f,118.79f},
        {106.2f,-49.f,193.5f},{24.08f,-37.3f,116.55f},{14.41f,-37.3f,106.55f},{14.85f,-33.9f,76.25f},{26.f,-35.f,71.f},{0,0,0},{0,0,0},{29.f,-37.f,106.f}};
    static_assert(UE_ARRAY_COUNT(Centres)==UE_ARRAY_COUNT(Cache));
    TArray<FVector3f> Points=Wheel->Points;
    for (auto& P:Points)
    {
        P-=Centres[Variant];
        if (Variant==4) P.X/=.88f; // undo the SUV dashboard fit
    }
    Cache[Variant]=Build(*Wheel,Points);
    return Cache[Variant].Get();
}

// These FVC bodies include the stationary brake hardware. Split before raising
// the cabin so the calipers retain their original clearance inside the rims.
static void SplitBrakes(ShadyportFleetMeshes::FGeometry& Source,const FVector& Origin,
                        const TArray<ShadyportFleetMeshes::FPart>& Parts,bool Truck)
{
    ShadyportFleetMeshes::FGeometry Fixed;
    Fixed.Paint=Source.Paint;
    Fixed.BodyModel=Source.BodyModel;
    Fixed.Steering=Source.Steering;
    TArray<FVector3f> Hubs;
    for (const auto& Part:Parts)
        if (Part.Name.ToString().StartsWith(TEXT("Roda_")))
        {
            Hubs.Emplace(Part.Offset-Origin);
            Fixed.Brakes.Add_GetRef(MakeShared<ShadyportFleetMeshes::FGeometry>())->Paint=Source.Paint;
        }
    int32 Start=0;
    for (const auto& Section:Source.Sections)
    {
        const FName Slot=Section.Slot;
        // The truck's "disc" section spans the axle. Its rotor is already on the wheel.
        const bool Candidate=Truck ? (Slot=="caliper" || Slot=="gasket") : Slot=="brake";
        const int32 Before=Fixed.Points.Num();
        for (int32 I=Start;I<Section.End;I+=3)
        {
            const auto* P=Source.Points.GetData()+I;
            const auto* N=Source.Normals.GetData()+I;
            int32 Hub=INDEX_NONE;
            if (Candidate)
                Hub=Hubs.IndexOfByPredicate([&](const FVector3f& H)
                {
                    const float Radius=.94f*(H.Z+float(Origin.Z));
                    for (int32 J=0;J<3;++J)
                    {
                        const FVector3f D=P[J]-H;
                        if (FMath::Abs(D.Y)>=24.f || D.X*D.X+D.Z*D.Z>=Radius*Radius) return false;
                    }
                    return true;
                });
            if (Hub==INDEX_NONE)
            {
                AppendFace(Fixed,P,N,Source.Glazing[I/3],Source.Pane(I/3));
                Fixed.Upholstery.Add(Source.Upholstery[I/3]);
            }
            else
            {
                const auto H=Hubs[Hub];
                const FVector3f Local[]={P[0]-H,P[1]-H,P[2]-H};
                auto& Brake=*Fixed.Brakes[Hub];
                AppendFace(Brake,Local,N,false,0);
                Brake.Upholstery.Add(false);
            }
        }
        if (Fixed.Points.Num()>Before) Fixed.Sections.Add({Slot,Fixed.Points.Num()});
        if (Candidate) for (auto& Brake:Fixed.Brakes)
            if (Brake->Points.Num()>(Brake->Sections.IsEmpty()?0:Brake->Sections.Last().End))
                Brake->Sections.Add({Slot,Brake->Points.Num()});
        Start=Section.End;
    }
    Source=MoveTemp(Fixed);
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
        // Donor cabins still need the original points.
        auto Geometry=MakeShared<ShadyportFleetMeshes::FGeometry>(*Part.Geometry);
        if (!FString(Slug).EndsWith(TEXT("Bay")) &&
            ((Variant>=1 && Variant<=4 && Part.Name=="Body") || (Variant==5 && Part.Name=="Trim")))
        {
            FitCabinSeats(Variant,*Geometry,Part.Offset.X);
            auto Wheel=SplitWheel(Variant,*Geometry);
            Geometry->Steering=MoveTemp(Wheel);
        }
        if (!FString(Slug).EndsWith(TEXT("Bay")) &&
            ((Variant==2 && Part.Name=="Body") || (Variant==6 && Part.Name=="Trim")) &&
            !AddRearSeat(Variant,*Geometry,FVector(Part.Offset))) return false;
        const FName Model(Slug);
        if (Part.Name=="Body" && (Model=="apex" || Model=="regent" || Model=="thunder"))
            SplitBrakes(*Geometry,Part.Offset,Loaded,Model=="thunder");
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
