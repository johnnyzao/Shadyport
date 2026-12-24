#include "ShadyportReloadView.h"
#include "ShadyportShipyard.h"
#include "ShadyportFpsRules.h"
#include "ShadyportBodyMesh.h"
#include "Materials/MaterialInterface.h"

namespace
{
    constexpr int32 MK4A=0, AWX=ShadyportBolt::Design, MX7=5, GR12=ShadyportDrum::Design, VX9=7, DesertHawk=8;
    constexpr double ExchangeRelease=.23, MX7Return=.38, ExchangeSeat=.71;
    const FVector MX7Pull(4.5,-11.,-.6);
    const FVector MX7ReturnFrom(7.,-13.,-2.8);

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

namespace
{
    FTransform BoltPose(double Lift,double Pull)
    {
        return About(FVector(8.2,0,9.1),FVector(-9.*Pull,0,0),FRotator(FQuat(FVector::ForwardVector,FMath::DegreesToRadians(50.*Lift))));
    }
}

FTransform ShadyportBolt::At(double Phase)
{
    const auto Ease=[Phase](double A,double B){ return FMath::SmoothStep(A,B,Phase); };
    const double Lift=Ease(.79,.83)-Ease(.92,.96), Pull=Ease(.82,.875)-Ease(.885,.93);
    return BoltPose(Lift,Pull);
}

ShadyportBolt::FShot ShadyportBolt::Shot(double Seconds,double Share)
{
    const auto Ease=[Seconds](double A,double B){ return FMath::SmoothStep(A,B,Seconds); };
    // Accelerates into the stop, where the sound is, instead of braking before it.
    const auto Hit=[Seconds](double A,double B)
    {
        const double X=FMath::Clamp((Seconds-A)/(B-A),0.,1.);
        return .5*X*X*(3.-2.*X)+.5*X*X;
    };
    FShot Out;
    Out.Lift=Share*(Ease(.56,.67)-Hit(.94,1.03));
    Out.Pull=Share*(Hit(.65,.79)-Hit(.82,.95));
    Out.Hand=Share*(Ease(.25,.545)-Ease(1.035,ShotEnd));
    Out.Open=Share*Ease(.20,.31)*(1.-Ease(1.09,ShotEnd));
    Out.Roll=Share*(2.4*Ease(.54,.66)-4.2*Ease(.66,1.02)+1.8*Ease(1.02,ShotEnd));
    Out.Pitch=Share*(1.1*Ease(.60,.79)-2.*Ease(.79,.95)+.9*Ease(.95,ShotEnd));
    Out.Lean=Share*(Ease(.52,.76)-Ease(.84,1.04));
    return Out;
}

FTransform ShadyportBolt::FShot::Lever() const { return BoltPose(Lift,Pull); }

FTransform ShadyportMag::Well(double Phase)
{
    const bool bOut=Phase<.5*(AtPouch+Leave);
    const double Down=bOut ? FMath::SmoothStep(Grab,Release+.02,Phase) : 1.-FMath::SmoothStep(AtWell-.03,Seated,Phase);
    // Upright through the well. It only tips once it is clear.
    const double Tip=FMath::SmoothStep(.4,1.,Down);
    return FTransform(FRotator((bOut ? -8. : 7.)*Tip,0.,0.),Centre+FVector(0.,0.,-9.*Down));
}

double ShadyportMag::Pouch(double Phase)
{
    return FMath::SmoothStep(Release-.03,AtPouch,Phase)-FMath::SmoothStep(Leave,AtWell,Phase);
}

double ShadyportMag::Hand(double Phase)
{
    return FMath::SmoothStep(.04,Grab,Phase)-FMath::SmoothStep(LetGo,Gone,Phase);
}

double ShadyportBolt::Hand(double Phase,bool bFree)
{
    return FMath::SmoothStep(bFree ? ShadyportMag::LetGo-.01 : .67,.79,Phase)-FMath::SmoothStep(.955,1.,Phase);
}

bool ShadyportReload::Running(double Until,double Now,int32 Design)
{
    return Until>0. && Now<Until+(ShadyportFps::LoadsByShell(Design) ? .05 : 0.);
}

FTransform ShadyportPump::Gate(double Phase)
{
    // Nose up on the way in, level once the thumb pushes.
    const double Push=FMath::SmoothStep(AtGate,Seated,Phase)*(1.-FMath::SmoothStep(Seated,1.,Phase));
    return FTransform(FRotator(16.*(1.-Push),0.,0.),FVector(15.2+2.6*Push,0.,-4.6+.5*Push));
}

FTransform ShadyportPump::Shell(double Phase)
{
    FTransform Out=Gate(FMath::Min(Phase,AtGate));
    const double Push=FMath::SmoothStep(AtGate,Seated,Phase);
    Out.SetLocation(FMath::Lerp(Out.GetLocation(),FVector(19.6,0.,-.3),Push));
    Out.SetRotation(FQuat::Slerp(Out.GetRotation(),FQuat::Identity,Push).GetNormalized());
    return Out;
}

double ShadyportPump::Pouch(double Phase)
{
    return FMath::SmoothStep(0.,AtPouch,Phase)-FMath::SmoothStep(Leave,AtGate,Phase);
}

double ShadyportPump::Back(double Seconds,double Wait,double Length)
{
    const double T=(Seconds-Wait)/Length;
    // Short enough for the wrist to follow it inside its range.
    return 4.5*(FMath::SmoothStep(0.,.46,T)-FMath::SmoothStep(.54,1.,T));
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
    const bool Slide=Design==ShadyportPump::Design;
    // The R-880 also shows its parts while the pump closes, after the reload's clock, and after each shot.
    if (Slide)
    {
        auto* Body=Cast<UShadyportBodyMesh>(Model.GetAttachParent());
        Phase=Body && Body->LoadingShells() ? 0.f : -1.f;
        // The body places them once the hands have their final pose.
        if (Body && Showing()) Body->SetShellParts(Piece.Get(),Loose.Get(),Brass.Get());
    }
    // The AWX shows its bolt as a part of its own while it is worked after a shot, with the magazine seated.
    const auto* Shooter=Design==AWX ? Cast<UShadyportBodyMesh>(Model.GetAttachParent()) : nullptr;
    const bool bShotBolt=Shooter && Shooter->WorkingBolt();
    if (bShotBolt && Phase<0) Phase=0.f;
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
    const bool bPistol=Shipyard::IsPistol(Design);
    if (!Fixed.IsValid() || Current!=Design)
    {
        const auto& Art=Shipyard::Designs[Design];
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
        Insert->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,Design==AWX ? *Art.ReloadPath(TEXT("_Bolt")) :
            Design==GR12 ? *Art.ReloadPath(TEXT("_Handle")) : TEXT("/Game/Shadyport/Art/Clay/SM_Bevel")));
        Insert->EmptyOverrideMaterials();
        if (bPistol) Insert->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Shipyard/MI_coal")));
        Fixed->SetStaticMesh(A);
        Piece->SetStaticMesh(B);
        Fixed->EmptyOverrideMaterials();
        Piece->EmptyOverrideMaterials();
        for (int32 SlotIndex=0;SlotIndex<Model.GetNumOverrideMaterials();++SlotIndex)
        {
            Fixed->SetMaterial(SlotIndex,Model.GetMaterial(SlotIndex));
            Piece->SetMaterial(SlotIndex,Model.GetMaterial(SlotIndex));
            if (Design==AWX || Design==GR12) Insert->SetMaterial(SlotIndex,Model.GetMaterial(SlotIndex));
        }
        Loose->SetStaticMesh(Slide ? LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder")) : B);
        Loose->EmptyOverrideMaterials();
        // The R-880's shell is the one of the inventory: red hull and brass head, two plain cylinders.
        if (Slide) Loose->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Shipyard/MI_red")));
        Brass->SetStaticMesh(Slide ? Loose->GetStaticMesh() : nullptr);
        Brass->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Shipyard/MI_brass")));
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
    if (Slide)
    {
        LastPhase=Phase;
        return;
    }
    const double T=Phase;
    const auto Smooth=[T](double A,double B){ return FMath::SmoothStep(A,B,T); };
    const auto Pivot=Piece->GetStaticMesh()->GetBoundingBox().GetCenter();
    const auto& Drum=ShadyportDrum::Beats(bEmpty);
    const double Release=Design==GR12 ? Drum.Release : Design==AWX ? ShadyportMag::Release : ExchangeRelease;
    const double Reappear=Design==MX7 ? MX7Return : Design==GR12 ? Drum.Reappear : Design==AWX ? ShadyportMag::Take : .43;
    const double Travel=bPistol ? 12. : 17.;
    const auto PullOffset=Design==MX7 ? MX7Pull : Design==GR12 ? FVector(1,-2,-8.5) : FVector(1,-2,-Travel*.38);
    FTransform Pose=FTransform::Identity;
    if (Design==GR12) Pose=ShadyportDrum::Pose(T,bEmpty);
    else if (Design==AWX) Pose=FTransform(-ShadyportMag::Centre)*ShadyportMag::Well(T);
    else if (T<Release)
    {
        const double Pull=Smooth(.10,Release);
        Pose=About(Pivot,PullOffset*Pull,FRotator(-5*Pull,0,0));
    }
    else if (Design==MX7)
    {
        // Keep the new piece at the edge of the silhouette before crossing inwards.
        const double Lift=1.-Smooth(.47,ExchangeSeat);
        Pose=About(Pivot,MX7ReturnFrom*Lift,FRotator(-8*Lift,12*Lift,5*Lift));
    }
    else if (Design==MK4A || Design==VX9)
    {
        // Hold the broad face and constant scale through the final approach.
        const double Lift=1.-Smooth(.46,ExchangeSeat);
        Pose=About(Pivot,FVector(0,-5,-22)*Lift,FRotator(-5*Lift,0,2*Lift));
    }
    else
    {
        const double Lift=1.-Smooth(.43,.73);
        const double Seat=Smooth(.68,.73)-Smooth(.73,.81);
        Pose=About(Pivot,FVector(3*Lift,-10*Lift,-(Travel+12)*Lift+1.1*Seat),FRotator(-15*Lift,6*Lift,9*Lift));
    }
    // The AWX's goes where the hand has it. The body places it with the final pose.
    auto* Carrier=Design==AWX ? Cast<UShadyportBodyMesh>(Model.GetAttachParent()) : nullptr;
    const bool bCarried=Carrier && Carrier->SetMagParts(Piece.Get(),Style.Get(),StyleBind);
    if (!bCarried) Piece->SetRelativeTransform(Pose);
    Piece->SetHiddenInGame(T>=Release && T<Reappear);
    if (Style.IsValid())
    {
        if (!bCarried) Style->SetRelativeTransform(StyleBind*Pose);
        Style->SetHiddenInGame(Piece->bHiddenInGame);
    }
    const bool bInsert=bPistol && T>=.18 && T<=.72 && !Piece->bHiddenInGame;
    // The bodies of the AWX and the GR-12 come without bolt and handle, so these show through the whole reload.
    Insert->SetHiddenInGame(!bInsert && Design!=AWX && Design!=GR12);
    if (bInsert)
    {
        // Each magazine body leans with its own grip.
        const bool bDesertHawk=Design==DesertHawk;
        Insert->SetRelativeTransform(FTransform(FRotator(bDesertHawk ? -15. : -12.,0,0),Pivot+FVector(bDesertHawk ? 1.2 : .7,0,4.6),
            bDesertHawk ? FVector(.042,.027,.091) : FVector(.048,.031,.091))*Pose);
    }
    else if (Design==AWX) Insert->SetRelativeTransform(bShotBolt ? Shooter->BoltState().Lever() : ShadyportBolt::At(T));
    else if (Design==GR12) Insert->SetRelativeTransform(FTransform(FVector(bEmpty ? -ShadyportDrum::Handle(T) : 0.,0,0)));
    // Detached pieces fall in world space even if the camera turns.
    // The AWX's reload became longer, but its magazine still falls at the pace of the 1.32 s it was made for.
    const double Fall=(T-Release)*(Design==AWX ? ShadyportFps::ReloadSeconds(AWX)/1.32 : 1.);
    const bool Drop=Fall>=0 && Fall<(Design==MX7 ? .32 : .55);
    Loose->SetHiddenInGame(!Drop);
    if (Drop)
    {
        if (LastPhase<Release || Phase<LastPhase)
            DropStart=Design==AWX ? (bCarried ? Carrier->Mag().Part : ShadyportMag::Well(Release))*Model.GetComponentTransform() : Model.GetComponentTransform();
        const auto Start=Design==AWX ? FVector::ZeroVector : Pivot+PullOffset;
        const auto Offset=Design==MX7 ? FVector(7,-55,-13) : Design==AWX ? FVector(6,0,-44) : FVector(8,-26,-44);
        const auto Point=DropStart.TransformPosition(Start+Offset*Fall)-FVector(0,0,475*Fall*Fall);
        const auto Turn=DropStart.GetRotation()*FRotator((Design==AWX ? 0. : -5.)+Fall*210,Fall*95,Fall*153.).Quaternion();
        const auto Scale=Design==MK4A || Design==MX7 || Design==GR12 || Design==VX9 ?
            DropStart.GetScale3D() : FVector::OneVector;
        Loose->SetWorldTransform(FTransform(Turn,Point-Turn.RotateVector(Pivot*Scale),Scale));
    }
    LastPhase=Phase;
}
