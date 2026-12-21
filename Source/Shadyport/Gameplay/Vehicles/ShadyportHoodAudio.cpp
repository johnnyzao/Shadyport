#include "Components/AudioComponent.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"

void PlayHoodAudio(AActor* Car, bool bOpening)
{
    if (!IsValid(Car) || Car->GetNetMode() == NM_DedicatedServer) return;

    // Original gallery cues, decoded to interleaved stereo PCM16 at 48 kHz.
    static TArray<uint8> Clips[2];
    TArray<uint8>& Clip = Clips[bOpening ? 0 : 1];
    if (Clip.IsEmpty())
    {
        const FString File = FPaths::ProjectContentDir() / TEXT("Shadyport/Frota") /
            (bOpening ? TEXT("hood-abrir.pcm") : TEXT("hood-fechar.pcm"));
        if (!FFileHelper::LoadFileToArray(Clip, *File) || Clip.IsEmpty()) return;
    }

    USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>();
    Wave->SetSampleRate(48000);
    Wave->NumChannels = 2;
    Wave->Duration = Clip.Num() / (48000.f * 4.f);
    Wave->QueueAudio(Clip.GetData(), Clip.Num());
    if (UAudioComponent* Audio = UGameplayStatics::SpawnSound2D(Car, Wave))
    {
        // Procedural streams may keep playing silence after their queue drains.
        Audio->StopDelayed(Wave->Duration + 0.1f);
    }
}
