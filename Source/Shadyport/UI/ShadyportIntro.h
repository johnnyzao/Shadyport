#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShadyportIntro.generated.h"

class UAudioComponent;
class UCameraComponent;
class UPointLightComponent;
class USoundWave;
class UStaticMeshComponent;

// Menu opening: one round enters the cylinder for each weapon loaded, then every shot sets a letter.
// The stage has its own lighting channel, away from the menu scenery.
UCLASS(Transient, NotPlaceable)
class AShadyportIntro : public AActor
{
    GENERATED_BODY()
public:
    AShadyportIntro();
    virtual void BeginPlay() override;
    void Advance(float Dt);
    void Frame(UCameraComponent* Camera, FVector2D View);
    // Jumps to the finished name as soon as everything has loaded.
    void Skip() { bSkip = true; }
    // Seconds since the finished name starts to hand over to the menu. Negative until then.
    float Reveal() const;
    float Elapsed() const { return Time; }
    int32 Rounds() const { return Filled; }

    static constexpr int32 Chambers = 8;
    static constexpr int32 Letters = 9;
    // Width and height of the finished name in the 1280 x 720 layout, centred on the screen.
    static constexpr float NameWidth = 938.7f, NameHeight = 104.5f;

private:
    struct FBill
    {
        float Born;
        FVector From, Speed, Spin, Turn;
    };

    UPROPERTY() TObjectPtr<UStaticMeshComponent> Coin;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Cylinder;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Flash;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Bullets;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Glyphs;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Bills;
    UPROPERTY() TObjectPtr<UPointLightComponent> FlashLight;
    UPROPERTY() TMap<FName, TObjectPtr<USoundWave>> Sounds;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Voices;
    TArray<FBill> Flights;
    float Entered[Chambers] = {};
    float Time = 0, Next = .38f, Fire = 0;
    int32 Filled = 0;
    float Heard = 0;
    bool bSkip = false, bFired = false, bClosed = false;

    UStaticMeshComponent* Part(const TCHAR* Asset);
    UPointLightComponent* Light(FVector Location, FColor Color, float Candelas, bool bShadows);
    bool Loaded(int32 Round) const;
    void Pose();
    void Cue(FName Name, float Pitch = 1.f);
    void Hear();
};
