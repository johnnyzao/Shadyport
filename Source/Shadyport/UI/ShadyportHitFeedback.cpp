#include "ShadyportHitFeedback.h"
#include "ShadyportSfx.h"
#include "Components/AudioComponent.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"

// Loaded only for a local player or a Doca session. Keep the wave and atlas alive
// across respawns so a collection cannot stall a rapid sequence.
struct FShadyportSeriesMedia
{
    TStrongObjectPtr<UTexture2D> Sheets[FShadyportHitFeedback::Levels];
    TStrongObjectPtr<USoundWave> Voices[FShadyportHitFeedback::Levels];
    TStrongObjectPtr<USoundWave> Opening;

    FShadyportSeriesMedia()
    {
        for (int32 I=0; I<FShadyportHitFeedback::Levels; ++I)
        {
            const FString Name=FString::Printf(TEXT("Series13_%d"),I+1);
            const FString Path=TEXT("/Game/Shadyport/Art/Barro/HUD/")+Name+TEXT(".")+Name;
            Sheets[I].Reset(LoadObject<UTexture2D>(nullptr,*Path));
            Voices[I].Reset(ShadyportSfx::Load(*Name));
        }
        if (FParse::Param(FCommandLine::Get(),TEXT("ShadyportFirstKill")))
            Opening.Reset(ShadyportSfx::Load(TEXT("Series13_First")));
    }
};

void FShadyportHitFeedback::Prepare()
{
    ShadyportSfx::HitConfirmation(false);
    ShadyportSfx::HitConfirmation(true);
    ShadyportSfx::HitConfirmation(false,true,false);
    ShadyportSfx::HitConfirmation(false,true,true);
    if (!Media) Media=MakeShared<FShadyportSeriesMedia>();
}

void FShadyportHitFeedback::Reset()
{
    if (Voice.IsValid()) Voice->FadeOut(.025f,0.f);
    auto Bank=MoveTemp(Media);
    *this=FShadyportHitFeedback{};
    Media=MoveTemp(Bank);
}

void FShadyportHitFeedback::Show(double Now,int32 Amount,bool HeadHit,bool Eliminated)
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

void FShadyportHitFeedback::Announce(const UObject* Owner,bool Opening)
{
    if (!Count || !Media || !ShadyportSfx::CanPlay(Owner->GetWorld())) return;
    USoundWave* Cue=Opening && Media->Opening.IsValid() ? Media->Opening.Get() : Media->Voices[Level()-1].Get();
    if (!Cue) return;
    if (Voice.IsValid()) Voice->FadeOut(.025f,0.f);
    Voice=UGameplayStatics::SpawnSound2D(Owner,Cue,.59f);
}

UTexture2D* FShadyportHitFeedback::Sheet() const
{
    return Count && Media ? Media->Sheets[Level()-1].Get() : nullptr;
}

FString FShadyportHitFeedback::Caption() const
{
    static const TCHAR* Names[]={TEXT("ELIMINATION"),TEXT("DOUBLE KILL"),TEXT("MULTI KILL"),
        TEXT("ULTRA KILL"),TEXT("FANTASTIC"),TEXT("UNBELIEVABLE")};
    static_assert(UE_ARRAY_COUNT(Names)==Levels);
    if (Count<2) return FString();
    // From the eighth elimination the series reads as endless: ∞ replaces the ×N counter.
    return Count>=8 ? FString::Printf(TEXT("%s   ∞"),Names[Level()-1])
        : FString::Printf(TEXT("%s   ×%d"),Names[Level()-1],Count);
}
