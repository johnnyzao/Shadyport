#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "FugaDisplay.generated.h"

class FViewport;

// Window mode and resolution chosen in Definições → Gráficos.
// A borderless window always covers the desktop, so there the resolution sets how many
// pixels the 3D scene renders. In a normal window it is the size of the window.
namespace FugaDisplay
{
    bool Borderless();
    FIntPoint Resolution();
    bool AtLimit(int32 Direction);
    bool StepResolution(int32 Direction);
    void ToggleBorderless();
}

// Applies the saved choice when the game opens. Runs with an explicit window on the
// command line (tests, captures, the local pair) keep the one they asked for.
UCLASS()
class UFugaDisplay : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
};
