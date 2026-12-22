#pragma once
#include "CoreMinimal.h"

// The hole a shot leaves in the scenery, with the round of its calibre stuck in it. Cosmetic and local to each screen.
namespace ShadyportBulletMarks
{
    // Surface: ShadyportContact::ESurface. Ammo: item kind from ShadyportFieldGrid::AmmoOf. Travel: where the shot was going.
    void Add(UWorld* World,const FVector& Point,const FVector& Normal,const FVector& Travel,uint8 Surface,uint8 Ammo);
    void Clear(UWorld* World);
    int32 Count(const UWorld* World);
}
