#include "FugaSfx.h"
#include "AudioDeviceManager.h"
#include "AudioMixerBlueprintLibrary.h"
#include "AudioMixerDevice.h"
#include "AudioMixerSubmix.h"
#include "FugaSettings.h"
#include "Misc/ConfigCacheIni.h"
#include "SubmixEffects/AudioMixerSubmixEffectDynamicsProcessor.h"
#if !UE_BUILD_SHIPPING
#include "Audio.h"
#include "ISubmixBufferListener.h"
#include "Misc/FileHelper.h"
#include "TimerManager.h"
#endif

namespace FugaSfx
{
    namespace
    {
        USubmixEffectDynamicsProcessorPreset* MasterPreset(const TCHAR* Name,const FSubmixEffectDynamicsProcessorSettings& Settings)
        {
            // Reuse the running presets after Live Coding. Init() copies Settings into
            // the runtime copy on first instantiation, overwriting SetSettings alone.
            auto* Preset=FindObject<USubmixEffectDynamicsProcessorPreset>(GetTransientPackage(),Name);
            if (!Preset) Preset=NewObject<USubmixEffectDynamicsProcessorPreset>(GetTransientPackage(),Name,RF_Transient);
            if (!FSubmixEffectDynamicsProcessorSettings::StaticStruct()->CompareScriptStruct(&Preset->Settings,&Settings,0))
            {
                Preset->Settings=Settings;
                Preset->SetSettings(Settings);
            }
            return Preset;
        }

        void InstallLimiter(UWorld* World,Audio::FMixerDevice& Device,USoundSubmix& Main)
        {
            FSubmixEffectDynamicsProcessorSettings Glue;
            Glue.DynamicsProcessorType=ESubmixEffectDynamicsProcessorType::Compressor;
            Glue.PeakMode=ESubmixEffectDynamicsPeakMode::Peak;
            Glue.LinkMode=ESubmixEffectDynamicsChannelLinkMode::Peak;
            Glue.InputGainDb=6.f;
            Glue.ThresholdDb=-17.f;
            Glue.Ratio=3.f;
            Glue.KneeBandwidthDb=6.f;
            Glue.LookAheadMsec=3.f;
            Glue.AttackTimeMsec=4.f;
            Glue.ReleaseTimeMsec=140.f;
            Glue.OutputGainDb=10.f;

            FSubmixEffectDynamicsProcessorSettings Limit;
            Limit.DynamicsProcessorType=ESubmixEffectDynamicsProcessorType::Limiter;
            Limit.PeakMode=ESubmixEffectDynamicsPeakMode::Peak;
            Limit.LinkMode=ESubmixEffectDynamicsChannelLinkMode::Peak;
            Limit.ThresholdDb=-1.5f;
            Limit.KneeBandwidthDb=0.f;
            Limit.LookAheadMsec=0.f;
            Limit.AttackTimeMsec=0.f;
            Limit.ReleaseTimeMsec=70.f;

            // Keep the presets on the submix for device reinitialisation. Only
            // replace a missing chain, so slider changes preserve the envelopes.
            Main.SubmixEffectChain.AddUnique(MasterPreset(TEXT("FugaMasterGlue"),Glue));
            Main.SubmixEffectChain.AddUnique(MasterPreset(TEXT("FugaMasterLimiter"),Limit));
            if (auto Running=Device.GetMainSubmix().Pin())
            {
                bool bOverride=false;
                TArray<USoundEffectSubmixPreset*> Chain;
                for (USoundEffectSubmixPreset* Preset : Main.SubmixEffectChain)
                    if (Preset) Chain.Add(Preset);
                if (Running->GetCurrentEffectChainPresets(bOverride)!=Chain)
                    UAudioMixerBlueprintLibrary::SetSubmixEffectChainOverride(World,&Main,Chain,0.f);
            }
        }

#if !UE_BUILD_SHIPPING
        // Unreal's StartRecordingOutput taps the signal before the output fader.
        // A buffer listener receives the actual scaled samples, including mute.
        struct FMasterProbe final : ISubmixBufferListener
        {
            FCriticalSection Mutex;
            TArray<float> Samples;
            int32 Channels=0,Rate=0;

            virtual bool IsRenderingAudio() const override { return true; }
            virtual void OnNewSubmixBuffer(const USoundSubmix*,float* Data,int32 Count,int32 NumChannels,int32 SampleRate,double) override
            {
                FScopeLock Lock(&Mutex);
                Channels=NumChannels;
                Rate=SampleRate;
                Samples.Append(Data,Count);
            }

            void Write(const FString& Folder)
            {
                TArray<float> Data;
                int32 NumChannels,SampleRate;
                {
                    FScopeLock Lock(&Mutex);
                    Data=MoveTemp(Samples);
                    NumChannels=Channels;
                    SampleRate=Rate;
                }
                float Peak=0.f;
                TArray<int16> PCM;
                PCM.Reserve(Data.Num());
                for (float Sample : Data)
                {
                    Peak=FMath::Max(Peak,FMath::Abs(Sample));
                    PCM.Add(int16(FMath::RoundToInt(FMath::Clamp(Sample,-1.f,1.f)*32767.f)));
                }
                TArray<uint8> Wav;
                if (!PCM.IsEmpty())
                    SerializeWaveFile(Wav,reinterpret_cast<const uint8*>(PCM.GetData()),PCM.Num()*sizeof(int16),NumChannels,SampleRate);
                if (!Wav.IsEmpty() && FFileHelper::SaveArrayToFile(Wav,*(Folder/TEXT("FugaAudioProbe.wav"))))
                {
                    UE_LOG(LogTemp,Display,TEXT("FUGA_AUDIO_PROBE done %s peak=%.6f"),*Folder,Peak);
                }
                else
                    UE_LOG(LogTemp,Error,TEXT("FUGA_AUDIO_PROBE no capture saved to %s"),*Folder);
            }
        };
#endif
    }

    void ApplyMaster(UWorld* World,int32 Percent)
    {
        if (!CanPlay(World)) return;
        auto* Device=FAudioDeviceManager::GetAudioMixerDeviceFromWorldContext(World);
        if (!Device) return;
        USoundSubmix& Main=Device->GetMainSubmixObject();
        Device->SetTransientPrimaryVolume(MasterGain);
        InstallLimiter(World,*Device,Main);
        Main.SetSubmixOutputVolume(World,FMath::Clamp(Percent,0,100)*.01f);
        UE_LOG(LogTemp,Display,TEXT("FUGA_AUDIO master=%d%% chain=%d"),Percent,Main.SubmixEffectChain.Num());
    }

    void ApplyStoredMaster(UWorld* World)
    {
        int32 Percent=100;
        if (GConfig && !GGameUserSettingsIni.IsEmpty())
            GConfig->GetInt(FugaSettings::Section,FugaSettings::Volume,Percent,GGameUserSettingsIni);
        ApplyMaster(World,Percent);
#if !UE_BUILD_SHIPPING
        // -FugaAudioProbe=<folder> [-FugaAudioProbeVolume=60] records a local shot.
        // Add -FugaInventory -FugaAudioProbeSuite for isolated UI, shot and harbour.
        FString Probe;
        static bool bProbed=false;
        if (CanPlay(World) && !bProbed && FParse::Value(FCommandLine::Get(),TEXT("FugaAudioProbe="),Probe))
        {
            auto Device=World->GetAudioDevice();
            if (!Device.IsValid()) return;
            bProbed=true;
            const bool bSuite=FParse::Param(FCommandLine::Get(),TEXT("FugaAudioProbeSuite"));
            if (FParse::Value(FCommandLine::Get(),TEXT("FugaAudioProbeVolume="),Percent)) ApplyMaster(World,Percent);
            UE_LOG(LogTemp,Display,TEXT("FUGA_AUDIO_PROBE start master=%d%% gain=%.2f"),Percent,MasterGain);
            auto Capture=MakeShared<FMasterProbe,ESPMode::ThreadSafe>();
            Device->RegisterSubmixBufferListener(Capture,Device->GetMainSubmixObject());
            auto Play=[World](float Time,const TCHAR* Name,float Volume)
            {
                FTimerHandle Timer;
                World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(World,[World,Name,Volume]()
                {
                    if (auto* Cue=Load(Name)) UGameplayStatics::PlaySound2D(World,Cue,Volume);
                }),Time,false);
            };
            if (bSuite) Play(.4f,TEXT("SFX_MenuMove"),.36f);
            Play(bSuite ? 1.f : .4f,TEXT("Lambda0_shot0_0"),1.05f);
            if (bSuite) Play(2.4f,TEXT("SFX_Harbour"),.1f);
            FTimerHandle Stop;
            World->GetTimerManager().SetTimer(Stop,FTimerDelegate::CreateWeakLambda(World,[Device,Capture,Probe]() mutable
            {
                Device->UnregisterSubmixBufferListener(Capture,Device->GetMainSubmixObject());
                Capture->Write(Probe);
                FPlatformMisc::RequestExit(false);
            }),bSuite ? 3.8f : 1.8f,false);
        }
#endif
    }
}
