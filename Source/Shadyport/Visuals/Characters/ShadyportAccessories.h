#pragma once

#include "CoreMinimal.h"

class UStaticMeshComponent;

namespace ShadyportAccessories
{
    inline constexpr int32 Models=7, Rows=3, Columns=4;
    inline constexpr uint64 Mask=(uint64(1)<<(Models*6))-1;
    inline constexpr uint8 Kit(uint64 Value,int32 Model) { return uint8((Value>>(6*Model))&63); }
    inline constexpr int32 Pick(uint8 Bits,int32 Row) { return (Bits>>(Row*2))&3; }
    inline constexpr uint64 Choose(uint64 Value,int32 Model,int32 Row,int32 Option)
    {
        const int32 Shift=6*Model+Row*2;
        return (Value & ~(uint64(3)<<Shift)) | (uint64(Option)<<Shift);
    }
    inline constexpr int32 Capacity(int32 Base,uint8 Bits)
    {
        const int32 Level=Pick(Bits,1);
        return Base+(Level==3 ? (Base+1)/2 : Level==2 ? (Base+3)/4 : 0);
    }
    inline constexpr float Gain(uint8 Bits) { return Pick(Bits,2)==3 ? .48f : 1.f; }
    inline constexpr float Zoom(uint8 Bits) { return Pick(Bits,0)==3 ? 5.f : Pick(Bits,0)==2 ? 2.f : 0.f; }
    const TCHAR* Name(int32 Row,int32 Column);
    uint64 Load();
    void Save(uint64 Selection);
    // Visuals are children of the existing animated art and never participate in contacts.
    bool Apply(UStaticMeshComponent* Parent,int32 Model,uint8 Bits,bool FirstPerson,bool Pawn);
    float Top(int32 Model,uint8 Bits,float Base);
    // World position of the visible barrel tip, including a fitted muzzle piece.
    FVector Muzzle(const UStaticMeshComponent& Display,int32 Model);
}
