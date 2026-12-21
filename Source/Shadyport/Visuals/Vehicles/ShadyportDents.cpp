#include "ShadyportDents.h"
#include "Async/ParallelFor.h"

namespace
{
    constexpr uint32 PanelsPerSide=3;
    constexpr double PanelCentres[]={-.73,0.,.73};

    struct FDamageSignature
    {
        uint32 Packed=0;
        uint64 SideFolds=0;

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

    };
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
