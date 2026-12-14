#include "FugaTrack.h"
#include "FugaKeys.h"
#include "FugaGallery.h"
#include "FugaCar.h"
#include "FugaContact.h"
#include "FugaDriving.h"
#include "FugaSettings.h"
#include "FugaSfx.h"
#include "AudioDevice.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Misc/ConfigCacheIni.h"
#include "Kismet/GameplayStatics.h"

namespace
{
    int32 ContactPanel(const AFugaCar& Car,const FVector& Outward)
    {
        const auto Local=Car.GetActorRotation().UnrotateVector(Outward);
        return FMath::Abs(Local.X)>=FMath::Abs(Local.Y) ? (Local.X>=0 ? 0 : 1) : (Local.Y<0 ? 2 : 3);
    }

    float PanelOrbit(int32 Panel)
    {
        constexpr float Yaws[]={-33,-148,-70,70};
        return Yaws[Panel];
    }
}

void FFugaTrack::Reset(int32 Index)
{
    if (Car->bEast && Partner.IsValid()) Swap(Car,Partner);
    auto& C=*Car.Get();
    Lane=Index;
    PairView=Lane==8;
    Inspect=AutoInspect=LastPair=false;
    Orbit=-80;
    Elevation=22;
    ContactAge=10;
    HitPanel=INDEX_NONE;
    InspectionBlend=0;
    Launched=PairHit=false;
    Pulses=0;
    PulseDelay=0;
    C.ResetDamage();
    Air=false;
    Velocity=Pitch=Roll=Vertical=AirTime=Metres=Impact=SlipPeak=0;
    Hits=Landings=0;
    C.Gas=C.Turn=C.Speed=C.Rack=C.Slip=C.Spin=C.SmoothYaw=0;
    C.Brake=false;
    C.Smooth=FVector(Lane==8 ? -4800. : Lane>=5 ? -5700. : 0.,Lanes[Lane],73);
    FVector Start=C.Smooth+FVector(425,375,0);
    double Yaw=180;
    if (Lane==5) Start=FVector(5000,Lanes[Lane],73);
    if (Lane==6) { Start=FVector(600,Lanes[Lane]+65,73); Yaw=90; }
    if (Lane==7) Start=C.Smooth+FVector(1350,1200,0);
    // Park across the open apron, aligned with the centre of the orange GT.
    if (Lane==8) { Start=C.Smooth+FVector(1950,0,0); Yaw=90; }
    if (!Partner.IsValid())
        Partner=C.GetWorld()->SpawnActor<AFugaCar>(Start,FRotator(0,Yaw,0));
    if (Partner.IsValid())
    {
        auto& B=*Partner.Get();
        B.Track=C.Track;
        B.bEast=true;
        B.Gas=B.Turn=B.Speed=B.Rack=B.Slip=B.Spin=0;
        B.Brake=false;
        B.Smooth=Start;
        B.SmoothYaw=Yaw;
        B.SetActorLocationAndRotation(Start,FRotator(0,Yaw,0));
        B.ResetDamage();
        B.ClearContact();
        B.ResetMotion();
        if (B.Skid) B.Skid->Stop();
    }
    C.SetActorLocationAndRotation(C.Smooth,FRotator::ZeroRotator);
    C.ClearContact();
    FugaContact::Clear(C.GetWorld());
    C.ResetMotion();
    for (auto* Vehicle:{Car.Get(),Partner.Get()})
    {
        if (!Vehicle) continue;
        if (!Vehicle->Skid)
        {
            Vehicle->Skid=NewObject<UAudioComponent>(Vehicle);
            Vehicle->Skid->bAutoActivate=false;
            Vehicle->Skid->SetupAttachment(Vehicle->Hull);
            Vehicle->Skid->SetSound(FugaSfx::Load(TEXT("GT_Skid")));
            Vehicle->Skid->RegisterComponent();
            Vehicle->LandingSound=FugaSfx::Load(TEXT("GT_Landing"));
        }
        Vehicle->Skid->Stop();
    }
}

void FFugaTrack::ShowContact(const FVector& Outward,bool Pair)
{
    LastPair=Pair;
    ContactAge=0;
    HitPanel=ContactPanel(*Car.Get(),Outward);
    AutoInspect=!Pair && !Reduced && !Inspect;
    if (!Inspect)
    {
        Orbit=PanelOrbit(HitPanel);
        Elevation=25;
    }
}

void FFugaTrack::SwitchCar()
{
    if (!Partner.IsValid() || Paused || Air || Lane==7) return;
    const float SpeedLimit=Lane==8 ? 25.f : 120.f;
    const auto Moving=[SpeedLimit](const AFugaCar& GT)
    {
        return FMath::Abs(GT.Speed)>SpeedLimit || GT.ContactVelocity.SizeSquared()>FMath::Square(SpeedLimit) ||
            FMath::Abs(GT.YawKick)>1.f;
    };
    if (Moving(*Car.Get()) || Moving(*Partner.Get())) return;
    Car->Gas=Car->Turn=0;
    Car->Brake=true;
    Swap(Car,Partner);
    PairView=AutoInspect=Inspect=false;
    InspectionBlend=0;
    Launched=PairHit=true;
    HitPanel=INDEX_NONE;
    if (LastPair)
    {
        // The struck GT can now face away from its original point of impact.
        const int32 Panel=Car->Contacts.IsEmpty() ? ContactPanel(*Car.Get(),Partner->GetActorLocation()-Car->GetActorLocation())
                                                 : int32(Car->Contacts.Last().Panel);
        Orbit=PanelOrbit(Panel);
        Elevation=25;
    }
    Car->Smooth=Car->GetActorLocation();
    Car->SmoothYaw=Car->GetActorRotation().Yaw;
    Car->ClearContact();
}

void FFugaTrack::BlastSample()
{
    if (Paused || Car->bBurnt) return;
    // Feed the same radial event the engine delivers to a vehicle in a match.
    const FVector Origin=Car->GetActorLocation()+Car->GetActorForwardVector()*155.+FVector(0,0,90);
    UGameplayStatics::ApplyRadialDamage(Car.Get(),100.f,Origin,210.f,nullptr,{},nullptr,nullptr,true);
}

void FFugaTrack::DamageSample()
{
    auto& C=*Car.Get();
    if (Paused || PulseDelay>0 || C.bBurnt) return;
    PulseDelay=.12f;
    FHitResult Hit;
    uint64 Address=0;
    uint8 Kind=0;
    const auto Pose=C.GetActorTransform();
    const double Y=(Pulses*37)%85-42;
    const double Z=(Pulses*17)%19-17;
    const double Front=C.CollisionExtent().X+78.;
    const double Height=C.FleetVariant==3 ? Z+45. : Z;
    if (!C.PanelContact(Pose.TransformPosition({Front,Y,Height}),Pose.TransformPosition({0,Y,Height}),Hit,Address,Kind)) return;
    ++Pulses;
    C.RegisterPulse(Address);
    FugaContact::Show(C.GetWorld(),Hit.ImpactPoint,Hit.ImpactNormal,Kind,Reduced,false);
    if (!Muted && FugaSfx::CanPlay(C.GetWorld()))
        if (auto* S=FugaSfx::Load(TEXT("Metal"))) UGameplayStatics::PlaySound2D(&C,S,.4f);
}

void FFugaTrack::StepPartner(float H)
{
    if (!Partner.IsValid()) return;
    AFugaCar& B=*Partner.Get();
    const bool Drive=Lane==5 && Launched && !PairHit && B.Running();
    const float Yaw=FugaDriving::Advance(H,Drive ? FugaDriving::Power(B.Integrity) : 0.f,0,!B.Running(),
        B.Speed,B.Rack,B.Slip,B.DriveTune())+B.RotatePush(H);
    if (!B.Speed && B.ContactVelocity.IsZero() && Yaw==0) return;
    FRotator Face(0,B.GetActorRotation().Yaw+Yaw,0);
    const FVector From=B.GetActorLocation();
    const FVector Travel=FRotator(0,Face.Yaw+B.Slip,0).Vector();
    const FVector To=From+(Travel*B.Speed+B.ContactVelocity)*H;
    const FVector End=B.SweepDrive(From,To,Face,Travel,H);
    B.SetActorLocationAndRotation(End,Face);
}

void FFugaTrack::Step(float Dt)
{
    auto& C=*Car.Get();
    auto* World=C.GetWorld();
    PulseDelay=FMath::Max(0.f,PulseDelay-Dt);
    Launched|=C.Gas>0;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(TrackDrive),false,&C);
    if (Partner.IsValid()) Query.AddIgnoredActor(Partner.Get());
    auto Cue=[&](USoundWave* Sound,float Gain)
    {
        if (Sound && !Muted && FugaSfx::CanPlay(World))
            UGameplayStatics::PlaySound2D(&C,Sound,Gain);
    };
    float Left=FMath::Min(Dt,.15f);
    while (Left>0)
    {
        const float H=FMath::Min(Left,1.f/120);
        Left-=H;
        StepPartner(H);
        if (!C.Running()) { C.Gas=C.Turn=0; C.Brake=true; }
        if (!Air && C.Speed==0 && C.Gas==0 && C.ContactVelocity.IsZero() && C.YawKick==0)
        {
            if (Partner.IsValid()) continue;
            break;
        }
        // Hold the launch velocity in flight. Brakes and steering need ground contact.
        const float Turn=Air ? 0 : FugaDriving::Advance(H,C.Gas*FugaDriving::Power(C.Integrity),C.Turn,C.Brake,C.Speed,C.Rack,C.Slip,C.DriveTune())+C.RotatePush(H);
        FRotator Facing(0,C.GetActorRotation().Yaw+Turn,0);
        const FVector Travel=FRotator(0,Facing.Yaw+C.Slip,0).Vector();
        const FVector From=C.GetActorLocation();
        FVector To=From+(Travel*C.Speed+C.ContactVelocity)*H;
        FHitResult Ground;
        // Decks answer the downward probe. Solid obstacles answer the chassis sweep.
        if (!World->LineTraceSingleByChannel(Ground,To+FVector(0,0,1200),To-FVector(0,0,2400),ECC_Visibility,Query))
        {
            Reset(Lane);
            break;
        }
        // A tilted box exposes a short, steep end face beyond its lip. Treat that
        // face as a drop to the quay, never as a downward launch surface.
        const bool OnDeck=Ground.ImpactNormal.Z>.8;
        const double Floor=OnDeck ? Ground.ImpactPoint.Z+73 : 73;
        const FVector N=OnDeck ? Ground.ImpactNormal : FVector::UpVector;
        if (Floor>From.Z+30)
        {
            C.Speed=C.Slip=C.Rack=0;
            C.ContactVelocity=FVector::ZeroVector;
            if (!Air) { Vertical=0; break; }
            To=From;
        }
        else To=C.SweepDrive(From,To,Facing,Travel,H);
        if (!Air && From.Z-Floor>20)
        {
            Air=true;
            Launch=From;
            AirTime=Metres=0;
        }
        if (Air)
        {
            AirTime+=H;
            Vertical+=World->GetGravityZ()*H;
            To.Z=From.Z+Vertical*H;
            Metres=FVector::Dist2D(Launch,To)*.01f;
            const float Attitude=FMath::RadiansToDegrees(FMath::Atan2(Vertical,FMath::Max(650.f,FMath::Abs(C.Speed))));
            Pitch=FMath::FInterpTo(Pitch,FMath::Clamp(Attitude,-13.f,18.f),H,4.f);
            if (Vertical<0) Pitch=FMath::Max(Pitch,-float(FMath::Max(0.,To.Z-Floor))*.20f);
            Roll=FMath::FInterpTo(Roll,0.f,H,3.f);
            if (To.Z<=Floor)
            {
                ++Landings;
                Cue(C.LandingSound,FMath::Clamp(-Vertical/1000.f,.32f,1.f));
                Air=false;
            }
        }
        if (!Air)
        {
            const FVector Forward=Facing.Vector();
            To.Z=Floor;
            Vertical=-FVector::DotProduct(N,Travel)*C.Speed/FMath::Max(.5,N.Z);
            Pitch=FMath::RadiansToDegrees(FMath::Atan2(-FVector::DotProduct(N,Forward),N.Z));
            Roll=FMath::RadiansToDegrees(FMath::Atan2(FVector::DotProduct(N,FVector::CrossProduct(FVector::UpVector,Forward)),N.Z));
            if (!Reduced) Roll+=C.Rack*FMath::Abs(C.Speed)/2950.f*2.7f;
        }
        C.SetActorLocationAndRotation(To,FRotator(Pitch,Facing.Yaw,Roll));
    }
    Velocity=FMath::Abs(C.Speed)*.036f;
    SlipPeak=FMath::Max(SlipPeak,FMath::Abs(C.Slip));
}

void AFugaGallery::SetupTrack()
{
    Track=MakeShared<FFugaTrack>();
    auto& T=*Track;
    int32 Volume=100;
    if (GConfig && !GGameUserSettingsIni.IsEmpty())
    {
        GConfig->GetInt(FugaSettings::Section,FugaSettings::Volume,Volume,GGameUserSettingsIni);
        GConfig->GetBool(FugaSettings::Section,FugaSettings::Motion,bReduced,GGameUserSettingsIni);
    }
    FugaSfx::ApplyMaster(GetWorld(),Volume);
    bReduced|=GetWorld()->URL.HasOption(TEXT("Comfort"));
    T.Build(GetWorld());
    FugaContact::Prepare(GetWorld());
    T.Car=GetWorld()->SpawnActor<AFugaCar>(FVector(0,0,73),FRotator::ZeroRotator);
    T.Car->Track=Track;
    const FString Model=GetWorld()->URL.GetOption(TEXT("Frota="),TEXT(""));
    if (!Model.IsEmpty()) T.Car->SelectFleetCar(FCString::Atoi(*Model));
    T.Reset(Model.IsEmpty() ? 8 : 0);
    SwitchView(EGalleryView::Track);
    TrackTick(0);
    UE_LOG(LogTemp,Display,TEXT("FUGA_TRACK ready lanes=%d audio=%d"),T.Count,int32(FugaSfx::CanPlay(GetWorld())));
}

void AFugaGallery::TrackAction(FKey K)
{
    auto& T=*Track;
    if (!T.Paused && !T.Air && T.Car.IsValid() && FMath::Abs(T.Car->Speed)<25.f)
    {
        const FKey Choices[]={EKeys::Zero,EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
        static_assert(UE_ARRAY_COUNT(Choices)==AFugaCar::LastGarageCar+1);
        for (int32 Index=0;Index<UE_ARRAY_COUNT(Choices);++Index)
            if (K==Choices[Index])
            {
                if (T.Car->bEast && T.Partner.IsValid()) Swap(T.Car,T.Partner);
                if (T.Car->SelectFleetCar(Index))
                {
                    T.Car->bOpen=false;
                    T.Car->OpenAngle=0;
                    T.Reset(0);
                }
                return;
            }
        if (K==EKeys::O) { T.Car->bOpen=!T.Car->bOpen; return; }
    }
    if (K==EKeys::Escape)
    {
        T.Paused=!T.Paused;
        SetCursorMode(T.Paused);
    }
    else if (K==EKeys::BackSpace && T.Paused)
        UGameplayStatics::OpenLevel(this,TEXT("/Game/Fuga/Maps/Mostruario"));
    else if (K==EKeys::F1) bReduced=!bReduced;
    else if (K==EKeys::M) T.Muted=!T.Muted;
    else if (K==EKeys::Q) T.SwitchCar();
    else if (K==EKeys::V && !T.Paused)
    {
        T.Inspect=!(T.Inspect || T.AutoInspect);
        T.PairView=T.AutoInspect=false;
    }
    else if (K==EKeys::SpaceBar && T.Lane==7) T.DamageSample();
}

void AFugaGallery::TrackTick(float Dt)
{
    auto& T=*Track;
    auto& C=*T.Car.Get();
    T.Reduced=bReduced;
    auto Axis=[this](FKey A,FKey B){return int(IsInputKeyDown(A))-int(IsInputKeyDown(B));};
    C.Gas=T.Lane==7 ? 0 : Axis(FugaKeys::Get(EFugaAction::Forward),FugaKeys::Get(EFugaAction::Backward));
    if (!T.Paused && T.Lane==7 && IsInputKeyDown(FugaKeys::Get(EFugaAction::Jump))) T.DamageSample();
    C.Turn=Axis(FugaKeys::Get(EFugaAction::Right),FugaKeys::Get(EFugaAction::Left));
    C.Brake=IsInputKeyDown(FugaKeys::Get(EFugaAction::Jump));
    const bool Manoeuvring=C.Gas<0 || C.Turn!=0 || C.Brake;
    const float Speed=FMath::Abs(C.Speed);
    FMinimalViewInfo Camera;
    C.Follow(Dt,Camera);
    if (!T.Paused)
    {
        T.ContactAge+=Dt;
        if (Speed>=245.f || (T.Reduced && C.Gas!=0)) T.PairView=false;
        if (C.Gas<0 || (T.ContactAge>.45f && FMath::Abs(C.Speed)>380)) T.AutoInspect=false;
        if (T.Inspect || (T.AutoInspect && T.InspectionBlend>.95f))
        {
            float DX=0,DY=0;
            GetInputMouseDelta(DX,DY);
            T.Orbit+=DX*.28f;
            T.Elevation=FMath::Clamp(T.Elevation-DY*.2f,5.f,70.f);
        }
        const float Goal=(T.Inspect || (T.AutoInspect && T.ContactAge>.14f && FMath::Abs(C.Speed)<170)) ? 1.f : 0.f;
        T.InspectionBlend=T.Reduced ? Goal : FMath::FInterpTo(T.InspectionBlend,Goal,Dt,7.5f);
    }
    if (T.PairView && T.Partner.IsValid())
    {
        const auto Other=T.Partner->GetActorLocation();
        const auto Centre=(Other+C.GetActorLocation())*.5+FVector(0,0,39);
        const double Span=FVector::Dist2D(C.GetActorLocation(),Other);
        const double Distance=FMath::Clamp(605.+.89*Span,1050.,2260.);
        const FVector Eye=Centre+FVector(-.205,1.,.326)*Distance;
        const float Blend=1.f-FMath::SmoothStep(0.f,245.f,Speed);
        Camera.Location=FMath::Lerp(Camera.Location,Eye,Blend);
        Camera.Rotation=FMath::Lerp(Camera.Rotation,(Centre-Eye).Rotation(),Blend);
        Camera.FOV=FMath::Lerp(Camera.FOV,65.f,Blend);
    }
    else if (T.Lane==8 && T.LastPair && T.Partner.IsValid() && !T.Reduced && !Manoeuvring && !T.Inspect &&
        T.ContactAge<1.6f)
    {
        const FVector From=C.GetActorLocation();
        const FVector Other=T.Partner->GetActorLocation();
        const FVector Offset=(Other-From)*.5;
        const FVector Aim=From+Offset.GetClampedToMaxSize(360.)+FVector(0,0,48);
        const FRotator Heading(0,Camera.Rotation.Yaw,0);
        const double Side=T.HitPanel==2 ? -1. : 1.;
        const FVector Desired=Aim+Heading.RotateVector(FVector(-875,675*Side,344));
        FHitResult Hit;
        const FVector Eye=GetWorld()->SweepSingleByChannel(Hit,Aim,Desired,FQuat::Identity,ECC_Camera,
            FCollisionShape::MakeSphere(18),FCollisionQueryParams(SCENE_QUERY_STAT(PairContactView),false,&C)) ? Hit.Location : Desired;
        const float Framing=C.Gas>0 ? .16f : FMath::Lerp(.72f,.16f,FMath::SmoothStep(100.f,440.f,Speed));
        const float Blend=Framing*FMath::SmoothStep(0.f,.20f,T.ContactAge)*(1.f-FMath::SmoothStep(.76f,1.6f,T.ContactAge));
        Camera.Location=FMath::Lerp(Camera.Location,Eye,Blend);
        Camera.Rotation=FMath::Lerp(Camera.Rotation,(Aim-Eye).Rotation(),Blend);
    }
    if (T.InspectionBlend>.001f)
    {
        const auto Centre=C.GetActorLocation()+FVector(0,0,16);
        const auto Aim=FRotator(T.Elevation,C.GetActorRotation().Yaw+T.Orbit,0);
        const auto Eye=Centre+Aim.Vector()*808.;
        FHitResult Hit;
        const auto At=GetWorld()->SweepSingleByChannel(Hit,Centre,Eye,FQuat::Identity,ECC_Camera,
            FCollisionShape::MakeSphere(18),FCollisionQueryParams(SCENE_QUERY_STAT(PanelView),false,&C)) ? Hit.Location : Eye;
        const float K=T.InspectionBlend;
        // A wall can cut a short orbit through the bonnet. Raise the eye
        // above the contact instead of clipping the camera into a panel.
        const FVector SafeEye=FVector::DistSquared(Centre,At)<FMath::Square(440.) ?
            At+FVector(0,0,500) : At;
        Camera.Location=FMath::Lerp(Camera.Location,SafeEye,K);
        Camera.Rotation=FMath::Lerp(Camera.Rotation,(Centre-SafeEye).Rotation(),K);
        Camera.FOV=FMath::Lerp(Camera.FOV,57.f,K);
    }
    if (IsInputKeyDown(EKeys::C))
    {
        const FRotator Heading(0,C.GetActorRotation().Yaw,0);
        const FVector Centre=C.GetActorLocation()+FVector(0,0,20);
        const FVector Eye=Centre+Heading.RotateVector(FVector(-340,1310,304));
        FHitResult Hit;
        FCollisionQueryParams Q(SCENE_QUERY_STAT(TrackCamera),false,&C);
        Camera.Location=GetWorld()->SweepSingleByChannel(Hit,Centre,Eye,FQuat::Identity,ECC_Camera,
            FCollisionShape::MakeSphere(15),Q) ? Hit.Location : Eye;
        Camera.Rotation=(Centre+Heading.Vector()*108-Camera.Location).Rotation();
        Camera.FOV=65;
    }
    if (T.Lane==7 && !T.Inspect && !IsInputKeyDown(EKeys::C))
    {
        const FVector Centre=C.GetActorLocation()+FVector(0,0,58);
        Camera.Location=Centre+FVector(615,-695,245);
        Camera.Rotation=(Centre-Camera.Location).Rotation();
        Camera.FOV=63;
    }
#if !UE_BUILD_SHIPPING
    if (T.PitView)
    {
        const auto Pose=C.GetActorTransform();
        const bool Side=T.PitView==1;
        const FVector Centre=Pose.TransformPosition(Side ? FVector(0,-89,11) : FVector(198,0,-10));
        Camera.Location=Pose.TransformPosition(Side ? FVector(19,-264,57) : FVector(413,-42,46));
        Camera.Rotation=(Centre-Camera.Location).Rotation();
        Camera.FOV=49;
    }
#endif
    Lens->SetActorLocationAndRotation(Camera.Location,Camera.Rotation);
    Lens->GetCameraComponent()->SetFieldOfView(Camera.FOV);
}
