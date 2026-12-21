#include "ShadyportVoiceComponent.h"

#include "ShadyportConnection.h"
#include "ShadyportPlayerState.h"
#include "ShadyportGameState.h"
#include "ShadyportAdminMenu.h"
#include "ShadyportBlock.h"
#include "Components/AudioComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "Interfaces/VoiceCapture.h"
#include "Interfaces/VoiceCodec.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"
#include "UObject/StrongObjectPtr.h"
#include "VoiceModule.h"

namespace
{
    // Two 20 ms Opus frames in each unreliable RPC. Never retransmit stale speech.
    constexpr int Rate=16000, SamplesPerPacket=640, PacketLimit=480;
    constexpr double Hangover=.24;
    using FPlayer=AShadyportPlayerState;

    FPlayer* Member(const APlayerController* PC)
    {
        auto* PS=PC ? PC->GetPlayerState<FPlayer>() : nullptr;
        const auto* GS=PC && PC->GetWorld() ? PC->GetWorld()->GetGameState<AShadyportGameState>() : nullptr;
        return GS && GS->bCity && PS && PC->GetPawn() && !PS->bReturning && !PS->IsOnlyASpectator() ? PS : nullptr;
    }

    float VoiceGain(const FPlayer* Speaker,const FPlayer* Listener)
    {
        if (!Speaker || !Listener || Speaker->bReturning || Speaker->IsOnlyASpectator()) return 0.f;

        const auto* A=Speaker->GetPawn();
        const auto* B=Listener->GetPawn();
        if (!A || !B) return 0.f;
        // World units are centimetres. Keep conversation level up close.
        constexpr float NearCm=300.f, RangeCm=2500.f;
        return FMath::Clamp((RangeCm-A->GetDistanceTo(B))/(RangeCm-NearCm),0.f,1.f);
    }

    bool ValidPacket(const TArray<uint8>& Data)
    {
        // UE Voice's two-frame header has a count, generation and two cumulative offsets.
        if (Data.Num()<8 || Data.Num()>PacketLimit || Data[0]!=2) return false;
        const int First=Data[2]+256*Data[3], Last=Data[4]+256*Data[5];
        return First>0 && First<Last && Last==Data.Num()-6;
    }

    bool Audible(const int16* Samples)
    {
        int64 Energy=0;
        for (int I=0;I<SamplesPerPacket;++I) Energy+=int64(Samples[I])*Samples[I];
        return Energy>int64(SamplesPerPacket)*150*150;
    }

    struct FStream
    {
        TSharedPtr<IVoiceDecoder> Decoder;
        TStrongObjectPtr<USoundWaveProcedural> Wave;
        TWeakObjectPtr<UAudioComponent> Output;
        double Until=0, LastAt=0;
        uint16 Sequence=0;
        int32 Squad=0;

        void Stop()
        {
            if (Output.IsValid()) Output->Stop();
            if (Wave.IsValid()) Wave->ResetAudio();
        }
    };
}

struct FShadyportVoiceSession
{
    TMap<TWeakObjectPtr<const AShadyportPlayerState>,FStream> Streams;
    TSharedPtr<IVoiceCapture> Mic;
    TSharedPtr<IVoiceEncoder> Encoder;
    TArray<int16> Pending;
    FKey Held;
    int32 Squad=0;
    uint16 Sequence=0;
    double Until=0, PressedAt=0;
#if !UE_BUILD_SHIPPING
    bool Test=false, Silence=false;
    double NextSample=0;
    int32 Sent=0, Received=0;
#endif
};

UShadyportVoiceComponent::UShadyportVoiceComponent()
{
    SetIsReplicatedByDefault(true);
    PrimaryComponentTick.bCanEverTick=true;
    PrimaryComponentTick.bTickEvenWhenPaused=true;
    PrimaryComponentTick.TickGroup=TG_PostUpdateWork;
}

void UShadyportVoiceComponent::BeginPlay()
{
    Super::BeginPlay();
    const auto* PC=Cast<APlayerController>(GetOwner());
    if (!PC || !PC->IsLocalController()) { SetComponentTickEnabled(false); return; }
    Session=MakeShared<FShadyportVoiceSession>();
#if !UE_BUILD_SHIPPING
    Session->Test=FParse::Param(FCommandLine::Get(),TEXT("VoiceTest"));
#endif
}

void UShadyportVoiceComponent::EndPlay(const EEndPlayReason::Type Reason)
{
    StopTalking();
    if (Session) for (auto& Pair:Session->Streams) Pair.Value.Stop();
    Session.Reset();
    Super::EndPlay(Reason);
}

void UShadyportVoiceComponent::Press(const FKey& Key)
{
    UE_LOG(LogTemp,Verbose,TEXT("Voice pressed %s"),*Key.ToString());
    auto* PC=Cast<AShadyportPlayerController>(GetOwner());
    if (!PC || !Session || Session->Held.IsValid()) return;
    const auto* PS=Member(PC);
    if (!PS) return;
    auto& S=*Session;
    auto& Voice=FVoiceModule::Get();
    S.Encoder=Voice.CreateVoiceEncoder(Rate,1,EAudioEncodeHint::VoiceEncode_Voice);
    if (S.Encoder) S.Encoder->SetBitrate(24000);
    bool Ready=false;
#if !UE_BUILD_SHIPPING
    if (S.Test) Ready=true;
    else
#endif
    if (S.Encoder && FSlateApplication::IsInitialized() && FSlateApplication::Get().IsActive())
    {
        S.Mic=Voice.CreateVoiceCapture(FString(),Rate,1);
        Ready=S.Mic && S.Mic->Start();
        UE_LOG(LogTemp,Verbose,TEXT("Voice microphone started=%d"),int32(Ready));
    }
    if (!Ready || !S.Encoder)
    {
        StopTalking();
        PC->CityNotice(TEXT("Microphone unavailable"),true);
        return;
    }
    S.Held=Key;
    S.PressedAt=FPlatformTime::Seconds();
    S.Squad=PS->Squad;
}

void UShadyportVoiceComponent::Release(const FKey& Key)
{
    if (Session && Session->Held==Key) StopTalking();
}

void UShadyportVoiceComponent::StopTalking()
{
    if (!Session) return;
    auto& S=*Session;
    if (S.Mic)
    {
        S.Mic->Stop();
        UE_LOG(LogTemp,Verbose,TEXT("Voice microphone stopped"));
    }
    S.Mic.Reset();
    S.Encoder.Reset();
    S.Pending.Reset();
    S.Held=FKey();
    S.Until=0;
    S.Squad=0;
}

bool UShadyportVoiceComponent::Speaking(const FPlayer* Player) const
{
    const auto* Me=Member(Cast<APlayerController>(GetOwner()));
    if (!Session || !Me || !Player || Player->bReturning) return false;
    const double Now=FPlatformTime::Seconds();
    if (Player==Me) return Session->Squad==Me->Squad && Now<Session->Until;
    const auto* Stream=Session->Streams.Find(Player);
    return Stream && Stream->Squad==Player->Squad && VoiceGain(Player,Me)>0 && Now<Stream->Until;
}

void UShadyportVoiceComponent::SendFrame(const int16* Samples)
{
    auto& S=*Session;
    const double Now=FPlatformTime::Seconds();
    if (Audible(Samples)) S.Until=Now+Hangover;
    if (Now>=S.Until) return;
    TArray<uint8> Packet;
    Packet.SetNumUninitialized(PacketLimit);
    uint32 Size=PacketLimit;
    S.Encoder->Encode(reinterpret_cast<const uint8*>(Samples),SamplesPerPacket*sizeof(int16),Packet.GetData(),Size);
    if (!Size || Size>PacketLimit) return;
    Packet.SetNum(Size,EAllowShrinking::No);
    if (!ValidPacket(Packet)) return;
    ServerAudio(S.Squad,++S.Sequence,Packet);
#if !UE_BUILD_SHIPPING
    ++S.Sent;
#endif
}

void UShadyportVoiceComponent::TickComponent(float Delta,ELevelTick Type,FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta,Type,Tick);
    if (!Session) return;
    auto& S=*Session;
    auto* PC=Cast<AShadyportPlayerController>(GetOwner());
    const auto* Me=Member(PC);
    const double Now=FPlatformTime::Seconds();
    for (auto It=S.Streams.CreateIterator();It;++It)
    {
        const auto* Player=It.Key().Get();
        if (!Player || VoiceGain(Player,Me)<=0 || It.Value().Squad!=Player->Squad || Now-It.Value().LastAt>1.)
        {
            It.Value().Stop();
            It.RemoveCurrent();
        }
    }
    if (!S.Held.IsValid()) return;
    if (!Me || Me->Squad!=S.Squad || !PC->GetPawn() || PC->SettingsOpen() || PC->MapOpen() ||
        PC->FieldOpen() || PC->Trading() || PC->bShowMouseCursor || (PC->Admin && PC->Admin->bOpen))
    {
        StopTalking();
        return;
    }
#if !UE_BUILD_SHIPPING
    if (S.Test)
    {
        if (Now>=S.NextSample)
        {
            // Exercise the real gate, encoder, RPCs and decoders without a microphone.
            int16 PCM[SamplesPerPacket]={};
            if (!S.Silence) for (int I=0;I<SamplesPerPacket;++I) PCM[I]=int16(5000*FMath::Sin(I*2*UE_PI/40));
            S.NextSample=Now+.04;
            SendFrame(PCM);
        }
        return;
    }
#endif
    const auto* GS=GetWorld()->GetGameState<AShadyportGameState>();
    auto* View=GetWorld()->GetGameViewport();
    if (!View || !View->Viewport || !View->Viewport->HasFocus() || !FSlateApplication::Get().IsActive() ||
        (Now-S.PressedAt>.1 && !PC->IsInputKeyDown(S.Held)) || (GS->Block && GS->Block->Shop.Open()))
    {
        StopTalking();
        return;
    }
    uint32 Bytes=0;
    const auto State=S.Mic->GetCaptureState(Bytes);
    if (State==EVoiceCaptureState::NoData) return;
    if (State!=EVoiceCaptureState::Ok || Bytes>65536)
    {
        StopTalking();
        PC->CityNotice(TEXT("Microphone unavailable"),true);
        return;
    }
    const int32 Offset=S.Pending.Num();
    S.Pending.AddUninitialized((Bytes+1)/2);
    uint32 Read=0;
    uint64 Clock=0;
    if (Bytes) S.Mic->GetVoiceData(reinterpret_cast<uint8*>(S.Pending.GetData()+Offset),Bytes,Read,Clock);
    S.Pending.SetNum(Offset+int32(Read/2),EAllowShrinking::No);
    const int32 Frames=S.Pending.Num()/SamplesPerPacket;
    for (int32 I=FMath::Max(0,Frames-4);I<Frames;++I) SendFrame(S.Pending.GetData()+I*SamplesPerPacket);
    if (Frames) S.Pending.RemoveAt(0,Frames*SamplesPerPacket,EAllowShrinking::No);
}

void UShadyportVoiceComponent::ServerAudio_Implementation(int32 Squad,uint16 Sequence,const TArray<uint8>& Packet)
{
    auto* Author=Member(Cast<APlayerController>(GetOwner()));
    if (!Author || Squad!=Author->Squad || !ValidPacket(Packet)) return;
    const double Now=FPlatformTime::Seconds();
    Credits=FMath::Min(5.f,Credits+float(Now-LastPacket)*27.f);
    LastPacket=Now;
    if (Credits<1) return;
    --Credits;
    for (auto It=GetWorld()->GetPlayerControllerIterator();It;++It)
    {
        auto* Other=It->Get();
        const auto* Listener=Member(Other);
        if (!Listener || Listener==Author || VoiceGain(Author,Listener)<=0) continue;
        if (auto* Voice=Other->FindComponentByClass<UShadyportVoiceComponent>())
            Voice->ClientAudio(Author,Squad,Sequence,Packet);
    }
}

void UShadyportVoiceComponent::ClientAudio_Implementation(AShadyportPlayerState* Speaker,int32 Squad,
    uint16 Sequence,const TArray<uint8>& Packet)
{
    const auto* Me=Member(Cast<APlayerController>(GetOwner()));
    if (!Session || !Me || !IsValid(Speaker) || Speaker==Me || Speaker->bReturning ||
        Speaker->Squad!=Squad || !ValidPacket(Packet)) return;
    const float Gain=VoiceGain(Speaker,Me);
    if (Gain<=0) return;
    auto& Stream=Session->Streams.FindOrAdd(Speaker);
    const double Now=FPlatformTime::Seconds();
    if (Stream.LastAt && int16(Sequence-Stream.Sequence)<=0 && Now-Stream.LastAt<1.) return;
    if (!Stream.Decoder) Stream.Decoder=FVoiceModule::Get().CreateVoiceDecoder(Rate,1);
    if (!Stream.Decoder) return;
    // UE's decoder reserves room for six Opus frames per call, even for one frame.
    int16 PCM[4096];
    uint32 Size=sizeof(PCM);
    Stream.Decoder->Decode(Packet.GetData(),Packet.Num(),reinterpret_cast<uint8*>(PCM),Size);
    if (Size!=SamplesPerPacket*sizeof(int16)) return;
    Stream.LastAt=Now;
    Stream.Sequence=Sequence;
    Stream.Squad=Squad;
    if (Audible(PCM)) Stream.Until=Now+Hangover;
    if (Gain<1.f) for (int I=0;I<SamplesPerPacket;++I) PCM[I]=int16(PCM[I]*Gain);
    if (!Stream.Wave.IsValid())
    {
        auto* Wave=NewObject<USoundWaveProcedural>(this);
        Wave->SetSampleRate(Rate);
        Wave->NumChannels=1;
        Wave->Duration=INDEFINITELY_LOOPING_DURATION;
        Wave->SoundGroup=SOUNDGROUP_Voice;
        Wave->bLooping=false;
        Stream.Wave.Reset(Wave);
    }
    auto* Wave=Stream.Wave.Get();
    if (Wave->GetAvailableAudioByteCount()>int32(Size)*5) Wave->ResetAudio();
    Wave->QueueAudio(reinterpret_cast<const uint8*>(PCM),Size);
#if !UE_BUILD_SHIPPING
    // In the probe, consume the wave instead of playing test tones on the device.
    if (Session->Test)
    {
        int16 Rendered[SamplesPerPacket];
        if (Wave->GeneratePCMData(reinterpret_cast<uint8*>(Rendered),SamplesPerPacket)==int32(Size) &&
            FMemory::Memcmp(Rendered,PCM,Size)==0)
        {
            ++Session->Received;
            if (Audible(Rendered))
                UE_LOG(LogTemp,Display,TEXT("VOICE_PLAYBACK player=%d seq=%u gain=%.3f"),Speaker->GetPlayerId(),uint32(Sequence),Gain);
        }
        return;
    }
#endif
    if (GetWorld()->AllowAudioPlayback() && (!Stream.Output.IsValid() || !Stream.Output->IsPlaying()))
        Stream.Output=UGameplayStatics::SpawnSound2D(this,Wave);
}

#if !UE_BUILD_SHIPPING
void UShadyportVoiceComponent::ProbeVoice(const FString& Verb,const FString& Arg)
{
    if (!Session || !Session->Test) return;
    auto& S=*Session;
    if (Verb==TEXT("voice")) S.Silence=Arg==TEXT("silence");
    if (Verb==TEXT("voicereport"))
    {
        int32 Active=0;
        for (const auto& Pair:S.Streams) if (Speaking(Pair.Key.Get())) ++Active;
        UE_LOG(LogTemp,Display,TEXT("VOICE_REPORT %s local=%d tx=%d rx=%d active=%d"),*Arg,
            int32(Speaking(Member(Cast<APlayerController>(GetOwner())))),S.Sent,S.Received,Active);
    }
}
#endif
