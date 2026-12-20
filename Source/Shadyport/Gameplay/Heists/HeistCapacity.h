#pragma once

namespace BahiaHeists
{
    // Furniture uses the same cell addresses as the backpack, including the
    // gaps between short rows. A two-cell display can hold either orientation
    // of a pair, without rotating the item or opening a third cell.
    struct StockGrid
    {
        static constexpr int Stride=6, Rows=5;
        int Cells;
        unsigned Occupied=0;

        static constexpr unsigned Mask(int At,int Width,int Height)
        {
            if (At<0 || At>=Stride*Rows || Width<=0 || Height<=0 ||
                Width>Stride-At%Stride || Height>Rows-At/Stride) return 0;
            unsigned Bits=0;
            for (int Y=0;Y<Height;++Y) Bits|=((1u<<Width)-1u)<<(At+Y*Stride);
            return Bits;
        }

        // The two visible slots are horizontal until a tall item is present
        // or being dragged over the empty display.
        constexpr unsigned Slots(int IncomingHeight=1) const
        {
            if (Cells==2)
                return (Occupied & Mask(Stride,1,1)) || (!Occupied && IncomingHeight==2)
                    ? Mask(0,1,2) : Mask(0,2,1);
            if (Cells==Stride*Rows) return Mask(0,Stride,Rows);
            if (Cells!=4 && Cells!=6 && Cells!=8 && Cells!=12) return 0;
            return Mask(0,Cells/2,2);
        }

        constexpr bool Contains(int At,int Width=1,int Height=1) const
        {
            const unsigned Bits=Mask(At,Width,Height);
            return Bits && !(Bits & ~Slots(Height));
        }

        constexpr bool Fits(int At,int Width,int Height) const
        {
            return Contains(At,Width,Height) && !(Occupied & Mask(At,Width,Height));
        }

        constexpr bool Place(int At,int Width,int Height)
        {
            if (!Fits(At,Width,Height)) return false;
            Occupied|=Mask(At,Width,Height);
            return true;
        }

        constexpr int FirstFit(int Width,int Height,bool ByColumn=false) const
        {
            for (int I=0;I<Stride*Rows;++I)
            {
                const int At=ByColumn ? (I%Rows)*Stride+I/Rows : I;
                if (Fits(At,Width,Height)) return At;
            }
            return -1;
        }

        template<class Stock,class Description>
        bool Read(const Stock& Items,Description Describe,int IgnoreId=0,int RejectId=0)
        {
            Occupied=0;
            for (const auto& Entry : Items)
            {
                if (Entry.Id<=0 || Entry.Id==RejectId) return false;
                if (Entry.Id==IgnoreId) continue;
                const auto Shape=Describe(Entry.Kind);
                if (!Place(Entry.Cell,Shape.Width,Shape.Height)) return false;
            }
            return true;
        }
    };

    // Only fresh rolls may be rearranged. Keep their order and IDs intact.
    // Fill short columns first to leave room for a crown or drill. A cabinet
    // with both a drill and pistol needs the two small stacks in the same row.
    template<class Stock,class Description>
    bool ArrangeRoll(int Cells,Stock& Items,Description Describe)
    {
        int Positions[StockGrid::Stride*StockGrid::Rows];
        const bool ColumnsFirst=Cells==6 || (Cells==8 && Items.Num()==2);
        for (int Pass=0;Pass<2;++Pass)
        {
            StockGrid Grid{Cells};
            int N=0;
            bool Complete=true;
            for (const auto& Entry : Items)
            {
                const auto Shape=Describe(Entry.Kind);
                const int At=Grid.FirstFit(Shape.Width,Shape.Height,Pass==0 ? ColumnsFirst : !ColumnsFirst);
                if (!Grid.Place(At,Shape.Width,Shape.Height))
                {
                    Complete=false;
                    break;
                }
                Positions[N++]=At;
            }
            if (!Complete) continue;
            N=0;
            for (auto& Entry : Items) Entry.Cell=static_cast<unsigned char>(Positions[N++]);
            return true;
        }
        return false;
    }

    struct DepositPlan { bool Allowed; int Cell; };

    // Read-only preflight. A quick move may join several stacks before placing
    // its remainder. An explicit drop can join only the stack under the pointer.
    template<class Stock,class Entry,class Description,class Limit,class Lookup>
    DepositPlan PlanDeposit(int Cells,const Stock& Items,Entry Moving,int Cell,bool Internal,
        Description Describe,Limit StackLimit,Lookup FindStack)
    {
        StockGrid Grid{Cells};
        const int Max=StackLimit(Moving.Kind);
        if (Cell<-1 || Moving.Id<=0 || Moving.Count<=0 || Moving.Count>Max ||
            !Grid.Read(Items,Describe,Internal ? Moving.Id : 0,Internal ? 0 : Moving.Id)) return {false,-1};
        Moving.bPersonal=false;
        const auto Shape=Describe(Moving.Kind);
        if (Cell!=-1)
        {
            if (!Grid.Contains(Cell,Shape.Width,Shape.Height)) return {false,-1};
            if (Grid.Fits(Cell,Shape.Width,Shape.Height)) return {true,Cell};
            const int Stack=FindStack(Items,Moving,Cell);
            return {Stack!=-1 && Items[Stack].Count<=Max-Moving.Count,-1};
        }
        if (!Internal && Max>1)
        {
            int Left=Moving.Count;
            for (const auto& Open : Items)
                if (Open.Id!=Moving.Id && Open.Kind==Moving.Kind && !Open.bPersonal && Open.Count<Max)
                {
                    Left-=Max-Open.Count;
                    if (Left<=0) return {true,-1};
                }
        }
        const int At=Grid.FirstFit(Shape.Width,Shape.Height);
        return {At!=-1,At};
    }
}
