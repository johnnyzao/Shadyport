#pragma once

#include "CoreMinimal.h"

namespace FugaMenu
{
    enum ERow : int32 { Play, Gallery, Inventory, Outfit, Range, Track, Simulation, Quit, Count };

    struct FRow
    {
        const TCHAR* Label;
        const TCHAR* Description;
        float Y, Width, Height;
    };

    constexpr float Left = 76;
    constexpr FRow Rows[Count] = {
        {TEXT("A MINHA BASE"), TEXT("Perfis, cofre e servidores"), 265, 345, 64},
        {TEXT("MOSTRUÁRIO"), nullptr, 334, 345, 40},
        {TEXT("INVENTÁRIO"), nullptr, 378, 345, 40},
        {TEXT("PERSONALIZAR"), nullptr, 422, 345, 40},
        {TEXT("CAMPO DE TREINO"), nullptr, 466, 345, 40},
        {TEXT("PISTA DE TESTES"), nullptr, 510, 345, 40},
        {TEXT("SIMULAÇÃO"), nullptr, 554, 345, 40},
        {TEXT("SAIR"), nullptr, 598, 165, 40},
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
