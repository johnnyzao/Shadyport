#pragma once
#include "ShadyportStreet.h"

namespace StreetFitting
{
    constexpr int32 Jacket=1, Mask=2, Both=Jacket|Mask, Onda=4, FaceSlot=Mask|Onda;
    bool HasOnda();
    constexpr int32 Normalize(int32 Pieces)
    {
        return (Pieces&Jacket) | ((Pieces&Onda) ? Onda : (Pieces&Mask));
    }
    bool Installed();
    bool RavenInstalled();
    int32 Read();
    bool Save(const ShadyportStreet::FLook& Look,int32 Pieces);
    void Dress(USkeletalMeshComponent& Rig,const ShadyportStreet::FLook& Look,int32 Pieces);
    void Update(USkeletalMeshComponent& Rig,int32 Sex);
}
