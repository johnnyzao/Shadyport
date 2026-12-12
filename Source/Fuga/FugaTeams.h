#pragma once

namespace FugaTeams
{
    constexpr int SideSize = 3;
    constexpr int Capacity = 2 * SideSize;

    // Bits 0..2 are Poente, 3..5 Nascente. Never move an existing occupant.
    constexpr int NextSeat(unsigned occupied)
    {
        int count[2]{};
        int first[2]{-1,-1};
        for (int i=0; i<Capacity; ++i)
        {
            const int side=i/SideSize;
            if (occupied & (1u<<i)) ++count[side];
            else if (first[side]<0) first[side]=i;
        }
        return first[count[1]<count[0] ? 1 : 0];
    }
}
