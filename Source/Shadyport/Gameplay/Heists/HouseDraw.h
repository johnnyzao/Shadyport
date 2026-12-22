#pragma once

#include "HeistCatalog.h"

// Which furniture holds loot on this visit. The main pieces always do. The common ones are drawn on every refill
// and the one left out hands its roll to the rest of the place, so the visit keeps its value. Bare furniture has
// no caption and never opens.
namespace BayHeists
{
    // Bits of the common pieces of a place. Shelves, displays, registers and whatever a job or the first run
    // counts on stay out.
    constexpr unsigned CommonPieces(int Id)
    {
        if (Id>=0 && Id<6) return 1u<<1;                  // wardrobe
        if (Id>=25 && Id<=27) return 1u<<0 | 1u<<2;       // desk, wardrobe
        if (Id==31) return 1u<<1 | 1u<<2;                 // nursing cart, filing cabinet
        if (Id==33) return 1u<<3;                         // cargo pallet
        if (Id==34) return 1u<<0 | 1u<<2;                 // nightstand, bar cabinet
        return 0;
    }

    // Common models of the TestZone town, where nothing is locked and no value is kept.
    constexpr bool CommonModel(int Model)
    {
        return (Model>=1 && Model<=3) || Model==15 || Model==16 || Model==18 || Model==21;
    }

    // One of the common pieces, or -1. A single common piece is left out every other time.
    template<class Random>
    int DrawBare(int Id,Random Rand)
    {
        const unsigned Common=CommonPieces(Id);
        int Options[32], Count=0;
        for (int I=0;I<Containers(Id);++I) if (Common & 1u<<I) Options[Count++]=I;
        if (!Count) return -1;
        const int Drawn=Rand(0,Count>1 ? Count-1 : 1);
        return Drawn<Count ? Options[Drawn] : -1;
    }

    // Loot never moves behind anything harder than a lockpick, nor out of a locked piece into an open one.
    constexpr bool TakesOver(int Id,int From,int To)
    {
        if (From==To) return false;
        const Container Old=ContainerAt(Id,From), New=ContainerAt(Id,To);
        if (New.Cells<=0) return false;
        if (New.RequiredItem==PickKind) return !Old.RequiredItem || Old.RequiredItem==PickKind;
        return !Old.RequiredItem && !New.RequiredItem;
    }

    // Moves the whole roll of one piece into the others, joining equal stacks first. All or nothing: false leaves
    // every piece as it was and the piece keeps its loot.
    template<class Stock,class Description,class Limit>
    bool HandOver(int Id,int From,Stock* Boxes,Description Describe,Limit StackLimit)
    {
        const int Count=Containers(Id);
        Stock Trial[20];
        for (int I=0;I<Count;++I) Trial[I]=Boxes[I];
        for (const auto& Item : Boxes[From])
        {
            bool Placed=false;
            for (int To=0;To<Count && !Placed;++To)
            {
                if (!TakesOver(Id,From,To)) continue;
                for (auto& Other : Trial[To])
                    if (Other.Kind==Item.Kind && Other.Count+Item.Count<=StackLimit(Item.Kind))
                    {
                        Other.Count+=Item.Count;
                        Placed=true;
                        break;
                    }
            }
            for (int To=0;To<Count && !Placed;++To)
            {
                if (!TakesOver(Id,From,To)) continue;
                Stock Fuller=Trial[To];
                Fuller.Add(Item);
                if (!ArrangeRoll(ContainerAt(Id,To).Cells,Fuller,Describe)) continue;
                Trial[To]=Fuller;
                Placed=true;
            }
            if (!Placed) return false;
        }
        Trial[From]=Stock();
        for (int I=0;I<Count;++I) Boxes[I]=Trial[I];
        return true;
    }
}
