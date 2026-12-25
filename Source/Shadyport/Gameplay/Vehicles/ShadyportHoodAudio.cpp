#include "ShadyportSfx.h"
#include "Components/AudioComponent.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"

void PlayHoodAudio(AActor* Car, const FVector& Point, bool bOpening)
{
    if (!IsValid(Car) || Car->GetNetMode() == NM_DedicatedServer) return;

    // Original gallery cues, decoded to interleaved stereo PCM16 at 48 kHz.
    static TArray<uint8> Clips[2];
    TArray<uint8>& Clip = Clips[bOpening ? 0 : 1];
    if (Clip.IsEmpty())
    {
        const FString File = FPaths::ProjectContentDir() / TEXT("Shadyport/Fleet") /
            (bOpening ? TEXT("hood-open.pcm") : TEXT("hood-close.pcm"));
        if (!FFileHelper::LoadFileToArray(Clip, *File) || Clip.IsEmpty()) return;
    }

    USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>();
    Wave->SetSampleRate(48000);
    Wave->NumChannels = 2;
    Wave->Duration = Clip.Num() / (48000.f * 4.f);
    Wave->QueueAudio(Clip.GetData(), Clip.Num());
    ShadyportSfx::Route(Wave); // The Effects volume, like every other gesture.
    // Full level for whoever is at the car, gone at 18 m like the boot always was.
    auto* Space = NewObject<USoundAttenuation>(Wave);
    Space->Attenuation.bSpatialize = true;
    Space->Attenuation.bAttenuate = true;
    Space->Attenuation.AttenuationShapeExtents = FVector(600.f, 0.f, 0.f);
    Space->Attenuation.FalloffDistance = 1200.f;
    Space->Attenuation.NonSpatializedRadiusStart = 600.f;
    Space->Attenuation.NonSpatializedRadiusEnd = 200.f;
    // Both sit at -20 dB after the game mix, like the armour plate. The closing take is much hotter.
    if (UAudioComponent* Audio = UGameplayStatics::SpawnSoundAtLocation(
        Car, Wave, Point, FRotator::ZeroRotator, bOpening ? .19f : .093f, 1.f, 0.f, Space))
    {
        // Procedural streams may keep playing silence after their queue drains.
        Audio->StopDelayed(Wave->Duration + 0.1f);
    }
}
