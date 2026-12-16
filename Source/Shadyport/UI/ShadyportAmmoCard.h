#pragma once
#include "CoreMinimal.h"

class AShadyportCharacter;
namespace ShadyportHUDCanvas { struct FClay; }

struct FShadyportAmmoCard
{
    int32 Loaded=0,Capacity=0;
    float Reload=-1.f;

    static FShadyportAmmoCard For(const AShadyportCharacter& Player,int32 Design);
    void Draw(const ShadyportHUDCanvas::FClay& Board,const FString& Name,float X,float Bottom,
        float Width,bool Active,float Scale=1.f) const;
};
