// Rules of the trust of a contact: marks, offers, news and the saved line.
#include "../Source/Shadyport/Core/ShadyportTrustRules.h"
#include "../Source/Shadyport/Gameplay/Heists/Missions/MissionRules.h"
#include <cassert>
#include <cstdio>
#include <random>

#ifdef NDEBUG
#error Assertions must be enabled
#endif

using namespace ShadyportTrust;
namespace Jobs=BayHeists::Missions;
static_assert(KsumJobs[0]==Jobs::FirstNight && KsumJobs[1]==Jobs::QuietHands && KsumJobs[2]==Jobs::ShoppingList);
// The city starts an accepted job from the first page of the thief.
static_assert(Jobs::Offer(0,0)==Jobs::FirstNight && Jobs::Offer(0,1)==Jobs::ShoppingList && Jobs::Offer(0,2)==Jobs::QuietHands);

static void Check(const FContact& C)
{
    assert(C.Trust>=0 && C.Trust<=Limit && C.Heard>=0 && C.Heard<=Limit && C.Notes<=Lines && C.Fresh<=Lines && C.Waiting<=JobCount);
    if (!C.Fresh) assert(C.Heard==C.Trust);
    for (int I=0;I<C.Notes;++I) for (int J=0;J<I;++J) assert(C.Page[I].Job!=C.Page[J].Job);
    FContact Back;
    assert(Back.Decode(C.Encode()) && Back.Encode()==C.Encode());
}

int main()
{
    FContact C;
    assert(C.Calling() && C.Offer()==Jobs::FirstNight && !C.Trust);
    C.Note();
    assert(C.Notes==1 && C.Page[0].Mark==Offered);
    assert(C.Answer(true) && C.Taken==Jobs::FirstNight && !C.Calling() && !C.Answer(true));
    // Quitting changes nothing. Finishing pays once and the page waits for the call.
    assert(C.Close(Jobs::FirstNight,true) && C.Trust==2 && C.Heard==0 && !C.Taken && C.Calling());
    assert(C.Hear().bDone && C.Heard==2 && C.Page[0].Mark==Done && C.Offer()==Jobs::QuietHands);
    // Refusing is free and the next offer is another job.
    assert(C.Answer(false) && C.Trust==2 && C.Offer()==Jobs::ShoppingList);
    assert(C.Answer(true) && C.Close(Jobs::ShoppingList,false) && C.Trust==0 && !C.Hear().bDone && C.Heard==0);
    // Cancelling is free too. Other people's jobs do not count.
    assert(C.Offer()==Jobs::QuietHands && C.Answer(true) && C.Cancel(Jobs::QuietHands) && !C.Trust && C.Waiting==2);
    assert(!C.Close(Jobs::Patrol,true) && !C.Close(Jobs::SmashAndRun,true) && !C.Cancel(Jobs::QuietHands));
    // A job taken from the city map without the phone counts as well.
    assert(C.Close(Jobs::QuietHands,true) && C.Close(Jobs::ShoppingList,true) && C.Trust==4 && C.Fresh==2);
    C.Hear(); C.Hear();
    assert(C.Heard==4 && !C.Calling());

    for (const char* Bad : {"","1","2,0,0,0,0,0,0","1,31,0,0,0,0,0","1,0,0,4,0,0,0","1,0,0,0,2,1,1,0,0","1,0,0,1,1,1,0,0","1,0,0,0,0,0,0,","1,0,0,0,0,0,0,5","1,a,0,0,0,0,0","1,0,0,0,0,9,0"})
    {
        FContact D=C;
        assert(!D.Decode(Bad) && D.Encode()==C.Encode());
    }
    std::mt19937 Dice(7);
    for (int Run=0;Run<2000;++Run)
    {
        FContact R;
        for (int Step=0;Step<60;++Step)
        {
            const int Job=KsumJobs[Dice()%3];
            switch (Dice()%5)
            {
            case 0: R.Note(); break;
            case 1: R.Answer(Dice()%2!=0); break;
            case 2: R.Close(Job,Dice()%2!=0); break;
            case 3: R.Cancel(R.Taken); break;
            default: R.Hear();
            }
            Check(R);
        }
    }
    std::puts("TRUST_RULES ok");
}
