#pragma once

namespace FugaSlotArt
{
    // Cut-paper silhouettes for the two carried slots, plus the active accessory.
    template<class TBar,class TStroke,class TDisc>
    inline void ItemGlyph(int Id,TBar Bar,TStroke Stroke,TDisc Disc)
    {
        if (Id==-2)
        {
            Stroke(-17,11,0,0,8); Stroke(0,0,15,-9,11); Stroke(10,-6,25,-15,6);
            Stroke(-7,-5,2,8,3);
        }
        else if (Id==-1)
        {
            Disc(0,3,10); Bar(-5,-11,10,9); Stroke(0,-11,10,-10,3); Stroke(10,-10,14,-3,3);
        }
        else if (Id==1)
        {
            Bar(-22,-11,43,9); Bar(-19,-14,4,4); Bar(15,-13,4,3);
            Stroke(-11,-4,-16,13,10); Stroke(-9,6,0,6,2); Stroke(0,6,3,-3,2);
        }
        else
        {
            const float L=Id==3 ? 51 : Id==5 ? 39 : 45;
            Bar(-24,-8,49,8); Bar(18,-6,L-20,4); Bar(L-4,-7,7,6);
            Stroke(-19,-5,-42,0,5); Bar(-44,-3,5,11);
            Stroke(-12,-1,-17,13,6); Stroke(2,-1,Id==3 ? 3 : 7,Id==3 ? 9 : 14,7);
            if (Id==3 || Id==2 || Id==6) { Bar(-15,-16,27,6); Bar(-7,-11,9,5); Bar(9,-17,5,8); }
            else Bar(-17,-11,10,4);
            if (Id==4 || Id==5) Bar(10,0,13,4);
            if (Id==6) Bar(10,-10,14,2);
            if (Id==2) Bar(9,0,12,3);
            Stroke(-12,5,0,5,1.8f);
        }
    }

}
