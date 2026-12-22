#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Engine/Scene.h"
#include "GameFramework/Actor.h"
#include "ShadyportStreet.h"
#include "ShadyportWorldMap.h"
#include "ShadyportMenuScene.generated.h"

class ACameraActor;
class ULevelStreamingDynamic;
class USkeletalMeshComponent;
class UStaticMeshComponent;

// Local pose of every bone of the mesh, in mesh order. Bones the clip does not know keep the reference pose.
struct FShadyportMenuPoseProxy : FAnimInstanceProxy
{
    using FAnimInstanceProxy::FAnimInstanceProxy;
    virtual void PreUpdate(UAnimInstance* Instance,float Dt) override;
    virtual bool Evaluate(FPoseContext& Output) override;
    TArray<TPair<int32,FTransform>> Pose;
};

UCLASS(Transient)
class UShadyportMenuPose : public UAnimInstance
{
    GENERATED_BODY()
public:
    TArray<TPair<int32,FTransform>> Pose;
protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override { return new FShadyportMenuPoseProxy(this); }
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* Proxy) override { delete Proxy; }
};

// The basement behind the main menu: the player's own character in one of five scenes. A different one on every entry.
// The set, its lights and its camera are the level MenuBasement (Tools/Menu/build_menu_basement.py).
// The motion is solved on each body and packed by Tools/Menu/pack_menu_motion.py.
UCLASS(Transient, NotPlaceable)
class AShadyportMenuScene : public AActor
{
    GENERATED_BODY()
public:
    enum EScene : int32 { Pistol, Grenade, Rifle, Cash, Shoulder, Scenes };

    AShadyportMenuScene();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void Tick(float Dt) override;
    // Everything the first picture needs is loaded.
    bool Ready() const { return bReady; }
    // Puts the player's saved look on the set, in the next scene of the shuffled five.
    // A number picks the scene without touching the shuffle: tests only.
    void Enter(int32 Fixed=INDEX_NONE);
    // Takes over the view and the light of the level, or gives them back.
    void Show(bool bShow);
    bool Shown() const { return bShown; }
    // Colour of the picture and units of the lamps, for the Wardrobe. Null while the level loads.
    const FPostProcessSettings* Studio(ELightUnits& Units) const;
    // World map on the wall bench: the menu copies its state here and the camera and the lamps follow it.
    ShadyportWorldMap::FMap Map;
    // Where a destination is on screen, in the 1280 by 720 units of the menu.
    bool Where(int32 Place,FVector2D& At) const;

private:
    struct FClip
    {
        FName Name;
        int32 Frames=0,Objects=0;
        float Hz=60;
        TArray<uint16> Moving;
        TArray<FTransform> Rest;
        TArray<FVector3f> Pelvis,Hand;
        TArray<int16> Turns;
        TArray<FTransform> Things;
    };
    struct FBody
    {
        FString File;
        FTransform Place;
        TArray<FName> Bones;
        TArray<FClip> Clips;
        bool Load(const FString& Name);
    };

    void Furnish();
    void Dress();
    void Seat();
    void Follow();
    void Lamps();
    int32 NextScene() const;
    UStaticMeshComponent* Thing(const FString& Path,bool bShadow);
    FTransform ThingAt(const FClip& Clip,int32 Index) const;

    UPROPERTY() TObjectPtr<ULevelStreamingDynamic> Level;
    UPROPERTY() TObjectPtr<ACameraActor> Camera;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Rig;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Held;
    TArray<TWeakObjectPtr<USceneComponent>> Dimmed;
    TWeakObjectPtr<AActor> Before;
    // Lights of the room that go down for the map, with their approved power, and the two lamps over the bench.
    struct FLamp { TWeakObjectPtr<class ULightComponent> Light; float Power=0; };
    TArray<FLamp> Room;
    FLamp Key,Spot;
    FVector Places[ShadyportWorldMap::PlaceCount];
    FVector Push=FVector::ZeroVector;
    double Slope=1;     // tangent of half the angle of the lens, for a 16:9 window
    FBody Body;
    TArray<int32> MeshBones;
    ShadyportStreet::FLook Look;
    int32 Pieces=0,Scene=Pistol;
    float Clock=0;
    bool bReady=false,bShown=false,bDressed=false;
};
