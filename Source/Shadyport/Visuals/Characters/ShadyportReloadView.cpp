#include "ShadyportReloadView.h"
#include "ShadyportEstaleiro.h"
#include "Materials/MaterialInterface.h"

namespace
{
    constexpr int32 Vaga=0, Falesia=ShadyportBolt::Design, Norte=5, Basalto=ShadyportDrum::Design, Corrente=7, Ancora=8;
    constexpr double ExchangeRelease=.23, NorteReturn=.38, ExchangeSeat=.71;
    constexpr double FalesiaFinishStart=.78;
    const FVector NortePull(4.5,-11.,-.6);
    const FVector NorteReturnFrom(7.,-13.,-2.8);

    UStaticMeshComponent* Layer(UStaticMeshComponent& Model)
    {
        auto* Part=NewObject<UStaticMeshComponent>(Model.GetOwner());
        Part->SetupAttachment(&Model);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->SetOnlyOwnerSee(Model.bOnlyOwnerSee);
        Part->SetOwnerNoSee(Model.bOwnerNoSee);
        Part->SetHiddenInGame(true);
        Part->RegisterComponent();
        return Part;
    }
    FTransform About(const FVector& Pivot,const FVector& Delta,const FRotator& Rotation)
    {
        return FTransform(Rotation,Pivot+Delta-Rotation.RotateVector(Pivot));
    }
}

FTransform ShadyportBolt::At(double Phase)
{
    const auto Ease=[Phase](double A,double B){ return FMath::SmoothStep(A,B,Phase); };
    const double Lift=Ease(.79,.83)-Ease(.92,.96), Pull=Ease(.82,.875)-Ease(.885,.93);
    return About(FVector(8.2,0,9.1),FVector(-9.*Pull,0,0),FRotator(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(50.*Lift))));
}

double ShadyportBolt::Hand(double Phase)
{
    return FMath::SmoothStep(.64,.79,Phase)-FMath::SmoothStep(.955,1.,Phase);
}

double ShadyportPump::Back(double Phase)
{
    return 6.6*(FMath::SmoothStep(.09,.36,Phase)-FMath::SmoothStep(.49,.78,Phase));
}

double ShadyportPump::Hand(double Phase)
{
    return FMath::SmoothStep(0.,.10,Phase);
}

const ShadyportDrum::FBeats& ShadyportDrum::Beats(bool bEmpty)
{
    static constexpr FBeats Partial{.12,.29,.43,.46,.71}, Empty{.12,.266,.37,.39,.632};
    return bEmpty ? Empty : Partial;
}

double ShadyportDrum::Handle(double Phase)
{
    return 5.7*(FMath::SmoothStep(.685,.745,Phase)-FMath::SmoothStep(.80,.841,Phase));
}

FTransform ShadyportDrum::Pose(double Phase,bool bEmpty)
{
    static const FVector Pivot(19.05,0.,-2.75);
    const auto& Beat=Beats(bEmpty);
    if (Phase<Beat.Reappear)
    {
        const double Pull=FMath::SmoothStep(Beat.Pull,Beat.Release,Phase);
        return About(Pivot,FVector(1.,-2.,-8.5)*Pull,FRotator(-5.*Pull,0.,0.));
    }
    // The drum is wider than the weapon: it comes straight up from below, tipped to the left.
    const double Lift=1.-FMath::SmoothStep(Beat.Lift,Beat.Seat,Phase);
    return About(Pivot,FVector(0.,-4.,-22.)*Lift,FRotator(-4.*Lift,0.,6.*Lift));
}

double ShadyportDrum::Hand(double Phase,bool bEmpty,bool bHandle)
{
    const auto& Beat=Beats(bEmpty);
    return FMath::Max(FMath::SmoothStep(.01,Beat.Pull,Phase)-FMath::SmoothStep(Beat.Release,Beat.Release+.05,Phase),
        FMath::SmoothStep(Beat.Reappear-.06,Beat.Reappear,Phase)-(bHandle ? FMath::SmoothStep(Beat.Seat,Beat.Seat+.05,Phase) : FMath::SmoothStep(.86,.96,Phase)));
}

double ShadyportDrum::HandleHand(double Phase,bool bEmpty)
{
    return bEmpty ? FMath::SmoothStep(.635,.685,Phase)-FMath::SmoothStep(.86,.96,Phase) : 0.;
}

void FShadyportReloadView::Update(UStaticMeshComponent& Model,int32 Design,float Phase,bool bEmpty)
{
    if (Phase<0 || Design!=Current)
    {
        if (Showing())
        {
            Model.SetHiddenInGame(false);
            for (auto P:{Fixed,Piece,Loose,Insert,Brass}) if (P.IsValid()) P->SetHiddenInGame(true);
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
    const bool Slide=Design==2, bPistol=Estaleiro::IsPistol(Design);
    if (!Fixed.IsValid() || Current!=Design)
    {
        const auto& Art=Estaleiro::Designs[Design];
        auto* A=LoadObject<UStaticMesh>(nullptr,*Art.ReloadPath(TEXT("_Fixed")));
        auto* B=LoadObject<UStaticMesh>(nullptr,*Art.ReloadPath(TEXT("_Piece")));
        if (!A || !B) return;
        if (!Fixed.IsValid())
        {
            Fixed=Layer(Model);
            Piece=Layer(Model);
            Loose=Layer(Model);
            Insert=Layer(Model);
            Brass=Layer(Model);
        }
        Insert->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Design==Falesia ? *Art.ReloadPath(TEXT("_Bolt")) :
            Design==Basalto ? *Art.ReloadPath(TEXT("_Handle")) : TEXT("/Game/Shadyport/Art/Barro/SM_Bevel")));
        Insert->EmptyOverrideMaterials();
        if (bPistol) Insert->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Estaleiro/MI_coal")));
        Fixed->SetStaticMesh(A);
        Piece->SetStaticMesh(B);
        Fixed->EmptyOverrideMaterials();
        Piece->EmptyOverrideMaterials();
        for (int32 SlotIndex=0;SlotIndex<Model.GetNumOverrideMaterials();++SlotIndex)
        {
            Fixed->SetMaterial(SlotIndex,Model.GetMaterial(SlotIndex));
            Piece->SetMaterial(SlotIndex,Model.GetMaterial(SlotIndex));
            if (Design==Falesia || Design==Basalto) Insert->SetMaterial(SlotIndex,Model.GetMaterial(SlotIndex));
        }
        Loose->SetStaticMesh(Slide ? LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder")) : B);
        Loose->EmptyOverrideMaterials();
        // The shotguns throw out a shell like the one of the inventory: red hull and brass head, two plain cylinders.
        if (Slide) Loose->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Estaleiro/MI_red")));
        Brass->SetStaticMesh(Slide ? Loose->GetStaticMesh() : nullptr);
        Brass->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Estaleiro/MI_brass")));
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
    const auto& Drum=ShadyportDrum::Beats(bEmpty);
    const double Release=Slide ? .33 : Design==Basalto ? Drum.Release : ExchangeRelease;
    const double Reappear=Design==Norte ? NorteReturn : Design==Basalto ? Drum.Reappear : .43;
    const double Travel=bPistol ? 12. : Design==3 ? 9. : 17.;
    const auto PullOffset=Design==Norte ? NortePull : Design==Basalto ? FVector(1,-2,-8.5) : FVector(1,-2,-Travel*.38);
    FTransform Pose=FTransform::Identity;
    if (Slide)
    {
        Pose.SetTranslation(FVector(Design==ShadyportPump::Design ? -ShadyportPump::Back(T) : -8.*(Smooth(.09,.36)-Smooth(.49,.78)),0,0));
    }
    else if (Design==Basalto) Pose=ShadyportDrum::Pose(T,bEmpty);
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
    else if (Design==Vaga || Design==Corrente)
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
    const bool bInsert=bPistol && T>=.18 && T<=.72 && !Piece->bHiddenInGame;
    // The bodies of the Crag and the Basalt come without bolt and handle, so these show through the whole reload.
    Insert->SetHiddenInGame(!bInsert && Design!=Falesia && Design!=Basalto);
    if (bInsert)
    {
        // Each magazine body leans with its own grip.
        const bool bAncora=Design==Ancora;
        Insert->SetRelativeTransform(FTransform(FRotator(bAncora ? -15. : -12.,0,0),Pivot+FVector(bAncora ? 1.2 : .7,0,4.6),
            bAncora ? FVector(.042,.027,.091) : FVector(.048,.031,.091))*Pose);
    }
    else if (Design==Falesia) Insert->SetRelativeTransform(ShadyportBolt::At(T));
    else if (Design==Basalto) Insert->SetRelativeTransform(FTransform(FVector(bEmpty ? -ShadyportDrum::Handle(T) : 0.,0,0)));
    // Detached pieces fall in world space even if the camera turns.
    const double Fall=T-Release;
    const bool Drop=Fall>=0 && Fall<(Design==Norte ? .32 : .55);
    Loose->SetHiddenInGame(!Drop);
    Brass->SetHiddenInGame(!Drop || !Slide);
    if (Drop)
    {
        if (LastPhase<Release || Phase<LastPhase) DropStart=Model.GetComponentTransform();
        const auto Start=Design==ShadyportPump::Design ? FVector(15.,3.,1.5) : Slide ? FVector(-4.,-3.,5.) : Pivot+PullOffset;
        const auto Offset=Slide ? FVector(18,-60,161) : Design==Norte ? FVector(7,-55,-13) : FVector(8,-26,-44);
        const auto Point=DropStart.TransformPosition(Start+Offset*Fall)-FVector(0,0,475*Fall*Fall);
        const auto Turn=DropStart.GetRotation()*FRotator(-5+Fall*210,Fall*95,Fall*(Slide?800.:153.)).Quaternion();
        const auto Scale=Slide ? FVector(.021,.021,.055) : Design==Vaga || Design==Norte || Design==Basalto || Design==Corrente ?
            DropStart.GetScale3D() : FVector::OneVector;
        Loose->SetWorldTransform(FTransform(Turn,Slide ? Point : Point-Turn.RotateVector(Pivot*Scale),Scale));
        // The head closes the lower end of the hull, slightly wider.
        if (Slide) Brass->SetWorldTransform(FTransform(Turn,Point-Turn.GetUpVector()*2.6,FVector(.0235,.0235,.017)));
    }
    LastPhase=Phase;
}
