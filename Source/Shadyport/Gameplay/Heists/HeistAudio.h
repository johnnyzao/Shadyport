#pragma once

#include "Components/AudioComponent.h"
#include "GameFramework/Actor.h"
#include "ShadyportSfx.h"
#include "TimerManager.h"

namespace BayHeists::Audio
{
    // Local playback only. The replicated house owns the alarm interval.
    inline UAudioComponent* StartAlarm(AActor* Source)
    {
        if (!IsValid(Source) || !IsValid(Source->GetRootComponent())) return nullptr;
        UWorld* World=Source->GetWorld();
        if (!ShadyportSfx::CanPlay(World)) return nullptr;
        USoundWave* Siren=ShadyportSfx::Load(TEXT("Siren"));
        if (!Siren || Siren->GetDuration()<=0.f) return nullptr;

        auto* Playing=NewObject<UAudioComponent>(Source);
        Playing->bAutoActivate=false;
        Playing->bAutoDestroy=false;
        Playing->bStopWhenOwnerDestroyed=true;
        Playing->SetupAttachment(Source->GetRootComponent());
        Playing->SetSound(Siren);
        Playing->bAllowSpatialization=true;
        Playing->bOverrideAttenuation=true;
        auto& Range=Playing->AttenuationOverrides;
        Range.bAttenuate=true;
        Range.bSpatialize=true;
        Range.AttenuationShape=EAttenuationShape::Sphere;
        Range.DistanceAlgorithm=EAttenuationDistanceModel::Linear;
        Range.AttenuationShapeExtents=FVector(500.f,0.f,0.f);
        Range.FalloffDistance=12000.f-Range.AttenuationShapeExtents.X;
        Playing->RegisterComponent();
        Playing->Play();

        // ApoioV2/Siren is shared and non-looping. Retry even if the previous
        // pulse was culled outside the radius. The delegate holds a weak UObject.
        FTimerHandle Pulse;
        World->GetTimerManager().SetTimer(Pulse,
            FTimerDelegate::CreateUObject(Playing,&UAudioComponent::Play,0.f),
            Siren->GetDuration(),true);
        return Playing;
    }

    inline void StopAlarm(UAudioComponent* Playing)
    {
        if (!IsValid(Playing)) return;
        if (UWorld* World=Playing->GetWorld())
            World->GetTimerManager().ClearAllTimersForObject(Playing);
        Playing->Stop();
        Playing->DestroyComponent();
    }
}
