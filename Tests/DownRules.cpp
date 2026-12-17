#include "../Source/Shadyport/Gameplay/ShadyportDownRules.h"

// Knockdown: the last one standing falls for good unless a syringe gives a chance.
namespace DownChecks
{
    using namespace ShadyportDown;
    static_assert(Knocks(true,false) && Knocks(true,true) && Knocks(false,true));
    static_assert(!Knocks(false,false));
    // Knock health: 100 to finish, then gone. Armour does not apply.
    static_assert(Health==100 && AfterHit(Health,30)==70 && AfterHit(70,70)==0 && AfterHit(10,95)==0);
    static_assert(AfterHit(0,50)==0 && AfterHit(40,0)==40 && AfterHit(40,-5)==40);
    // Approved values: revive 75 health, syringe 100 in 4 s, bleed out in about 30 s, squads of three.
    static_assert(ReviveHealth==75 && SyringeHealth==100 && SyringeSeconds==4.);
    static_assert(BleedSeconds==30. && BleedRate*BleedSeconds==Health);
    static_assert(SquadSize==3 && ReviveKeep>ReviveReach);
}
