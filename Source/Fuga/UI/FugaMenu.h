#pragma once

#include "CoreMinimal.h"

namespace FugaMenu
{
    enum ERow : int32 { Play, Base, Outfit, Range, Track, Simulation, Settings, Quit, Count };

    struct FRow
    {
        const TCHAR* Label;
        const TCHAR* Description;
        float Y, Width, Height;
    };

    constexpr float Left = 76;
    constexpr FRow Rows[Count] = {
        {TEXT("JOGAR BAHIA"), TEXT("Porto, Gaia e Marina"), 214, 345, 64},
        {TEXT("A MINHA BASE"), TEXT("Perfis, garagem e servidores"), 289, 345, 40},
        {TEXT("PERSONALIZAR"), nullptr, 338, 345, 40},
        {TEXT("CAMPO DE TREINO"), nullptr, 384, 345, 40},
        {TEXT("PISTA DE TESTES"), nullptr, 430, 345, 40},
        {TEXT("SIMULAÇÃO"), nullptr, 476, 345, 40},
        {TEXT("DEFINIÇÕES"), nullptr, 522, 345, 40},
        {TEXT("SAIR"), nullptr, 572, 165, 40},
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
