#include "FugaHitFeedback.h"
#include "FugaSfx.h"
#include "Components/AudioComponent.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"

// Loaded only for a local player or a Doca session. Keep the wave and atlas alive
// across respawns so a collection cannot stall a rapid sequence.
struct FFugaSeriesMedia
{
    TStrongObjectPtr<UTexture2D> Sheets[FFugaHitFeedback::Levels];
    TStrongObjectPtr<USoundWave> Voices[FFugaHitFeedback::Levels];
    TStrongObjectPtr<USoundWave> Opening;

    FFugaSeriesMedia()
    {
        for (int32 I=0; I<FFugaHitFeedback::Levels; ++I)
        {
            const FString Name=FString::Printf(TEXT("Series13_%d"),I+1);
            const FString Path=TEXT("/Game/Fuga/Art/Barro/HUD/")+Name+TEXT(".")+Name;
            Sheets[I].Reset(LoadObject<UTexture2D>(nullptr,*Path));
            Voices[I].Reset(FugaSfx::Load(*Name));
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("FugaFirstKill")))
            Opening.Reset(FugaSfx::Load(TEXT("Series13_First")));
    }
};

void FFugaHitFeedback::Prepare()
{
    FugaSfx::HitConfirmation(false);
    FugaSfx::HitConfirmation(true);
    FugaSfx::HitConfirmation(false,true,false);
    FugaSfx::HitConfirmation(false,true,true);
    if (!Media) Media=MakeShared<FFugaSeriesMedia>();
}

void FFugaHitFeedback::Reset()
{
    if (Voice.IsValid()) Voice->FadeOut(.025f,0.f);
    auto Bank=MoveTemp(Media);
    *this=FFugaHitFeedback{};
    Media=MoveTemp(Bank);
}

void FFugaHitFeedback::Show(double Now,int32 Amount,bool HeadHit,bool Eliminated)
{
    HitAt=Now;
    Damage=Amount;
    Head=HeadHit;
    Alternate=!Alternate;
    if (!Eliminated) return;
    Prepare();
    Count=Count && Now>=EliminationAt && Now-EliminationAt<=Window ? Count+1 : 1;
    EliminationAt=Now;
}

void FFugaHitFeedback::Announce(const UObject* Owner,bool Opening)
{
    if (!Count || !Media || !FugaSfx::CanPlay(Owner->GetWorld())) return;
    USoundWave* Cue=Opening && Media->Opening.IsValid() ? Media->Opening.Get() : Media->Voices[Level()-1].Get();
    if (!Cue) return;
    if (Voice.IsValid()) Voice->FadeOut(.025f,0.f);
    Voice=UGameplayStatics::SpawnSound2D(Owner,Cue,.59f);
}

UTexture2D* FFugaHitFeedback::Sheet() const
{
    return Count && Media ? Media->Sheets[Level()-1].Get() : nullptr;
}

FString FFugaHitFeedback::Caption() const
{
    static const TCHAR* Names[]={TEXT("ELIMINATION"),TEXT("DOUBLE KILL"),TEXT("MULTI KILL"),
        TEXT("ULTRA KILL"),TEXT("FANTASTIC"),TEXT("UNBELIEVABLE")};
    static_assert(UE_ARRAY_COUNT(Names)==Levels);
    if (Count<2) return FString();
    // From the eighth elimination the series reads as endless: ∞ replaces the ×N counter.
    return Count>=8 ? FString::Printf(TEXT("%s   ∞"),Names[Level()-1])
        : FString::Printf(TEXT("%s   ×%d"),Names[Level()-1],Count);
}
