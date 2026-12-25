#pragma once

#include "CoreMinimal.h"
#include "ShadyportKeys.h"
#include "ShadyportSettingsPanel.h"
#include "GameFramework/PlayerController.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "ShadyportCity.h"
#include "ShadyportCashRules.h"
#include "ShadyportFieldGrid.h"
#include "Heists/PoliceShift.h"
#include "ShadyportConnection.generated.h"

class AShadyportCharacter;
namespace ShadyportFieldInventoryUI { struct FView; }

UENUM()
enum class EShadyportTestZonePractice : uint8 { Restart, ClearCars, Targets };

namespace ShadyportConnection
{
    inline constexpr TCHAR Full[]=TEXT("Match full.");
    inline constexpr TCHAR Version[]=TEXT("The two games have different versions. Update both and try again.");
}

// Keep the reason across the engine's return to the local map.
UCLASS()
class UShadyportConnection : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    FString Notice;
    TWeakPtr<class SWidget> HostNotice;
    FString LastAddress=TEXT("127.0.0.1:7777");
    FString LastSale;
    int32 LastProfile=0;
    int32 LastGarageCar=0; // AShadyportCar::DefaultCar until the player picks one
    int32 LastGarageCoat=0;
    // The last visit was an Alpha-Tester room, so a lost connection selects TestZone.
    bool bAlpha=false;
    // Weapons loaded by the opening, one entry for each round of the cylinder.
    TArray<TSharedPtr<struct FStreamableHandle>> Arsenal;
#if !UE_BUILD_SHIPPING
    // A client travel creates a new controller. Consume each probe command once.
    FString LastProbeCommand;
#endif
};

UCLASS()
class AShadyportPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    AShadyportPlayerController();
    UFUNCTION(Client,Reliable)
    void AnnounceKill(const FString& KillerName,const FString& KillerTag,int32 KillerLook,uint8 KillerRole,
                      const FString& VictimName,const FString& VictimTag,int32 VictimLook,uint8 VictimRole,
                      const FString& AssistName,const FString& AssistTag,int32 AssistLook,uint8 AssistRole,
                      bool bHead,bool bSmoke,bool bBlind,uint8 WeaponId);
    UPROPERTY() TObjectPtr<class UShadyportChatComponent> Chat;
    TSharedPtr<class SShadyportChat> ChatView;
    void LayoutChat(float Scale,int32 Allies);
    bool OpenChat();
    void RemoveChat();
    virtual void PawnLeavingGame() override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual bool InputKey(const FInputKeyEventArgs& Args) override;
    virtual void PlayerTick(float DeltaTime) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(Replicated) bool bParcel=false;
    UPROPERTY(Replicated) bool bCard=false;
    UPROPERTY(Replicated) int32 Cipher=0;
    UPROPERTY(Replicated) int32 Decoded=0;
    UPROPERTY(Replicated) FVector Report=FVector::ZeroVector;
    BayHeists::PoliceShift Shift;
    UPROPERTY(Replicated) double ReportUntil=0;
    double NextReport=0;
    double NextAction=0;
    double MessageUntil=0;
    FString CityMessage;
    bool bMessageRefused=false;
    // Last object with a caption on screen, so that a refusal can take its place.
    mutable FVector PromptAt=FVector::ZeroVector;
    mutable double PromptSeen=-10,PromptStart=0;
    // Refused marks an action that did not happen. Everything else is an event.
    UFUNCTION(Client,Reliable) void CityNotice(const FString& Message,bool bRefused=false);
    // The local base supplies a single initial profile. Only the server changes it during a visit.
    ShadyportCity::FBase Wallet;
    bool bAskedForBase=false, bHasBase=false;
    FString LastSavedBase;
    TSharedPtr<class FShadyportVaultSession> VaultSession;
    bool bVaultRejected=false;
    int32 VaultPicks=0;
    int32 VaultSale=0;
    UFUNCTION(Server,Reliable) void ServerVaultResult(int32 Operation,bool Saved);
    void DeliverReservedPicks(AShadyportCharacter& Runner);
    TWeakObjectPtr<class AShadyportCar> GarageVehicle;
    // Pinned on the server for this connection, even if social presence expires.
    FString GarageAccount;
    bool bAwaitingGarage=false;
    int32 PendingGarageModel=INDEX_NONE,PendingGarageCoat=0;
    UPROPERTY(Replicated) int32 Cloth=0;
    UPROPERTY(Replicated) int32 Watches=0;
    UPROPERTY(Replicated) double SaleStart=-1;
    UPROPERTY(Replicated) int32 PracticeCredits=0;
    int32 PracticePoint=INDEX_NONE;
    void TickPracticeSale(AShadyportCharacter& Runner);
    UPROPERTY(Replicated) int32 Applying=0;
    UPROPERTY(Replicated) double ApplyEnd=0;
    UPROPERTY(Replicated) double CocaineUntil=0;
    // Server world time of the next allowed dose. Replicated so the hotbar can count it down.
    UPROPERTY(Replicated) double CocaineReady=0;
    double NextTrade=0;
    int32 HealthAtUse=0,ArmorAtUse=0;
    bool bHoldingSyringe=false;
    void BeginSyringeHold(AShadyportCharacter& Runner);
    void EndSyringeHold(AShadyportCharacter& Runner);
    // Server: an accepted shot drops a plate or medkit in progress. The next use starts from zero.
    UFUNCTION(Client,Reliable) void ClientUseInterrupted(int32 ItemId,uint8 Kind);
    int32 InterruptedItemId=0;
    uint8 InterruptedKind=0;
    double InterruptedAt=-1.;
    void InterruptUse(AShadyportCharacter& Runner);
    void CancelUseOnShot(AShadyportCharacter& Runner);
    // Server: another action takes the hands. The supply in use goes back whole; the syringe has its own hold.
    void DropUse(AShadyportCharacter& Runner);
    TWeakObjectPtr<class AShadyportCar> RepairTarget;
    int32 ShopTab=0, ShopRow=0;
    bool bShop=false, bBagMenu=false;
    bool Trading() const { return bShop || bBagMenu; }
    bool FieldOpen() const { return FieldLocalMode!=0; }
    bool CanSelectUtility(uint8 Slot) const;
    bool FieldReady() const { return bFieldReady; }
    void SelectFieldItem(int32 Id);
    bool FieldInput(const FInputKeyEventArgs& Args,AShadyportCharacter& Runner);
    static class AShadyportCar* FieldNearbyBoot(AShadyportCharacter& Runner);
    ShadyportFieldInventoryUI::FView FieldView() const;
    void FieldTick(AShadyportCharacter& Runner);
    void ResetTestZoneInventory(AShadyportCharacter& Runner);
    bool ChooseCombatKit(AShadyportCharacter& Runner,int32 Choice);
    // Rarity is ShadyportFieldGrid::ERarity; INDEX_NONE keeps the weapon's own rarity.
    bool EquipTestZoneItem(AShadyportCharacter& Runner,int32 Design,int32 Rarity=INDEX_NONE);
    // Full kit of an Alpha-Tester room, on arrival and after every knockout.
    void EquipAlpha(AShadyportCharacter& Runner);
    // bDeath also takes the supplies of the player. Only the pouch worn and what is inside it stay.
    void ClearFieldLoot(AShadyportCharacter* Runner,bool bDrop,bool bDeath=false);
    void CloseFieldInventory();
    int32 FieldLootValue(bool IncludeSaleBonus=true) const;
    void CashTick(AShadyportCharacter& Runner);
    void PileTick(AShadyportCharacter& Runner);
    bool CashKey(FKey Key,EInputEvent Event);
    int32 PocketCash() const;
    bool TakeCash(int32 Amount);
    TWeakObjectPtr<AActor> CashDesk;
    TWeakObjectPtr<class UInstancedStaticMeshComponent> CashPile,CashLoose;
    ShadyportCashRules::Layout CashLayout;
    // Credits left on the table, credits of the place being taken, and the places of this press in the order they leave.
    int32 CashBalance=0,CashAmount=0;
    TArray<int32> CashQueue;
    int32 CashNext=0;
    double CashStart=0,CashPressed=0;
    bool bCashNear=false,bCashTaking=false,bCashDirty=true;
    // When the key asked for the gold cart. The gesture waits a moment for the runner to stop.
    double PileAsked=-1;
    // Puts cash in the backpack, in stacks of up to ShadyportFieldGrid::CashStack. All of it or none.
    bool GrantFieldCash(int32 Amount);
    bool GrantMissionPicks(int32 Count);
    bool SpendHeistTool(uint8 Kind);
    bool HasHeistGold() const;
    const TArray<FShadyportFieldItem>& SeizablePack() const { return FieldPack; }
    bool GrantHeistItem(uint8 Kind);
    // Puts one full stack of a calibre (ShadyportFieldGrid::EAmmo) in the backpack. All of it or none.
    bool GrantFieldAmmo(int32 Ammo);
    // The same stack from the TestZone shop. A guest asks the server.
    bool BuyTestZoneAmmo(int32 Ammo);
    // Rounds in the backpack and the pouch for a weapon design, and the ones a finished reload takes out.
    int32 FieldReserve(int32 Design) const;
    int32 TakeFieldAmmo(int32 Design,int32 Rounds);
    // Keeps the rounds inside each equipped weapon with that weapon when it is swapped, stored or dropped.
    void SyncMagazines(AShadyportCharacter& Runner);
    // Every life starts with at least one stack for each equipped weapon.
    void RestockFieldAmmo();
    // Puts one pouch in the backpack: 0 Epic, 1 Covert, 2 Legendary.
    bool GrantFieldPouch(int32 Pouch);
    // Spaces of the pouch worn, 0 without one.
    int32 FieldPouchSpaces() const;
    // The pouch extends the backpack: whatever is used, reloaded or bound to a key can come from either.
    TArray<FShadyportFieldItem> FieldCarried() const;
    const FShadyportFieldItem* FindCarried(int32 Id) const;
    bool FieldOwnsDesign(uint8 Design) const;
    bool FieldFitsCase() const;
    bool FieldFitsTradeItem(uint8 Kind) const;
    // Any carried field item of this kind (ShadyportSquad.cpp).
    bool FieldCarries(uint8 Kind) const;
    bool ConsumeFieldSupply(int32 Kind);
    UFUNCTION(Server,Reliable) void ServerUseLoose(int32 Revision,AActor* Target);
    UFUNCTION(Server,Reliable) void ServerFieldAccess(int32 Request,uint8 Mode,AActor* Target);
    UFUNCTION(Server,Reliable) void ServerFieldDelete(int32 Request,int32 Item);
    // One press empties a shelf or a gold cart into the backpack.
    UFUNCTION(Server,Reliable) void ServerEmptyShelf(class AShadyportFieldCache* Shelf);
    UFUNCTION(Server,Reliable) void ServerFieldMove(int32 Request,int32 Item,uint8 Zone,int32 Cell);
    UFUNCTION(Server,Reliable) void ServerFieldUse(int32 Item,double ObservedReloadEnd=0.0);
    UFUNCTION(Client,Reliable) void ClientFieldAccess(int32 Request,uint8 Mode);
    ShadyportTrade::Goods Goods() const { return {Cloth,Watches}; }
    void CityReward(uint8 Job,int32 Sale=0,bool Bank=false);
    void TradeTick(AShadyportCharacter* Runner);
    void LoseGoods(AShadyportCharacter* Runner,bool Drop,bool bDeath=false);
    void TradeMenu(bool Shop,bool Bag);
    void TradeInput(FKey Key);
    void FinishOrder(int32 Id,bool Store);
    void UpdateMarketVest(AShadyportCharacter& Runner,uint8 Vest,bool bResetArmor);
    void StartUse(AShadyportCharacter& Runner,int32 Id);
    UFUNCTION(Client,Reliable) void ClientAskBase();
    UFUNCTION(Server,Reliable) void ServerEnterCity(const FString& Data);
    UFUNCTION(Client,Reliable) void ClientStatement(const FString& Data,int32 Job,int32 Value);
    UFUNCTION(Client,Reliable) void ClientMarket();
    UFUNCTION(Server,Reliable) void ServerTrade(int32 Id,bool Store,bool Use);
    UFUNCTION(Server,Reliable) void ServerCityAction(int32 Choice);
    bool bRoomOpen=false;
    int32 RoomRow=0,RoomKit=INDEX_NONE;
    // Server: the player is choosing, after an elimination or on arrival in a room.
    bool bAwaitingReturn=false;
    bool bArrivalChoice=false,bArrivalAsked=false;
    // Client: the same choice is open on this screen.
    bool bChoosingReturn=false;
    UFUNCTION(Client,Reliable) void ClientChooseReturn(int32 Kit);
    UFUNCTION(Server,Reliable) void ServerChooseReturn(int32 Kit);
    // Row of the team list. The new name replicates to every open list at once.
    UFUNCTION(Server,Reliable) void ServerJoinTeam(int32 Choice);
    UFUNCTION(Client,Reliable) void ClientReturnReady();
    FString RoomAddress,RoomStatus;
    void RoomInput(FKey Key);
    bool SettingsOpen() const { return bSettingsOpen; }
    bool MapOpen() const { return bMapOpen; }
    // Solo development, or every player of an Alpha-Tester room. Admin is the inventory and flight, never immunity.
    bool AdminMode() const;
    TSharedPtr<struct FShadyportAdminMenu> Admin;
    struct FShadyportAdminMenu& AdminMenu();
    // Flight of the admin. The server applies the same state, otherwise it corrects the client back to the ground.
    bool ToggleAdminFlight(AShadyportCharacter& Runner);
    UFUNCTION(Server,Reliable) void ServerAdminFlight(bool bFly);
    UFUNCTION(Server,Reliable) void ServerAdminItem(uint8 Kind,int32 Index,const FString& Path,const FString& Name,bool bGround);
    UFUNCTION(Server,Reliable) void ServerAdminClear();
    UFUNCTION(Client,Reliable) void ClientAdminStatus(const FString& Status,int32 Spawned);
    // Purchases at the TestZone desks of a shared room run on the server.
    UFUNCTION(Server,Reliable) void ServerTestZoneEquip(int32 Design,int32 Rarity);
    UFUNCTION(Server,Reliable) void ServerTestZoneAmmo(int32 Ammo);
    UFUNCTION(Server,Reliable) void ServerTestZoneCar(int32 Model,int32 Coat=-1,bool bStartDriving=false);
    UFUNCTION(Server,Reliable) void ServerTestZonePractice(EShadyportTestZonePractice Action);
    bool ControlsOpen() const { return bSettingsOpen && SettingsPanel.OnKeys(); }
    bool CapturingKey() const { return bSettingsOpen && SettingsPanel.Keys.bCapture; }
    const ShadyportKeys::FEditor& Keys() const { return SettingsPanel.Keys; }
    int32 SettingsSelection() const { return SettingsPanel.Row; }
    const ShadyportSettingsPanel::FPanel& Settings() const { return SettingsPanel; }
    ShadyportSettings::FValues MatchPrefs() const;
    // Position in the 1280 × 720 menu space of the shared Settings panel.
    bool SettingsMouse(FVector2D& MenuPosition) const;
    void SettingsPoint(FVector2D MenuPosition,bool bClick);
    void SettingsRelease();
private:
    friend struct FShadyportAlphaNet;
    friend struct FShadyportDamageTest;
    friend struct FShadyportFieldProbeAccess;
    friend struct FShadyportLootTest;
    void ProcessTrade(int32 Id,bool Store,bool Use,int32 ItemId);
    bool ApplyCombatKit(AShadyportCharacter& Runner,int32 Choice);
    UPROPERTY(Replicated)
    bool bFieldReady=false;
    // Item whose rounds are in the primary pool and in the pistol pool of the character. Server only.
    int32 MagazineItem[2]={0,0};
    // Server-only receipt for the last detachable magazine transfer.
    struct FReloadReceipt
    {
        TWeakObjectPtr<AShadyportCharacter> Owner;
        double End=0;
        int32 Weapon=0,Loaded=0,Taken=0;
        TArray<FShadyportFieldItem> Pack,Pouch;
    } ReloadReceipt;
    UPROPERTY(Replicated)
    TArray<FShadyportFieldItem> FieldPack;
    UPROPERTY(Replicated)
    TArray<FShadyportFieldItem> FieldEquipment;
    // Inside the pouch worn. Cell is the space.
    UPROPERTY(Replicated)
    TArray<FShadyportFieldItem> FieldPouch;
    UPROPERTY(Replicated)
    TArray<int32> FieldShortcuts;
    UPROPERTY(Replicated)
    TArray<FShadyportFieldItem> FieldExternal;
    // Items of the open drawers still closed, and how fast this container goes.
    UPROPERTY(Replicated)
    TArray<FShadyportClosedItem> FieldClosed;
    UPROPERTY(Replicated)
    float FieldPace=1.f;
    UPROPERTY(Replicated)
    FString FieldTitle;
    UPROPERTY(Replicated)
    FString FieldSubtitle;
    UPROPERTY(Replicated)
    uint8 FieldContainerCells=30;
    // Who owns the open container (a garage car): guild tag and player name. Empty for an unowned source.
    UPROPERTY(Replicated)
    FString FieldOwnerTag;
    UPROPERTY(Replicated)
    FString FieldOwner;
    void FieldCarOwner(const class AShadyportCar& Car);
    int32 FieldRequest=0,FieldAuthorityRequest=0;
    bool bHoldingFurniture=false;
    FTimerHandle FurnitureTimer;
    TWeakObjectPtr<class AShadyportFieldCache> OpeningFurniture;
    TWeakObjectPtr<AShadyportCharacter> OpeningRunner;
    int32 OpeningHealth=0;
    void AdvanceFurniture();
    void ReleaseFurniture();
    // Shelf being emptied by this player. Server only.
    FTimerHandle ShelfTimer;
    TWeakObjectPtr<class AShadyportFieldCache> EmptyingShelf;
    TWeakObjectPtr<AShadyportCharacter> ShelfRunner;
    // What this player can take, in the order the hand passes. The rest stays on the boards.
    TArray<int32> ShelfPlan;
    int32 ShelfNext=0;
    double ShelfSince=0;
    // The sack is already drawn, so its items are not drawn one by one.
    bool bShelfQuiet=false;
    void AdvanceShelf();
    void ReleaseShelf();
    uint8 FieldLocalMode=0,FieldAuthorityMode=0;
    TWeakObjectPtr<AActor> FieldTarget;
    int32 FieldPendingDelete=0;
    int32 FieldSelected=0,FieldPressed=0,FieldApplying=0;
    FVector2D FieldPressPoint=FVector2D::ZeroVector;
    FIntPoint FieldGrabOffset=FIntPoint::ZeroValue;
    bool bFieldPointerDown=false;
    // Quick move held down: the modifier plus the left button passes every object of one grid under the pointer.
    FKey FieldSweepKey;
    uint8 FieldSweepFrom=0,FieldSweepTo=0;
    FVector2D FieldSweepPoint=FVector2D::ZeroVector;
    TSet<int32> FieldSwept;
    // Objects waiting to pass, one at a time. "Take all" uses the same queue without a button held.
    TArray<int32> FieldQueue;
    double FieldQueueNext=0;
    // The furniture this window asked for, and when each of its reels stopped. An item seen before never stops again.
    TWeakObjectPtr<AActor> FieldSource;
    TMap<int32,double> FieldArrivals;
    TSet<int32> FieldKnown;
    // Closed items as this machine draws them. Counting is zero while they wait their turn. Turn is in pictures.
    struct FFieldSpin { double Dropped=0,Counting=0,Turn=0; bool bHeard=false; };
    TMap<int32,FFieldSpin> FieldSpins;
    double FieldSpunAt=0,FieldLandAt=0;
    // Loot sounds of this window: the reel in progress and everything still ringing.
    TArray<TWeakObjectPtr<class UAudioComponent>> FieldVoices;
    TWeakObjectPtr<class UAudioComponent> FieldReel;
    int32 FieldStage=0,FieldPlace=0;
    class UAudioComponent* FieldCue(const TCHAR* Name,float Pitch=1.f);
    void EndFieldCues();
    double FieldOpenedAt=0;
    // "Take all" goes on while items keep appearing. A second click stops it.
    bool bFieldTakeAll=false;
    double FieldTakeAt=0;
    void FieldRevealTick();
    void FieldSweepTick();
    void FieldQueueTick();
    void EndFieldSweep();
    void SetFieldMode(uint8 Mode);
    void RequestField(uint8 Mode,AActor* Target=nullptr);
    void BeginField(AShadyportCharacter& Runner);
    void SyncFieldPack(AShadyportCharacter& Runner);
    void SyncFieldTarget(AShadyportCharacter& Runner);
    bool CanAccessFieldTarget(const AShadyportCharacter& Runner) const;
    bool FieldMouse(FVector2D& Position,float& Width,float& Height) const;
    void FieldButton(int32 Action);
    void FieldDefaultWeapon(AShadyportCharacter& Runner);
    // A move returns the receiving stack id, or zero when refused.
    int32 MoveFieldItem(int32 Request,int32 ItemId,uint8 RawZone,int32 Cell);
    UFUNCTION(Client,Reliable) void ClientFieldResult(int32 Request,int32 ItemId,bool bAccepted);
    void PulseFieldItem(int32 ItemId,bool bAccepted);
    struct FFieldPulse { double Started; bool bAccepted; };
    TMap<int32,FFieldPulse> FieldPulses;
    int32 MoveToFieldPouch(AShadyportCharacter& Runner,TArray<FShadyportFieldItem>& Source,FShadyportFieldItem Item,int32 Cell);
    bool bAdminMode=false;
    float FlightWalkAcceleration=0.f;
    void ApplyAdminFlight(AShadyportCharacter& Runner,bool bFly);
    void SetSettingsOpen(bool bOpen);
    void SetMapOpen(bool bOpen);
    bool bMapOpen=false;
    void SettingsInput(AShadyportCharacter& Runner,const FKey& Key,bool bRepeat);
    bool bSettingsOpen=false;
    ShadyportSettingsPanel::FPanel SettingsPanel;
    UPROPERTY() TObjectPtr<class UShadyportSettingsWidget> SettingsView;
public:
    UPROPERTY() TObjectPtr<class UShadyportStoreWidget> StoreView;
private:
    void SettingsResult(ShadyportSettingsPanel::EResult Result);
    void LeaveMatch();
    FTimerHandle LeavingMatch;
    bool SettingsStep(int32 Row,int32 Direction);
    bool SettingsSlide(int32 Row,float Fraction);
    TSet<FKey> MenuKeys;
#if !UE_BUILD_SHIPPING
    void Probe();
    FString ProbePath;
    FTimerHandle ProbeTimer;
#endif
};
