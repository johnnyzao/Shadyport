#pragma once

#include "CoreMinimal.h"

class UTexture;

// Photographs of the real models for the shops and the administrator inventory. Every subject goes through
// the same stage, with the same lights, lens and backdrop, when a card first asks for it. A new item needs no
// picture of its own. The stage is a separate scene, so the map and the time of day never show.
namespace ShadyportStudio
{
    enum class EState : uint8 { Waiting, Ready, Missing };

    // What to photograph. The same subject gives the same picture on every page.
    struct FSubject
    {
        enum EKind : uint8 { None, Mesh, Car, Bag, Safe, Plate, Cash, Ammo, Pouch, Card };
        EKind Kind=None;
        FString Path;      // Mesh and Card
        int32 Index=0;     // Car: 0 and 1 are the two Tidal GT, then the garage, as in the administrator menu
        FString Key() const;
    };
    FSubject Mesh(const FString& Path);
    inline FSubject Car(int32 Index) { return {FSubject::Car,{},Index}; }
    // The inventory picture of a cash stack of this value. It has no model.
    inline FSubject Cash(int32 Amount) { return {FSubject::Cash,{},Amount}; }
    // The neutral inventory card of a calibre. It has no model.
    inline FSubject Ammo(int32 Id) { return {FSubject::Ammo,{},Id}; }
    // The inventory card of the pouch at this rarity. It has no model.
    inline FSubject Pouch(int32 Rarity) { return {FSubject::Pouch,{},Rarity}; }
    // A ready-made card in its rarity colour, shown instead of a photo of the model.
    inline FSubject Card(const FString& Texture) { return {FSubject::Card,Texture,0}; }
    FSubject Weapon(int32 Design);
    FSubject Utility(int32 Kind);
    // Backpacks, vests, tools and supplies. None when the item has no model.
    FSubject Gear(int32 TradeId);

    // Cheap to call on every painted frame. The first call for a subject queues it.
    EState Photo(const FSubject& Subject,UTexture*& Out);
    // The same shot at the size of the detail panel. Only one is kept.
    EState Portrait(const FSubject& Subject,UTexture*& Out);
    // Cards waiting for their turn. Also the number of pictures in memory, for the tests.
    int32 Pending();
    int32 Stored();
}
