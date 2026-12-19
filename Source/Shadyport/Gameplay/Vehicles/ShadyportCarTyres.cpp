#include "ShadyportCar.h"
#include "ShadyportContact.h"
#include "ShadyportSfx.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

int32 AShadyportCar::TyreIndex(const UPrimitiveComponent* Part) const
{
    if (!Part) return INDEX_NONE;
    return (FleetVariant ? FleetWheels : Wheels).IndexOfByPredicate(
        [Part](const TObjectPtr<UStaticMeshComponent>& Wheel) { return Wheel.Get()==Part; });
}

ShadyportTyres::State AShadyportCar::TyreState(int32 Wheel) const
{
    return ShadyportTyres::At(TyreHits,Wheel,bArmouredTyres);
}

FVector AShadyportCar::WheelHub(int32 Wheel) const
{
    if (FleetVariant) return FleetHubs.IsValidIndex(Wheel) ? FleetHubs[Wheel] : FVector::ZeroVector;
    return {Wheel<2 ? 151. : -141.,Wheel%2 ? 87. : -87.,26.};
}

bool AShadyportCar::HitTyre(const UPrimitiveComponent* Part)
{
    if (!HasAuthority() || bBurnt) return false;
    const int32 Wheel=TyreIndex(Part);
    const uint32 Next=ShadyportTyres::Hit(TyreHits,Wheel,bArmouredTyres);
    if (Next==TyreHits) return false;
    TyreHits=Next;
    ForceNetUpdate();
    return true;
}

void AShadyportCar::SetArmouredTyres(bool bArmoured)
{
    if (!HasAuthority()) return;
    // Fitting another set also replaces the damaged ones.
    bArmouredTyres=bArmoured;
    TyreHits=0;
    ForceNetUpdate();
}

ShadyportDriving::Flats AShadyportCar::TyreFlats() const
{
    ShadyportDriving::Flats Out;
    if (!TyreHits) return Out;
    float Loss[4]={};
    int32 Count[4]={};
    for (int32 I=0;I<(FleetVariant ? FleetWheels : Wheels).Num();++I)
    {
        const FVector Hub=WheelHub(I);
        const int32 Corner=(Hub.X>0 ? 0 : 2)+(Hub.Y>0 ? 1 : 0);
        Loss[Corner]+=ShadyportTyres::Loss(TyreState(I));
        ++Count[Corner];
    }
    for (int32 I=0;I<4;++I) if (Count[I]) Loss[I]/=Count[I];
    if (IsMotorcycle()) return {Loss[0],Loss[0],Loss[2],Loss[2]};
    return {Loss[0],Loss[1],Loss[2],Loss[3]};
}

float AShadyportCar::TyreDrop(int32 Wheel)
{
    const auto State=TyreState(Wheel);
    return State==ShadyportTyres::State::Sound ? 0.f : ShadyportTyres::Sink(State,float(WheelHub(Wheel).Z+14.),WheelRim(Wheel));
}

void AShadyportCar::UpdateTyres(float Dt)
{
    using namespace ShadyportTyres;
    const auto& Parts=FleetVariant ? FleetWheels : Wheels;
    const int32 Count=Parts.Num();
    if (TyreSink.Num()!=Count || SoundWheels.Num()!=Count)
    {
        SoundWheels.Reset();
        for (const auto& Part:Parts) SoundWheels.Add(FleetVariant ? Part->GetStaticMesh().Get() : OriginalWheel.Get());
        TyreSink.Init(0.f,Count);
        bTyresShown=false;
    }
    if (TyreTrail.Num()!=Count) TyreTrail.Init(0.f,Count);
    const bool bShow=GetNetMode()!=NM_DedicatedServer && FApp::CanEverRender();
    int32 Bare=0;
    for (int32 I=0;I<Count;++I) Bare+=TyreState(I)==State::Rim;
    if (bShow && TyreHits && Bursts.IsEmpty() && ShadyportSfx::CanPlay(GetWorld()))
    {
        for (int32 I=1;I<=4;++I)
        {
            auto* Wave=LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/Shadyport/Audio/Rim/TyreBurst%d.TyreBurst%d"),I,I));
            ShadyportSfx::Route(Wave);
            Bursts.Add(Wave);
        }
        BurstSpace=NewObject<USoundAttenuation>(this);
        BurstSpace->Attenuation.bAttenuate=false;
        BurstSpace->Attenuation.bSpatialize=true;
    }
    const FVector Travel=FRotator(0,GetActorRotation().Yaw+Slip,0).Vector()*Speed;
    for (int32 I=0;I<Count;++I)
    {
        // The hub of a sound wheel sits one radius above the ground, 14 cm below the body origin.
        const float Radius=float(WheelHub(I).Z+14.);
        const auto Now=TyreState(I);
        const auto Before=bTyresShown ? At(ShownTyreHits,I,bShownArmour) : State::Sound;
        const float Goal=TyreDrop(I);
        TyreSink[I]=bTyresShown ? FMath::FInterpConstantTo(TyreSink[I],Goal,Dt,70.f) : Goal;
        if (!bShow) continue;
        const FVector Side=GetActorRightVector()*(WheelHub(I).Y>0 ? 1. : -1.);
        if (Now!=Before || !bTyresShown)
        {
            PitsDirty=true;
            auto* Worn=WornWheel(I);
            Parts[I]->SetStaticMesh(Worn ? Worn : SoundWheels[I].Get());
            // Cars already damaged when they come into view stay quiet.
            if (bTyresShown && Now>Before)
            {
                ShadyportContact::BurstTyre(GetWorld(),Parts[I]->GetComponentLocation(),Side,Travel,Radius);
                PlayBurst(I);
            }
        }
        if (Now==State::Sound) { TyreTrail[I]=0; continue; }
        TyreTrail[I]+=FMath::Abs(Speed)*Dt;
        // The same total of sparks however many rims touch the road.
        const float Every=20.f*Bare;
        if (TyreTrail[I]<Every || FMath::Abs(Speed)<220.f) continue;
        // A slow frame may cover several of them. Two are enough.
        const int32 Pieces=FMath::Min(2,int32(TyreTrail[I]/Every));
        TyreTrail[I]=FMath::Fmod(TyreTrail[I],Every);
        const FVector Ground=Parts[I]->GetComponentLocation()-FVector(0,0,Radius-Goal);
        for (int32 N=0;N<Pieces;++N) ShadyportContact::DragTyre(GetWorld(),Ground-Travel*(Dt*N*.5f),Side,Travel);
    }
    ShownTyreHits=TyreHits;
    bShownArmour=bArmouredTyres;
    bTyresShown=true;
    PoseTyres();
    if (bShow) UpdateRims(Dt);
}

void AShadyportCar::PlayBurst(int32 Wheel)
{
    const auto* PC=GetWorld()->GetFirstPlayerController();
    if (Bursts.IsEmpty() || !PC || !PC->GetPawn()) return;
    // Each tyre of a car sounds different from the last one.
    static int32 Take=0;
    auto* Wave=Bursts[Take++%Bursts.Num()].Get();
    // A bang carries much further than the rolling sounds of the car.
    const float Near=FMath::Clamp(1.f-FVector::Distance(PC->GetPawn()->GetActorLocation(),GetActorLocation())/9000.f,0.f,1.f);
    const float Gain=.8f*FMath::Square(Near);
    if (!Wave || Gain<.005f) return;
    // Same trick as the rims: further out, so that the side is clear from the chase camera.
    FVector Place=WheelHub(Wheel);
    Place.Y+=Place.Y>0 ? 350. : -350.;
    UGameplayStatics::PlaySoundAtLocation(this,Wave,GetActorTransform().TransformPosition(Place),Gain,FMath::FRandRange(.95f,1.05f),0.f,BurstSpace);
}

void AShadyportCar::UpdateRims(float Dt)
{
    if (!ShadyportSfx::CanPlay(GetWorld())) return;
    const auto* PC=GetWorld()->GetFirstPlayerController();
    const float Distance=PC && PC->GetPawn() ? FVector::Distance(PC->GetPawn()->GetActorLocation(),GetActorLocation()) : 1.e5f;
    const float Near=FMath::Clamp(1.f-Distance/3200.f,0.f,1.f);
    const float V=FMath::Min(1.f,FMath::Abs(Speed)/DriveTune().ForwardSpeed);
    for (int32 Right=0;Right<2;++Right)
    {
        FVector Place=FVector::ZeroVector;
        int32 Bare=0;
        for (int32 I=0;I<TyreSink.Num();++I)
        {
            const FVector Hub=WheelHub(I);
            if ((Hub.Y>0)!=(Right!=0) || TyreState(I)!=ShadyportTyres::State::Rim) continue;
            Place+=Hub;
            ++Bare;
        }
        auto& Voice=RimAudio[Right];
        const float Gain=Bare ? .42f*FMath::Pow(V,.35f)*FMath::Min(1.25f,.85f+.15f*Bare)*Near : 0.f;
        if (Gain<.001f || V<.015f)
        {
            if (Voice && Voice->IsPlaying()) Voice->FadeOut(.08f,0.f);
            continue;
        }
        if (!Voice)
        {
            auto* Wave=LoadObject<USoundWave>(nullptr,TEXT("/Game/Shadyport/Audio/Rim/RimRoll.RimRoll"));
            if (!Wave) return;
            ShadyportSfx::Route(Wave);
            Voice=NewObject<UAudioComponent>(this);
            Voice->bAutoActivate=false;
            Voice->SetupAttachment(Hull);
            Voice->bAllowSpatialization=true;
            // Distance is handled above, as in the other layers. Only the direction comes from the engine.
            Voice->bOverrideAttenuation=true;
            Voice->AttenuationOverrides.bAttenuate=false;
            Voice->AttenuationOverrides.bSpatialize=true;
            Voice->AttenuationOverrides.SpatializationAlgorithm=ESoundSpatializationAlgorithm::SPATIALIZATION_Default;
            Voice->SetSound(Wave);
            Voice->RegisterComponent();
        }
        // The chase camera sits far behind, where both sides of a car are almost straight ahead.
        // Push the source outwards so that the burst side is unmistakable.
        Place/=Bare;
        Place.Y+=Right ? 350. : -350.;
        Voice->SetRelativeLocation(Place);
        Voice->SetVolumeMultiplier(Gain);
        Voice->SetPitchMultiplier(.72f+.62f*V);
        // Two sides never start on the same sample, which would fold them into one centred source.
        if (!Voice->IsPlaying()) Voice->FadeIn(.05f,1.f,Right ? 1.7f : 0.f);
    }
}

void AShadyportCar::PoseTyres()
{
    const int32 Count=TyreSink.Num();
    TyreLift.Init(0.f,Count);
    TyreHeave=TyrePitch=TyreRoll=0.f;
    if (!Count || !TyreSink.ContainsByPredicate([](float Drop) { return Drop>0.f; })) return;

    // Rest the body on the plane that best fits the sunken hubs.
    double MeanX=0,MeanSink=0,AlongX=0,AlongY=0,SpreadX=0,SpreadY=0;
    for (int32 I=0;I<Count;++I) { MeanX+=WheelHub(I).X/Count; MeanSink+=TyreSink[I]/Count; }
    for (int32 I=0;I<Count;++I)
    {
        const FVector Hub=WheelHub(I);
        AlongX+=(Hub.X-MeanX)*TyreSink[I];
        AlongY+=Hub.Y*TyreSink[I];
        SpreadX+=FMath::Square(Hub.X-MeanX);
        SpreadY+=FMath::Square(Hub.Y);
    }
    const double SlopeX=SpreadX>0 ? AlongX/SpreadX : 0., SlopeY=SpreadY>0 ? AlongY/SpreadY : 0.;
    TyreHeave=float(MeanSink-SlopeX*MeanX);
    TyrePitch=-float(FMath::RadiansToDegrees(FMath::Atan(SlopeX)));
    TyreRoll=float(FMath::RadiansToDegrees(FMath::Atan(SlopeY)));
    // The wheels hang from the body, so return the part of the sag that is not theirs.
    for (int32 I=0;I<Count;++I)
    {
        const FVector Hub=WheelHub(I);
        TyreLift[I]=float(MeanSink+SlopeX*(Hub.X-MeanX)+SlopeY*Hub.Y)-TyreSink[I];
    }
}
