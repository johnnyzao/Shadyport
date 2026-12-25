#include "ShadyportCar.h"
#include "ShadyportArc.h"
#include "../../Tests/ShadyportPoleTest.h"
#include "../Vehicles/ShadyportPit.h"

#include "ShadyportRepair.h"
#include "ShadyportDents.h"
#include "ShadyportContact.h"
#include "ShadyportGameMode.h"
#include "ShadyportCharacter.h"
#include "ShadyportSfx.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/DamageEvents.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    // One small, softly edged noise field shared by all the GTs. The shaded
    // lobes stretch, turn and dissolve individually over their lifetimes.
    UTexture2D* PlumeMap()
    {
        static TWeakObjectPtr<UTexture2D> Shared;
        if (Shared.IsValid()) return Shared.Get();
        constexpr int32 N=96;
        TArray<FColor> Pixels;
        Pixels.Reserve(N*N);
        for (int32 Y=0;Y<N;++Y)
            for (int32 X=0;X<N;++X)
            {
                const FVector2D UV((2.*X+1)/N-1,(2.*Y+1)/N-1);
                const double Noise=FMath::PerlinNoise2D(UV*2.7)+.46*FMath::PerlinNoise2D(UV*5.9)
                    +.21*FMath::PerlinNoise2D(UV*12.7)+.09*FMath::PerlinNoise2D(UV*25.6);
                const double Radius=UV.Size();
                const double Coverage=FMath::Clamp((1.-Radius)*2.1-.41+Noise*.71,0.,1.);
                const uint8 Alpha=uint8(255*Coverage*Coverage*(3.-2.*Coverage)*FMath::Clamp(6.*(1.-Radius),0.,1.));
                const uint8 Tone=uint8(255*FMath::Clamp(.80-.28*Radius+.28*Noise,0.,1.));
                Pixels.Add(FColor(Tone,Tone,Tone,Alpha));
            }
        const TConstArrayView64<uint8> Bytes(reinterpret_cast<const uint8*>(Pixels.GetData()),Pixels.Num()*sizeof(FColor));
        auto* Result=UTexture2D::CreateTransient(N,N,PF_B8G8R8A8,NAME_None,Bytes);
        if (Result)
        {
            Result->SRGB=false;
            Result->UpdateResource();
            Shared=Result;
        }
        return Result;
    }
}

bool AShadyportCar::RepairInPlace()
{
    if (!HasAuthority() || !ShadyportRepair::CanRepair(*this)) return false;
    ResetDamage();
    ForceNetUpdate();
    return true;
}

void AShadyportCar::ResetDamage()
{
    Integrity=100;
    CollisionRemainder=0;
    bBurnt=false;
    Crumple=0;
    SideFolds=0;
    Contacts.Reset();
    BrokenPanes=0;
    TyreHits=0;
    Pits.Reset();
    MotorHits=ReserveHits=0;
    OnRep_Pits();
    RecoverAt=YawKick=SmokeAge=0;
    for (const auto& Pair:PairCooldowns)
        if (AShadyportCar* Peer=Pair.Key.Get()) Peer->PairCooldowns.Remove(this);
    PairCooldowns.Reset();
    BurstAge=10;
    for (auto& Cloud:Plume) Cloud->SetVisibility(false);
    if (auto* Light=FindComponentByClass<UPointLightComponent>()) Light->SetVisibility(false);
    if (Body->GetStaticMesh()) UpdateBodyDamage(0);
}

float AShadyportCar::TakeDamage(float DamageAmount,const FDamageEvent& Event,AController* EventInstigator,AActor* DamageCauser)
{
    if (!HasAuthority() || bBurnt) return 0.f;
    const float Accepted=Super::TakeDamage(DamageAmount,Event,EventInstigator,DamageCauser);
    // Receive the game's radial damage event. Effects never emit another damage event.
    if (Accepted>0 && Event.IsOfType(FRadialDamageEvent::ClassID))
    {
        const auto& Radial=static_cast<const FRadialDamageEvent&>(Event);
        const FVector Origin=Radial.Origin-GetActorLocation();
        DamageBody(Origin.GetSafeNormal2D(),FMath::RoundToInt(FMath::Min(Accepted,100.f)),true,Origin.Dot(GetActorForwardVector()));
    }
    return Accepted;
}

void AShadyportCar::RecordCollision(const FVector& Outward,const FVector& Arm,const FVector& Impulse,
                                  float Closing,bool Pair,bool Pane,float OtherMass)
{
    const FRotator Rotation=GetActorRotation();
    const auto Local=Rotation.UnrotateVector(Arm);
    const auto Side=Rotation.UnrotateVector(Outward);
    const uint8 Panel=FMath::Abs(Side.X)>=FMath::Abs(Side.Y) ? (Side.X>=0 ? 0 : 1) : (Side.Y<0 ? 2 : 3);
    const int32 Units=DriveTune().CollisionUnits(Pane ? Closing*.62f : Closing,OtherMass,Panel);
    CollisionRemainder+=Units;
    const int32 Cost=CollisionRemainder/ShadyportDriving::DamageScale;
    CollisionRemainder%=ShadyportDriving::DamageScale;
    const uint8 Prior=Integrity;
    DamageBody(Outward,Cost,ShadyportDriving::CanIgnite(Pair,Closing),Local.X);
    if (Contacts.Num()>=16) Contacts.RemoveAt(0,1,EAllowShrinking::No);
    Contacts.Add(FShadyportCarContact{Local,Rotation.UnrotateVector(Impulse),Closing,YawKick,Panel,uint8(Prior-Integrity),Pair});
}

void AShadyportCar::DamageBody(const FVector& Outward,int32 Amount,bool Ignition,float Along)
{
    if (!HasAuthority() || Amount<=0 || bBurnt) return;
    const auto Side=GetActorRotation().UnrotateVector(Outward);
    const int32 Zone=FMath::Abs(Side.X)>=FMath::Abs(Side.Y) ? (Side.X>=0 ? 0 : 1) : (Side.Y<0 ? 2 : 3);
    Crumple=ShadyportDriving::Dent(Crumple,Zone,Amount);
    if (Zone>=2) SideFolds=ShadyportDriving::SideDent(SideFolds,Zone==3,Along,Amount);
    ApplyIntegrity(uint8(FMath::Max(0,int32(Integrity)-Amount)),Ignition);
}

void AShadyportCar::ApplyIntegrity(uint8 Next,bool Ignition)
{
    const bool WasRunning=Running();
    Integrity=Next;
    if (WasRunning && !Running())
    {
        Gas=Turn=Rack=0;
        Brake=true;
        bOpen=bCoasting=false;
        OpenAngle=0;
        {
            if (auto* GM=GetWorld()->GetAuthGameMode<AShadyportGameMode>()) GM->ReleaseCargo(this);
            for (TActorIterator<AShadyportCharacter> It(GetWorld());It;++It)
                if (It->Ride==this) It->Dismount(true);
            Driver=nullptr;
            RecoverAt=GetWorld()->GetTimeSeconds()+20.;
        }
    }
    // A crushed, smoking body may have zero integrity without ever igniting.
    if (!Integrity && Ignition)
    {
        bBurnt=true;
        RecoverAt=GetWorld()->GetTimeSeconds()+20.;
        WreckBurst();
    }
    ForceNetUpdate();
}

namespace
{
    // Clip the two oriented support faces on their common tangent. Sweeps can
    // return either corner of a broad face, which is not the centre of pressure.
    struct FGTSpan { double Low,High; };
    FGTSpan SupportSpan(const FVector& Centre,const FVector& Forward,const FVector& Extent,
                        const FVector& Out,const FVector& Tangent)
    {
        const double Mid=Centre.Dot(Tangent);
        FGTSpan Span{Mid,Mid};
        const auto Extend=[&](const FVector& Axis,double Half)
        {
            const double D=Axis.Dot(Out);
            const double Tip=D<0 ? -Half : Half;
            // Small contact depth lets a lightly angled bumper bear along a strip.
            const double Depth=FMath::Min(2.*Half,8./FMath::Max(.0001,FMath::Abs(D)));
            const double Edge=Tip+(D<0 ? Depth : -Depth);
            const double U=Axis.Dot(Tangent);
            Span.Low+=FMath::Min(U*Tip,U*Edge);
            Span.High+=FMath::Max(U*Tip,U*Edge);
        };
        Extend(Forward,Extent.X);
        Extend(FVector(-Forward.Y,Forward.X,0),Extent.Y);
        return Span;
    }
    FVector AtContact(const FVector& Velocity,const FVector& Arm,float Spin)
    {
        return Velocity+FVector(-Arm.Y,Arm.X,0)*FMath::DegreesToRadians(Spin);
    }
}

void AShadyportCar::ReceivePush(FVector Velocity,const FVector& Arm,const FVector& Impulse)
{
    const FVector Heading=FRotator(0,GetActorRotation().Yaw+Slip,0).Vector();
    // Whatever this push adds is lent: it moves the car but never runs anyone over.
    Lent+=Velocity-(Heading*Speed+ContactVelocity);
    Speed=Velocity.Dot(Heading);
    ContactVelocity=Velocity-Heading*Speed;
    if (FMath::Abs(Speed)<1.f) Speed=0;
    const float Delta=ShadyportDriving::SpinDegrees(FVector::CrossProduct(Arm,Impulse).Z,CollisionBody());
    YawKick=FMath::Clamp(YawKick+Delta,-360.f,360.f);
    ForceNetUpdate();
}

float AShadyportCar::RotatePush(float Step)
{
    if (!YawKick) return 0.f;
    const float Damp=FMath::Exp(-4.2f*Step);
    const float Delta=YawKick*((1.f-Damp)/4.2f);
    YawKick*=Damp;
    if (FMath::Abs(YawKick)<.2f) YawKick=0;
    // Rotate the shell under its velocity, without steering the whole impulse.
    const float Heading=GetActorRotation().Yaw+Slip;
    const FVector V=FRotator(0,Heading,0).Vector()*Speed+ContactVelocity;
    const FVector NewAxis=FRotator(0,Heading+Delta,0).Vector();
    Speed=V.Dot(NewAxis);
    ContactVelocity=V-NewAxis*Speed;
    return Delta;
}

void AShadyportCar::TakePush()
{
    bTyresTakePush=false;
    if (!YawKick && ContactVelocity.IsZero()) return;
    const float Heading=GetActorRotation().Yaw;
    const FVector V=FRotator(0,Heading+Slip,0).Vector()*Speed+ContactVelocity;
    const FVector Nose=FRotator(0,Heading,0).Vector();
    ShadyportPit::Take(V.Dot(Nose),V.Dot(FVector(-Nose.Y,Nose.X,0)),Speed,Slip,YawKick,DriveMotion);
    ContactVelocity=FVector::ZeroVector;
}

void AShadyportCar::CheckPit(AShadyportCar& Ahead,const FVector& Arm,const FVector& AheadArm,float Closing,float Kick)
{
    if (!Driver || !Ahead.Driver || IsMotorcycle() || Ahead.IsMotorcycle() || bAirborne || Ahead.bAirborne ||
        Ahead.bTumbling || Ahead.bOnRoof || Ahead.RoadState.Pit>0) return;
    const FVector Nose=FRotator(0,GetActorRotation().Yaw,0).Vector();
    const FVector Other=FRotator(0,Ahead.GetActorRotation().Yaw,0).Vector();
    const float Shove=ShadyportPit::Strength(Closing,Nose.Dot(Other),Ahead.Speed,Speed,AheadArm.Dot(Other),
        Ahead.CollisionBody().HalfLength,Arm.Dot(Nose),CollisionBody().HalfLength,Kick);
    if (!Shove) return;
    Ahead.RoadState.Pit=ShadyportPit::Duration;
#if !UE_BUILD_SHIPPING
    if (this==ShadyportPoleTest::Back && &Ahead==ShadyportPoleTest::Front && !ShadyportPoleTest::Pit)
        ShadyportPoleTest::Pit=++ShadyportPoleTest::Sequence;
#endif
    Ahead.RoadState.Shove=Shove;
    Ahead.bTyresTakePush=bTyresTakePush=true;
}

FVector AShadyportCar::ResolvePair(AShadyportCar& Other,const FHitResult& Hit,const FShadyportCarShape& Shape,
                             const FRotator& Facing,FVector Velocity,FVector Normal)
{
    const FVector Counter=FRotator(0,Other.GetActorRotation().Yaw+Other.Slip,0).Vector()*Other.Speed+Other.ContactVelocity;
    const FVector Safe=Hit.Location+Normal*.5;
    const FVector Tangent(-Normal.Y,Normal.X,0);
    const FVector B=Other.GetActorLocation();
    FVector Patch=Hit.ImpactPoint;
    if (const auto* Box=Cast<UBoxComponent>(Hit.GetComponent()))
    {
        const auto FaceA=SupportSpan(Hit.Location+Facing.RotateVector(Shape.Centre),Facing.Vector(),
                                     Shape.Extent,-Normal,Tangent);
        const auto FaceB=SupportSpan(Box->GetComponentLocation(),Box->GetForwardVector(),
                                     Box->GetScaledBoxExtent(),Normal,Tangent);
        const double Lo=FMath::Max(FaceA.Low,FaceB.Low), Hi=FMath::Min(FaceA.High,FaceB.High);
        if (Lo<=Hi) Patch+=Tangent*((Lo+Hi)*.5-Tangent.Dot(Patch));
    }
    const FVector ArmA=Patch-Hit.Location, ArmB=Patch-B;
    const FVector Relative=AtContact(Counter,ArmB,Other.YawKick)-AtContact(Velocity,ArmA,YawKick);
    const float Closing=Relative.Dot(Normal);
    if (Closing<=0) return Safe;
#if !UE_BUILD_SHIPPING
    if (!ShadyportPoleTest::Bumper && Closing>=170.f &&
        ((this==ShadyportPoleTest::Back && &Other==ShadyportPoleTest::Front) ||
         (this==ShadyportPoleTest::Front && &Other==ShadyportPoleTest::Back)))
        ShadyportPoleTest::Bumper=++ShadyportPoleTest::Sequence;
#endif
    const auto Lever=[](const FVector& R,const FVector& Axis){return float(FVector::CrossProduct(R,Axis).Z);};
    const auto ModelA=CollisionBody(), ModelB=Other.CollisionBody();
    const auto Impulse=ShadyportDriving::SolvePair(Closing,Relative.Dot(Tangent),
        Lever(ArmA,Normal),Lever(ArmB,Normal),Lever(ArmA,Tangent),Lever(ArmB,Tangent),ModelA,ModelB);
    const FVector Push=Normal*Impulse.Normal+Tangent*Impulse.Tangent;
    ReceivePush(Velocity+Push*ModelA.InvMass(),ArmA,Push);
    Other.ReceivePush(Counter-Push*ModelB.InvMass(),ArmB,-Push);
    CheckPit(Other,ArmA,ArmB,Closing,ShadyportDriving::SpinDegrees(Lever(ArmB,-Push),ModelB));
    Other.CheckPit(*this,ArmB,ArmA,Closing,ShadyportDriving::SpinDegrees(Lever(ArmA,Push),ModelA));
    // Suppress repeated bumper pressure only between these two cars. A third
    // vehicle can take a separate hit in the very same simulation step.
    const bool Repeated=PairCooldowns.Contains(&Other) || Other.PairCooldowns.Contains(this);
    if (Repeated && Closing>=500.f) return Safe;
    if (Repeated || Closing>=170.f)
    {
        PairCooldowns.Add(&Other,.54f);
        Other.PairCooldowns.Add(this,.54f);
        if (Repeated) return Safe;
        const uint8 Strength=uint8(FMath::Min(255.f,Closing*255.f/3900.f));
        WallImpact(Patch,Normal,ShadyportContact::Metal,Strength);
        Other.WallImpact(Patch,-Normal,ShadyportContact::Metal,Strength);
        RecordCollision(-Normal,ArmA,Push,Closing,true,false,ModelB.Mass);
        Other.RecordCollision(Normal,ArmB,-Push,Closing,true,false,ModelA.Mass);
    }
    return Safe;
}

void AShadyportCar::WreckBurst_Implementation()
{
    if (GetNetMode()==NM_DedicatedServer) return;
    BurstAge=0;
    const FVector Centre=GetActorLocation()+FVector(0,0,50);
    for (double Side:{-1.,1.})
        ShadyportContact::ShowCar(GetWorld(),Centre+GetActorRightVector()*Side*76,
            (GetActorRightVector()*Side+FVector::UpVector).GetSafeNormal(),ShadyportContact::Metal,.95f);
    FShadyportArc::Emit(*this,EShadyportCue::Explosion,Centre,6000.f);
    if (!ShadyportSfx::CanPlay(GetWorld())) return;
    const auto* PC=GetWorld()->GetFirstPlayerController();
    const float DistanceGain=PC && PC->GetPawn() ?
        FMath::Clamp(1.f-float(FVector::Distance(PC->GetPawn()->GetActorLocation(),Centre))/6000.f,0.f,1.f) : 0.f;
    // A frontal collision mixes two chassis transients and two bursts.
    const float Gain=DistanceGain*(ImpactAge<.32f ? .62f : 1.f);
    if (Gain>0)
    {
        if (CrashSound) UGameplayStatics::PlaySoundAtLocation(this,CrashSound,Centre,Gain*.4f,.59f,0.f,ShadyportSfx::Direction());
        if (WreckSound) UGameplayStatics::PlaySoundAtLocation(this,WreckSound,Centre,Gain,1.f,0.f,ShadyportSfx::Direction());
    }
}

void AShadyportCar::UpdateBodyDamage(float Dt)
{
    UpdateFleetDamage();
    if (GetNetMode()==NM_DedicatedServer || !FApp::CanEverRender()) return;
    const bool Bent=VisiblePanes!=BrokenPanes || VisibleDents!=Crumple || VisibleSideFolds!=SideFolds;
    if (Bent || VisibleIntegrity!=Integrity)
    {
        VisiblePanes=BrokenPanes;
        if (Bent) VisibleSideFolds=SideFolds;
        if (Bent) VisibleDents=Crumple;
        VisibleIntegrity=Integrity;
        if (Integrity==100) BurstAge=10;
    }
    if (Bent || PitsDirty || DisplayedPits!=Pits.Num()) RefreshPits(Bent || PitsDirty);
    if (Integrity>45 && BurstAge>2)
    {
        if (SmokeAge>0) for (auto& Cloud:Plume) Cloud->SetVisibility(false);
        SmokeAge=0;
        return;
    }
    if (Plume.IsEmpty())
    {
        auto* Puff=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Plane"));
        auto* Mask=PlumeMap();
        auto* Soft=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Translucent"));
        auto* Chip=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Shadyport/Art/Clay/SM_Bevel"));
        auto* Bright=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_light"));
        auto* Ember=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Shadyport/Art/Palette/M_amber"));
        auto* Light=NewObject<UPointLightComponent>(this);
        Light->SetupAttachment(GetRootComponent());
        Light->SetRelativeLocation(FVector(40,0,96));
        Light->SetCastShadows(false);
        Light->SetAttenuationRadius(650.f);
        Light->SetLightColor(FLinearColor(1.f,.23f,.037f));
        Light->SetVisibility(false);
        Light->RegisterComponent();
        for (int32 I=0;I<36;++I)
        {
            auto* Cloud=NewObject<UStaticMeshComponent>(this);
            Cloud->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Cloud->SetCanEverAffectNavigation(false);
            Cloud->SetCastShadow(false);
            Cloud->SetStaticMesh(I>=24 ? Chip : Puff);
            if (I>=24) Cloud->SetMaterial(0,I%2 ? Ember : Bright);
            else if (Soft && Mask)
            {
                auto* Mat=Cloud->CreateDynamicMaterialInstance(0,Soft);
                Mat->SetTextureParameterValue(TEXT("SlateUI"),Mask);
                Mat->SetScalarParameterValue(TEXT("OpacityFromTexture"),1.f);
                Mat->SetVectorParameterValue(TEXT("BackColor"),FLinearColor::Transparent);
                Cloud->SetTranslucentSortPriority(I<2 ? 3 : I<9 ? 2 : 1);
            }
            Cloud->SetVisibility(false);
            Cloud->RegisterComponent();
            Plume.Add(Cloud);
        }
    }
    if (auto* Light=FindComponentByClass<UPointLightComponent>())
    {
        const bool Lit=BurstAge<.54f;
        if (Lit) Light->SetIntensity(55000.f*FMath::Square(1.f-BurstAge/.54f));
        if (Light->IsVisible()!=Lit) Light->SetVisibility(Lit);
    }
    const FVector Base=GetActorLocation()+FVector(0,0,16);
    const FVector Hood=Base+GetActorForwardVector()*(128.*EngineEnd());
    const auto* Viewer=GetWorld()->GetFirstPlayerController();
    const auto* Camera=Viewer ? Viewer->PlayerCameraManager.Get() : nullptr;
    const FVector Eye=Camera ? Camera->GetCameraLocation() : Base+FVector(-800,0,320);
    for (int32 I=0;I<Plume.Num();++I)
    {
        auto* Cloud=Plume[I].Get();
        const bool Flame=I<9;
        const bool Smoke=I>=16 && I<24;
        const bool Spark=I>=24;
        if ((!Smoke && BurstAge>1.8f) || (Smoke && Running() && I%2))
        {
            if (Cloud->IsVisible()) Cloud->SetVisibility(false);
            continue;
        }
        const double T=Smoke ? FMath::Frac(SmokeAge*.59+I*.125) :
            (BurstAge-.022*(I%5))/(Spark ? .55+.08*(I%4) : Flame ? .56+.05*(I%3) : 1.15+.12*(I%4));
        if (T<0 || T>=1)
        {
            if (Cloud->IsVisible()) Cloud->SetVisibility(false);
            continue;
        }
        const double A=I*2.39996;
        const FVector Radial(FMath::Cos(A),FMath::Sin(A),0);
        const double Ease=1.-FMath::Square(1.-T);
        const double Bloom=FMath::Sin(PI*T);
        if (Spark)
        {
            const FVector Out=Radial*(310.+47.*(I%4))+FVector(0,0,146.+65.*(I%5));
            const FVector P=Base+Out*T-FVector(0,0,175*T*T);
            const FVector Size=FVector(1.05,.049,.049)*FMath::Max(.0001,Bloom*(1.-T));
            Cloud->SetWorldTransform(FTransform((Out-FVector(0,0,350*T)).Rotation(),P,Size));
        }
        else
        {
            const double Width=Smoke ? (Running()?88.:142.) : Flame ? (I<2?240.:152.+I%4*21.) : 154.+I%3*36.;
            const double Size=Width*(Smoke ? .25+T : .26+.84*Ease);
            const double Span=Flame ? (I<2 ? 47. : 147.) : 166.+12.*(I%4);
            const FVector P=Smoke ? Hood+Radial*(6.+10.*T)+FVector(-58*T,0,7+T*198.)
                    -GetActorForwardVector()*(Speed*.23*T) :
                Base+Radial*Ease*Span+FVector(0,0,T*(Flame ? 74.+31*(I%4) : 235.+42*(I%4)));
            const FQuat Look=FRotationMatrix::MakeFromZ((Eye-P).GetSafeNormal()).ToQuat();
            const FQuat SpinCloud(FVector::UpVector,A+(I%2 ? T : -T)*1.45);
            Cloud->SetWorldTransform(FTransform(Look*SpinCloud,P,FVector(Size*.01,Size*.012,1)));
            if (auto* Mat=Cast<UMaterialInstanceDynamic>(Cloud->GetMaterial(0)))
            {
                const bool Hot=I<2;
                FLinearColor Tint=Flame ? (Hot ? FLinearColor(6.f,2.4f,.56f) :
                    FLinearColor(3.1f, .22f+.085f*(I%4),.038f)) :
                    FLinearColor(.028f,.044f,.058f)*(I%3==0 ? 2.3f : 1.f);
                Tint.A=Flame ? FMath::Min(1.f,float(Bloom*1.35)) :
                    float(Bloom*(Smoke ? (Running()?.32:.66) : .90));
                Mat->SetVectorParameterValue(TEXT("TintColorAndOpacity"),Tint);
            }
        }
        if (!Cloud->IsVisible()) Cloud->SetVisibility(true);
    }
    SmokeAge+=Dt;
    BurstAge+=FMath::Min(Dt,.10f);
}
