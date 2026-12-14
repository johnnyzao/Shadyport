#pragma once

#include "CoreMinimal.h"

namespace FugaMenu
{
    enum ERow : int32 { Map, Outfit, Lab, Settings, Quit, Count };

    struct FRow
    {
        const TCHAR* Label;
        const TCHAR* Description;
        float Y, Width, Height;
    };

    constexpr float Left = 76;
    constexpr FRow Rows[Count] = {
        {TEXT("MAPA"), TEXT("Baía e a minha base"), 214, 345, 64},
        {TEXT("VESTUÁRIO"), nullptr, 289, 345, 40},
        {TEXT("ZONA DE TESTES"), nullptr, 335, 345, 40},
        {TEXT("DEFINIÇÕES"), nullptr, 381, 345, 40},
        {TEXT("SAIR"), nullptr, 431, 165, 40},
    };

    inline int32 Hit(FVector2D Position)
    {
        for (int32 Index = 0; Index < Count; ++Index)
        {
            const FRow& Row = Rows[Index];
            if (Position.X >= Left && Position.X < Left + Row.Width &&
                Position.Y >= Row.Y && Position.Y < Row.Y + Row.Height)
                return Index;
        }
        return INDEX_NONE;
    }
}
