#pragma once

// Loot appears drawer by drawer: one press opens the window, the server opens the furniture from the bottom up and
// each item leaves the open drawer after a wait set by its rarity. Plain C++, checked by Tests/LootReveal.cpp.
namespace ShadyportLootReveal
{
    // How a piece opens. Fixed pieces never do: shelves are taken from the front and the others from the top.
    // Door is also a lid. Passage is a door, gate or vault people walk through.
    enum class EShape { Fixed, Drawer, Door, Doors, Drawers, Passage };

    // Seconds. Travel lasts as long as the drawer sound; the first item does not wait for the end of it.
    inline constexpr double Pull=.35, Travel=.8, Flight=.32;
    // No container takes longer than this. Fuller ones speed up as a whole.
    inline constexpr double Longest=6.;
    // Dropped bags and bodies last 120 s, so they are searched in half the time.
    inline constexpr double BagPace=.5;
    // By ShadyportFieldGrid::ERarity. From Rare up the open drawer glows during the wait.
    inline constexpr double Waits[]={.30,.30,.35,.60,.80,1.10};
    inline constexpr int FirstGlow=2;
    inline constexpr int MostStages=3;

    // Dial, wheel and bolts turn during the last seconds of the wait, so the door can follow at once.
    inline constexpr double LockTime=5.;

    // Slot machine sounds. A reel spins during the glow of Epic, Covert and Legendary items.
    inline constexpr int FirstReel=3;
    // The item touches the grid a little before its flight ends, so the next one starts clean.
    inline constexpr double Land=.30;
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

    constexpr double WaitFor(int Rarity) { return Waits[Rarity<0 ? 0 : Rarity>5 ? 5 : Rarity]; }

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
                if (Spent<Pull*Pace) return false;
                Spent-=Pull*Pace;
                bPulling=false;
            }
            if (Spent<WaitFor(Rarity)*Pace) return false;
            Spent-=WaitFor(Rarity)*Pace;
            return true;
        }
        bool Glows(int Rarity) const { return !bPulling && Rarity>=FirstGlow; }
        // Nobody looking: the item in progress starts over.
        void Pause() { Spent=0; }
    };
}
