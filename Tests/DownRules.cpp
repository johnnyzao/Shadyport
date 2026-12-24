#include "../Source/Shadyport/Gameplay/ShadyportDownRules.h"

// Knockdown: the last one standing falls for good unless a syringe gives a chance.
namespace DownChecks
{
    using namespace ShadyportDown;
    static_assert(Knocks(true,false) && Knocks(true,true) && Knocks(false,true));
    static_assert(!Knocks(false,false));
    // Knock health: 150 to finish, then gone. Armour does not apply.
    static_assert(Health==150 && AfterHit(Health,100)==50 && AfterHit(Health,150)==0 && AfterHit(70,70)==0 && AfterHit(10,95)==0);
    static_assert(AfterHit(0,50)==0 && AfterHit(40,0)==40 && AfterHit(40,-5)==40);
    // Both revives leave the runner at half health.
    static_assert(ReviveHealth==50 && SyringeHealth==50 && SyringeSeconds==4.);
    static_assert(BleedSeconds==60. && BleedRate==2.5 && BleedRate*BleedSeconds==Health);
    static_assert(SquadSize==3 && ReviveKeep>ReviveReach);
}
