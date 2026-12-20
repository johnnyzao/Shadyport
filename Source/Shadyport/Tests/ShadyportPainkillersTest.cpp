#if WITH_DEV_AUTOMATION_TESTS

#include "ShadyportCharacter.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadyportPainkillersTest, "Shadyport.Supplies.Painkillers",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FShadyportPainkillersTest::RunTest(const FString& Parameters)
{
    UWorld* World=UWorld::CreateWorld(EWorldType::Game,false);
    AShadyportCharacter* Runner=World->SpawnActor<AShadyportCharacter>();
    if (!TestNotNull(TEXT("Authoritative player"),Runner))
    {
        World->DestroyWorld(false);
        return false;
    }

    Runner->HP=40;
    Runner->StartPainkillerRecovery(10.);
    TestEqual(TEXT("No immediate recovery"),Runner->TickPainkillerRecovery(10.),0);
    TestEqual(TEXT("First second"),Runner->TickPainkillerRecovery(11.),12);
    Runner->StartPainkillerRecovery(11.);
    TestEqual(TEXT("Second second after attempted repeat"),Runner->TickPainkillerRecovery(12.),13);
    TestEqual(TEXT("Health halfway"),Runner->HP,65);
    TestEqual(TEXT("Fourth second after a delayed tick"),Runner->TickPainkillerRecovery(14.),25);
    TestEqual(TEXT("Exactly 50 HP granted"),Runner->HP,90);
    TestFalse(TEXT("Dose finished"),Runner->RecoveringFromPainkillers());

    Runner->HP=96;
    Runner->StartPainkillerRecovery(20.);
    TestTrue(TEXT("Can start another dose after four seconds"),Runner->RecoveringFromPainkillers());
    TestEqual(TEXT("Recovery stops at the health cap"),Runner->TickPainkillerRecovery(21.),4);
    Runner->HP=90;
    TestEqual(TEXT("Excess healing is consumed by the clock"),Runner->TickPainkillerRecovery(21.1),1);
    Runner->HP=0;
    TestEqual(TEXT("Cannot heal a runner with zero HP"),Runner->TickPainkillerRecovery(22.),0);
    TestFalse(TEXT("Recovery discarded when the runner falls"),Runner->RecoveringFromPainkillers());
    Runner->HP=50;
    TestEqual(TEXT("No recovery carries over"),Runner->TickPainkillerRecovery(23.),0);

    Runner->HP=40;
    Runner->Armor=50;
    Runner->StartPainkillerRecovery(30.);
    Runner->TickPainkillerRecovery(31.);
    Runner->SetHealthAfterDamage(52,50);
    TestTrue(TEXT("A hit with no loss keeps the dose"),Runner->RecoveringFromPainkillers());
    Runner->SetHealthAfterDamage(52,40);
    TestFalse(TEXT("Armor damage cancels immediately"),Runner->RecoveringFromPainkillers());
    TestEqual(TEXT("Armor damage preserves the HP already restored"),Runner->HP,52);
    TestEqual(TEXT("No deferred recovery after armor damage"),Runner->TickPainkillerRecovery(34.),0);

    Runner->StartPainkillerRecovery(40.);
    TestTrue(TEXT("Can start another dose after losing armor"),Runner->RecoveringFromPainkillers());
    Runner->TickPainkillerRecovery(41.);
    Runner->SetHealthAfterDamage(60,40);
    TestFalse(TEXT("Health damage cancels immediately"),Runner->RecoveringFromPainkillers());
    TestEqual(TEXT("No deferred recovery after health damage"),Runner->TickPainkillerRecovery(44.),0);
    TestEqual(TEXT("Existing recovery and subsequent damage both count"),Runner->HP,60);

    World->DestroyWorld(false);
    return true;
}

#endif
