#include "ShadyportDoorAudio.h"
#include "ShadyportSfx.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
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
    Space->Attenuation.bAttenuate = true;
    Space->Attenuation.AttenuationShapeExtents = FVector(450.f, 0.f, 0.f);
    Space->Attenuation.FalloffDistance = Reach - 450.f;
    if (UAudioComponent* Audio = UGameplayStatics::SpawnSoundAtLocation(
        World, Wave, Position, FRotator::ZeroRotator, 0.8f, 1.f, 0.f, Space))
    {
        // Stop the procedural stream after its last buffer drains.
        Audio->StopDelayed(Wave->Duration + 0.1f);
#if !UE_BUILD_SHIPPING
        if (FParse::Param(FCommandLine::Get(),TEXT("DoorTestExit")))
            UE_LOG(LogTemp,Display,TEXT("DOOR_AUDIO samples=%d playing=%d"),Clip.Num()/2,int32(Audio->IsPlaying()));
#endif
    }
}
