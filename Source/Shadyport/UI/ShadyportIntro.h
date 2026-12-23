#pragma once

#include "CoreMinimal.h"
#include "Engine/Scene.h"
#include "GameFramework/Actor.h"
#include "ShadyportIntro.generated.h"

class AShadyportMenuScene;
class UAudioComponent;
class UCameraComponent;
class ULocalLightComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class USoundWave;
class USpotLightComponent;
class UStaticMeshComponent;

// Menu opening, approved on 23 December 2026: a coin rolls along the bench under one lamp, and where it is is what has loaded.
// It comes back to be the O, and the name goes to the corner of the menu while the basement appears behind it.
// The bench and the name have their own lighting channels, away from the scenery of the menu.
UCLASS(Transient, NotPlaceable)
class AShadyportIntro : public AActor
{
    GENERATED_BODY()
public:
    AShadyportIntro();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    // The basement that loads meanwhile. It enters as soon as the character is in memory, unless it already has.
    void Await(AShadyportMenuScene* Scene,bool bEntered);
    void Advance(float Dt);
    void Frame(UCameraComponent* Camera, FVector2D View);
    // The basement took the view: the name goes on in front of its camera.
    void Behind(UCameraComponent* Camera);
    // Straight to the menu as soon as everything has loaded.
    void Skip() { bSkip = true; }
    // Seconds since the name left the bench. Negative until then.
    float Reveal() const { return LeaveAt < 0 ? -1.f : Time - LeaveAt; }
    bool Cut() const { return bCut; }
    // Seconds of Reveal at which the basement takes over and at which the menu is complete.
    float SceneAt() const { return bCut ? .14f : .30f; }
    float EndAt() const { return bCut ? .45f : .95f; }
    // The coin is in its place, or the opening was cut short.
    bool Seated() const { return SeatAt >= 0 || LeaveAt >= 0; }
    // Seconds to the next sixteenth of the music. Negative without it.
    TFunction<float()> Beat;
    float Elapsed() const { return Time; }
    float Progress() const { return Done; }
    int32 Percent() const { return Count; }

    static constexpr int32 Letters = 9;
    // T_EntryName: size of the picture, and where the name lies in it.
    static constexpr float ArtWidth = 945, ArtHeight = 122, ArtMargin = 6, ArtBase = 111;

private:
    static constexpr double Return0 = .52;
    enum class EStage : uint8 { Roll, Return, Name };

    UPROPERTY() TObjectPtr<USceneComponent> Name;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Coin;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Black;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Glyphs;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Room;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Metals;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Veil;
    // The percentage painted on the bench, with a mark for every ten that the coin passes.
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Paint;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Ink;
    // One lamp does the work. The other two only keep the unlit letters readable.
    struct FLamps
    {
        USpotLightComponent* Lamp = nullptr;
        UPointLightComponent* Warm = nullptr;
        UPointLightComponent* Cold = nullptr;
    };
    UPROPERTY() TArray<TObjectPtr<ULocalLightComponent>> Lights;
    FLamps Bench, Own;
    UPROPERTY() TMap<FName, TObjectPtr<USoundWave>> Sounds;
    UPROPERTY() TObjectPtr<UAudioComponent> Rolling;
    float RollGain = 0, RollPitch = 1;

    TWeakObjectPtr<AShadyportMenuScene> Scene;
    // Strand hair loads its simulation in one go and stops the picture, so that comes in first, a little per frame.
    void Fetch();
    static bool Settled(const TSharedPtr<struct FStreamableHandle>& Item);
    TSharedPtr<struct FStreamableHandle> Springs, Character;
    TArray<FSoftObjectPath> Wants;
    bool bEntered = false;

    TArray<TWeakObjectPtr<USceneComponent>> Outside;
    TWeakObjectPtr<UCameraComponent> Lens, Eye;
    FPostProcessSettings Kept;
    FTransform Away;    // the name from the camera when it leaves the bench

    // The movement, in metres and fixed steps. The picture lies between the last two.
    struct FState { double X = 0, LampX = 0, LampW = 0, Seat = 0; };
    FState Now, Last;
    EStage Stage = EStage::Roll;
    double Clock = 0, Place = 0, Speed = 0, Idle = 0, From = 0, Left = 0;
    double Back = Return0;  // seconds the coin takes back to its place
    double ReturnAt = -1, SeatAt = -1, LeaveAt = -1;
    double Time = 0;
    float Done = 0;
    int32 Count = 0;        // the number on the bench
    double Quiet = 0;       // seconds since something arrived from the disk
    bool bSkip = false, bCut = false, bLit = false, bKnocked = false, bClicked = false;

    UStaticMeshComponent* Part(const TCHAR* Path, USceneComponent* Parent, bool bName);
    UStaticMeshComponent* Seat(const TCHAR* Path, FVector Centre, float Yaw);
    template<class T> T* Light(USceneComponent* Parent, FColor Color, float Reach, bool bBench);
    float Measure();
    double ToBeat() const;
    void Step(double Dt);
    void Leave();
    void Restore();
    void Pose();
    void Brush(double X, double LampX, double LampW, float On, bool bShow);
    void Hear(float Dt);
    void Cue(FName Sound, float Gain, float Pitch = 1.f);
};
