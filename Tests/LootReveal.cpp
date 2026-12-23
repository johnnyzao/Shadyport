// Rules of the drawer by drawer loot reveal, without Unreal. Built and run by Tests/loot_reveal.py.
#include "../Source/Shadyport/Gameplay/ShadyportLootReveal.h"
#include "../Source/Shadyport/Gameplay/Heists/HeistCatalog.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
using namespace ShadyportLootReveal;

#define CHECK(X) do { if (!(X)) { std::printf("FAIL line %d: %s\n",__LINE__,#X); std::exit(1); } } while (0)

static double Run(EShape Kind,const std::vector<int>& Rarities,bool bBag,double Frame,int* Drawers=nullptr)
{
    const int Steps=Stages(Kind),Count=int(Rarities.size());
    double Total=0;
    int Last=-1;
    for (int I=0;I<Count;++I)
    {
        const int Step=StageOf(I,Count,Steps);
        CHECK(Step>=Last && Step<Steps);
        Total+=WaitFor(Rarities[I])+(Step!=Last ? Ready : 0);
        Last=Step;
    }
    FClock Clock;
    Clock.Pace=Pace(Total,bBag);
    int Drawn=0,Next=0,Before=0;
    double Time=0;
    while (Next<Count)
    {
        while (Next<Count && Clock.Reveal(StageOf(Next,Count,Steps),Rarities[Next],Drawn)) ++Next;
        // One drawer at a time, from the bottom, and never an item from a closed one.
        CHECK(Drawn>=Before && Drawn<=Before+1);
        if (Next) CHECK(Drawn>StageOf(Next-1,Count,Steps));
        Before=Drawn;
        if (Next<Count) { Clock.Spent+=Frame; Time+=Frame; }
        CHECK(Time<30);
    }
    if (Drawers) *Drawers=Drawn;
    return Time;
}

int main(int Count,char** Args)
{
    // Pairs "model shape" read from the furniture itself.
    for (int I=1;I+1<Count;I+=2) CHECK(int(Shape(std::atoi(Args[I])))==std::atoi(Args[I+1]));

    int Opened=0;
    const double Plain=Run(EShape::Drawers,{0,0,1,1,0},false,1/60.,&Opened);
    CHECK(Opened==3 && std::abs(Plain-(3*Ready+5*.28))<.12);
    const double Rich=Run(EShape::Drawers,{1,2,3,4,5},false,1/60.);
    CHECK(Rich>Plain && Rich<=Longest+.1);
    CHECK(Run(EShape::Fixed,std::vector<int>(30,0),false,1/60.)<=Longest+.1);
    CHECK(Run(EShape::Drawers,std::vector<int>(12,5),false,1/30.)<=Longest+.1);
    CHECK(std::abs(Run(EShape::Fixed,{0,0,3},true,1/60.)-.5*(Ready+1.21))<.08);
    // The frame rate changes nothing but the last frame.
    CHECK(std::abs(Run(EShape::Drawers,{1,2,3,4,5},false,1/20.)-Rich)<.12);

    // Closing halfway starts the item in progress over, and the count waits for the drawer.
    FClock Clock;
    int Drawn=0;
    CHECK(!Clock.Reveal(0,5,Drawn) && Drawn==1 && !Clock.Counts());
    Clock.Spent=Ready+1.;
    CHECK(!Clock.Reveal(0,5,Drawn) && Clock.Counts());
    Clock.Pause();
    Clock.Spent=1.;
    CHECK(!Clock.Reveal(0,5,Drawn));
    Clock.Spent=1.2;
    CHECK(Clock.Reveal(0,5,Drawn));

    // The count only goes up, passes every rarity up to the real one and ends on the exact price.
    for (int Rarity=0;Rarity<6;++Rarity)
    {
        CHECK(Climb(-1,Rarity).Step==0 && PriceAt(Climb(0,Rarity),Rarity,3200)==0);
        int Step=0,Price=0;
        for (int I=0;I<=600;++I)
        {
            const auto At=Climb(I/500.,Rarity);
            const int Now=PriceAt(At,Rarity,3200);
            CHECK(At.Step>=Step && At.Step<=Step+1 && At.Ease>=0 && At.Ease<=1 && Now>=Price);
            Step=At.Step;
            Price=Now;
        }
        CHECK(Step==Rarity && Price==3200 && PriceAt(Climb(1,Rarity),Rarity,50000)==50000);
        CHECK(Rarity<FirstReel || ReelSound[Rarity]<=WaitFor(Rarity));
        CHECK(!Rarity || Spin(Rarity)<Spin(Rarity-1));
    }
    // A reel starts above the window, never sinks below its cell, bounces twice and ends straight and still.
    int Bounces=0;
    double High=-1;
    for (int I=0;I<=700;++I)
    {
        const double T=I/1000.,Now=FallAt(T);
        CHECK(Now>=-1 && Now<=1e-9 && std::abs(Now-High)<.01 && LeanAt(T)>=-1e-9 && LeanAt(T)<=26);
        if (T>.3 && Now<-1e-4 && High>=-1e-4) ++Bounces;
        High=Now;
    }
    CHECK(Bounces==2 && FallAt(Falls)==0 && LeanAt(Falls)==0 && std::abs(FallAt(Fall))<1e-9);
    CHECK(SlipAt(0)==-1.2 && SlipAt(Lock)==0 && std::abs(SlipAt(.55*Lock)-.14)<1e-6 && std::abs(SlipAt(.8*Lock)+.05)<1e-6);

    // Closed is untouched. Doors stay ajar, passages open fully and the bottom drawer stays furthest out.
    for (const EShape Kind:{EShape::Drawer,EShape::Door,EShape::Doors,EShape::Drawers,EShape::Passage})
        for (int Group=0;Group<(Kind==EShape::Drawers ? 3 : Kind==EShape::Doors ? 2 : 1);++Group)
        {
            CHECK(Open(Kind,Group,0)==0);
            const double Out=Open(Kind,Group,Stages(Kind));
            CHECK(Out>0 && Out<=1);
            if (Kind==EShape::Door || Kind==EShape::Doors) CHECK(98*Out<=20 && Stages(Kind)==1);
            if (Kind==EShape::Passage) CHECK(Out==1);
            if (Kind==EShape::Drawers && Group) CHECK(Out<Open(Kind,Group-1,3) && Open(Kind,Group,Group)==0);
        }
    // The drag grows with the pile, up to three seconds, and the first and the last object keep their place in the clip.
    CHECK(Cart(25) && !Cart(5) && !Shelf(25) && DragGap(1)==0 && DragStill<DragMoves);
    for (int Pile=2;Pile<=43;++Pile)
        CHECK(DragSpan(Pile)>=.4 && DragSpan(Pile)<=3 && DragSpan(Pile)>=DragSpan(Pile-1) && std::abs(DragGap(Pile)*(Pile-1)-DragSpan(Pile))<1e-9);
    CHECK(Shelf(5) && Shelf(10) && Shape(5)==EShape::Fixed && Shape(10)==EShape::Fixed && !Shelf(0));
    CHECK(Ease(0)==0 && Ease(1)==1 && Ease(.5)>.5);

    // Only shelves and the gold cart take one press. All the rest is held, at least a second and a half.
    int Touch=0,Hold=0;
    for (int Site=0;Site<=37;++Site)
        for (int Index=0;Index<BayHeists::Containers(Site);++Index)
        {
            const auto Box=BayHeists::ContainerAt(Site,Index);
            const int Model=BayHeists::ModelAt(Site,Index);
            const bool bOne=BayHeists::OneTouch(Site,Index);
            CHECK(!bOne || (Box.Cells>0 && !Box.RequiredItem && !BayHeists::IsControl(Site,Index) && (Shelf(Model) || Model==25)));
            CHECK(bOne || Box.Cells==0 || Model==11 || Box.OpenSeconds>=1.5);
            // What the TestZone shows by hand never takes longer than the real one.
            CHECK(Box.Cells==0 || BayHeists::LooseSeconds(Model)<=Box.OpenSeconds);
            // Hands and furniture 1.5 s, registers 3 s, small and wall safes 5 s.
            if (Model<=3 || (Model>=14 && Model<=19)) CHECK(Box.OpenSeconds==1.5);
            if (Model==9) CHECK(Box.OpenSeconds==3);
            if (Model==6 || Model==7) CHECK(Box.OpenSeconds==5);
            (bOne ? Touch : Hold)++;
        }
    CHECK(BayHeists::OneTouch(6,1) && !BayHeists::OneTouch(0,0) && !BayHeists::OneTouch(31,0));
    CHECK(BayHeists::LooseSeconds(0)==1.5 && BayHeists::LooseSeconds(4)==1.5 && BayHeists::LooseSeconds(10)==0 && BayHeists::LooseSeconds(-1)==0);

    // More objects take longer, up to 3.5 s with the 1.1 s of the clip, and up to 16 objects never have more than two in the air.
    CHECK(SweepGap(0)==0 && SweepGap(1)==0 && SweepGap(2)==SweepSlow);
    double Before=0;
    for (int Items=1;Items<=25;++Items)
    {
        const double Middle=SweepGap(Items)*(Items-1);
        CHECK(Middle>=Before && Middle<=SweepSpan+1e-9);
        // Shops hold five to a board on five boards: 25 at most.
        if (Items>1) CHECK(SweepFly/SweepGap(Items)<=2.41);
        if (Items>1 && Items<=16) CHECK(SweepFly/SweepGap(Items)<2.);
        Before=Middle;
    }
    CHECK(std::abs(1.1+SweepGap(3)*2-1.44)<1e-9 && std::abs(1.1+SweepGap(8)*7-2.29)<1e-9 && std::abs(1.1+SweepGap(16)*15-3.5)<1e-9);
    // The scale climbs through the drawers and stays at the top.
    CHECK(Semitones(0,0)==0 && Semitones(0,1)==2 && Semitones(1,0)==4 && Semitones(2,9)==16 && Semitones(-1,-1)==0);
    for (int Step=0;Step<12;++Step) CHECK(Semitones(0,Step)<=Semitones(0,Step+1));
    std::printf("PASS plain %.2f s, rich %.2f s, one press %d, hold %d\n",Plain,Rich,Touch,Hold);
}
