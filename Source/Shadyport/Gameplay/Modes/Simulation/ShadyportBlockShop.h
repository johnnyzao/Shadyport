#pragma once
#include "CoreMinimal.h"

class AShadyportCharacter;
class AShadyportPlayerController;
namespace ShadyportHUDCanvas { struct FClay; struct FBruma; }

// Owned by the standalone simulation, never by the profile or the shared city.
struct FShadyportBlockShop
{
    inline static const FVector Counter{-1500,555,0};
    enum class EView : uint8 { Closed, Shop, Inventory, Cars };
    bool bLab=false;
    inline static const FVector EquipmentDesk{-3850,825,0};
    inline static const FVector CarDesk{-3850,-825,0};
    TArray<TWeakObjectPtr<class AShadyportCar>> Fleet;
    bool AtCars(const AShadyportCharacter& P) const;
    static class UTexture2D* ItemPhoto(int32 Id);
    void PreloadCarPhotos();
    TArray<TSoftObjectPtr<UTexture2D>> CarPhotos;
    TSharedPtr<struct FStreamableHandle> CarPhotoLoad;
    void ClearFleet();
    void BuyCar(AShadyportPlayerController& PC);
    EView View=EView::Closed;
    TArray<int32> Slots;
    int32 Selected=INDEX_NONE,Previous=INDEX_NONE,Row=0;
    bool Open() const { return View!=EView::Closed; }
    static FShadyportBlockShop* For(const AShadyportCharacter& P);
    static bool Near(const AShadyportCharacter& P);
    static bool Available(const AShadyportCharacter& P);
    static bool EmptyHands(const AShadyportCharacter& P);
    void SetView(AShadyportPlayerController& PC,EView Next);
    void Reset(AShadyportPlayerController& PC,AShadyportCharacter& P);
    void Select(int32 Id,AShadyportCharacter& P);
    bool Input(AShadyportPlayerController& PC,const FKey& Key);
    void Draw(const ShadyportHUDCanvas::FClay& Board,const AShadyportPlayerController& PC) const;
    void DrawGear(const ShadyportHUDCanvas::FBruma& B,const AShadyportCharacter& P) const;
};
