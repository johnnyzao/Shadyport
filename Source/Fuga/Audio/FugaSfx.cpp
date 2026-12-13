#include "FugaSfx.h"
#include "AudioDevice.h"
#include "AudioMixerBlueprintLibrary.h"
#include "FugaSettings.h"
#include "Misc/ConfigCacheIni.h"
#include "SubmixEffects/AudioMixerSubmixEffectDynamicsProcessor.h"

namespace FugaSfx
{
    namespace
    {
        void InstallLimiter(UWorld* World,const FAudioDeviceHandle& Device)
        {
            static TSet<Audio::FDeviceId> Ready;
            if (Ready.Contains(Device.GetDeviceID())) return;
            static USubmixEffectDynamicsProcessorPreset* Preset=nullptr;
            if (!Preset)
            {
                Preset=NewObject<USubmixEffectDynamicsProcessorPreset>(GetTransientPackage(),TEXT("FugaMasterLimiter"));
                Preset->AddToRoot();
                FSubmixEffectDynamicsProcessorSettings Settings;
                Settings.DynamicsProcessorType=ESubmixEffectDynamicsProcessorType::Limiter;
                Settings.PeakMode=ESubmixEffectDynamicsPeakMode::Peak;
                // Doubles the whole mix after the per-sound gains, which Unreal caps at x4.
                Settings.InputGainDb=6.f;
                Settings.ThresholdDb=-1.f;
                Settings.LookAheadMsec=3.f;
                Settings.AttackTimeMsec=1.f;
                Settings.ReleaseTimeMsec=140.f;
                Preset->SetSettings(Settings);
            }
            UAudioMixerBlueprintLibrary::AddMasterSubmixEffect(World,Preset);
            Ready.Add(Device.GetDeviceID());
        }
    }

    void ApplyMaster(UWorld* World,int32 Percent)
    {
        if (!World) return;
        auto Device=World->GetAudioDevice();
        if (!Device.IsValid()) return;
        Device->SetTransientPrimaryVolume(FMath::Clamp(Percent,0,100)*.01f*MasterGain);
        if (CanPlay(World)) InstallLimiter(World,Device);
    }

    void ApplyStoredMaster(UWorld* World)
    {
        int32 Percent=100;
        if (GConfig && !GGameUserSettingsIni.IsEmpty())
            GConfig->GetInt(FugaSettings::Section,FugaSettings::Volume,Percent,GGameUserSettingsIni);
        ApplyMaster(World,Percent);
    }
}
