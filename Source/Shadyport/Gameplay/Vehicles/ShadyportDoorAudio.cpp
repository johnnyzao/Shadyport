#include "ShadyportDoorAudio.h"
#include "ShadyportSfx.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"

void ShadyportDoorAudio::Play(UWorld* World, const FVector& Position, bool bOpening)
{
    if (!IsValid(World) || World->GetNetMode() == NM_DedicatedServer ||
        !FApp::CanEverRender() || FParse::Param(FCommandLine::Get(), TEXT("NullRHI")) ||
        !World->AllowAudioPlayback()) return;

    constexpr float Inner = 450.f;
    const float Range = Reach(bOpening);
    float Gain = 0.8f;
    // Measure the short impact at the player, independent of chase camera distance.
    // Keep the latch as the spatial source and let openings use their original falloff.
    const APawn* Listener = bOpening ? nullptr : UGameplayStatics::GetPlayerPawn(World, 0);
    if (Listener)
    {
        const float Distance = FVector::Distance(Listener->GetActorLocation(), Position);
        if (Distance >= Range) return;
        Gain *= FMath::Sqrt(FMath::Min(1.f, (Range - Distance) / (Range - Inner)));
    }

    // Mono PCM16, stored alongside the staged bonnet cues.
    static TArray<uint8> Clips[2];
    TArray<uint8>& Clip = Clips[bOpening ? 1 : 0];
    if (Clip.IsEmpty())
    {
        const FString File = FPaths::ProjectContentDir() / TEXT("Shadyport/Fleet") /
            (bOpening ? TEXT("door-open01.pcm") : TEXT("door-direct01.pcm"));
        if (!FFileHelper::LoadFileToArray(Clip, *File) || Clip.IsEmpty()) return;
    }

    auto* Wave = NewObject<USoundWaveProcedural>();
    Wave->SetSampleRate(48000);
    Wave->NumChannels = 1;
    Wave->Duration = Clip.Num() / (48000.f * 2.f);
    Wave->QueueAudio(Clip.GetData(), Clip.Num());
    ShadyportSfx::Route(Wave); // The Effects volume, like every other gesture.

    auto* Space = NewObject<USoundAttenuation>(Wave);
    Space->Attenuation.bSpatialize = true;
    Space->Attenuation.bAttenuate = !Listener;
    Space->Attenuation.AttenuationShapeExtents = FVector(Inner, 0.f, 0.f);
    Space->Attenuation.FalloffDistance = Range - Inner;
    if (UAudioComponent* Audio = UGameplayStatics::SpawnSoundAtLocation(
        World, Wave, Position, FRotator::ZeroRotator, Gain, 1.f, 0.f, Space))
    {
        // Stop the procedural stream after its last buffer drains.
        Audio->StopDelayed(Wave->Duration + 0.1f);
#if !UE_BUILD_SHIPPING
        if (FParse::Param(FCommandLine::Get(),TEXT("DoorTestExit")) ||
            FParse::Param(FCommandLine::Get(),TEXT("VehicleReloadPair")))
            UE_LOG(LogTemp,Display,TEXT("DOOR_AUDIO samples=%d playing=%d opening=%d"),Clip.Num()/2,int32(Audio->IsPlaying()),int32(bOpening));
#endif
    }
}
