#pragma once

// Loot appears drawer by drawer: one press opens the window, the server opens the furniture from the bottom up and
// each drawer pours its items into the window as closed reels. One at a time they count up to their rarity and stop.
// Plain C++, checked by Tests/LootReveal.cpp.
namespace ShadyportLootReveal
{
    // How a piece opens. Fixed pieces never do: shelves are taken from the front and the others from the top.
    // Door is also a lid. Passage is a door, gate or vault people walk through.
    enum class EShape { Fixed, Drawer, Door, Doors, Drawers, Passage };

    // Seconds. Travel lasts as long as the drawer sound. The reels drop while the drawer is still coming out, and the
    // first count starts when they touch the grid, during the bounce.
    inline constexpr double Travel=.8, Drop=.15, Fall=.30, Falls=.62, Ready=Drop+Fall;
    // The picture settles in its cell, and the price leaves it.
    inline constexpr double Lock=.26, Paid=.30;
    // No container takes longer than this. Fuller ones speed up as a whole.
    inline constexpr double Longest=6.;
    // Dropped bags and bodies last 120 s, so they are searched in half the time.
    inline constexpr double BagPace=.5;
    // Length of the count, by ShadyportFieldGrid::ERarity.
    inline constexpr double Waits[]={.28,.28,.40,.65,.85,1.15};
    inline constexpr int MostStages=3;

    // Dial, wheel and bolts turn during the last seconds of the wait, so the door can follow at once.
    inline constexpr double LockTime=5.;

    // Slot machine sounds. A reel is heard at the end of the count of Epic, Covert and Legendary items.
    inline constexpr int FirstReel=3;
    inline constexpr double ReelSound[]={0,0,0,.60,.80,1.10};
    // Common and Uncommon items climb a pentatonic scale, two steps for each drawer, and stay at the top.
    constexpr int Semitones(int Stage,int Place)
    {
        constexpr int Scale[]={0,2,4,7,9,12,14,16};
        const int Step=2*(Stage<0 ? 0 : Stage)+(Place<0 ? 0 : Place);
        return Scale[Step>7 ? 7 : Step];
    }

    // By furniture model (Heists/HouseBlocks.inl). Tests/loot_reveal.py compares it with the moving parts there.
    constexpr EShape Shape(int Model)
    {
        switch (Model)
        {
        case 0: case 15: case 18: return EShape::Drawers;
        case 2: case 3: case 17: case 20: case 22: return EShape::Doors;
        case 1: case 9: case 12: case 16: return EShape::Drawer;
        case 4: case 6: case 7: case 8: case 13: case 14: case 19: case 21: case 23: case 31: case 34: return EShape::Door;
        case 24: case 26: case 27: case 28: case 30: return EShape::Passage;
        default: return EShape::Fixed;
        }
    }

    // The bookcase and the shop shelf.
    constexpr bool Shelf(int Model) { return Model==5 || Model==10; }

    // One press empties a shelf into a sack, in one gesture that lasts as long as the number of objects asks for.
    // The first object leaves its board, the others follow at one pace, and a full shelf never takes more than 3.5 s.
    // The arrival, the throw and the length of one object belong to the clip (ShadyportLootGesture.h).
    inline constexpr double SweepFirst=.18, SweepFly=.24, SweepSlow=.17, SweepSpan=2.4;
    constexpr double SweepGap(int Count) { return Count<2 ? 0. : SweepSpan/(Count-1)<SweepSlow ? SweepSpan/(Count-1) : SweepSlow; }
    // One press takes a whole pile with one drag of the hand, only while the runner stands still. Longer with more loot.
    // The gold cart: its three bars are in plain sight.
    constexpr bool Cart(int Model) { return Model==25; }
    // Below the first speed it starts, above the second it lets go. Centimetres per second.
    inline constexpr double DragStill=25., DragMoves=60.;
    // Seconds a press waits for somebody who is still stopping.
    inline constexpr double DragPatience=.6;
    constexpr double DragSpan(int Count) { return .25+.0675*Count<.4 ? .4 : .25+.0675*Count>3. ? 3. : .25+.0675*Count; }
    constexpr double DragGap(int Count) { return Count<2 ? 0. : DragSpan(Count)/(Count-1); }
    // Rows of decoration that go together without a gesture leave one after the other.
    inline constexpr double RowGap=.12;

    // Only a set of drawers opens bit by bit. Everything else opens once and stays that way.
    constexpr int Stages(EShape Kind) { return Kind==EShape::Drawers ? 3 : 1; }

    // Opening step that holds item N of Count.
    constexpr int StageOf(int N,int Count,int Steps) { return Count>0 ? N*Steps/Count : 0; }

    // Share of the full travel, kept until the piece refills: taking things out moves nothing.
    // Doors and lids stay ajar, 16 degrees, enough to tell it was opened without showing the inside.
    // Drawers stay stepped, the bottom one furthest out, so all three can be seen.
    constexpr double Open(EShape Kind,int Group,int Drawn)
    {
        if (Kind==EShape::Fixed || Group<0 || Group>=MostStages) return 0;
        if (Kind==EShape::Drawers) return Drawn<=Group ? 0. : Group==0 ? .75 : Group==1 ? .56 : .375;
        return Drawn<=0 ? 0. : Kind==EShape::Passage ? 1. : Kind==EShape::Drawer ? .5 : .16;
    }

    constexpr double Ease(double T)
    {
        const double Left=T<=0 ? 1. : T>=1 ? 0. : 1.-T;
        return 1.-Left*Left*Left;
    }

    // Multiplies every time of a container whose steps add up to Total seconds.
    constexpr double Pace(double Total,bool bBag)
    {
        const double Wanted=bBag ? BagPace : 1.;
        return Total*Wanted>Longest ? Longest/Total : Wanted;
    }

    constexpr int Rank(int Rarity) { return Rarity<0 ? 0 : Rarity>5 ? 5 : Rarity; }
    constexpr double WaitFor(int Rarity) { return Waits[Rank(Rarity)]; }

    // The count goes through every rarity from Common to the real one. Each step jumps and then slows down.
    struct FClimb { int Step=0; double Ease=0; };
    // T is the share of the count already done.
    constexpr FClimb Climb(double T,int Rarity)
    {
        const int Steps=Rank(Rarity)+1;
        const double Last=Steps-.001, At=T<=0 ? 0. : T*Steps>Last ? Last : T*Steps;
        const int Step=int(At);
        return {Step,Ease(At-Step)};
    }
    constexpr int PriceAt(FClimb At,int Rarity,int Price)
    {
        return int(Price*(At.Step+At.Ease)/(Rank(Rarity)+1)+.5);
    }
    // Pictures per second on a reel: full speed until its turn, slower at each step.
    constexpr double Spin(int Step)
    {
        constexpr double Speeds[]={13,11,9,7,5,3.5};
        return Step<0 ? 13. : Speeds[Rank(Step)];
    }
    // Height of a reel T seconds after it drops: from -1, above the window, to 0 in its cell, with two bounces.
    constexpr double FallAt(double T)
    {
        if (T<=0) return -1;
        if (T<Fall) return (T/Fall)*(T/Fall)-1;
        const double First=(T-.4)/.1, Second=(T-.56)/.06;
        if (T<.5) return -.055*(1-First*First);
        return T<Falls ? -.014*(1-Second*Second) : 0.;
    }
    // Lean of a falling reel in degrees, straight when it lands.
    constexpr double LeanAt(double T)
    {
        return T>=Falls ? 0. : T<Fall ? 26*(1-(T<0 ? 0 : T)/Fall) : 5*FallAt(T)/-.055;
    }
    // Where the picture is when the reel stops, in heights of itself: it drops past its place and comes back.
    constexpr double SlipAt(double T)
    {
        const double K=T/Lock;
        if (K<=0) return -1.2;
        if (K<.55) return -1.2+1.34*Ease(K/.55);
        if (K<.8) return .14-.19*Ease((K-.55)/.25);
        return K<1 ? -.05*(1-Ease((K-.8)/.2)) : 0.;
    }

    // Server clock of one container, shared by everybody looking into it.
    struct FClock
    {
        double Spent=0, Pace=1;
        bool bPulling=true;

        // True when the next item appears. Opens its drawer first when needed.
        bool Reveal(int Stage,int Rarity,int& Drawn)
        {
            if (Drawn<=Stage) { Drawn=Stage+1; bPulling=true; }
            if (bPulling)
            {
                if (Spent<Ready*Pace) return false;
                Spent-=Ready*Pace;
                bPulling=false;
            }
            if (Spent<WaitFor(Rarity)*Pace) return false;
            Spent-=WaitFor(Rarity)*Pace;
            return true;
        }
        // The reels have landed and the next item is counting.
        bool Counts() const { return !bPulling; }
        // Nobody looking: the item in progress starts over.
        void Pause() { Spent=0; }
    };
}
