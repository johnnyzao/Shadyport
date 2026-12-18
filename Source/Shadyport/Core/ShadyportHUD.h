#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ShadyportHUD.generated.h"

UCLASS()
class AShadyportHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
private:
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Relief;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Chart;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> BrumaPoints;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> BrumaIcons;
};
