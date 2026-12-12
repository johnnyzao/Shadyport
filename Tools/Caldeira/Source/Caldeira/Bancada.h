#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Bancada.generated.h"

UCLASS()
class ABancadaMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ABancadaMode();
};

UCLASS()
class ABancada : public AHUD
{
    GENERATED_BODY()
public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;
private:
    UPROPERTY() TObjectPtr<AActor> Stage;
    UPROPERTY() TObjectPtr<class ACameraActor> Cam;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Model;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Shell;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> FX;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Pulse;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Bits;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Voices;
    UStaticMeshComponent* Shape(const TCHAR*,FVector,FVector,const TCHAR*,float=0);
    void Dock();
    void Select(int Item);
    void Sound(const TCHAR* Id);
    void Update();
    void Receive(int32 W,int32 H,const TArray<FColor>& Pixels);
    FString Folder,Study;
    int Choice=0,Last=6,Frame=0,Warm=32,Hold=0;
    bool Field=true,Capture=false,Waiting=false,Muted=false,Played=false,Paused=false;
    float Age=-.6f,Shot=-10,Blast=-10,Offset=0,Scale=1;
};
