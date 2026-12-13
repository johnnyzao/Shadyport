#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "FugaCity.h"
#include "FugaConnection.generated.h"

class AFugaCharacter;

namespace FugaConnection
{
    inline constexpr TCHAR Full[]=TEXT("Partida cheia (6/6).");
}

// Keep the reason across the engine's return to the local map.
UCLASS()
class UFugaConnection : public UGameInstanceSubsystem
{
    GENERATED_BODY()
public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;
    FString Notice;
    FString LastAddress=TEXT("127.0.0.1:7777");
    FString LastSale;
    int32 LastProfile=0;
    int32 LastGarageCar=1;
#if !UE_BUILD_SHIPPING
    // A client travel creates a new controller. Consume each probe command once.
    FString LastProbeCommand;
#endif
};

UCLASS()
class AFugaPlayerController : public APlayerController
{
    GENERATED_BODY()
public:
    virtual void PawnLeavingGame() override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual bool InputKey(const FInputKeyEventArgs& Args) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(Replicated) bool bParcel=false;
    UPROPERTY(Replicated) bool bCard=false;
    UPROPERTY(Replicated) int32 Cipher=0;
    UPROPERTY(Replicated) int32 Decoded=0;
    UPROPERTY(Replicated) FVector Report=FVector::ZeroVector;
    UPROPERTY(Replicated) double ReportUntil=0;
    double NextReport=0;
    double NextAction=0;
    double MessageUntil=0;
    FString CityMessage;
    UFUNCTION(Client,Reliable) void CityNotice(const FString& Message);
    // The local base supplies a single initial profile. Only the server changes it during a visit.
    FugaCity::FBase Wallet;
    bool bAskedForBase=false, bHasBase=false;
    FString LastSavedBase;
    TWeakObjectPtr<class AFugaCar> GarageVehicle;
    UPROPERTY(Replicated) int32 Cloth=0;
    UPROPERTY(Replicated) int32 Watches=0;
    UPROPERTY(Replicated) double SaleStart=-1;
    UPROPERTY(Replicated) int32 Applying=0;
    UPROPERTY(Replicated) double ApplyEnd=0;
    UPROPERTY(Replicated) double CoffeeUntil=0;
    double CoffeeReady=0, NextTrade=0, NextHeal=0;
    int32 Bandages=0, Meals=0, HealthAtUse=0;
    bool bWaterUsed=false;
    TWeakObjectPtr<class AFugaCar> RepairTarget;
    int32 ShopTab=0, ShopRow=0;
    bool bShop=false, bBagMenu=false;
    bool Trading() const { return bShop || bBagMenu; }
    FugaTrade::Goods Goods() const { return {Cloth,Watches}; }
    void CityReward(uint8 Job,int32 Sale=0,bool Bank=false);
    void TradeTick(AFugaCharacter* Runner);
    void LoseGoods(AFugaCharacter* Runner,bool Drop);
    void TradeMenu(bool Shop,bool Bag);
    void TradeInput(FKey Key);
    void FinishOrder(int32 Id,bool Store);
    void StartUse(AFugaCharacter& Runner,int32 Id);
    UFUNCTION(Client,Reliable) void ClientAskBase();
    UFUNCTION(Server,Reliable) void ServerEnterCity(const FString& Data);
    UFUNCTION(Client,Reliable) void ClientStatement(const FString& Data,int32 Job,int32 Value);
    UFUNCTION(Client,Reliable) void ClientMarket();
    UFUNCTION(Server,Reliable) void ServerTrade(int32 Id,bool Store,bool Use);
    UFUNCTION(Server,Reliable) void ServerCityAction(int32 Choice);
    bool SettingsOpen() const { return bSettingsOpen; }
    bool MapOpen() const { return bMapOpen; }
    bool AdminMode() const { return bAdminMode; }
    TSharedPtr<struct FFugaAdminMenu> Admin;
    FKey PingButton() const;
    const TCHAR* PingButtonName() const;
    bool ControlsOpen() const { return bSettingsControls; }
    int32 SettingsSelection() const { return SettingsRow; }
private:
    bool bAdminMode=false;
    void SetSettingsOpen(bool bOpen);
    void SetMapOpen(bool bOpen);
    void SelectPingButton(int32 Step);
    int32 PingChoice=0;
    bool bMapOpen=false;
    void SettingsInput(AFugaCharacter& Runner,const FKey& Key,bool bRepeat);
    bool bSettingsOpen=false;
    bool bSettingsControls=false;
    int32 SettingsRow=0;
    TSet<FKey> MenuKeys;
#if !UE_BUILD_SHIPPING
    void Probe();
    FString ProbePath;
    FTimerHandle ProbeTimer;
#endif
};
