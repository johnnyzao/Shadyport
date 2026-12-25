#pragma once

#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Sound/SoundWave.h"

class USoundAttenuation;
enum class EShadyportSetting : uint8;

namespace ShadyportSfx
{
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

    // Direction of a sound in the world. Without it Unreal plays the sound centred, on stereo and surround alike.
    // The caller's gain carries the distance. Far also dulls the highs of shots beyond 40 m.
    USoundAttenuation* Direction(bool bFar=false);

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

    // In the basement the bar and the Settings panel have quieter takes, fitted to its music. A match and My Base keep theirs.
    void SetBasement(bool bInside);
    // Plays one sound of the menu. The music steps back for the heavy ones.
    void PlayMenu(const UObject* Owner,const TCHAR* Name,float Gain,bool bTravelling=false);

    // Menu sounds of the Drum menu family (Tools/build_drum_audio.py). Shared by the menu, Settings, map and shops.
    enum class EMenu : uint8 { None, Move, Tab, Value, Latch, Back, Place, Fire, DeleteWarning, Count };
    void Menu(const UObject* Owner,EMenu Cue,bool bTravelling=false);
    void WarmMenu(UWorld* World);
    inline void MenuCue(const UObject* Owner,bool bConfirm) { Menu(Owner,bConfirm ? EMenu::Latch : EMenu::Move); }
}
