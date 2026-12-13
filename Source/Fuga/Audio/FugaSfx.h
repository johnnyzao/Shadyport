#pragma once

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundWave.h"

namespace FugaSfx
{
    enum ECaseCue : uint8 { Throw, Catch, Bounce };

    // Fixed gain before compression. The cues keep their relative
    // balance; the master limiter catches overlapping shots and collisions.
    inline constexpr float MasterGain=2.f;

    // Applies the player's linear 0-100 setting after the compressor and
    // master limiter on the active device.
    void ApplyMaster(UWorld* World,int32 Percent);
    // Applies the stored volume setting when no player has loaded it yet.
    void ApplyStoredMaster(UWorld* World);

    inline bool CanPlay(const UWorld* World)
    {
        return World && World->GetNetMode()!=NM_DedicatedServer && GEngine && GEngine->UseSound()
            && !FParse::Param(FCommandLine::Get(),TEXT("NoSound"));
    }

    inline USoundWave* Load(const TCHAR* Name)
    {
        const FString Path=FString::Printf(TEXT("/Game/Fuga/Audio/%s.%s"),Name,Name);
        return LoadObject<USoundWave>(nullptr,*Path,nullptr,LOAD_NoWarn);
    }

    inline void PlayElimination(const UObject* Owner)
    {
        if (auto* Voice=Load(TEXT("Elimination"))) UGameplayStatics::PlaySound2D(Owner,Voice,.59f);
    }

    inline void MenuCue(const UObject* Owner,bool bConfirm,bool bTravelling=false)
    {
        if (!CanPlay(Owner->GetWorld())) return;
        auto* Cue=Load(bConfirm ? TEXT("SFX_MenuConfirm") : TEXT("SFX_MenuMove"));
        if (!Cue) return;
        if (bTravelling)
            UGameplayStatics::SpawnSound2D(Owner,Cue,.46f,1.f,0.f,nullptr,true);
        else
            UGameplayStatics::PlaySound2D(Owner,Cue,bConfirm ? .46f : .36f);
    }
}
