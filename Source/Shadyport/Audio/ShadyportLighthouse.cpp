#include "ShadyportLighthouse.h"
#include "ActiveSound.h"
#include "AudioDevice.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundBase.h"

namespace
{
    constexpr double Recovery=.150;

    bool AudibleKey(const FActiveSound& Key)
    {
        const auto* Class=Key.GetSoundClass();
        return !Key.bIsPaused && Key.GetVolume()>0.f && (!Class || Class->Properties.Volume>0.f);
    }

    // A soft contraction of the stereo pan, preserving side and front/back.
    float LighthouseAzimuth(float Degrees)
    {
        const float Angle=FMath::DegreesToRadians(Degrees);
        const float Pan=.9f*FMath::Sin(Angle);
        const float Front=FMath::Cos(Angle);
        return FMath::Fmod(FMath::RadiansToDegrees(FMath::Atan2(Pan,Front))+360.f,360.f);
    }
}

void UShadyportLighthouse::NotifyActiveSoundCreated(FActiveSound& Sound)
{
    const auto* Cue=Sound.GetSound();
    if (!Cue || !Sound.AudioDevice || Sound.bIsPreviewSound) return;
    const FString Path=Cue->GetPathName();
    const bool Weapon=Path.StartsWith(TEXT("/Game/Shadyport/Equipment/Weapons/"));
    if (!Weapon && !Path.StartsWith(TEXT("/Game/Shadyport/Audio/"))) return;
    const FString Name=Cue->GetName();
    FVoice Voice;
    float Hold=0.f;
    if (Weapon)
    {
        if (Sound.bAllowSpatialization || !Name.StartsWith(TEXT("Shipyard_")) || !Name.EndsWith(TEXT("_Shot"))) return;
        Voice.LocalShot=true;
    }
    else if (Name.StartsWith(TEXT("Series13_Hush_")) || Name.StartsWith(TEXT("Series13_Raven_")))
    {
        if (Sound.bAllowSpatialization || !AudibleKey(Sound)) return;
        Voice.KillCueUntil=Sound.AudioDevice->GetAudioClock()+.180;
    }
    else if (Name==TEXT("SFX_Harbour")) Voice={4.f,12.f};
    else if (Name==TEXT("EngineLoop") || Name.StartsWith(TEXT("GT_"))) Voice={-3.f,12.f,0.,true};
    else if (Name.StartsWith(TEXT("SFX_Case")) || Name==TEXT("Horn") || Name==TEXT("Siren"))
        Voice={-1.f,5.04f,0.,true};
    else if (Name.StartsWith(TEXT("Lambda0_shot")) || Name.StartsWith(TEXT("Pulp_reload")))
        Voice={-1.f,7.92f};
    else if (Name.StartsWith(TEXT("Step")) || Name.StartsWith(TEXT("Hard")) ||
        Name.StartsWith(TEXT("M12_Walk_")) || Name.StartsWith(TEXT("M12_Run_")) ||
        Name.StartsWith(TEXT("M12_Crouch_")))
        Voice.TrimDb=1.f;
    else if (Path.Contains(TEXT("/Laura1/")) || Name==TEXT("Series13_First")) Hold=1.050f;
    // Swap_Key_ is left out on purpose: the weapon swap stays in the background and never ducks other sounds.
    else if (Name==TEXT("Equip") || Name.StartsWith(TEXT("M12_Equip_")) || Name==TEXT("Hurt") || Path.Contains(TEXT("/Consumables/")) || Name.StartsWith(TEXT("Vest_"))) Hold=.380f;
    else if (Name.StartsWith(TEXT("PlateV1_")) || Name==TEXT("Direct11_body_01") || Name==TEXT("Cinema10_head_01") ||
        Name.StartsWith(TEXT("SFX_Menu")) || Name==TEXT("Purchase") || Name==TEXT("Ping") || Name==TEXT("Chime"))
        Hold=.105f;
    else if (Path.Contains(TEXT("/Materials11/")) || Path.Contains(TEXT("/PanelsV4/")))
    {
        Voice.TrimDb=1.f;
        Hold=.105f;
    }
    else return;

    // Only confirmed, local playback can open a gap. Remote spatial impacts
    // never signal an event via the mix, including when confirmations are off.
    if (Hold>0.f)
    {
        if (Sound.bAllowSpatialization || !AudibleKey(Sound)) return;
        const float Remaining=Cue->GetDuration()-FMath::Max(0.f,Sound.RequestedStartTime);
        if (Name.StartsWith(TEXT("PlateV1_"))) Voice.HitUntil=Sound.AudioDevice->GetAudioClock()+.075;
        Voice.HoldUntil=Sound.AudioDevice->GetAudioClock()+FMath::Clamp(Remaining,0.f,Hold);
    }
#if !UE_BUILD_SHIPPING
    static const bool Probe=FParse::Param(FCommandLine::Get(),TEXT("ShadyportAudioProbeLighthouse"));
    Voice.Trace=Probe && (Voice.LocalShot || Name==TEXT("EngineLoop"));
    if (Probe) UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LIGHTHOUSE cue=%s trim=%.2f duck=%.2f hold=%.3f"),*Name,Voice.TrimDb,Voice.DuckDb,Hold);
#endif
    Voices.Add(&Sound,Voice);
}

void UShadyportLighthouse::NotifyActiveSoundDeleting(const FActiveSound& Sound)
{
    FVoice Voice;
    if (!Voices.RemoveAndCopyValue(&Sound,Voice) || !Sound.AudioDevice || Voice.HoldUntil<=0.) return;
    const double Now=Sound.AudioDevice->GetAudioClock();
    for (auto It=Releases.CreateIterator();It;++It)
        if (It.Value()+Recovery<=Now) It.RemoveCurrent();
    const double End=FMath::Min(Now,Voice.HoldUntil);
    if (End+Recovery>Now && AudibleKey(Sound))
    {
        double& Last=Releases.FindOrAdd(Sound.GetWorldID());
        Last=FMath::Max(Last,End);
    }
}

void UShadyportLighthouse::SubsystemsAdjustParseParams(const FActiveSound& Sound,FSoundParseParameters& Params)
{
    FVoice* Voice=Voices.Find(&Sound);
    if (!Voice) return;
    float GainDb=Voice->TrimDb;
    if (Voice->DuckDb>0.f || Voice->LocalShot)
    {
        const double Now=Sound.AudioDevice->GetAudioClock();
        const uint32 World=Sound.GetWorldID();
        const double* Released=Releases.Find(World);
        double End=Released && !Voice->LocalShot ? *Released : Now-Recovery;
        double HitEnd=Now-.070;
        for (const auto& Entry : Voices)
        {
            // A confirmed hit and the kill cue compete for the same space in our local gun.
            if (Voice->LocalShot && Entry.Value.HitUntil>HitEnd && Entry.Key->GetWorldID()==World && AudibleKey(*Entry.Key))
                HitEnd=Entry.Value.HitUntil;
            const double Until=Voice->LocalShot ? Entry.Value.KillCueUntil : Entry.Value.HoldUntil;
            if (Until<=0. || Until<=End || Entry.Key->GetWorldID()!=World) continue;
            if (AudibleKey(*Entry.Key)) End=Until;
        }
        // Take the strongest request once, even when UI, speech and HUD overlap.
        const float Amount=float(FMath::Clamp(1.+(End-Now)/Recovery,0.,1.));
        const float HitAmount=float(FMath::Clamp(1.+(HitEnd-Now)/.070,0.,1.));
        GainDb-=Voice->LocalShot ? FMath::Max(12.f*Amount,5.f*HitAmount) : Voice->DuckDb*Amount;
#if !UE_BUILD_SHIPPING
        const bool Ducked=Amount>.99f || (Voice->LocalShot && HitAmount>.99f);
        if (Voice->Trace && (Ducked!=Voice->Ducked || (Voice->LocalShot && Amount>.99f)))
        {
            Voice->Ducked=Ducked;
            if (Voice->LocalShot) { UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LIGHTHOUSE shot_db=%.2f clock=%.4f"),GainDb,Now); }
            else { UE_LOG(LogTemp,Display,TEXT("SHADYPORT_LIGHTHOUSE motor_db=%.2f clock=%.4f"),GainDb,Now); }
        }
#endif
    }
    if (Voice->Narrow && Params.bUseSpatialization)
        Params.AbsoluteAzimuth=LighthouseAzimuth(Params.AbsoluteAzimuth);
    Params.VolumeMultiplier*=FMath::Pow(10.f,GainDb/20.f);
}
