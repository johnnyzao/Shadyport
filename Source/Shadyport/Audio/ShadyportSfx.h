#pragma once

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundWave.h"

enum class EShadyportSetting : uint8;

namespace ShadyportSfx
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

    void Route(USoundBase* Sound);
    int32 CategoryVolume(EShadyportSetting Setting);
    // Changes the level heard now. The settings file is written by ShadyportSettings::Save.
    bool SetCategory(EShadyportSetting Setting,int32 Level);
    bool StepCategory(EShadyportSetting Setting,int32 Direction);

    FString WavePath(const TCHAR* Name);
    USoundWave* HitConfirmation(bool bHead,bool bArmorHit=false,bool bArmorBreak=false);
    void PlayHitConfirmation(const UObject* Owner,bool bHead,bool bArmorHit=false,bool bArmorBreak=false);

    inline USoundWave* Load(const TCHAR* Name)
    {
        const FString Path=WavePath(Name);
        auto* Wave=LoadObject<USoundWave>(nullptr,*Path,nullptr,LOAD_NoWarn);
        Route(Wave);
        return Wave;
    }

    inline void PurchaseCue(const UObject* Owner)
    {
        if (!CanPlay(Owner->GetWorld())) return;
        if (auto* Cue=Load(TEXT("Purchase"))) UGameplayStatics::PlaySound2D(Owner,Cue,.28f);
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
