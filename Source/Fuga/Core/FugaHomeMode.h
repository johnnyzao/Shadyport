#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "FugaHomeMode.generated.h"

UCLASS()
class AFugaHomeMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AFugaHomeMode();
    static void Travel(UObject* Context);
    virtual void InitGameState() override;
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
};
