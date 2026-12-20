#include "ShadyportCharacter.h"
#include "ShadyportConsume.h"
#include "ShadyportSfx.h"
#include "ShadyportTradeRules.h"
#include "Components/AudioComponent.h"

namespace
{
    // One finished mix per actual server duration. Never pitch-shift the repeating gestures.
    struct FRecorteClip { int32 Item, Tenths, Family; const TCHAR* Stem; const TCHAR* Folder=TEXT("Recorte09"); int32 Takes=3; };
    constexpr int32 MaxTakes=3;
    constexpr FRecorteClip RecorteClips[]={
        // Cocaine: the approved Discreta sniff, two takes that alternate. The sniff starts at 1.20 s, fist at the nose.
        {ShadyportTrade::Cocaine,32,0,TEXT("Cocaine"),TEXT("GestoArma"),2},
        {ShadyportTrade::Fonte,10,1,TEXT("Fonte")}, {ShadyportTrade::Fonte,15,1,TEXT("Fonte")},
        {ShadyportTrade::Conserva,20,2,TEXT("Conserva")}, {ShadyportTrade::Conserva,25,2,TEXT("Conserva")},
        {ShadyportTrade::MedicKit,50,4,TEXT("Kit"),TEXT("PlacaKit")}, {ShadyportTrade::MedicKit,55,4,TEXT("Kit"),TEXT("PlacaKit")},
        {ShadyportTrade::RepairKit,60,5,TEXT("RepairKit"),TEXT("GestoArma")}, {ShadyportTrade::RepairKit,65,5,TEXT("RepairKit"),TEXT("GestoArma")},
        {ShadyportTrade::Plate,20,6,TEXT("Placa"),TEXT("PlacaKit")}, {ShadyportTrade::Barra,20,7,TEXT("Colete"),TEXT("GestoArma")}
    };
}

void AShadyportCharacter::StopConsumeAudio()
{
    if (auto* Active=ConsumeVoice.Get()) Active->FadeOut(.009f,0.f);
    ConsumeVoice.Reset();
    AudioUseGroup=INDEX_NONE;
}

void AShadyportCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
    StopConsumeAudio();
    Super::EndPlay(Reason);
}

void AShadyportCharacter::UpdateConsumeAudio()
{
    if (!IsLocallyControlled() || IsBot() || !ShadyportSfx::CanPlay(GetWorld()))
    {
        if (AudioUseGroup!=INDEX_NONE) StopConsumeAudio();
        return;
    }
    if (ConsumeBank.IsEmpty())
    {
        ConsumeBank.Reserve(UE_ARRAY_COUNT(RecorteClips)*MaxTakes);
        for (const auto& Clip : RecorteClips)
            for (int32 Take=0;Take<MaxTakes;++Take)
            {
                const FString Name=FString::Printf(TEXT("%s_%d_%c"),Clip.Stem,Clip.Tenths,'A'+Take);
                const FString Path=FString::Printf(TEXT("/Game/Shadyport/Audio/%s/%s.%s"),Clip.Folder,*Name,*Name);
                auto* Wave=Take<Clip.Takes ? LoadObject<USoundWave>(nullptr,*Path) : nullptr;
                ShadyportSfx::Route(Wave);
                ConsumeBank.Add(Wave);
            }
    }
    // The weapon goes away and comes back within the same take.
    if (!ShowConsumeGesture() && (!Consuming ||
        ShadyportConsume::GestureBeat(Consuming,ConsumeStart,ConsumeEnd,Clock())==ShadyportConsume::EBeat::Hands))
    {
        if (AudioUseGroup!=INDEX_NONE) StopConsumeAudio();
        return;
    }
    // Pills borrow the approved Sardines mix (same Eat gesture and length) until a take of their own is approved.
    const int32 Item=Consuming>=ShadyportTrade::Barra && Consuming<=ShadyportTrade::Ribeira ? ShadyportTrade::Barra :
        Consuming==ShadyportTrade::Pills ? ShadyportTrade::Conserva : Consuming;
    const int32 Tenths=FMath::RoundToInt((ConsumeEnd-ConsumeStart)*10.);
    int32 Group=INDEX_NONE;
    for (int32 Index=0;Index<int32(UE_ARRAY_COUNT(RecorteClips));++Index)
        if (RecorteClips[Index].Item==Item && RecorteClips[Index].Tenths==Tenths) { Group=Index; break; }
    if (Group==AudioUseGroup && AudioUseStart==ConsumeStart) return;
    StopConsumeAudio();
    if (Group==INDEX_NONE) return;
    const double Age=Clock()-ConsumeStart;
    if (Age<0. || Age>=ConsumeEnd-ConsumeStart) return;
    int32& Last=LastConsumeTake[RecorteClips[Group].Family];
    // A briefly hidden gesture returns at its current position with the same take.
    const int32 Takes=RecorteClips[Group].Takes;
    if (AudioUseStart!=ConsumeStart || !Last || Last>Takes)
        Last=Last && Last<=Takes ? (Takes<2 ? 1 : (Last-1+FMath::RandRange(1,Takes-1))%Takes+1) : FMath::RandRange(1,Takes);
    AudioUseStart=ConsumeStart;
    AudioUseGroup=Group;
    if (auto* Cue=ConsumeBank[Group*MaxTakes+Last-1].Get())
        ConsumeVoice=UGameplayStatics::SpawnSound2D(this,Cue,.58f,1.f,float(Age));
}
