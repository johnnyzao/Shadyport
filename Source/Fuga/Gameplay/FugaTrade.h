#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "FugaCity.h"
#include "FugaTrade.generated.h"

class AFugaPlayerController;
class AFugaCharacter;
namespace FugaHUDCanvas { struct FClay; }

UCLASS()
class AFugaConsignment : public AActor
{
    GENERATED_BODY()
public:
    AFugaConsignment();
    // Server only. No account data, outfit, purchase or personal item lives on a drop.
    FugaTrade::Goods Contents;
    static AFugaConsignment* Nearby(AFugaCharacter* Runner);
};

namespace FugaTrade
{
    const TCHAR* ItemName(int Id);
    void Draw(const FugaHUDCanvas::FClay& Board,const AFugaPlayerController& User,
        AFugaCharacter* Runner,float W,float H);
    void DrawMap(const FugaHUDCanvas::FClay& Board,const AFugaPlayerController& User,
        const FVector& Position,float L,float T);
}
