#include "../Commerce/ShadyportLocalCommerce.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

using namespace ShadyportSC;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadyportCommerceTest, "Shadyport.Commerce.Flow",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FShadyportCommerceTest::RunTest(const FString& Parameters)
{
    FCommerce Wallet;
    TestEqual(TEXT("Initial simulated balance"), Wallet.Balance(), 850);
    TestTrue(TEXT("Insufficient funds"), Wallet.Buy(0) == EResult::Insufficient);
    TestTrue(TEXT("A quoted exact load must match the shortfall"), Wallet.LoadExact(0, 349) == EResult::Invalid);
    TestTrue(TEXT("Exact load succeeds"), Wallet.LoadExact(0, 350) == EResult::Ok);
    TestEqual(TEXT("Loaded without buying"), Wallet.Balance(), 1200);
    TestFalse(TEXT("Loading did not grant the item"), Wallet.Owns(0));
    TestTrue(TEXT("Purchase succeeds"), Wallet.Buy(0) == EResult::Ok);
    TestTrue(TEXT("Duplicate rejected"), Wallet.Buy(0) == EResult::Owned);
    TestEqual(TEXT("Balance after purchase"), Wallet.Balance(), 0);
    TestTrue(TEXT("Equip owned item"), Wallet.SetEquipped(0, true) == EResult::Ok);
    TestTrue(TEXT("Refund eligible item"), Wallet.Refund(0) == EResult::Ok);
    TestFalse(TEXT("Refund revokes equipped state"), Wallet.Equipped(0));
    TestEqual(TEXT("Refund restores paid lot"), Wallet.Balance(EOrigin::Paid), 350);
    TestEqual(TEXT("Refund restores test lot"), Wallet.Balance(EOrigin::Test), 850);
    TestTrue(TEXT("Test balance cannot finance gifts"), Wallet.Gift(0) == EResult::Insufficient);

    Wallet.SetNextPayment(EResult::Failed);
    TestTrue(TEXT("Decline is simulated"), Wallet.LoadPack(1) == EResult::Failed);
    TestEqual(TEXT("Decline leaves balance unchanged"), Wallet.Balance(), 1200);
    TestTrue(TEXT("Pack top-up"), Wallet.LoadPack(2) == EResult::Ok);
    TestEqual(TEXT("Pack creates bonus lot"), Wallet.Balance(EOrigin::Bonus), 50);
    TestTrue(TEXT("Give a cosmetic to the test account"), Wallet.Gift(0) == EResult::Ok);
    TestTrue(TEXT("Recipient owns gift"), Wallet.RecipientOwns(0));
    TestFalse(TEXT("Sender does not receive gift"), Wallet.Owns(0));
    TestTrue(TEXT("Duplicated gifts are rejected"), Wallet.Gift(0) == EResult::Owned);
    TestTrue(TEXT("Unlock all cosmetics once"), Wallet.UnlockAll() == EResult::Ok);
    for (int32 Id = 0; Id < CosmeticCount; ++Id)
    {
        TestTrue(TEXT("Cosmetic unlocked"), Wallet.Owns(Id));
    }
    TestFalse(TEXT("Unlock all excludes the premium pass"), Wallet.Owns(PassId));

    Wallet.SetBalance(1000);
    for (int32 Step = 0; Step < PassLevels; ++Step)
    {
        TestTrue(TEXT("Advance pilot pass"), Wallet.AdvancePass() == EResult::Ok);
    }
    TestTrue(TEXT("Claim free track"), Wallet.ClaimPass() == EResult::Ok);
    TestEqual(TEXT("Free payout"), Wallet.Balance(), 1100);
    TestTrue(TEXT("Purchase pass after progressing"), Wallet.Buy(PassId) == EResult::Ok);
    TestTrue(TEXT("Claim premium track"), Wallet.ClaimPass() == EResult::Ok);
    TestEqual(TEXT("Both tracks yield 700 SC"), Wallet.Balance(), 700);
    TestTrue(TEXT("A reward is only issued once"), Wallet.ClaimPass() == EResult::Ineligible);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadyportCommercePersistenceTest, "Shadyport.Commerce.Persistence",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FShadyportCommercePersistenceTest::RunTest(const FString& Parameters)
{
    IFileManager& Files = IFileManager::Get();
    const FString Root = FPaths::Combine(FPaths::ProjectDir(), TEXT("output"),
        TEXT("commerce-") + FGuid::NewGuid().ToString(EGuidFormats::Digits));
    const FString Path = FPaths::Combine(Root, TEXT("TestProfile"));
    {
        FCommerce Wallet(Path);
        Wallet.SetNextPayment(EResult::Pending);
        TestTrue(TEXT("Top-up is queued"), Wallet.LoadPack(1) == EResult::Pending);
        TestEqual(TEXT("Pending top-up does not credit the wallet"), Wallet.Balance(), 850);
    }
    {
        FCommerce Wallet(Path);
        TestTrue(TEXT("Pending order survives restart"), Wallet.HasPending());
        TestTrue(TEXT("Pending order blocks another payment"), Wallet.LoadPack(1) == EResult::Pending);
        TestTrue(TEXT("Pending order resolves once"), Wallet.ResolvePending(true) == EResult::Ok);
        TestTrue(TEXT("Duplicate approval is rejected"), Wallet.ResolvePending(true) == EResult::Invalid);
        TestEqual(TEXT("Resolved balance"), Wallet.Balance(), 1350);
        TestTrue(TEXT("Favorite was saved"), Wallet.ToggleFavorite(0) == EResult::Ok);
    }
    {
        const FCommerce Wallet(Path);
        TestFalse(TEXT("Resolved order is not pending after restart"), Wallet.HasPending());
        TestEqual(TEXT("Balance persists"), Wallet.Balance(), 1350);
        TestTrue(TEXT("Favorite persists"), Wallet.IsFavorite(0));
        TestEqual(TEXT("Single receipt persists"), Wallet.History().Num(), 1);
    }
    TestTrue(TEXT("Corrupt latest revision"), FFileHelper::SaveStringToFile(TEXT("truncated"), *(Path + TEXT(".1"))));
    {
        FCommerce Wallet(Path);
        TestFalse(TEXT("Previous revision loads without the new favorite"), Wallet.IsFavorite(0));
        TestEqual(TEXT("Previous valid balance is recovered"), Wallet.Balance(), 1350);
        TestTrue(TEXT("Reset restores initial state"), Wallet.Reset() == EResult::Ok);
        TestEqual(TEXT("Reset balance"), Wallet.Balance(), 850);
    }
    Files.Delete(*(Path + TEXT(".0")));
    Files.Delete(*(Path + TEXT(".1")));
    Files.DeleteDirectory(*Root);
    return true;
}

#endif
