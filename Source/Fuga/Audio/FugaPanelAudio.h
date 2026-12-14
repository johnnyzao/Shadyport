#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "FugaPanelAudio.generated.h"

class USoundWave;

// One bank per listener world, shared by every car on the map.
UCLASS()
class UFugaPanelAudio : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    void Prepare();
    static void NoteLocalShot(UWorld* World);
    static bool Play(const UObject* Owner,uint8 Surface,bool Tyre=false,bool Lamp=false);
private:
    UPROPERTY() TArray<TObjectPtr<USoundWave>> Samples;
    double LastShotTime=-1.;
    FRandomStream Variation{6721};
    uint8 Remaining[4]={};
    int32 Previous[4]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
    int32 Next(int32 Group);
};
