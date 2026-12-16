#include "ShadyportWindowsVolume.h"
#include "CoreMinimal.h"

#if PLATFORM_WINDOWS
#include "Windows/WindowsHWrapper.h"
#include "Microsoft/COMPointer.h"
#include "Windows/AllowWindowsPlatformTypes.h"
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <audioclient.h>
#include "Windows/HideWindowsPlatformTypes.h"
#endif

void ShadyportWindowsVolume::RestoreChannels()
{
#if PLATFORM_WINDOWS
    TComPtr<IMMDeviceEnumerator> Devices;
    TComPtr<IMMDevice> Device;
    TComPtr<IAudioSessionManager2> Manager;
    TComPtr<IAudioSessionEnumerator> Sessions;
    int32 Count=0;
    if (FAILED(::CoCreateInstance(__uuidof(MMDeviceEnumerator),nullptr,CLSCTX_ALL,__uuidof(IMMDeviceEnumerator),reinterpret_cast<void**>(&Devices))) ||
        FAILED(Devices->GetDefaultAudioEndpoint(eRender,eConsole,&Device)) ||
        FAILED(Device->Activate(__uuidof(IAudioSessionManager2),CLSCTX_ALL,nullptr,reinterpret_cast<void**>(&Manager))) ||
        FAILED(Manager->GetSessionEnumerator(&Sessions)) || FAILED(Sessions->GetCount(&Count)))
    {
        UE_LOG(LogTemp,Warning,TEXT("SHADYPORT_AUDIO windows session unavailable"));
        return;
    }
    const ::DWORD Own=::GetCurrentProcessId();
    for (int32 Index=0;Index<Count;++Index)
    {
        TComPtr<IAudioSessionControl> Session;
        TComPtr<IAudioSessionControl2> Control;
        TComPtr<IChannelAudioVolume> Volume;
        ::DWORD Process=0;
        ::UINT32 Channels=0;
        if (FAILED(Sessions->GetSession(Index,&Session)) ||
            FAILED(Session->QueryInterface(__uuidof(IAudioSessionControl2),reinterpret_cast<void**>(&Control))) ||
            FAILED(Control->GetProcessId(&Process)) || Process!=Own ||
            FAILED(Session->QueryInterface(__uuidof(IChannelAudioVolume),reinterpret_cast<void**>(&Volume))) ||
            FAILED(Volume->GetChannelCount(&Channels))) continue;
        for (::UINT32 Channel=0;Channel<Channels;++Channel)
        {
            float Gain=1.f;
            if (FAILED(Volume->GetChannelVolume(Channel,&Gain)) || Gain>=.999f) continue;
            const bool bRestored=SUCCEEDED(Volume->SetChannelVolume(Channel,1.f,nullptr));
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_AUDIO windows channel %u gain=%.4f restored=%d"),uint32(Channel),Gain,int32(bRestored));
        }
    }
#endif
}
