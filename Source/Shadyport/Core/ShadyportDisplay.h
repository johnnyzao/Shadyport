#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ShadyportDisplay.generated.h"

class FViewport;

// Window mode and resolution chosen in Settings → Video.
// A borderless window always covers the desktop, so there the resolution sets how many
// pixels the 3D scene renders. In a normal window it is the size of the window.
namespace ShadyportDisplay
{
    bool Borderless();
    FIntPoint Resolution();
    bool AtLimit(int32 Direction);
    bool StepResolution(int32 Direction);
    // Position of the resolution among the ones this screen offers, and the last position.
    void Range(int32& Index,int32& Last);
    FIntPoint Choice(int32 Index);
    bool SetResolution(int32 Index);
    void ToggleBorderless();
}

// Applies the saved choice when the game opens. Runs with an explicit window on the
// command line (tests, captures, the local pair) keep the one they asked for.
UCLASS()
class UShadyportDisplay : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
};
