#include "ShadyportMenuMusic.h"
#include "ShadyportSfx.h"
#include "Quartz/QuartzSubsystem.h"

namespace
{
    // The files are at -20 LUFS. Both have bars of four beats: 4 in the opening, 20 in the theme.
    constexpr float Gain=.126f, PageGain=.63f, HitGain=.708f, FadeAway=1.2f, Ring=.9f;
    // A click in the middle of the opening cuts it short, so the two cross over a whole bar at the same tempo.
    constexpr float Pass=12.632f, SoftIn=Pass/4, SoftOut=3.2f, Whisper=.02f;
    constexpr float OpeningBeats=60*16/12.632f, ThemeBeats=60*80/63.148f;
    double HitAt=-10;

    float Toward(float Value,float Goal,float Dt,float Time) { return Goal+(Value-Goal)*FMath::Exp(-Dt/Time); }

    // Outlives the menu, so the fade goes on while the next map loads.
    UAudioComponent* Make(const UObject* Owner,const TCHAR* Name)
    {
        auto* Wave=ShadyportSfx::Load(Name);
        return Wave ? UGameplayStatics::CreateSound2D(Owner,Wave,Gain,1.f,0.f,nullptr,true,false) : nullptr;
    }
}

void FShadyportMenuMusic::GiveWay() { HitAt=FPlatformTime::Seconds(); }

void FShadyportMenuMusic::Begin(const UObject* Owner,bool bOpening)
{
    if (Playing() || !Owner || !ShadyportSfx::CanPlay(Owner->GetWorld())) return;
    auto* Quartz=UQuartzSubsystem::Get(Owner->GetWorld());
    if (!Quartz) return;
    static int32 Number=0;
    FQuartzClockSettings Settings;
    Settings.TimeSignature.NumBeats=4;
    UQuartzClockHandle* Handle=Quartz->CreateNewClock(Owner,FName(TEXT("MenuMusic"),++Number),Settings,true);
    if (!Handle) return;
    Clock.Reset(Handle);
    Place=Owner;
    Handle->SetBeatsPerMinute(Owner,FQuartzQuantizationBoundary(),FOnQuartzCommandEventBP(),Handle,bOpening ? OpeningBeats : ThemeBeats);
    auto& First=bOpening ? Loop : Tune;
    First.Reset(Make(Owner,bOpening ? TEXT("Music_MenuOpening") : TEXT("Music_MenuTheme")));
    bDue=bSoft=false;
    RingOut=-1;
    Heard=0;
    Page=Room=1;
    Level=-1;
    Play(Owner,First.Get(),bOpening ? .35f : .6f);
    UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MUSIC %s ready=%d"),bOpening ? TEXT("opening") : TEXT("theme"),First.IsValid());
}

void FShadyportMenuMusic::Play(const UObject* Owner,UAudioComponent* Sound,float Fade)
{
    UQuartzClockHandle* Handle=Clock.Get();
    if (!Sound || !Handle) return;
    FQuartzQuantizationBoundary Bar(EQuartzCommandQuantization::Bar);
    // The first sound sets the clock going, so both start on the same sample.
    Bar.bResumeClockOnQueued=true;
    Sound->PlayQuantized(Owner,Handle,Bar,FOnQuartzCommandEventBP(),0.f,Fade,1.f);
}

float FShadyportMenuMusic::To(EQuartzCommandQuantization Line) const
{
    auto* Handle=Clock.Get();
    if (!Handle || !Place.IsValid() || !Handle->IsClockRunning(Place.Get())) return -1;
    return (1-Handle->GetBeatProgressPercent(Line))*Handle->GetDurationOfQuantizationTypeInSeconds(Place.Get(),Line);
}
float FShadyportMenuMusic::ToBar() const { return To(EQuartzCommandQuantization::Bar); }
float FShadyportMenuMusic::ToSixteenth() const { return To(EQuartzCommandQuantization::SixteenthNote); }

void FShadyportMenuMusic::Tick(const UObject* Owner,float Dt,bool bNear)
{
    if (!Playing()) return;
    if (Opening()) Heard+=Dt;
    if (bDue && Opening())
    {
        // Too close to the line the theme could miss it, so it waits for the line to pass.
        const float Wait=ToBar();
        if (Wait>.1f)
        {
            bDue=false;
            RingOut=Wait;
            Tune.Reset(Make(Owner,TEXT("Music_MenuTheme")));
            // Only at the end of a pass does the opening close by itself.
            const float At=FMath::Fmod(Heard+Wait,Pass);
            bSoft=At>.3f && At<Pass-.3f;
            // A fade given to the engine runs out while the sound waits for its bar line, so the rise is made below.
            Play(Owner,Tune.Get(),0.f);
            UQuartzClockHandle* Handle=Clock.Get();
            Handle->SetBeatsPerMinute(Owner,FQuartzQuantizationBoundary(EQuartzCommandQuantization::Bar),FOnQuartzCommandEventBP(),Handle,ThemeBeats);
            UE_LOG(LogTemp,Display,TEXT("SHADYPORT_MUSIC theme in=%.2f soft=%d"),Wait,bSoft);
        }
    }
    else if (RingOut>=0 || bSoft)
    {
        // Below zero it is the time since the bar line.
        const bool bBefore=RingOut>=0;
        RingOut-=Dt;
        if (bBefore && RingOut<0 && Loop.IsValid() && Tune.IsValid()) { Loop->FadeOut(bSoft ? SoftOut : Ring,0.f); Loop->bAutoDestroy=true; Loop.Reset(); }
        if (RingOut<=-SoftIn) bSoft=false;
    }
    Page=Toward(Page,bNear ? 1.f : PageGain,Dt,.4f);
    const bool bHit=FPlatformTime::Seconds()-HitAt<.3;
    Room=Toward(Room,bHit ? HitGain : 1.f,Dt,bHit ? .03f : .25f);
    const float Next=Gain*Page*Room;
    if (!bSoft && FMath::Abs(Next-Level)<.0003f) return;
    Level=Next;
    // Never quite silent, or the engine could drop the sound before its bar line.
    const float Rise=bSoft ? FMath::Max(Whisper,FMath::Sin(HALF_PI*FMath::Clamp(-RingOut/SoftIn,0.f,1.f))) : 1.f;
    if (Loop.IsValid()) Loop->SetVolumeMultiplier(Level);
    if (Tune.IsValid()) Tune->SetVolumeMultiplier(Level*Rise);
}

void FShadyportMenuMusic::Stop()
{
    if (!Playing()) return;
    // A looping sound ends with its component, so these stay until the next menu lets them go.
    static TStrongObjectPtr<UAudioComponent> Fading[2];
    int32 Index=0;
    for (auto* Sound : {&Loop,&Tune})
    {
        auto& Kept=Fading[Index++];
        if (Kept.IsValid()) Kept->Stop();
        if (Sound->IsValid()) (*Sound)->FadeOut(FadeAway,0.f);
        Kept=MoveTemp(*Sound);
        Sound->Reset();
    }
    if (UQuartzClockHandle* Handle=Clock.Get(); Handle && Place.IsValid())
        if (auto* Quartz=UQuartzSubsystem::Get(Place->GetWorld())) Quartz->DeleteClockByHandle(Place.Get(),Handle);
    Clock.Reset();
    bDue=false;
    RingOut=-1;
}
