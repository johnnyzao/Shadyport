#pragma once

#include "CoreMinimal.h"
#include "ShadyportSCOutfits.h"

class FArchive;

namespace ShadyportSC
{
    constexpr int32 CosmeticCount = 6;
    constexpr int32 PassId = 6;
    constexpr int32 ClubId = 7;
    constexpr int32 FounderId = 8;
    constexpr int32 ProductCount = 9;
    constexpr int32 InitialBalance = 850;
    constexpr int32 MaxBalance = 10000000;
    constexpr int32 PassLevels = 10;

    enum class EResult : uint8 { Ok, Invalid, Insufficient, Owned, Failed, Pending, Ineligible, Unavailable };
    enum class EReceipt : uint8 { TopUp, Purchase, Club, Founder, Refund, Reward, Gift, Adjustment };
    enum class EOrigin : uint8 { Test, Paid, Bonus, Pass, Club, Founder, Count };
    constexpr int32 OriginCount = static_cast<int32>(EOrigin::Count);

    struct FProduct
    {
        int32 Id;
        const TCHAR* Name;
        const TCHAR* Weapon;
        int32 PriceSC;
        int32 PriceCents;
    };

    struct FPack
    {
        int32 Credits;
        int32 PriceCents;
        int32 BaseCredits;
    };

    struct FReceipt
    {
        EReceipt Kind = EReceipt::Adjustment;
        int32 ProductId = INDEX_NONE;
        int32 Delta = 0;
        int32 Balance = 0;
        int32 PriceCents = 0;
        int64 Id = 0;
        FDateTime TimeUtc;
    };

    TConstArrayView<FProduct> Products();
    TConstArrayView<FPack> Packs();
    const TCHAR* ResultText(EResult Result);
    const TCHAR* ReceiptText(EReceipt Kind);

    class FCommerce
    {
    public:
        explicit FCommerce(FString InProfilePath = {});

        int32 Balance() const;
        int32 Balance(EOrigin Origin) const;
        int32 Shortfall(int32 Id) const;
        bool Owns(int32 Id) const;
        bool Equipped(int32 Id) const;
        bool IsFavorite(int32 Id) const;
        bool RecipientOwns(int32 Id) const;
        bool HasPending() const;
        // Product of the payment that waits for an answer. A top-up has none.
        int32 PendingProduct() const { return State.Pending.Type == EOperation::TopUp ? INDEX_NONE : State.Pending.Id; }
        // Zero ticks when the finish did not come from a purchase.
        FDateTime BoughtAt(int32 Id) const;
        bool CanRefund(int32 Id) const;
        // Credits that ClaimPass would give now.
        int32 PassReward() const;
        bool ClaimedPremium() const { return State.bClaimedPremium; }
        int32 PassLevel() const { return State.Level; }
        FDateTime ClubUntil() const { return FDateTime(State.ClubUntilTicks); }
        TConstArrayView<FReceipt> History() const { return State.History; }

        EResult Buy(int32 Id);
        EResult LoadPack(int32 Index);
        EResult LoadExact(int32 Id, int32 QuotedCredits);
        EResult SetEquipped(int32 Id, bool bEquip);
        EResult SetEquippedMask(uint32 Mask);
        EResult ToggleFavorite(int32 Id);
        EResult Refund(int32 Id);
        EResult SetBalance(int32 Credits);
        EResult AddCredits(int32 Credits);
        EResult Unlock(int32 Id);
        EResult UnlockAll();
        EResult Reset();
        void SetNextPayment(EResult Result);
        EResult ResolvePending(bool bApprove);
        EResult AdvancePass();
        EResult ClaimPass();
        EResult Gift(int32 Id);

    private:
        friend class FOutfits;

        enum class EOperation : uint8 { None, Buy, TopUp, Gift };

        struct FPayment
        {
            EOperation Type = EOperation::None;
            int32 Id = INDEX_NONE;
            int32 Credits = 0;
            int32 PriceCents = 0;
            int32 BaseCredits = 0;
        };

        struct FPurchase
        {
            int32 Spent[OriginCount]{};
            int64 BoughtAtTicks = 0;
        };

        struct FState
        {
            int64 Revision = 0;
            int32 Lots[OriginCount]{InitialBalance};
            uint32 Owned = 0;
            uint32 Equipped = 0;
            uint32 Favorites = 0;
            uint32 RecipientOwned = 0;
            FPurchase Purchases[ProductCount];
            int32 Level = 0;
            bool bClaimedFree = false;
            bool bClaimedPremium = false;
            int64 ClubUntilTicks = 0;
            int64 NextId = 1;
            FPayment Pending;
            TArray<FReceipt> History;
            FOutfitState Outfits;
        };

        EResult Submit(const FPayment& Payment);
        EResult Apply(FState& Next, const FPayment& Payment) const;
        static int32 Total(const FState& InState);
        static void Record(FState& Next, EReceipt Kind, int32 Id, int32 Delta, int32 Cents = 0);
        static void Serialize(FArchive& Ar, FState& Data, int32 Version);
        bool ReadSlot(int32 Slot, FState& Data) const;
        EResult Commit(FState&& Next);

        FString ProfilePath;
        FState State;
        EResult NextPayment = EResult::Ok;
    };

    FCommerce& Get();
}
