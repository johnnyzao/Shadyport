#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShadyportCity.h"
#include "ShadyportTrade.generated.h"

class AShadyportPlayerController;
class AShadyportCharacter;
namespace ShadyportHUDCanvas { struct FClay; }

UCLASS()
class AShadyportConsignment : public AActor
{
    GENERATED_BODY()
public:
    AShadyportConsignment();
    // Server only. No account data, outfit, purchase or personal item lives on a drop.
    ShadyportTrade::Goods Contents;
    static AShadyportConsignment* Nearby(AShadyportCharacter* Runner);
};

namespace ShadyportTrade
{
    const TCHAR* ItemName(int Id);
    void Draw(const ShadyportHUDCanvas::FClay& Board,const AShadyportPlayerController& User,
        AShadyportCharacter* Runner,float W,float H);
    void DrawMap(const ShadyportHUDCanvas::FClay& Board,const AShadyportPlayerController& User,
        const FVector& Position,float L,float T);
}
