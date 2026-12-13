#pragma once
#include "CoreMinimal.h"

class AFugaCharacter;
namespace FugaHUDCanvas { struct FClay; }

struct FFugaAmmoCard
{
    int32 Loaded=0,Capacity=0;
    float Reload=-1.f;

    static FFugaAmmoCard For(const AFugaCharacter& Player,int32 Design);
    void Draw(const FugaHUDCanvas::FClay& Board,const FString& Name,float X,float Bottom,
        float Width,bool Active,float Scale=1.f) const;
};
