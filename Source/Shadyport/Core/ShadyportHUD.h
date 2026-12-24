#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ShadyportArc.h"
#include "ShadyportHUD.generated.h"

UCLASS()
class AShadyportHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
private:
    friend struct FShadyportArc;
    TArray<FShadyportArc> SoundArcs;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> ArcIcons;
    void DrawSoundArcs(const APawn& Listener, float Width, float Height);
    // The server clears a finished action before the HUD's 250 ms exit has played.
    FString OrbitName;
    double OrbitStart=0,OrbitEnd=0;
    int32 OrbitItem=0;
    FLinearColor OrbitTint=FLinearColor::White;
    bool bOrbitTimer=false;

    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Relief;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> Chart;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> MiniChart;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> HazePoints;
    UPROPERTY(Transient) TObjectPtr<class UTexture2D> HazeIcons;
};
