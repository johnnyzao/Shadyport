#include "FugaFacetas.h"
#include "FugaWardrobe.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace Facetas
{
    namespace
    {
        USceneComponent* Joint(USceneComponent* Parent)
        {
            auto* C=NewObject<USceneComponent>(Parent->GetOwner());
            C->SetupAttachment(Parent);
            C->RegisterComponent();
            return C;
        }

        UStaticMeshComponent* Piece(USceneComponent* Parent,UStaticMesh* Mesh,bool First,bool Private)
        {
            auto* C=NewObject<UStaticMeshComponent>(Parent->GetOwner());
            C->SetupAttachment(Parent);
            C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            C->SetGenerateOverlapEvents(false);
            C->SetCanEverAffectNavigation(false);
            C->SetOnlyOwnerSee(Private);
            if (auto* P=Cast<UPrimitiveComponent>(Parent)) C->SetOwnerNoSee(P->bOwnerNoSee);
            C->SetCastShadow(!First);
            C->SetVisibility(Parent->IsVisible());
            if (First) C->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
            C->SetStaticMesh(Mesh);
            C->RegisterComponent();
            return C;
        }

        void Span(UStaticMeshComponent* Part,FVector A,FVector B,double Width,double Depth)
        {
            const FVector Axis=B-A;
            const auto Q=FRotationMatrix::MakeFromZX(Axis,FVector::ForwardVector).ToQuat();
            Part->SetRelativeTransform(FTransform(Q,(A+B)*.5,FVector(Width,Depth,Axis.Size()+.82)*.01));
        }

        FTransform Orbit(FVector Pivot,double Angle)
        {
            const FQuat Q=FRotator(Angle,0,0).Quaternion();
            return FTransform(Q,Pivot-Q.RotateVector(Pivot));
        }
    }

    void Wings(UStaticMeshComponent* Main,bool Duet,bool InView)
    {
        // Only our two children are touched, even when the parent also carries a pendant.
        TArray<USceneComponent*,TInlineAllocator<2>> Old;
        for (USceneComponent* C:Main->GetAttachChildren())
            if (C->ComponentHasTag(TEXT("FacetasWing"))) Old.Add(C);
        for (auto* C:Old) C->DestroyComponent();
        if (!Duet) return;
        for (const TCHAR* Name:{TEXT("DuetoLua"),TEXT("DuetoSol")})
        {
            auto* Mesh=LoadObject<UStaticMesh>(nullptr,*(FString(TEXT("/Game/Fuga/Facetas/Approved/SM_"))+Name));
            auto* C=Piece(Main,Mesh,InView,Main->bOnlyOwnerSee);
            C->ComponentTags.Add(TEXT("FacetasWing"));
            if (FCString::Strcmp(Name,TEXT("DuetoLua"))==0) C->ComponentTags.Add(TEXT("FacetasLua"));
        }
    }

    void FView::Equip(USceneComponent* Parent,int32 Choice,double Time,bool OwnerOnly,int32 Glove,int32 Coat,bool East,bool Silent)
    {
        if (Choice<0 || Choice>=Count) return;
        if (!Root.IsValid())
        {
            Root=Joint(Parent);
            Palm=Joint(Root.Get());
            Support=Joint(Root.Get());
            Model=Piece(Palm.Get(),nullptr,true,OwnerOnly);
            auto* Soap=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Fuga/Art/Barro/SM_Soap"));
            auto* Clay=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Fuga/Art/Palette/M_Clay"));
            auto Paint=[&](FLinearColor Shade){
                auto* M=UMaterialInstanceDynamic::Create(Clay,Parent->GetOwner());
                M->SetVectorParameterValue(TEXT("Tint"),Shade);
                return M;
            };
            const auto Color=FugaWardrobe::Swatch(FugaWardrobe::GloveSlot,Glove);
            auto* Knit=Paint(Color);
            auto* Pad=Paint(FMath::Lerp(Color,FLinearColor(.012f,.019f,.028f),.53f));
            auto* Fabric=Paint(FLinearColor(FColor::FromHex(Coat>=0 ? FugaWardrobe::ClothingColor(Coat,0) :
                East ? TEXT("EA7964") : TEXT("65BFAB"))));
            auto* Stitch=Paint(FLinearColor(FColor::FromHex(TEXT("EAC58C"))));
            auto Form=[&](USceneComponent* Bone,UMaterialInterface* Material,FVector P=FVector::ZeroVector,
                FVector Size=FVector::OneVector,FRotator R=FRotator::ZeroRotator){
                auto* M=Piece(Bone,Soap,true,OwnerOnly);
                M->SetMaterial(0,Material);
                M->SetRelativeTransform(FTransform(R,P,Size*.01));
                return M;
            };
            for (int32 Side=0;Side<2;++Side)
            {
                Sleeve[Side]=Form(Root.Get(),Fabric);
                Cuff[Side]=Form(Root.Get(),Pad);
                Trim[Side]=Form(Root.Get(),Knit);
            }
            // Bound cuff seams stay perpendicular to each forearm as the wrist turns.
            for (int32 Side=0;Side<2;++Side)
            {
                auto Seam=[&](double Height,UMaterialInterface* Tone,double Thickness)
                {
                    auto* Stripe=Form(Cuff[Side].Get(),Tone,{0,0,Height},{101.,101.,Thickness});
                    Stripe->SetRelativeScale3D(FVector(1.015,1.015,Thickness*.01));
                };
                Seam(-16.,Knit,17.);
                Seam(8.,Stitch,6.);
            }
            auto* Hand=Palm.Get();
            Form(Hand,Knit,{-.6,.68,-3.02},{8.9,6.1,5.55},{-4,0,10});
            Form(Hand,Knit,{.7,-1.59,-1.86},{6.55,3.54,4.02},{-7,0,7});
            Form(Hand,Pad,{-.8,-1.75,-3.4},{6.7,.95,3.8},{-6,0,10});
            for (int32 I=0;I<4;++I)
            {
                Digits[I]=Form(Hand,Knit);
                Tips[I]=Form(Hand,I==0 ? Knit : Pad);
            }
            Digits[4]=Form(Hand,Knit);
            Tips[4]=Form(Hand,Knit);
            // The off hand has a different silhouette, with staggered fingertips.
            auto* Left=Support.Get();
            Form(Left,Knit,{0,0,0},{8.2,8.5,4.4});
            Form(Left,Pad,{-.6,0,1.98},{5.9,6.6,1.1});
            for (int32 I=0;I<3;++I)
                Form(Left,Stitch,{-1.4+I*.81,-1.4,2.52},{.38,1.9,.16},{0,-24,0});
            for (int32 I=0;I<4;++I)
            {
                const double Y=2.94-1.96*I, Length=I==1 ? 4.65 : I==3 ? 2.85 : 4.03;
                const FVector Base(3,Y,.64), Mid(3+Length,Y*1.18,1.-I*.36);
                Span(Form(Left,Knit),Base,Mid,1.92,1.94);
                Span(Form(Left,Pad),Mid,Mid+FVector(2.4-I*.32,Y*.08,-1.25-I*.38),1.82,1.78);
            }
            Span(Form(Left,Knit),{-2,3.2,-.7},{1.6,5.7,.1},3.28,3.04);
            Span(Form(Left,Knit),{1.6,5.7,.1},{4.8,5.5,1.3},2.52,2.44);
        }
        if (Index!=Choice)
        {
            Model->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Designs[Choice].Path()));
            Wings(Model.Get(),Choice==1,true);
        }
        Index=Choice;
        Root->SetVisibility(true,true);
        Clip=EClip::Draw;
        Started=Time;
        Gesture.Begin(uint8(Choice+1),Clip,Time);
        if (!Silent) Sound.Play(Parent->GetOwner(),Index,Clip,0,true);
        else Sound.Stop();
    }

    bool FView::Ready() const
    {
        if (!Showing() || !Model.IsValid() || !Model->GetStaticMesh() || !Model->IsVisible()) return false;
        if (Model->GetNumChildrenComponents()!=(Index==1 ? 2 : 0)) return false;
        for (USceneComponent* Part:Model->GetAttachChildren())
            if (!CastChecked<UStaticMeshComponent>(Part)->GetStaticMesh()) return false;
        return true;
    }

    void FView::Hide()
    {
        if (Showing() && Root.IsValid()) Root->SetVisibility(false,true);
        Sound.Stop();
        Gesture.Pending=false;
        Index=INDEX_NONE;
    }

    bool FView::Play(EClip Action,double Time,bool Silent)
    {
        if (!Showing() || !Root.IsValid()) return false;
        // A click can cut an inspection short, but cannot retrigger a swing mid-clip.
        if (Time-Started<Designs[Index].Duration(Clip) && !(Clip==EClip::Inspect && Attack(Action))) return false;
        Started=Time;
        Clip=Action;
        Gesture.Begin(uint8(Index+1),Action,Time);
        if (!Silent) Sound.Play(Root->GetOwner(),Index,Clip,Gesture.Take,true);
        else Sound.Stop();
        return true;
    }

    namespace
    {
        struct FInspectKey { double Time, Value[8]; };
        #include "FugaFacetKeys.inl"
        struct FMotion { double Roll,Pitch,Yaw,X,Z,Size,Upper,Lower; };

        // Same monotone cubic segments as the approved Blender curves. Unwrapped
        // angles preserve the long arcs through 180 and 360 degrees.
        FMotion InspectPose(int32 Index,double Time)
        {
            const TConstArrayView<FInspectKey> Curve=Index==0 ? TConstArrayView<FInspectKey>(Vortice) :
                Index==1 ? TConstArrayView<FInspectKey>(Dueto) : TConstArrayView<FInspectKey>(Vazante);
            int32 I=0;
            while (I+2<Curve.Num() && Curve[I+1].Time<Time) ++I;
            const auto& A=Curve[I];
            const auto& B=Curve[I+1];
            const double Width=B.Time-A.Time;
            const double T=FMath::Clamp((Time-A.Time)/Width,0.,1.);
            auto Channel=[&](int32 K)
            {
                auto Slope=[&](int32 J)
                {
                    if (!J || J+1>=Curve.Num()) return 0.;
                    const auto& L=Curve[J-1];
                    const auto& P=Curve[J];
                    const auto& R=Curve[J+1];
                    const double X=(P.Value[K]-L.Value[K])/(P.Time-L.Time);
                    const double Y=(R.Value[K]-P.Value[K])/(R.Time-P.Time);
                    return X*Y<=0 ? 0. : 2*X*Y/(X+Y);
                };
                return FMath::Lerp(A.Value[K],B.Value[K],T*T*(3.-2.*T))+
                    Width*T*(1.-T)*((1.-T)*Slope(I)-T*Slope(I+1));
            };
            return {Channel(0),Channel(1),Channel(2),Channel(3),Channel(4),Channel(5),Channel(6),Channel(7)};
        }

        FVector Anchor(int32 Index)
        {
            return FVector(Index==0 ? 4.12 : Index==1 ? 6.1 : 6.54,0,Index==0 ? .42 : 0.);
        }

        void Articulate(UStaticMeshComponent* Item,double Upper,double Lower)
        {
            for (USceneComponent* C:Item->GetAttachChildren())
                if (C->ComponentHasTag(TEXT("FacetasWing")))
                {
                    const bool Up=C->ComponentHasTag(TEXT("FacetasLua"));
                    C->SetRelativeTransform(Orbit({.105,0,Up ? .719 : -.719},Up ? Upper : Lower));
                }
        }
        void Opening(double T,double& Upper,double& Lower)
        {
            auto S=[T](double A,double B){return FMath::SmoothStep(A,B,T);};
            Upper=174.*(1.-S(.07,.49))+24.*(S(.49,.59)-S(.59,.69))+4.*(S(.69,.75)-S(.75,.82));
            Lower=-171.*(1.-S(.12,.31))-52.*(S(.31,.44)-S(.44,.69))-5.*(S(.69,.75)-S(.75,.84));
        }
    }

    void Outside(UStaticMeshComponent* Item,int32 Index,const FEvent& Gesture,double Now)
    {
        double Upper=0, Lower=0;
        FRotator Rotation(32,87,-8);
        if (Gesture.Choice==Index+1 && Gesture.Active(Now))
        {
            const double Age=FMath::Max(0.,Now-Gesture.Start);
            const double T=Age/Designs[Index].Duration(Gesture.Action);
            if (Gesture.Action==EClip::Inspect)
            {
                const auto M=InspectPose(Index,Age);
                const double Lift=FMath::SmoothStep(0.,.16,T)-FMath::SmoothStep(.82,1.,T);
                Rotation.Pitch+=22.*Lift-(M.Pitch+9.);
                Rotation.Roll+=M.Roll+19.;
                Rotation.Yaw+=Lift*15.;
                Upper=M.Upper; Lower=M.Lower;
            }
            else if (Gesture.Action==EClip::Draw)
            {
                Rotation.Pitch-=60.*(1.-FMath::SmoothStep(0.,.82,T));
                if (Index==1) Opening(T,Upper,Lower);
            }
            else
            {
                const double Peak=ContactTime(Gesture.Action)/Designs[Index].Duration(Gesture.Action);
                const double W=FMath::SmoothStep(.03,Peak,T)-FMath::SmoothStep(Peak,1.,T);
                Rotation.Yaw+=(Gesture.Action==EClip::Right ? 16. : 58.)*W;
                Rotation.Pitch-=(Gesture.Action==EClip::Right ? 54. : 23.)*W;
            }
        }
        const auto Q=Rotation.Quaternion()*FRotator(0,180,0).Quaternion();
        Item->SetRelativeLocationAndRotation(-Q.RotateVector(Anchor(Index)),Q);
        if (Index==1) Articulate(Item,Upper,Lower);
    }

    void FView::Pose(double Time,double Phase,double Weight,double Sprint,double Lean,double Dip,bool Reduced,double Fov)
    {
        if (!Showing() || !Root.IsValid()) return;
        const auto& D=Designs[Index];
        const bool Entry=Clip==EClip::Draw, Inspect=Clip==EClip::Inspect;
        const double Age=FMath::Max(0.,Time-Started);
        const double T=FMath::Clamp(Age/D.Duration(Clip),0.,1.);
        const auto Ramp=[T](double A,double B){return FMath::SmoothStep(A,B,T);};
        const auto Bell=[&](double A,double B,double C){return Ramp(A,B)-Ramp(B,C);};
        const double Motion=Reduced ? 0. : 1.;
        const double Focus=Inspect ? (Ramp(0,.115)-Ramp(.862,1.))*(Reduced?.32:1.) : 0.;
        const double Sway=Motion*(1.-Focus*.9);
        const double Run=FMath::Clamp(Sprint,0.,1.)*Sway;
        const double Bob=Weight*FMath::Sin(Phase)*Sway;
        const double Lift=Weight*FMath::Cos(Phase*2)*Sway;
        const double Breath=FMath::Sin(Time*2.35)*Sway;
        const double CameraScale=.90/FMath::Tan(FMath::DegreesToRadians(Fov*.5));
        FVector P(43.+2.*Run,16.2+Bob*1.18-Lean*Sway,
            -10.1+.48*Lift+.19*Breath-Dip*Sway-1.25*Run);
        FRotator Rotation((Index==0 ? 50. : Index==1 ? 26. : 32.)+Bob*2.-Run*15.,
            -53.+10.*Run,-8.+2.2*Bob-3.*Lean*Sway);
        double Upper=0,Lower=0,Open=0,Spin=0;
        FVector Pivot=Anchor(Index);
        FMotion M{};
        if (Entry)
        {
            const double Drop=1.-Ramp(0,.67),Settle=Bell(.53,.76,1.);
            P+=FVector(-1.6*Drop,4*Drop,-17.*Drop-1.1*Settle)*(Reduced?.22:1.);
            Rotation.Pitch+=Motion*(-42.*Drop-4.*Settle);
            if (!Reduced && Index==0)
            {
                const double Turn=Ramp(.04,.79);
                Open=FMath::Square(FMath::Sin(PI*Turn));
                Spin=-360.*Turn+8.*Bell(.79,.88,1.);
                Pivot=FMath::Lerp(Pivot,FVector(10.12,0,-1.48),Open);
                P+=Open*FVector(8.,-10.,10.4);
                Rotation.Yaw-=24.*Open;
                Rotation.Pitch-=36.*Open;
            }
            if (!Reduced && Index==1)
            {
                Opening(T,Upper,Lower);
                Open=1.-Ramp(.51,.81);
                Pivot=FMath::Lerp(Pivot,FVector(1.48,0,.61),Open);
                P+=FVector(2.,-7.5,8.)*Bell(.06,.41,.83);
                Rotation.Roll+=43.*Bell(.12,.38,.69)-16.*Bell(.52,.69,.88);
                Spin=-52.*(1.-Ramp(.14,.72));
            }
            if (!Reduced && Index==2)
            {
                const double Turn=Bell(.03,.54,.88);
                Rotation.Roll-=54.*Turn;
                Rotation.Pitch+=16.*Turn;
                P+=FVector(2.,-5.,3.2)*Turn;
                Spin=-94.*(1.-Ramp(.05,.61))+11.*Settle;
                Open=.46*Turn;
            }
        }
        else if (Inspect)
        {
            M=InspectPose(Index,Age);
            Rotation.Pitch=FMath::Lerp(Rotation.Pitch,9.,Focus);
            Rotation.Yaw=FMath::Lerp(Rotation.Yaw,-90.,Focus);
            Rotation.Roll=FMath::Lerp(Rotation.Roll,-7.,Focus);
            if (!Reduced)
            {
                Upper=M.Upper; Lower=M.Lower;
                Open=Index==0 ? Bell(.132,.285,.46) : Index==1 ? Bell(.079,.302,.565) :
                    Ramp(.11,.245)-Ramp(.827,.93);
                const FVector Hero=Index==0 ? FVector(10.12,0,-1.48) :
                    Index==1 ? FVector(.38,0,.32) : FVector(.012,0,.036);
                Pivot=FMath::Lerp(Pivot,Hero,Open);
            }
        }
        else
        {
            const bool Heavy=Clip==EClip::Right;
            const double Strike=ContactTime(Clip)/D.Duration(Clip);
            const double Load=Bell(0.,Heavy?.21:.12,Strike);
            const double Pass=Bell(Heavy?.19:.10,Strike+.045,.89);
            const double Follow=Bell(Strike,.57,1.);
            const double Amount=Reduced?.24:1.;
            if (Heavy)
            {
                P+=Amount*(Load*FVector(-4.3,4.,4.8)+Pass*FVector(14.,-12.5,6.)+Follow*FVector(3.2,-2.5,-4.));
                Rotation+=FRotator(31.*Load-29.*Pass,13.*Load+31.*Pass,-26.*Load+21.*Follow)*Amount;
            }
            else
            {
                P+=Amount*(Load*FVector(-1.8,4.,.9)+Pass*FVector(4.,-16.,6.)+Follow*FVector(1.,-4.,-2.));
                Rotation+=FRotator(11.*Load-26.*Pass,-48.*Pass+8.*Follow,-31.*Pass+12.*Follow)*Amount;
            }
        }
        P.X*=CameraScale;
        const auto PalmQ=Rotation.Quaternion();
        FQuat Q=PalmQ*FRotator(0,180.,0).Quaternion()*FRotator(Spin,0,0).Quaternion();
        if (Inspect)
        {
            const FQuat Facing=FRotator(M.Pitch,90.+M.Yaw,-M.Roll).Quaternion();
            if (!Reduced) Q=FQuat::Slerp(Q,Facing,Focus);
            const FVector Center((31.+13.*(1.-M.Size))*CameraScale,2.4+M.X,-3.6+M.Z);
            P=FMath::Lerp(P,Center+Q.RotateVector(Pivot),Focus);
        }
        Palm->SetRelativeLocationAndRotation(P,PalmQ);
        const auto Relative=PalmQ.Inverse()*Q;
        Model->SetRelativeLocationAndRotation(-Relative.RotateVector(Pivot),Relative);
        if (Index==1) Articulate(Model.Get(),Upper,Lower);

        const FVector L(41.*CameraScale,-17.4-Bob*1.35-2.2*Focus,-12.4+.55*Lift-.26*Breath+Run*1.6-Focus*2.);
        Support->SetRelativeLocationAndRotation(L,FRotator(10.+Run*7.-Bob*2.,29.+Run*3.,-34.+Bob*2.));
        for (int32 Side=0;Side<2;++Side)
        {
            const FVector Wrist=Side ? Support->GetRelativeTransform().TransformPosition({-3,0,-.8}) :
                Palm->GetRelativeTransform().TransformPosition({-1.,.35,-4.55});
            // Let each sleeve follow its own wrist instead of pivoting about a fixed screen point.
            const double Out=Side ? -1. : 1.;
            const FVector Elbow(15.*CameraScale,Out*25.+.22*(Wrist.Y-Out*17.),
                -30.+.24*(Wrist.Z+12.)-Run);
            const FVector Dir=(Elbow-Wrist).GetSafeNormal();
            Span(Sleeve[Side].Get(),Wrist+Dir*4.8,Elbow,10.5,10.7);
            Span(Cuff[Side].Get(),Wrist+Dir*2.5,Wrist+Dir*5.2,9.55,9.85);
            Span(Trim[Side].Get(),Wrist-Dir*.42,Wrist+Dir*2.7,8.44,8.74);
        }
        for (int32 I=0;I<4;++I)
        {
            const double X=2.32-I*1.94, LiftTip=Open*(.3+.29*I);
            const FVector Mid(X,1.51+LiftTip,2.51-.15*I+LiftTip*.44);
            Span(Digits[I].Get(),{X,2.62,-2.36},Mid,1.98,2.13);
            Span(Tips[I].Get(),Mid,{X-.24,-1.72+LiftTip,2.1-.17*I+LiftTip*1.6},1.88,2.);
        }
        const FVector Thumb(.52,-2.76,-.38);
        Span(Digits[4].Get(),{2.65,-1.87,-2.68},Thumb,3.25,3.19);
        Span(Tips[4].Get(),Thumb,{-2.65,-2.76,1.28-Open*1.63},2.58,2.59);
    }
}
