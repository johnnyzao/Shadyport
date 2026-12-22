#include "ShadyportHitFeedback.h"
#include "ShadyportSfx.h"
#include "ShadyportPanelAudio.h"
#include "ShadyportSettings.h"
#include "Components/AudioComponent.h"
#include "TimerManager.h"
#include "Engine/Texture2D.h"
#include "UObject/StrongObjectPtr.h"

// Loaded only for a local player or a Doca session. Keep the wave and atlas alive
// across respawns so a collection cannot stall a rapid sequence.
struct FShadyportSeriesMedia
{
    TStrongObjectPtr<UTexture2D> Sheets[FShadyportHitFeedback::Levels];
    TStrongObjectPtr<USoundWave> Voices[FShadyportHitFeedback::Levels];
    TStrongObjectPtr<USoundWave> Opening;

    // Keep the existing bank layout for live sessions. Prestige slots remain empty.
    void PrepareBase()
    {
        if (!Sheets[0].IsValid() || Sheets[0]->GetFName()!=FName(TEXT("BoneKill")))
            Sheets[0].Reset(LoadObject<UTexture2D>(nullptr,TEXT("/Game/Shadyport/Art/Clay/HUD/BoneKill.BoneKill")));
        // Two takes per victim: Hush first, then Raven.
        static constexpr const TCHAR* Grunts[]={
            TEXT("Series13_Hush_A"),TEXT("Series13_Hush_B"),TEXT("Series13_Raven_A"),TEXT("Series13_Raven_B")};
        static_assert(UE_ARRAY_COUNT(Grunts)<=FShadyportHitFeedback::Levels);
        for (int32 I=0;I<UE_ARRAY_COUNT(Grunts);++I)
            if (!Voices[I].IsValid() || Voices[I]->GetFName()!=FName(Grunts[I]))
                Voices[I].Reset(ShadyportSfx::Load(Grunts[I]));
    }

    // The two takes of each voice alternate, so the same one never plays twice in a row.
    bool Second[2]={};
    USoundWave* NextGrunt(bool bRaven)
    {
        const int32 Take=Second[bRaven] ? 1 : 0;
        Second[bRaven]=!Second[bRaven];
        return Voices[(bRaven ? 2 : 0)+Take].Get();
    }
};

void FShadyportHitFeedback::Prepare()
{
    ShadyportSfx::HitConfirmation(false);
    ShadyportSfx::HitConfirmation(false,true,false);
    ShadyportSfx::HitConfirmation(false,true,true);
    if (!Media) Media=MakeShared<FShadyportSeriesMedia>();
    Media->PrepareBase();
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
    if (Amount>0)
    {
        HitAt=Now;
        Damage=Amount;
        Head=HeadHit;
        ArmorDamage=0;
        ArmorRemaining=false;
    }
    if (!Eliminated) return;
    Prepare();
    Count=Count && Now>=EliminationAt && Now-EliminationAt<=Window ? Count+1 : 1;
    EliminationAt=Now;
}

void FShadyportHitFeedback::Announce(UObject* Owner,bool bRaven)
{
    if (!Media || !ShadyportSfx::CanPlay(Owner->GetWorld())) return;
    auto* Grunt=Media->NextGrunt(bRaven);
    if (!Grunt) return;
    // Leave room for the hit transient during a burst. Delayed kills keep the isolated mix.
    auto* World=Owner->GetWorld();
    const auto* Shots=World->GetSubsystem<UShadyportPanelAudio>();
    const bool InBurst=Shots && Shots->HasRecentShot(World->GetTimeSeconds()) &&
        ShadyportSfx::CategoryVolume(EShadyportSetting::Weapons)>0;
    FTimerHandle Handle;
    World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(Owner,[this,Owner,InBurst,Grunt=TStrongObjectPtr<USoundWave>(Grunt)]()
    {
        if (Count)
            Voice=UGameplayStatics::SpawnSound2D(Owner,Grunt.Get(),InBurst ? .65f : .19f);
    }),InBurst ? .110f : Contact,false);
}

UTexture2D* FShadyportHitFeedback::Sheet() const
{
    return Count && Media ? Media->Sheets[0].Get() : nullptr;
}
