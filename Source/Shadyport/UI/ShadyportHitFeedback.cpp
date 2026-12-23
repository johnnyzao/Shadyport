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
        // Two stereo takes of the skull breaking, the same for every victim.
        static constexpr const TCHAR* Cues[]={TEXT("Series13_Bone_A"),TEXT("Series13_Bone_B")};
        static_assert(UE_ARRAY_COUNT(Cues)<=FShadyportHitFeedback::Levels);
        for (int32 I=0;I<UE_ARRAY_COUNT(Cues);++I)
            if (!Voices[I].IsValid() || Voices[I]->GetFName()!=FName(Cues[I]))
                Voices[I].Reset(ShadyportSfx::Load(Cues[I]));
    }

    // The two takes alternate, so the same one never plays twice in a row.
    bool Second=false;
    USoundWave* NextCue()
    {
        const int32 Take=Second ? 1 : 0;
        Second=!Second;
        return Voices[Take].Get();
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

void FShadyportHitFeedback::Announce(UObject* Owner,bool /*bRaven: every victim shares the cue*/)
{
    if (!Media || !ShadyportSfx::CanPlay(Owner->GetWorld())) return;
    auto* Cue=Media->NextCue();
    if (!Cue) return;
    // Leave room for the hit transient during a burst. Delayed kills keep the isolated mix.
    auto* World=Owner->GetWorld();
    const auto* Shots=World->GetSubsystem<UShadyportPanelAudio>();
    const bool InBurst=Shots && Shots->HasRecentShot(World->GetTimeSeconds()) &&
        ShadyportSfx::CategoryVolume(EShadyportSetting::Weapons)>0;
    FTimerHandle Handle;
    World->GetTimerManager().SetTimer(Handle,FTimerDelegate::CreateWeakLambda(Owner,[this,Owner,InBurst,Cue=TStrongObjectPtr<USoundWave>(Cue)]()
    {
        if (Count)
            // Half the gain of the old mono cues: the engine plays a mono wave at half volume on each side.
            Voice=UGameplayStatics::SpawnSound2D(Owner,Cue.Get(),InBurst ? .325f : .095f);
    }),InBurst ? .110f : Contact,false);
}

UTexture2D* FShadyportHitFeedback::Sheet() const
{
    return Count && Media ? Media->Sheets[0].Get() : nullptr;
}
