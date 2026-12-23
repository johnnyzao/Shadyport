#pragma once

#include "CoreMinimal.h"
#include "ShadyportShelfSweep.h"

class AShadyportCharacter;
class UStaticMesh;
class UStaticMeshComponent;
struct FReferenceSkeleton;

// One item on its way to the backpack. Every client draws its own.
struct FShadyportLootThrow
{
    struct FItem
    {
        TWeakObjectPtr<UStaticMesh> Mesh;
        FTransform Home;       // Where it lies in the world. The location is its centre.
        bool bInside=false;    // It comes out of a drawer, so it grows on the way to the hand.
        TSharedPtr<FShadyportShelfSweep> Sweep; // A whole shelf, with the open sack as the object, or a pile.
    };
    FItem Item;
    TOptional<FItem> Next;
    TWeakObjectPtr<UStaticMeshComponent> Object;
    double Start=-1,Cancelled=-1;
    float Legs=1.f;
    bool bMirror=false;
};

namespace ShadyportLootGesture
{
    // Over the shoulder, recorded by Tools/Atelier/BakeCash.cjs in Motion/ShoulderCash.bin.
    // One take for every object, place and height: the object jumps to the hand, shrinks to fit it and flies into the bag.
    // The free arm reaches out and throws, the other keeps the weapon. With the weapon over the left shoulder
    // everything is mirrored. Times are normalised, except for the duration in seconds.
    constexpr double Duration=66./60.;
    constexpr double Leave=.18/Duration;
    constexpr double Take=.32/Duration;
    constexpr double Drop=.64/Duration;
    constexpr double Stowed=.98/Duration;

    // Model of an inventory item. Items without one travel in a tied sack.
    // Bottles come in five shapes, chosen by the place they stand in, so the one in the hand is the one from the shelf.
    UStaticMesh* Model(uint8 Kind,int32 Count,const FVector& At=FVector::ZeroVector);
    // Bottles, tins and boxes with a label on the front.
    constexpr bool IsGoods(uint8 Kind) { return Kind==112 || Kind==113 || Kind==114 || Kind==119; }
    // A second item waits for its turn. Further ones replace the one that waits.
    void Play(AShadyportCharacter& Runner,uint8 Kind,int32 Count,const FTransform& Home,bool bInside);
    // A whole shelf in one gesture, with the places in the order they are emptied.
    void PlayShelf(AShadyportCharacter& Runner,AShadyportFieldCache& Shelf,const TArray<uint8>& Places);
    // A pile in one drag of the free hand, in the order it leaves. Two objects or more, and only while the runner stands still.
    void PlayPile(AShadyportCharacter& Runner,TArray<FShadyportPileItem> Items,AShadyportFieldCache* Shelf=nullptr,const TArray<uint8>& Places={});
    // Slow enough to take a pile.
    bool Stands(const AShadyportCharacter& Runner);
    void Cancel(AShadyportCharacter& Runner);
    // Only a shelf: what is still on the boards stays there.
    void StopShelf(AShadyportCharacter& Runner);
    void Update(AShadyportCharacter& Runner,float Dt);
    // Of the clip, which waits while the hand empties a shelf. Negative outside a gesture.
    double Phase(const AShadyportCharacter& Runner);
    // Another item follows, so the bag stays open.
    bool Waiting(const AShadyportCharacter& Runner);
    // Turn that lays the long side of the object across the palm.
    FQuat Turn(const UStaticMesh& Mesh);
    // The arm that holds the weapon keeps its own pose over the moving chest. Turned is the heading of the body in degrees.
    void Apply(TArrayView<FTransform> Pose,const FReferenceSkeleton& Ref,const AShadyportCharacter& Runner,double Floor,double Turned);
    // Places the object on the finished pose.
    void Place(TArrayView<const FTransform> Pose,const FReferenceSkeleton& Ref,const AShadyportCharacter& Runner,double Floor,double Turned);
}
