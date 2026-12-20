#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Farm/ShadyportBunker.h"
#include "ShadyportHomeMode.generated.h"

UCLASS()
class AShadyportHomeMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    FShadyportBunker Bunker;
    AShadyportHomeMode();
    static void Travel(UObject* Context);
    virtual void InitGameState() override;
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
};
