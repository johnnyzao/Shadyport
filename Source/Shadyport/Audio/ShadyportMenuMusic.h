#pragma once

#include "CoreMinimal.h"
#include "Components/AudioComponent.h"
#include "Quartz/AudioMixerClockHandle.h"
#include "UObject/StrongObjectPtr.h"

// The music of the opening and of the basement, "Guitarra", approved on 23 December 2026. Never in a match, the city or My Base.
// The opening loops for as long as the loading takes. The theme comes in on a bar line and the opening rings out under it.
class FShadyportMenuMusic
{
public:
    void Open(const UObject* Owner) { Begin(Owner,true); }
    void Theme(const UObject* Owner) { Begin(Owner,false); }
    // The coin is in place: the theme is due on the next bar line.
    void Arrive() { bDue=true; }
    // It fades by itself, also while another map loads.
    void Stop();
    // bNear: the menu itself. A page in front has the music 4 dB lower.
    void Tick(const UObject* Owner,float Dt,bool bNear);

    bool Playing() const { return Loop.IsValid() || Tune.IsValid(); }
    bool Opening() const { return Loop.IsValid() && !Tune.IsValid(); }
    // Seconds to the next bar line and to the next sixteenth. Negative without music.
    float ToBar() const;
    float ToSixteenth() const;

    // A hit with weight: the music steps back 3 dB for it.
    static void GiveWay();

private:
    void Begin(const UObject* Owner,bool bOpening);
    void Play(const UObject* Owner,UAudioComponent* Sound,float Fade);
    float To(EQuartzCommandQuantization Line) const;

    TStrongObjectPtr<UQuartzClockHandle> Clock;
    TStrongObjectPtr<UAudioComponent> Loop,Tune;
    TWeakObjectPtr<const UObject> Place;
    bool bDue=false,bSoft=false;
    float Heard=0;      // seconds of the opening so far
    float RingOut=-1;   // seconds until the opening gives way to the theme
    float Page=1,Room=1,Level=-1;
};
