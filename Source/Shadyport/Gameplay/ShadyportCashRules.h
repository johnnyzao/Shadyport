#pragma once

// Values are exact credits. A partly filled last bundle still needs a mesh.
namespace ShadyportCashRules
{
    constexpr int Unit=10000, Stack=50000, Slots=10, Cap=Stack*Slots;
    constexpr double Thickness=1.8;
    constexpr int Visible(int Balance) { return Balance<0 ? 0 : Balance>Cap ? Cap : Balance; }
    constexpr int Count(int Balance) { return (Visible(Balance)+Unit-1)/Unit; }
    constexpr double Fraction(int Part) { return Part<=0 ? 0. : Part<1500 ? .15 : Part>=Unit ? 1. : double(Part)/Unit; }
    constexpr double Height(int Value) { return Thickness*(Value/Unit+Fraction(Value%Unit)); }
    constexpr int Amount(int Available) { return Available<0 ? 0 : Available>Stack ? Stack : Available; }
    struct Layout
    {
        int Piles[Slots]={};
        // Keep any incomplete pile in place when moving a whole stack.
        int Target(int Delta) const
        {
            if (Delta<0)
            {
                for (int I=Slots-1;I>=0;--I) if (Piles[I]==-Delta) return I;
                for (int I=Slots-1;I>=0;--I) if (Piles[I] && Piles[I]<Stack) return I;
                for (int I=Slots-1;I>=0;--I) if (Piles[I]) return I;
            }
            if (Delta<Stack)
                for (int I=0;I<Slots;++I) if (Piles[I] && Piles[I]<Stack) return I;
            for (int I=0;I<Slots;++I) if (!Piles[I]) return I;
            return Slots-1;
        }
        void Set(int Balance)
        {
            int Change=Visible(Balance);
            for (int Pile:Piles) Change-=Pile;
            while (Change)
            {
                int& Pile=Piles[Target(Change)];
                const int Step=Change>0 ? (Change<Stack-Pile ? Change : Stack-Pile) : (Change < -Pile ? -Pile : Change);
                Pile+=Step;
                Change-=Step;
            }
        }
    };
}
