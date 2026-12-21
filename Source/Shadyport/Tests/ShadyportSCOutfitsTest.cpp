#include "../Commerce/ShadyportLocalCommerce.h"
#include "../Commerce/ShadyportSCOutfits.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"

using namespace ShadyportSC;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FShadyportSCOutfitsTest, "Shadyport.Commerce.Outfits",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::CommandletContext | EAutomationTestFlags::ProductFilter)

bool FShadyportSCOutfitsTest::RunTest(const FString& Parameters)
{
    const FString Root = FPaths::Combine(FPaths::ProjectDir(), TEXT("output"),
        TEXT("commerce-outfits-") + FGuid::NewGuid().ToString(EGuidFormats::Digits));
    const FString Path = FPaths::Combine(Root, TEXT("TestProfile"));
    ON_SCOPE_EXIT
    {
        IFileManager& Files = IFileManager::Get();
        Files.Delete(*(Path + TEXT(".0")));
        Files.Delete(*(Path + TEXT(".1")));
        Files.DeleteDirectory(*Root);
    };
    constexpr EProfession Thief = EProfession::Thief;
    constexpr EProfession Police = EProfession::Police;
    constexpr EProfession Civil = EProfession::Civil;
    {
        FCommerce Wallet(Path);
        FOutfits Wardrobe(Wallet);
        TestTrue(TEXT("Unowned cosmetics cannot be equipped"), Wardrobe.SetEquipped(Police, 0, true) == EResult::Ineligible);
        Wallet.SetBalance(5000);
        Wallet.Buy(0);
        Wallet.Buy(1);
        Wallet.Buy(2);
        Wallet.SetEquipped(0, true);
        TestTrue(TEXT("Capture thief outfit with manual appearance"), Wardrobe.Capture(Thief, TEXT("Doca")) == EResult::Ok);
        if (!TestEqual(TEXT("One thief outfit"), Wardrobe.List(Thief).Num(), 1))
        {
            return false;
        }
        const int32 Dock = Wardrobe.List(Thief)[0].Id;
        TestTrue(TEXT("Rename outfit"), Wardrobe.Rename(Thief, Dock, TEXT("Wharf")) == EResult::Ok);
        TestTrue(TEXT("Duplicate outfit"), Wardrobe.Duplicate(Thief, Dock) == EResult::Ok);
        if (!TestEqual(TEXT("Two outfits following duplication"), Wardrobe.List(Thief).Num(), 2))
        {
            return false;
        }
        TestTrue(TEXT("Remove duplicate"), Wardrobe.Remove(Thief, Wardrobe.List(Thief)[1].Id) == EResult::Ok);
        TestTrue(TEXT("Reject a case-insensitive duplicate name"), Wardrobe.Capture(Thief, TEXT("CAIS")) == EResult::Owned);
        TestTrue(TEXT("Selecting police clears incompatible manual state"), Wardrobe.Select(Police) == EResult::Ok);
        TestFalse(TEXT("Thief appearance not carried to police"), Wallet.Equipped(0));
        Wallet.SetEquipped(2, true);
        TestTrue(TEXT("Capture police outfit"), Wardrobe.Capture(Police, TEXT("Patrulha")) == EResult::Ok);
        const int32 Patrol = Wardrobe.List(Police)[0].Id;
        TestTrue(TEXT("Edit a saved outfit to match the current look"),
            Wardrobe.SetEquipped(Police, 0, true) == EResult::Ok && Wardrobe.Update(Police, Patrol) == EResult::Ok);
        TestEqual(TEXT("Edited outfit saves both owned appearances"), Wardrobe.List(Police)[0].EquippedMask, 5u);
        TestTrue(TEXT("Reapply thief outfit"), Wardrobe.Apply(Thief, Dock) == EResult::Ok);
        TestTrue(TEXT("Thief appearance restored"), Wallet.Equipped(0));
        TestFalse(TEXT("Police appearance stays independent"), Wallet.Equipped(2));
        TestTrue(TEXT("Select one owned rotation candidate"), Wardrobe.ToggleRotationFavorite(Thief, 1) == EResult::Ok);
        TestTrue(TEXT("Enable rotation"), Wardrobe.SetRotationEnabled(Thief, true) == EResult::Ok);
        TestTrue(TEXT("Rotate selects eligible favorite"), Wardrobe.Rotate(Thief) == EResult::Ok);
        TestTrue(TEXT("Favorite applied for this session"), Wallet.Equipped(1));
        TestEqual(TEXT("Manual look persisted unchanged"), Wardrobe.ActiveMask(Thief), 1u);
        for (int32 Index = 0; Index < OutfitsPerProfession; ++Index)
        {
            TestTrue(TEXT("Civil slots available"), Wardrobe.Capture(Civil, FString::FromInt(Index)) == EResult::Ok);
        }
        TestTrue(TEXT("Civil cap enforced separately"), Wardrobe.Capture(Civil, TEXT("Extra")) == EResult::Ineligible);
    }
    {
        FCommerce Wallet(Path);
        FOutfits Wardrobe(Wallet);
        TestEqual(TEXT("Restored outfits after reload"), Wardrobe.List(Thief).Num(), 1);
        TestTrue(TEXT("Restored selected profession"), Wardrobe.CurrentProfession() == Thief);
        TestFalse(TEXT("Rotation does not survive reopening"), Wallet.Equipped(1));
        TestTrue(TEXT("Police look restored"), Wardrobe.Restore(Police) == EResult::Ok && Wallet.Equipped(2));
        TestTrue(TEXT("Refund removes skin from stored outfit"), Wallet.Refund(2) == EResult::Ok);
        if (!TestEqual(TEXT("Saved police outfit persists"), Wardrobe.List(Police).Num(), 1))
        {
            return false;
        }
        TestEqual(TEXT("Refund removes only the revoked cosmetic from the outfit"), Wardrobe.List(Police)[0].EquippedMask, 1u);
        TestTrue(TEXT("Wallet reset clears outfits and equipment"), Wallet.Reset() == EResult::Ok);
        TestEqual(TEXT("No outfits after reset"), Wardrobe.List(Thief).Num(), 0);
        TestEqual(TEXT("No rotation favorites after reset"), Wardrobe.RotationMask(Thief), 0u);
    }
    return true;
}

#endif
