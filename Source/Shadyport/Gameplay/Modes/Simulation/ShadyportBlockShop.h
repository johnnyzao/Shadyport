#pragma once
#include "CoreMinimal.h"

class AShadyportCharacter;
class AShadyportCar;
class AShadyportPlayerController;
namespace ShadyportHUDCanvas { struct FHaze; }
namespace ShadyportStore { struct FPage; }

// Owned by the standalone simulation, never by the profile or the shared city.
struct FShadyportBlockShop
{
    inline static const FVector Counter{-1500,555,0};
    // Cars is the catalogue on its page. Showroom looks at the turntable, see ShadyportTurntable.h.
    enum class EView : uint8 { Closed, Shop, Inventory, Cars, Showroom, Teams, CombatKits, CarDraw };
    TArray<int32> DrawCars;
    float DrawTime=0;
    static constexpr float SpinSeconds=3.2f;
    static constexpr float RevealSeconds=.95f;
    void BeginCarDraw(AShadyportPlayerController& PC);
    void TickCarDraw(AShadyportPlayerController& PC,float Delta);
    float ReelPosition() const;
    bool bLab=false;
    inline static const FVector EquipmentDesk{-3850,825,0};
    // Kiosk of the car dealer, in front of the turntable.
    inline static const FVector CarDesk{-4310,-825,0};
    TArray<TWeakObjectPtr<AShadyportCar>> Fleet;
    TMap<TWeakObjectPtr<AShadyportCar>,TWeakObjectPtr<AShadyportPlayerController>> Deliveries;
    bool AtCars(const AShadyportCharacter& P) const;
    uint64 NextOrder=0;
    int32 NextCoat=0;
    TMap<TWeakObjectPtr<AShadyportPlayerController>,uint64> PendingCars;
    void ClearFleet();
    int32 ClearDeliveredCars(AShadyportPlayerController& PC);
    void BuyCar(AShadyportPlayerController& PC);
    // Authority only. A shared room delivers the car of every player through the host's TestZone.
    void DeliverCar(AShadyportPlayerController& PC,int32 Model,int32 Coat=INDEX_NONE,bool bStartDriving=false);
    // Car and colour on the turntable, chosen on each machine by its own player.
    int32 Shown=4,ShownCoat=4;
    bool bTurning=false;
    EView View=EView::Closed;
    TArray<int32> Slots;
    int32 Selected=INDEX_NONE,Previous=INDEX_NONE,Row=0;
    // Section of the TestZone shop: weapons or ammunition.
    int32 Tab=0;
    bool SellsAmmo() const { return bLab && View==EView::Shop && Tab==1; }
    bool Open() const { return View!=EView::Closed; }
    static FShadyportBlockShop* For(const AShadyportCharacter& P);
    static bool Near(const AShadyportCharacter& P);
    static bool Available(const AShadyportCharacter& P);
    static bool EmptyHands(const AShadyportCharacter& P);
    void SetView(AShadyportPlayerController& PC,EView Next);
    void Reset(AShadyportPlayerController& PC,AShadyportCharacter& P);
    void Select(int32 Id,AShadyportCharacter& P);
    bool Input(AShadyportPlayerController& PC,const FKey& Key);
    int32 HoverKit(const AShadyportPlayerController& PC) const;
    void OpenTeams(AShadyportPlayerController& PC);
    void OpenKits(AShadyportPlayerController& PC);
    int32 LastKitHover=INDEX_NONE;
    void Page(const AShadyportPlayerController& PC,ShadyportStore::FPage& Out) const;
    void DrawGear(const ShadyportHUDCanvas::FHaze& B,const AShadyportCharacter& P) const;
};
