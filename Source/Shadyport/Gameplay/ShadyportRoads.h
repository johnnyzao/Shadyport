#pragma once
#include "ShadyportScenery.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"

// The baked Bay level has separate overlapping boxes for each road span.
// Resolve their shared junction heights on both server and clients. Coordinates
// are centreline nodes in world metres from Tools/foz_marina.py, independent of
// the order of the instances in the cooked level.
namespace ShadyportRoads
{
    // The procedural lots in foz_douro extend across two diagonal streets.
    // A lot consists of the building, a possible foundation and two pitched
    // roof halves. Match the footprint in metres, never a HISM index.
    inline bool OccupiesStreet(const FVector& P,const FVector& S,const FQuat& Q)
    {
        static const FVector2D Lots[]={
            {23.08,371.67},{29.25,371},{35.42,369},{41.58,368.42},
            {-4.21,350.31},{3.07,348.79},{10.36,347},
            {-27.44,328.47},{-21.06,324.87},{-14.69,323.38},{-8.31,322.37},{-1.94,322.54},
            {25.75,650.61},{39.25,646.97}};
        if (S.Y<14 || S.Y>43 || S.X>14 || P.X<-33 || P.X>46) return false;
        const bool Roof=FMath::IsNearlyEqual(S.Z,.48,.001) && FMath::Abs(Q.GetForwardVector().Z)>.3;
        if (!Roof && S.Z<5) return false;
        for (const FVector2D& Lot:Lots)
        {
            const FVector2D Delta=FVector2D(P)-Lot;
            if (!Roof && Delta.SizeSquared()<.0025) return true;
            if (Roof && FMath::Abs(Delta.Size()-S.X/(4*.539))<.04 &&
                FMath::Abs(Delta.Dot(FVector2D(Q.GetRightVector())))<.04) return true;
        }
        return false;
    }

    inline void ClearStreets(UHierarchicalInstancedStaticMeshComponent* Mesh)
    {
        bool Dirty=false;
        for (int32 I=Mesh->GetInstanceCount()-1;I>=0;--I)
        {
            FTransform T;
            if (!Mesh->GetInstanceTransform(I,T,true)) continue;
            FVector P=T.GetLocation()*.01;
            if (P.Y<290 || P.Y>760 || P.X<-190 || P.X>300) continue;
            FVector S=T.GetScale3D();
            if (OccupiesStreet(P,S,T.GetRotation()))
            {
                Mesh->RemoveInstance(I);
                continue;
            }
            auto At=[&](double X,double Y){return FMath::Abs(P.X-X)<.04 && FMath::Abs(P.Y-Y)<.04;};
            // Porto Este: set the first two rock steps and their wall back.
            if ((At(104,379)||At(109,371.3)) && S.X==20) P.Y-=13;
            else if ((At(101,379)||At(106,371.3)) && S.X<=6) P.Y-=13;
            // Gaia Este: keep both layers of each outcrop together.
            else if (S.X>85 && S.Y>85 && (At(139,631)||At(206,631)||At(242,598)||At(277,598)))
                P.Y+=At(277,598) ? 31. : 22.;
            // Leave room between the Morro viaduct and the garden.
            else if (At(35,671) && S.X>=61 && S.X<=64) P.X-=38;
            else if (P.X>=17 && P.X<=52 && P.Y>=651 && P.Y<=690 && FMath::Abs(P.Z-S.Z*.5-35)<.01)
                P.X-=38;
            else if (At(58,705) && S.Y==19) {P.Y+=2.5; S.Y-=5;}
            // Transversal: retain the north edge of the terraces, with
            // the houses and their roofs centred on the reduced lots.
            else if (FMath::Abs(P.Y-746)<.02 && P.X>=-175 && P.X<=55)
            {
                if (S.Y==24 && S.X==25) S.Y=12;
                else if (FMath::Abs(S.Y-17)<.4) S.Y-=7;
                else continue;
                P.Y-=6;
            }
            else continue;
            T.SetLocation(P*100.);
            T.SetScale3D(S);
            Dirty|=Mesh->UpdateInstanceTransform(I,T,true,false,true);
        }
        if (Dirty) Mesh->MarkRenderStateDirty();
    }

    inline void JoinRoads(UWorld* World)
    {
        static const FVector Nodes[]={
            // Alameda and the start of Via da Encosta
            {2.90,1231.29,4.00},{2.07,1236.97,4.10},{1.23,1242.64,4.34},
            {-508.53,1215.35,4.02},
            // Approach the hairpin on the peninsula before changing heading.
            {-519.38,1229.00,4.61},{-523.00,1233.54,5.62},{-526.61,1238.09,7.10},
            {-530.23,1242.64,8.73},{-533.84,1247.19,10.17},{-537.46,1251.74,11.02},
            {-536.75,1258.01,12.06},
            // Encosta / Colina. Keep the three overlapping arms nearly level.
            {-1.71,1295.18,5.92},{-1.03,1301.34,7.21},{-.35,1307.50,8.49},{.33,1313.66,9.05},
            {1.02,1319.82,9.05},{4.20,1314.73,9.05},{7.38,1309.65,9.23},
            {4.72,1324.32,9.79},{8.42,1328.83,11.15},{12.12,1333.34,12.61},
            {20.10,1289.31,15.46},{23.28,1284.23,17.02},{27.85,1279.94,18.48},
            // Upper junction with Rua Alta
            {65.93,1249.55,28.28},{71.28,1247.22,30.13},
            {76.62,1244.88,32.05},{81.97,1242.54,33.96},{87.32,1240.20,35.81},
            {92.67,1237.87,37.54},{98.02,1235.53,38.05},{103.78,1237.23,38.85},
            {99.41,1229.23,38.87},{109.54,1238.94,40.44},{115.30,1240.64,42.15},
            {121.07,1242.35,43.98},{126.83,1244.05,45.85},{132.59,1245.75,47.36},
            {137.21,1249.38,48.55},
            // East and south approaches
            {140.13,1186.01,48.61},{146.38,1186.33,50.65},{152.64,1186.65,52.85},
            {158.89,1186.98,54.64},{165.15,1187.30,55.15},
            {191.92,1207.48,53.79},{194.66,1212.70,52.46},{197.39,1217.93,50.77},
            {200.13,1223.15,48.95},{202.86,1228.38,47.02},
            {184.66,1306.96,34.37},{187.48,1312.08,33.66},{189.23,1306.33,34.60},
            {188.67,1318.17,33.13},{189.86,1324.25,31.61},{189.97,1388.36,21.13},{190.63,1382.68,21.17},
            {183.90,1389.50,21.07},{194.73,1384.93,21.15}
        };
        auto Adjust=[](FVector& Point)
        {
            for (const FVector& Node:Nodes)
                if (FVector::DistSquared2D(Node,Point)<.01 && FMath::Abs(Point.Z-Node.Z)<4.)
                {
                    Point.Z=Node.Z;
                    return true;
                }
            return false;
        };
        int32 Changed=0;
        for (TActorIterator<AShadyportScenery> It(World);It;++It)
        {
            auto* Mesh=It->Pieces.Get();
            if (!Mesh || !It->ActorHasTag(TEXT("FozWorld"))) continue;
            ClearStreets(Mesh);
            if (!Mesh->IsQueryCollisionEnabled()) continue;
            const auto* Mat=Mesh->GetMaterial(0);
            const bool Bank=Mat && Mat->GetFName()==TEXT("M_sand");
            if (!Mat || (!Bank && Mat->GetFName()!=TEXT("M_shale"))) continue;
            bool Dirty=false;
            TArray<FTransform> Ramps;
            for (int32 I=0;I<Mesh->GetInstanceCount();++I)
            {
                FTransform T;
                if (!Mesh->GetInstanceTransform(I,T,true)) continue;
                FVector Scale=T.GetScale3D();
                // The original approach met Rua do Morro at a sharp 26°
                // break. Blend the grade over the approach, keeping its
                // lower end on the quay and the upper road above its piers.
                const bool Approach=!Bank && FVector::Dist(T.GetLocation(),FVector(2550,61700,380))<3.;
                const bool Hill=!Bank && FVector::Dist(T.GetLocation(),FVector(4500,65800,2320))<3.;
                const bool Lower=!Bank && FVector::Dist(T.GetLocation(),FVector(1850,36150,915))<3.;
                const bool Upper=!Bank && FVector::Dist(T.GetLocation(),FVector(-1700,32600,2100))<3.;
                if (Approach || Hill || Lower || Upper)
                {
                    auto Span=[](FVector A,FVector B,double Depth)
                    {
                        const FQuat Tilt=(B-A).Rotation().Quaternion();
                        const FVector Middle=(A+B)*.5-Tilt.GetUpVector()*Depth*.5;
                        return FTransform(Tilt,Middle*100.,FVector(FVector::Dist(A,B)+.16,8.,Depth));
                    };
                    if (Lower || Upper)
                    {
                        const FVector A(36,380,4),B(1,343,15.7),C(-35,309,27.7);
                        // Ease into the slope from rest and round the crest
                        // before the last axle can launch off the bridge.
                        const FVector Lead(32.5,376.3,4.35),Rise(29,372.6,5.25);
                        const FVector Mid(-17,326,23.1),Shoulder(-26,317.5,26.05);
                        const FVector Crown(-30.5,313.25,27.08);
                        const auto Replacement=Lower ? Span(Rise,B,1.4) : Span(B,Mid,1.4);
                        if (Lower)
                        {
                            Ramps.Add(Span(A,Lead,.4));
                            Ramps.Add(Span(Lead,Rise,.7));
                        }
                        else
                        {
                            Ramps.Add(Span(Mid,Shoulder,1.4));
                            Ramps.Add(Span(Shoulder,Crown,1.4));
                            Ramps.Add(Span(Crown,C,1.4));
                            Ramps.Add(Span(C,FVector(-41,303.333,28.05),1.4));
                            Ramps.Add(Span(FVector(-41,303.333,28.05),FVector(-47,297.667,28.05),1.4));
                        }
                        if (Mesh->UpdateInstanceTransform(I,Replacement,true,false,true)) {Dirty=true; ++Changed;}
                        continue;
                    }
                    const FVector Start(23,612,4.),Join(28,622,5.75),End(62,694,46.15);
                    // Meet the upper road on its near shoulder. Continuing to
                    // its centreline exposes the side edge to through traffic.
                    const FVector Bend(56.333333,682,41.35);
                    if (Hill)
                    {
                        // Round off the grade over several wheelbases. Keep
                        // the nose of a long truck above the transverse slab.
                        const FVector Middle(58.222222,686,43.35),UpperBend(60.111111,690,44.95);
                        Ramps.Add(Span(Bend,Middle,1.2));
                        Ramps.Add(Span(Middle,UpperBend,1.2));
                        Ramps.Add(Span(UpperBend,End,1.2));
                        Ramps.Add(Span(End,FVector(65.4,701.2,47.12),1.2));
                    }
                    const FVector Low=FMath::Lerp(Start,Join,.45);
                    const FVector High=FMath::Lerp(Join,End,.075);
                    const FVector First(Low.X,Low.Y,4.35),Last(High.X,High.Y,7.96);
                    if (Approach) Ramps.Add(Span(First,Join,.4));
                    else Ramps.Add(Span(Join,Last,1.2));
                    const auto Replacement=Approach ? Span(Start,First,.4) : Span(Last,Bend,1.2);
                    if (Mesh->UpdateInstanceTransform(I,Replacement,true,false,true)) {Dirty=true; ++Changed;}
                    continue;
                }
                // Rua do Cais ends on a rising triangulated bank. Cover the
                // exposed terrain with a 25 m approach, flush at the low end.
                if (!Bank && FMath::IsNearlyEqual(Scale.Z,.25,.001) &&
                    FVector::Dist2D(T.GetLocation(),FVector(-7455.86,137087.10,0))<5.)
                {
                    const FVector Along=T.GetRotation().GetForwardVector();
                    const FVector End=T.GetLocation()+Along*3100.+FVector(0,0,12.5);
                    const FVector Start=End-Along*2500.;
                    // Continue past the end of the lane by a wheelbase so
                    // the rear axle stays supported when leaving the bank.
                    const FVector Rise=Along*3000.+FVector(0,0,355.2);
                    const FQuat Tilt=Rise.Rotation().Quaternion();
                    Ramps.Emplace(Tilt,Start+Rise*.5-FVector(0,0,150./Tilt.GetUpVector().Z),
                        FVector(Rise.Size()*.01,Scale.Y,3.));
                }
                if (T.GetLocation().Y<115000 || !FMath::IsNearlyEqual(Scale.Z,Bank ? 3. : .64,.001)) continue;
                const double Overlap=Bank ? 1. : 1.3;
                const FVector Axis=T.GetRotation().GetForwardVector();
                const double Down=Bank ? .58 : 0.;
                const FVector Centre=T.GetLocation()*.01+FVector(0,0,Down+Scale.Z*.5*T.GetRotation().GetUpVector().Z);
                FVector A=Centre-Axis*((Scale.X-Overlap)*.5),B=Centre+Axis*((Scale.X-Overlap)*.5);
                const bool Moved=Adjust(A);
                if (!Adjust(B) && !Moved) continue;
                const FQuat Rotation=(B-A).Rotation().Quaternion();
                Scale.X=FVector::Dist(A,B)+Overlap;
                T.SetScale3D(Scale);
                T.SetRotation(Rotation);
                T.SetLocation(((A+B)*.5-FVector(0,0,Down+Scale.Z*.5*Rotation.GetUpVector().Z))*100.);
                if (Mesh->UpdateInstanceTransform(I,T,true,false,true)) {Dirty=true; ++Changed;}
            }
            for (const FTransform& Ramp:Ramps) Mesh->AddInstance(Ramp,true);
            if (Dirty || Ramps.Num()) Mesh->MarkRenderStateDirty();
        }
        UE_LOG(LogTemp,Display,TEXT("BAY joined road spans=%d"),Changed);
    }
}
