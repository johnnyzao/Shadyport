#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "Engine/Scene.h"
#include "GameFramework/Actor.h"
#include "ShadyportWardrobeSet.generated.h"

class ACameraActor;
class AShadyportMenuScene;
class UMaterialInstanceDynamic;
class UStaticMesh;
class UStaticMeshComponent;
class UTexture2D;

// The Wardrobe: a corner of the basement with every choice as a photograph taped to the wall beside the character,
// and the colours as paint on a palette. Approved on 2026-12-22. Everything is built here; the colour of the picture and the light units come from the menu scene.
// Centimetres, camera along +X and +Y to the right of the picture.
UCLASS(Transient, NotPlaceable)
class AShadyportWardrobeSet : public AActor
{
    GENERATED_BODY()
public:
    struct FShot { FVector Eye=FVector::ZeroVector,Aim=FVector::ForwardVector; double Angle=46; };
    // A palette. Everything is in the 1280 by 720 units of the menu, seen from the shot it hangs for.
    struct FBoard
    {
        FString File,Dab;                       // the palette, and the paint on the tip of its brush
        FVector2D At=FVector2D::ZeroVector,Size=FVector2D::ZeroVector;
        FLinearColor Paint=FLinearColor::White;
    };
    static constexpr int32 Photos=12,Boards=3;  // places on the wall
    static const FVector Origin,Mark;       // the set in the world and the place of the character in the set

    AShadyportWardrobeSet();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    // Turntable of the character.
    USceneComponent* Stand() const { return Table; }
    // Side of the mark where the turntable is, and the character on it.
    void Seat(double Side);
    FVector Place() const { return Mark+FVector(0,Table->GetRelativeLocation().Y,0); }
    // The lamps glide to that side. A cut puts them there at once.
    void Lead(double Side,bool bCut=false);
    // Sun, sky and the other sets reach this far: they stay off while the Wardrobe is open.
    void Dim();
    // Seconds is the length of the move. Zero cuts.
    void Frame(const FShot& Shot,float Seconds);
    // The photographs and the palettes of a section, placed for the shot that shows them. Files by name.
    void Hang(const TArray<FString>& Prints,const TArray<FBoard>& Palettes,const FShot& Shot);
    // One bit for each chosen photograph. None leaves the whole wall in the same light.
    // Even keeps the photographs that are not chosen as bright as the chosen one.
    void Light(uint32 Chosen,int32 Hovered,bool bEven=false);
    void Advance(float Dt,ACameraActor& Lens,const AShadyportMenuScene* Basement,FVector2D Window,double Yaw);
    // The camera has arrived.
    bool Settled() const { return Travel>=1; }
    float Arrival() const { return Travel; }
    // Seconds since the picture opened.
    float Age() const { return Clock; }
    // Screen positions in the 1280 by 720 units of the menu.
    bool Project(const FVector& Local,FVector2D& At) const;
    bool Corners(int32 Photo,FVector2D (&At)[4]) const;
    int32 PhotoAt(FVector2D At) const;
    // A point of a palette, from its top left corner.
    bool Spot(int32 Board,FVector2D Local,FVector2D& At) const;

private:
    // Its parts hang from one component whose Y and Z scale turns menu units into centimetres.
    struct FSheet
    {
        FVector At,Right,Up;
        FVector2D Size=FVector2D::ZeroVector;
        double Scale=1;
        FString File;
        bool bShown=false;
        TWeakObjectPtr<USceneComponent> Hook;
        TWeakObjectPtr<UStaticMeshComponent> Image,Tip;
        TWeakObjectPtr<UMaterialInstanceDynamic> Picture,Paper,Paint;
        FLinearColor Colour=FLinearColor::White;
    };
    UStaticMeshComponent* Piece(UStaticMesh* Mesh,const FTransform& Place,class UMaterialInterface* Finish,USceneComponent* Parent=nullptr);
    UTexture2D* Print(const FString& File);
    void Place(FSheet& Item,FVector2D At,double Lean,const FShot& Shot,double Off);
    bool Edges(const FSheet& Item,FVector2D (&At)[4]) const;
    void Walls();
    void Pin();
    void Lamps(ELightUnits Units);

    UPROPERTY() TObjectPtr<USceneComponent> Table;
    UPROPERTY() TObjectPtr<USceneComponent> Rack;   // holds the lamps
    // Read from the disk the first time a section opens.
    UPROPERTY() TMap<FString,TObjectPtr<UTexture2D>> Prints;
    UPROPERTY() TObjectPtr<UStaticMesh> Sheet;
    TArray<FSheet> Wall,Palettes;
    TArray<TWeakObjectPtr<USceneComponent>> Dimmed;
    // The base and the garage use the same camera with their own picture.
    TWeakObjectPtr<ACameraActor> Borrowed;
    FPostProcessSettings Before;
    TEnumAsByte<EAspectRatioAxisConstraint> BeforeAxis=AspectRatio_MaintainXFOV;
    bool bBeforeAxis=false;
    FShot From,To,Now;
    double Slope=1,Turn=0,Led=0;
    float Travel=1,Length=1,Clock=0,Wait=0,Glow=0;
    float Pop=10;                               // seconds since the wall changed
    uint32 Lit=0;
    int32 Over=INDEX_NONE;
    bool bGraded=false,bStale=true;
};
