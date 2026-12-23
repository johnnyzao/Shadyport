#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "Engine/Scene.h"
#include "GameFramework/Actor.h"
#include "ShadyportGuildCabinet.h"
#include "ShadyportPhone.h"
#include "ShadyportPoliceFile.h"
#include "ShadyportShelf.h"
#include "ShadyportSettingsWall.h"
#include "ShadyportStoreCase.h"
#include "ShadyportStreet.h"
#include "ShadyportWorldMap.h"
#include "ShadyportMenuScene.generated.h"

class ACameraActor;
class UCameraComponent;
class ULevelStreamingDynamic;
class UMaterialInstanceDynamic;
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
    // The level will not come: nobody should wait for it.
    bool Missing() const;
    // What Enter reads from the disk for the saved look, to load it before.
    static TArray<FSoftObjectPath> Needs();
    UCameraComponent* View() const;
    // The name of the opening passes close to the lens: everything stays sharp until it has gone.
    void Sharpen(bool bHold) { bSharp=bHold; if (bHold) Sharpness=1; }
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
    bool Where(int32 Place,FVector2D& At) const { return Place>=0 && Place<ShadyportWorldMap::PlaceCount && Project(Places[Place],At); }
    // The phone on the middle bench works the same way.
    ShadyportPhone::FView Phone;
    bool Where(ShadyportPhone::EPoint Point,FVector2D& At) const { return Project(Points[Point],At); }
    // Ksum's page on the notepad. Null leaves it blank.
    void Paper(UTexture* Picture);
    // The key cabinet of the GUILD page, and the picture with everything written on it.
    ShadyportGuildCabinet::FView Guild;
    void GuildPaper(UTexture* Picture);
    // Rectangle of a printed piece on screen.
    bool Where(ShadyportGuildCabinet::ESpot Spot,FBox2D& Box) const;
    // The hard case of the STORE page (ShadyportMenuSceneStore.cpp), its picture and every sheet as the camera sees it.
    ShadyportStoreCase::FView Store;
    void StorePaper(UTexture* Picture);
    bool See(ShadyportStoreCase::FSeen* Seen) const;
    // The electrical panel of the SETTINGS page (ShadyportMenuSceneSettings.cpp) and its face.
    ShadyportSettingsWall::FView Settings;
    void SettingsPaper(UTexture* Picture);
    // The unit of the panel under a point of the 1280 by 720 menu.
    bool OnPanel(FVector2D At,FVector2D& Unit) const;
    bool FromPanel(FVector2D Unit,FVector2D& At) const;
    // The folder of the POLICE FILE page (ShadyportMenuSceneFile.cpp), its printed papers and the lower edge of its right side.
    ShadyportPoliceFile::FView Dossier;
    void FilePapers(const ShadyportPoliceFile::FDossier& Page);
    bool FileEdge(FVector2D& At) const;
    // The boards of the SHELF page (ShadyportMenuSceneShelf.cpp), their labels and the objects that have not reached them yet.
    ShadyportShelf::FView Shelf;
    void ShelfPapers(UTexture* Labels,uint32 New) { ShelfPaper=Labels; ShelfNew=New; }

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
    void MovePhone();
    void MoveGuild();
    // Where a frame of the cabinet is now. Its X goes away from the player and its Y to the right.
    FTransform GuildFrame(ShadyportGuildCabinet::EFrame Frame) const;
    struct FShot { FVector Eye,Aim; double Angle; };
    void FindStore(AActor& Item,UStaticMeshComponent& Part);
    void MoveStore();
    FShot StoreShot(double Near) const;
    // A point of the bench of the store, in the room.
    FVector StoreAt(const FVector& Local) const;
    double StoreReach() const;
    void FindSettings(AActor& Item,UStaticMeshComponent& Part);
    void MoveSettings();
    void FilmSettings(FVector& Eye,FVector& Target,double& Roll,double& Angle) const;
    void FocusSettings(const FVector& Eye,FPostProcessSettings& Picture) const;
    void FindFile(AActor& Item,UStaticMeshComponent& Part);
    void MoveFile();
    void FilmFile(FVector& Eye,FVector& Target,double& Angle,double Way) const;
    void FocusFile(const FVector& Eye,FPostProcessSettings& Picture,double Way) const;
    void FindShelf(AActor& Item,UStaticMeshComponent& Part);
    void MoveShelf();
    bool ShelfHeld() const;
    void FilmShelf(FVector& Eye,FVector& Target,double& Angle,double Way) const;
    void FocusShelf(const FVector& Eye,FPostProcessSettings& Picture,double Way) const;
    struct FBeam { FVector Eye,At; float Outer=0,Inner=0,Strength=0; };
    void LightShelf(FBeam& Hard,FBeam& Small) const;
    bool Project(const FVector& Place,FVector2D& At) const;
    int32 NextScene() const;
    UStaticMeshComponent* Thing(const FString& Path,bool bShadow);
    FTransform ThingAt(const FClip& Clip,int32 Index) const;

    UPROPERTY() TObjectPtr<ULevelStreamingDynamic> Level;
    void Join();
    UPROPERTY() TObjectPtr<ACameraActor> Camera;
    UPROPERTY() TObjectPtr<USkeletalMeshComponent> Rig;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Held;
    TArray<TWeakObjectPtr<USceneComponent>> Dimmed;
    TWeakObjectPtr<AActor> Before;
    // Lights of the room that go down for the map, with their approved power, and the two lamps over the bench.
    struct FLamp
    {
        TWeakObjectPtr<class ULightComponent> Light;
        float Power=0,Outer=0,Inner=0,Candela=0;
        FTransform Place;
    };
    TArray<FLamp> Room;
    FLamp Key,Spot;
    FVector Places[ShadyportWorldMap::PlaceCount];
    FVector Points[ShadyportPhone::PointCount];
    TWeakObjectPtr<UStaticMeshComponent> Handset,Button;
    FTransform HandsetRest;
    FVector ButtonRest=FVector::ZeroVector;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Cord;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Bulb;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Sheet;
    // Pieces of the cabinet in the order of MenuScene::GuildParts, and the keys on screen, taken from a few hidden ones.
    TArray<TWeakObjectPtr<UStaticMeshComponent>> GuildPart;
    UPROPERTY() TArray<TObjectPtr<UStaticMesh>> GuildKey;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Hung;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Print;
    TWeakObjectPtr<UTexture> Printed;
    bool bGuildRests=false;
    TArray<TWeakObjectPtr<UStaticMeshComponent>> StorePart;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> StoreInk;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> StoreWeapon;
    UPROPERTY() TArray<TObjectPtr<UMaterialInterface>> StorePaint;
    TWeakObjectPtr<UTexture> StoreWritten;
    int32 StoreShown=INDEX_NONE;
    bool bStoreRests=false;
    TWeakObjectPtr<UStaticMeshComponent> SettingsLid,SettingsLatch;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> SettingsFace;
    TWeakObjectPtr<UTexture> SettingsWritten;
    bool bSettingsRests=false;
    // Pieces in the order of MenuFile::Tags, then the ink of each picture, what the page has now and what is on the paper.
    TArray<TWeakObjectPtr<UStaticMeshComponent>> FilePart;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> FileInk;
    TWeakObjectPtr<UTexture> FilePaper[ShadyportPoliceFile::PictureCount],FileShown[ShadyportPoliceFile::PictureCount];
    bool bFileRests=false;
    // Objects in the order of ShadyportRecord::ETrophy.
    TArray<TWeakObjectPtr<UStaticMeshComponent>> ShelfPart;
    TWeakObjectPtr<UStaticMeshComponent> ShelfLabels;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> ShelfInk;
    TWeakObjectPtr<UTexture> ShelfPaper,ShelfShown;
    FVector ShelfAt=FVector::ZeroVector;
    uint32 ShelfNew=0;
    bool bShelfRests=false;
    TWeakObjectPtr<UTexture> Written;
    float Lifted=-1;
    FVector Push=FVector::ZeroVector;
    double Slope=1;     // tangent of half the angle of the lens, for a 16:9 window
    FBody Body;
    TArray<int32> MeshBones;
    ShadyportStreet::FLook Look;
    int32 Pieces=0,Scene=Pistol;
    float Clock=0;
    bool bReady=false,bShown=false,bDressed=false,bSharp=false;
    float Sharpness=0;
};
