#include "ShadyportReloadView.h"
#include "ShadyportEstaleiro.h"
#include "Materials/MaterialInterface.h"

namespace
{
    constexpr int32 Vaga=0, Falesia=3, Norte=5;
    constexpr double ExchangeRelease=.23, NorteReturn=.38, ExchangeSeat=.71;
    constexpr double FalesiaFinishStart=.78, FalesiaFinishAccent=.89, FalesiaFinishEnd=.96;
    const FVector NortePull(4.5,-11.,-.6);
    const FVector NorteReturnFrom(7.,-13.,-2.8);

    UStaticMeshComponent* Layer(UStaticMeshComponent& Model,bool First)
    {
        auto* Part=NewObject<UStaticMeshComponent>(Model.GetOwner());
        Part->SetupAttachment(&Model);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->SetOnlyOwnerSee(Model.bOnlyOwnerSee);
        Part->SetOwnerNoSee(Model.bOwnerNoSee);
        if (First) Part->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
        Part->SetHiddenInGame(true);
        Part->RegisterComponent();
        return Part;
    }
    FTransform About(const FVector& Pivot,const FVector& Delta,const FRotator& Rotation)
    {
        return FTransform(Rotation,Pivot+Delta-Rotation.RotateVector(Pivot));
    }
}

FVector FShadyportReloadView::Anchor(const UStaticMeshComponent& Model,int32 Design)
{
    // Painted upper side of each original mesh, in its own local frame.
    static const FVector Pins[]={{-10,2.4,6},{-10,2,6},{-5,3,5},{-9,2,5},{-11,3,5},{-4,2,8},{-6,2,4}};
    static_assert(UE_ARRAY_COUNT(Pins)==Estaleiro::Count);
    return Model.GetComponentTransform().TransformPosition(Pins[Design]);
}

FVector FShadyportReloadView::SupportOffset(const FVector& Palm,int32 Design) const
{
    if (!Showing() || !Piece.IsValid()) return FVector::ZeroVector;
    const bool Slide=Design==2 || Design==6;
    const double T=LastPhase;
    const double Weight=FMath::SmoothStep(.01,.14,T)*(1.-FMath::SmoothStep(.76,.97,T));
    const auto Centre=Piece->GetStaticMesh()->GetBoundingBox().GetCenter();
    FVector Grip=Slide ? FVector(0,-2.8,-1.7) : FVector(0,-2.5,-1.);
    if (Design==6) Grip=FVector(3.5,-3.3,-3.7);
    if (Design==Vaga) Grip=FVector(-.8,-3.2,-4.5);
    if (Design==Norte) Grip=FVector(.3,-3.6,-4.5);
    const auto Target=Piece->GetComponentTransform().TransformPosition(Centre+Grip);
    if (Design==Norte)
    {
        if (T>=ExchangeRelease && T<NorteReturn)
        {
            const auto Reach=FMath::SmoothStep(ExchangeRelease,NorteReturn,T);
            const auto Released=Loose.IsValid() && !Loose->bHiddenInGame ?
                Loose->GetComponentTransform().TransformPosition(Centre+Grip) :
                Piece->GetAttachParent()->GetComponentTransform().TransformPosition(Centre+NortePull+Grip);
            return (FMath::Lerp(Released,Target,Reach)-Palm)*Weight;
        }
        return (Target-Palm)*Weight;
    }
    if (Design==Falesia && T>=FalesiaFinishStart && Insert.IsValid() && !Insert->bHiddenInGame)
    {
        const auto Reach=FMath::SmoothStep(FalesiaFinishStart,.87,T);
        const auto Withdraw=FMath::SmoothStep(FalesiaFinishAccent,FalesiaFinishEnd,T);
        const auto ModelTransform=Piece->GetAttachParent()->GetComponentTransform();
        const auto DetailCentre=Insert->GetComponentTransform().TransformPosition(
            Insert->GetStaticMesh()->GetBoundingBox().GetCenter());
        const auto SidePalm=DetailCentre+ModelTransform.TransformVector(FVector(.85,-2.1,-4.2));
        return FMath::Lerp((Target-Palm)*Weight,SidePalm-Palm,Reach*(1.-Withdraw));
    }
    if (!Slide && T>=.23 && T<.43)
    {
        // Follow the discarded piece briefly, then reach below the frame for the next one.
        const auto Reach=FMath::SmoothStep(.23,.43,T);
        const auto Staging=Design==Vaga ? FVector(1.-Reach,-2.-3.*Reach,-6.46-15.54*Reach) :
            FVector(1.+2.*Reach,-2.-8.*Reach,-5.-24.*Reach);
        const auto Below=Piece->GetAttachParent()->GetComponentTransform().TransformPosition(
            Centre+Grip+Staging);
        return (Below-Palm)*Weight;
    }
    return (Target-Palm)*Weight;
}

void FShadyportReloadView::Update(UStaticMeshComponent& Model,int32 Design,float Phase,bool FirstPerson)
{
    if (Phase<0 || Design!=Current)
    {
        if (Showing())
        {
            Model.SetHiddenInGame(false);
            for (auto P:{Fixed,Piece,Loose,Insert}) if (P.IsValid()) P->SetHiddenInGame(true);
            if (Style.IsValid())
            {
                if (Design==Current) Style->SetRelativeTransform(StyleBind);
                Style->SetHiddenInGame(false);
            }
            Style.Reset();
            LastPhase=-1;
        }
        if (Phase<0 && Design==Current && Fixed.IsValid()) return;
    }
    const bool Slide=Design==2 || Design==6;
    if (!Fixed.IsValid() || Current!=Design)
    {
        const FString Base=FString(TEXT("/Game/Shadyport/Estaleiro/Recarga/SM_"))+Estaleiro::Designs[Design].Asset;
        auto* A=LoadObject<UStaticMesh>(nullptr,*(Base+TEXT("_Fixed")));
        auto* B=LoadObject<UStaticMesh>(nullptr,*(Base+TEXT("_Piece")));
        if (!A || !B) return;
        if (!Fixed.IsValid())
        {
            Fixed=Layer(Model,FirstPerson);
            Piece=Layer(Model,FirstPerson);
            Loose=Layer(Model,FirstPerson);
            Insert=Layer(Model,FirstPerson);
            Insert->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Art/Barro/SM_Bevel")));
        }
        if (Design==1 || Design==Falesia)
            Insert->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,Design==Falesia ?
                TEXT("/Game/Shadyport/Estaleiro/MI_steel") : TEXT("/Game/Shadyport/Estaleiro/MI_coal")));
        Fixed->SetStaticMesh(A);
        Piece->SetStaticMesh(B);
        Fixed->EmptyOverrideMaterials();
        Piece->EmptyOverrideMaterials();
        for (int32 SlotIndex=0;SlotIndex<Model.GetNumOverrideMaterials();++SlotIndex)
        {
            Fixed->SetMaterial(SlotIndex,Model.GetMaterial(SlotIndex));
            Piece->SetMaterial(SlotIndex,Model.GetMaterial(SlotIndex));
        }
        Loose->SetStaticMesh(Slide ? LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder")) : B);
        Loose->EmptyOverrideMaterials();
        if (Slide) Loose->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Estaleiro/MI_brass")));
        Current=Design;
    }
    // Load and register the component layers as soon as the item is equipped.
    // The full model stays visible until the layers have had a render frame.
    if (Phase<0) return;
    if (!Showing())
    {
        Model.SetHiddenInGame(true);
        Fixed->SetHiddenInGame(false);
        if (!Slide)
            for (USceneComponent* C:Model.GetAttachChildren())
                if (C && C->ComponentHasTag(TEXT("ShadyportStyle1")))
                {
                    Style=Cast<UStaticMeshComponent>(C);
                    StyleBind=C->GetRelativeTransform();
                    break;
                }
    }
    const double T=Phase;
    const auto Smooth=[T](double A,double B){ return FMath::SmoothStep(A,B,T); };
    const auto Pivot=Piece->GetStaticMesh()->GetBoundingBox().GetCenter();
    const double Release=Slide ? .33 : ExchangeRelease;
    const double Reappear=Design==Norte ? NorteReturn : .43;
    const double Travel=Design==1 ? 12. : Design==3 ? 9. : 17.;
    const auto PullOffset=Design==Norte ? NortePull : FVector(1,-2,-Travel*.38);
    FTransform Pose=FTransform::Identity;
    if (Slide)
    {
        const double Sweep=Smooth(.09,.36)-Smooth(.49,.78);
        Pose.SetTranslation(FVector(-(Design==2 ? 10. : 8.)*Sweep,0,0));
    }
    else if (T<Release)
    {
        const double Pull=Smooth(.10,Release);
        Pose=About(Pivot,PullOffset*Pull,FRotator(-5*Pull,0,0));
    }
    else if (Design==Norte)
    {
        // Keep the new piece at the edge of the silhouette before crossing inwards.
        const double Lift=1.-Smooth(.47,ExchangeSeat);
        Pose=About(Pivot,NorteReturnFrom*Lift,FRotator(-8*Lift,12*Lift,5*Lift));
    }
    else if (Design==Vaga)
    {
        // Hold the broad face and constant scale through the final approach.
        const double Lift=1.-Smooth(.46,ExchangeSeat);
        Pose=About(Pivot,FVector(0,-5,-22)*Lift,FRotator(-5*Lift,0,2*Lift));
    }
    else
    {
        const double Lift=1.-Smooth(.43,.73);
        const double Seat=Smooth(.68,.73)-Smooth(.73,Design==Falesia ? FalesiaFinishStart : .81);
        Pose=About(Pivot,FVector(3*Lift,-10*Lift,-(Travel+12)*Lift+1.1*Seat),FRotator(-15*Lift,6*Lift,9*Lift));
    }
    Piece->SetRelativeTransform(Pose);
    Piece->SetHiddenInGame(!Slide && T>=Release && T<Reappear);
    if (Style.IsValid())
    {
        Style->SetRelativeTransform(StyleBind*Pose);
        Style->SetHiddenInGame(Piece->bHiddenInGame);
    }
    const bool BrasaInsert=Design==1 && T>=.18 && T<=.72 && !Piece->bHiddenInGame;
    const bool FalesiaFinish=Design==Falesia && T>FalesiaFinishStart && T<FalesiaFinishEnd && Insert->GetStaticMesh();
    Insert->SetHiddenInGame(!BrasaInsert && !FalesiaFinish);
    if (BrasaInsert)
        Insert->SetRelativeTransform(FTransform(FRotator(12,0,0),Pivot+FVector(1,0,4.6),FVector(.048,.031,.091))*Pose);
    else if (FalesiaFinish)
    {
        const double Sweep=Smooth(FalesiaFinishStart,.86)-Smooth(FalesiaFinishAccent,FalesiaFinishEnd);
        constexpr double AccentTravel=3.8;
        const FBox Bounds=Insert->GetStaticMesh()->GetBoundingBox();
        const FVector Scale=FVector(2.4,2.1+AccentTravel*Sweep,1.9)/Bounds.GetSize();
        const FRotator Turn(0,-11.*Sweep,8.*Sweep);
        const FVector Centre(-5.4-6.7*Sweep,-2.6-AccentTravel*.5*Sweep,3.4+.25*Sweep);
        Insert->SetRelativeTransform(FTransform(Turn,Centre-Turn.RotateVector(Bounds.GetCenter()*Scale),Scale));
    }
    // Detached pieces fall in world space even if the camera turns.
    const double Fall=T-Release;
    const bool Drop=Fall>=0 && Fall<(Design==Norte ? .32 : .55);
    Loose->SetHiddenInGame(!Drop);
    if (Drop)
    {
        if (LastPhase<Release || Phase<LastPhase) DropStart=Model.GetComponentTransform();
        const auto Start=Slide ? FVector(-4.,-3.,5.) : Pivot+PullOffset;
        const auto Offset=Slide ? FVector(18,-60,161) : Design==Norte ? FVector(7,-55,-13) : FVector(8,-26,-44);
        const auto Point=DropStart.TransformPosition(Start+Offset*Fall)-FVector(0,0,475*Fall*Fall);
        const auto Turn=DropStart.GetRotation()*FRotator(-5+Fall*210,Fall*95,Fall*(Slide?800.:153.)).Quaternion();
        const auto Scale=Slide ? FVector(.021,.021,.055) : Design==Vaga || Design==Norte ?
            DropStart.GetScale3D() : FVector::OneVector;
        Loose->SetWorldTransform(FTransform(Turn,Slide ? Point : Point-Turn.RotateVector(Pivot*Scale),Scale));
    }
    LastPhase=Phase;
}
