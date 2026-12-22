#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShadyportTurntable.generated.h"

class AShadyportPlayerController;
struct FShadyportBlockShop;
namespace ShadyportHUDCanvas { struct FClay; }

// The turntable of the TestZone car dealer. Every machine has its own, so each player sees the car they are choosing.
UCLASS(NotPlaceable,Transient)
class AShadyportTurntable : public AActor
{
    GENERATED_BODY()
public:
    AShadyportTurntable();
    virtual void Tick(float Dt) override;

    // Centre of the disc, from the origin of the TestZone. Same place as SPIN in Assets/Environments/TownInteriors/rooms.py.
    inline static const FVector Place{-3930,-825,9};

private:
    void Watch(AShadyportPlayerController& PC,FShadyportBlockShop& Shop);
    void Turn(AShadyportPlayerController& PC,FShadyportBlockShop& Shop,float Dt);
    void Park(int32 Variant);

    UPROPERTY() TObjectPtr<class USceneComponent> Plate;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Disc;
    UPROPERTY() TObjectPtr<class UBoxComponent> Hull;
    UPROPERTY() TObjectPtr<class USpotLightComponent> Lamp;
    UPROPERTY() TObjectPtr<class UCameraComponent> Eye;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Pieces;
    int32 Parked=INDEX_NONE,Coat=INDEX_NONE;
    bool bWatched=false;
    // Seconds until the disc turns by itself again, and where the pointer was on the previous frame.
    float Rest=0;
    TOptional<double> Held;
};

// The bar under the car while a player chooses. Positions in the 1280 by 720 frame of the menus.
namespace ShadyportTurntable
{
    enum class EZone : uint8 { None, Bar, Previous, Next, Coat, Buy };
    struct FHit { EZone Zone=EZone::None; int32 Coat=INDEX_NONE; };
    FHit Under(FVector2D Pt,int32 Row);
    void Draw(const ShadyportHUDCanvas::FClay& Board,const AShadyportPlayerController& PC,const FShadyportBlockShop& Shop);
}
