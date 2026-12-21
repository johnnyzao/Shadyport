#pragma once

#include "CoreMinimal.h"
#include "ActiveSoundUpdateInterface.h"
#include "Subsystems/AudioEngineSubsystem.h"
#include "ShadyportLighthouse.generated.h"

// Lives on one audio device. All voice state is accessed only on its audio thread.
UCLASS()
class UShadyportLighthouse : public UAudioEngineSubsystem, public IActiveSoundUpdateInterface
{
    GENERATED_BODY()

public:
    virtual void NotifyActiveSoundCreated(FActiveSound& Sound) override;
    virtual void NotifyActiveSoundDeleting(const FActiveSound& Sound) override;
    virtual void SubsystemsAdjustParseParams(const FActiveSound& Sound,FSoundParseParameters& Params) override;

private:
    struct FVoice
    {
        float TrimDb=0.f;
        float DuckDb=0.f;
        double HoldUntil=0.;
        bool Narrow=false;
        bool LocalShot=false;
        double KillCueUntil=0.;
        double HitUntil=0.;
#if !UE_BUILD_SHIPPING
        bool Trace=false;
        bool Ducked=false;
#endif
    };
    TMap<const FActiveSound*,FVoice> Voices;
    TMap<uint32,double> Releases;
};
