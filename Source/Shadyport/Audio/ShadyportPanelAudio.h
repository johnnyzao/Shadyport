#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ShadyportPanelAudio.generated.h"

class USoundWave;

// One impact bank per listener world, shared by scenery and vehicles.
UCLASS()
class UShadyportPanelAudio : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    void Prepare();
    static void NoteLocalShot(UWorld* World);
    bool HasRecentShot(double Now) const { return Now>=LastShotTime && Now-LastShotTime<.35; }
    static bool Play(const UObject* Owner,uint8 Surface,bool Tyre=false,bool Lamp=false,bool CarPanel=true);
    static bool PlayAt(const UObject* Owner,const FVector& Point,uint8 Surface,bool Tyre=false,bool Lamp=false,bool CarPanel=true);
private:
    UPROPERTY() TArray<TObjectPtr<USoundWave>> Samples;
    double LastShotTime=-1.;
    FRandomStream Variation{6721};
    uint8 Remaining[8]={};
    int32 Previous[8]={INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE,INDEX_NONE};
    int32 Next(int32 Group);
};
