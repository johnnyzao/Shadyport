#pragma once
#include "CoreMinimal.h"

class AFugaCharacter;
class AFugaPlayerController;
namespace FugaHUDCanvas { struct FClay; struct FBruma; }

// Owned by the standalone simulation, never by the profile or the shared city.
struct FFugaBlockShop
{
    inline static const FVector Counter{-1500,555,0};
    enum class EView : uint8 { Closed, Shop, Inventory, Cars };
    bool bLab=false;
    inline static const FVector EquipmentDesk{-3850,825,0};
    inline static const FVector CarDesk{-3850,-825,0};
    TArray<TWeakObjectPtr<class AFugaCar>> Fleet;
    bool AtCars(const AFugaCharacter& P) const;
    static class UTexture2D* ItemPhoto(int32 Id);
    void PreloadCarPhotos();
    TArray<TSoftObjectPtr<UTexture2D>> CarPhotos;
    TSharedPtr<struct FStreamableHandle> CarPhotoLoad;
    void ClearFleet();
    void BuyCar(AFugaPlayerController& PC);
    EView View=EView::Closed;
    TArray<int32> Slots;
    int32 Selected=INDEX_NONE,Previous=INDEX_NONE,Row=0;
    bool Open() const { return View!=EView::Closed; }
    static FFugaBlockShop* For(const AFugaCharacter& P);
    static bool Near(const AFugaCharacter& P);
    static bool Available(const AFugaCharacter& P);
    static bool EmptyHands(const AFugaCharacter& P);
    void SetView(AFugaPlayerController& PC,EView Next);
    void Reset(AFugaPlayerController& PC,AFugaCharacter& P);
    void Select(int32 Id,AFugaCharacter& P);
    bool Input(AFugaPlayerController& PC,const FKey& Key);
    void Draw(const FugaHUDCanvas::FClay& Board,const AFugaPlayerController& PC) const;
    void DrawGear(const FugaHUDCanvas::FBruma& B,const AFugaCharacter& P) const;
};
