#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineBaseTypes.h"
#include "ShadyportPlayTimeCounter.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ShadyportPlayTime.generated.h"

UCLASS()
class UShadyportPlayTime : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    FString DisplayTotal() const;

private:
    void OnWorldTick(UWorld* World,ELevelTick TickType,float DeltaSeconds);
    void OnWorldExit(UWorld* World);
    void Checkpoint();

    bool bIsolatedProbe=false;
    FString FilePath;
    FString MutexName;
    TWeakObjectPtr<UWorld> PlayedWorld;
    ShadyportPlayTime::FCounter Counter;
    int64 SavedMilliseconds=0;
    double LastWorldTime=0.;
    double RetryAfter=0.;
};
