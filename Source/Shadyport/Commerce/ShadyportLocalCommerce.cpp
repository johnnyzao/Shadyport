#include "ShadyportLocalCommerce.h"

#include "HAL/FileManager.h"
#include "Misc/CommandLine.h"
#include "Misc/Crc.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"

namespace ShadyportSC
{
namespace
{
    constexpr FProduct Catalog[] = {
        {0, TEXT("Solstice"), TEXT("MK4-A"), 1200, 0},
        {1, TEXT("Polar"), TEXT("AWX"), 900, 0},
        {2, TEXT("Granada"), TEXT("Desert Hawk"), 500, 0},
        {3, TEXT("Olival"), TEXT("KA-47"), 750, 0},
        {4, TEXT("Iris"), TEXT("MX7"), 650, 0},
        {5, TEXT("Ferrugem"), TEXT("R-880"), 400, 0},
        {PassId, TEXT("Season Pass"), TEXT(""), 1000, 0},
        {ClubId, TEXT("Shady Club"), TEXT(""), 0, 999},
        {FounderId, TEXT("Founder's Pack"), TEXT(""), 0, 1999},
    };
    constexpr FPack CreditPacks[] = {
        {200, 199, 200}, {500, 499, 500}, {1050, 999, 1000},
        {2200, 1999, 2000}, {5750, 4999, 5000}, {12000, 9999, 10000},
    };
    constexpr uint32 FileMagic = 0x53434C31;
    constexpr int32 FileVersion = 2;
    constexpr int32 MaxReceipts = 100000;
    constexpr int32 MaxFileBytes = 8 * 1024 * 1024;
    constexpr uint32 CosmeticMask = (1u << CosmeticCount) - 1;
    constexpr uint32 ProductMask = (1u << ProductCount) - 1;
    constexpr int32 TestLot = static_cast<int32>(EOrigin::Test);
    constexpr int32 PaidLot = static_cast<int32>(EOrigin::Paid);
    constexpr int32 BonusLot = static_cast<int32>(EOrigin::Bonus);
    // Keep directly purchased credits available for gifts when other lots cover a personal purchase.
    constexpr int32 SpendOrder[] = {TestLot, BonusLot, 3, 4, 5, PaidLot};
    constexpr bool IsProduct(int32 Id) { return Id >= 0 && Id < ProductCount; }
    constexpr bool IsCosmetic(int32 Id) { return Id >= 0 && Id < CosmeticCount; }
    constexpr uint32 Bit(int32 Id) { return 1u << Id; }

    bool ValidTime(int64 Ticks)
    {
        return Ticks >= 0 && Ticks <= FDateTime::MaxValue().GetTicks();
    }

    FString DefaultProfilePath()
    {
        FString Override;
        if (FParse::Value(FCommandLine::Get(), TEXT("SCProfile="), Override) && !Override.IsEmpty())
        {
            return FPaths::ConvertRelativePathToFull(Override);
        }
        return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("CommerceSimulation"), TEXT("LocalProfile"));
    }
}

TConstArrayView<FProduct> Products() { return MakeArrayView(Catalog); }
TConstArrayView<FPack> Packs() { return MakeArrayView(CreditPacks); }

const TCHAR* ResultText(EResult Result)
{
    switch (Result)
    {
    case EResult::Ok: return TEXT("Completed");
    case EResult::Insufficient: return TEXT("Insufficient Shady Credits");
    case EResult::Owned: return TEXT("Already owned");
    case EResult::Failed: return TEXT("Simulated payment declined");
    case EResult::Pending: return TEXT("Simulated payment pending");
    case EResult::Ineligible: return TEXT("Not eligible");
    case EResult::Unavailable: return TEXT("Simulation unavailable");
    default: return TEXT("Invalid operation");
    }
}

const TCHAR* ReceiptText(EReceipt Kind)
{
    switch (Kind)
    {
    case EReceipt::TopUp: return TEXT("Credit top-up");
    case EReceipt::Purchase: return TEXT("Purchase");
    case EReceipt::Club: return TEXT("Shady Club");
    case EReceipt::Founder: return TEXT("Founder's Pack");
    case EReceipt::Refund: return TEXT("Refund");
    case EReceipt::Reward: return TEXT("Season reward");
    case EReceipt::Gift: return TEXT("Gift sent");
    default: return TEXT("Test adjustment");
    }
}

FCommerce& Get()
{
    static FCommerce Service(DefaultProfilePath());
    return Service;
}

FCommerce::FCommerce(FString InProfilePath)
    : ProfilePath(MoveTemp(InProfilePath))
{
    for (int32 Slot = 0; Slot < 2; ++Slot)
    {
        FState Snapshot;
        if (ReadSlot(Slot, Snapshot) && Snapshot.Revision > State.Revision)
        {
            State = MoveTemp(Snapshot);
        }
    }
}

int32 FCommerce::Total(const FState& InState)
{
    int32 Sum = 0;
    for (const int32 Credits : InState.Lots)
    {
        Sum += Credits;
    }
    return Sum;
}

int32 FCommerce::Balance() const { return Total(State); }

int32 FCommerce::Balance(EOrigin Origin) const
{
    const int32 Index = static_cast<int32>(Origin);
    return Index < OriginCount ? State.Lots[Index] : 0;
}

int32 FCommerce::Shortfall(int32 Id) const
{
    return IsProduct(Id) ? FMath::Max(0, Catalog[Id].PriceSC - Balance()) : 0;
}

bool FCommerce::Owns(int32 Id) const
{
    if (Id == ClubId)
    {
        return ClubUntil() > FDateTime::UtcNow();
    }
    return IsProduct(Id) && (State.Owned & Bit(Id)) != 0;
}

bool FCommerce::Equipped(int32 Id) const { return IsCosmetic(Id) && (State.Equipped & Bit(Id)) != 0; }
bool FCommerce::IsFavorite(int32 Id) const { return IsCosmetic(Id) && (State.Favorites & Bit(Id)) != 0; }
bool FCommerce::RecipientOwns(int32 Id) const { return IsCosmetic(Id) && (State.RecipientOwned & Bit(Id)) != 0; }
bool FCommerce::HasPending() const { return State.Pending.Type != EOperation::None; }

void FCommerce::Record(FState& Next, EReceipt Kind, int32 Id, int32 Delta, int32 Cents)
{
    Next.History.Add({Kind, Id, Delta, Total(Next), Cents, Next.NextId++, FDateTime::UtcNow()});
}

void FCommerce::Serialize(FArchive& Ar, FState& Data, int32 Version)
{
    Ar << Data.Revision;
    for (int32& Lot : Data.Lots)
    {
        Ar << Lot;
    }
    Ar << Data.Owned << Data.Equipped << Data.Favorites << Data.RecipientOwned;
    for (FPurchase& Purchase : Data.Purchases)
    {
        for (int32& Spent : Purchase.Spent)
        {
            Ar << Spent;
        }
        Ar << Purchase.BoughtAtTicks;
    }
    Ar << Data.Level << Data.bClaimedFree << Data.bClaimedPremium << Data.ClubUntilTicks << Data.NextId;
    uint8 Operation = static_cast<uint8>(Data.Pending.Type);
    Ar << Operation << Data.Pending.Id << Data.Pending.Credits << Data.Pending.PriceCents << Data.Pending.BaseCredits;
    if (Operation > static_cast<uint8>(EOperation::Gift))
    {
        Ar.SetError();
        return;
    }
    Data.Pending.Type = static_cast<EOperation>(Operation);

    int32 Count = Data.History.Num();
    Ar << Count;
    if (Count < 0 || Count > MaxReceipts)
    {
        Ar.SetError();
        return;
    }
    if (Ar.IsLoading())
    {
        Data.History.SetNum(Count);
    }
    for (FReceipt& Receipt : Data.History)
    {
        uint8 Kind = static_cast<uint8>(Receipt.Kind);
        int64 Ticks = Receipt.TimeUtc.GetTicks();
        Ar << Kind << Receipt.ProductId << Receipt.Delta << Receipt.Balance << Receipt.PriceCents << Receipt.Id << Ticks;
        if (Kind > static_cast<uint8>(EReceipt::Adjustment) || !ValidTime(Ticks))
        {
            Ar.SetError();
            return;
        }
        Receipt.Kind = static_cast<EReceipt>(Kind);
        Receipt.TimeUtc = FDateTime(Ticks);
    }
    if (Version >= 2)
    {
        Data.Outfits.Serialize(Ar);
    }
}

bool FCommerce::ReadSlot(int32 Slot, FState& Data) const
{
    if (ProfilePath.IsEmpty())
    {
        return false;
    }
    const FString File = FString::Printf(TEXT("%s.%d"), *ProfilePath, Slot);
    const int64 Size = IFileManager::Get().FileSize(*File);
    TArray<uint8> Bytes;
    if (Size < 12 || Size > MaxFileBytes || !FFileHelper::LoadFileToArray(Bytes, *File))
    {
        return false;
    }
    FMemoryReader Reader(Bytes);
    uint32 Magic = 0;
    int32 Version = 0;
    uint32 Checksum = 0;
    Reader << Magic << Version << Checksum;
    if (Magic != FileMagic || Version < 1 || Version > FileVersion ||
        Checksum != FCrc::MemCrc32(Bytes.GetData() + Reader.Tell(), Bytes.Num() - Reader.Tell()))
    {
        return false;
    }
    Serialize(Reader, Data, Version);
    if (Reader.IsError() || !Reader.AtEnd() || Data.Revision <= 0 ||
        Data.Level < 0 || Data.Level > PassLevels || !ValidTime(Data.ClubUntilTicks) ||
        (Data.Owned & ~ProductMask) != 0 || (Data.Equipped & ~(Data.Owned & CosmeticMask)) != 0 ||
        ((Data.Favorites | Data.RecipientOwned) & ~CosmeticMask) != 0 ||
        Data.NextId != static_cast<int64>(Data.History.Num()) + 1)
    {
        return false;
    }
    if (Version == 1)
    {
        Data.Outfits.Current().LastManualMask = Data.Equipped;
    }
    if (!Data.Outfits.IsValid(Data.Owned))
    {
        return false;
    }
    Data.Equipped = Data.Outfits.Current().LastManualMask;
    for (const int32 Credits : Data.Lots)
    {
        if (Credits < 0 || Credits > MaxBalance)
        {
            return false;
        }
    }
    return Total(Data) <= MaxBalance;
}

EResult FCommerce::Commit(FState&& Next)
{
#if UE_BUILD_SHIPPING
    return EResult::Unavailable;
#else
    if (Total(Next) > MaxBalance || Next.History.Num() > MaxReceipts)
    {
        return EResult::Unavailable;
    }
    Next.Revision = State.Revision + 1;
    if (!ProfilePath.IsEmpty())
    {
        // Alternate between two files, keeping the previous valid revision during a write.
        TArray<uint8> Bytes;
        FMemoryWriter Writer(Bytes);
        uint32 Magic = FileMagic;
        int32 Version = FileVersion;
        uint32 Checksum = 0;
        Writer << Magic << Version << Checksum;
        const int64 Payload = Writer.Tell();
        Serialize(Writer, Next, Version);
        Checksum = FCrc::MemCrc32(Bytes.GetData() + Payload, Bytes.Num() - Payload);
        Writer.Seek(sizeof(Magic) + sizeof(Version));
        Writer << Checksum;

        IFileManager::Get().MakeDirectory(*FPaths::GetPath(ProfilePath), true);
        const FString File = FString::Printf(TEXT("%s.%d"), *ProfilePath, int32(Next.Revision % 2));
        if (Writer.IsError() || !FFileHelper::SaveArrayToFile(Bytes, *File))
        {
            return EResult::Unavailable;
        }
    }
    State = MoveTemp(Next);
    return EResult::Ok;
#endif
}

EResult FCommerce::Buy(int32 Id) { return Submit({EOperation::Buy, Id}); }

EResult FCommerce::LoadPack(int32 Index)
{
    if (!Packs().IsValidIndex(Index))
    {
        return EResult::Invalid;
    }
    const FPack& Pack = CreditPacks[Index];
    return Submit({EOperation::TopUp, INDEX_NONE, Pack.Credits, Pack.PriceCents, Pack.BaseCredits});
}

EResult FCommerce::LoadExact(int32 Id, int32 QuotedCredits)
{
    if (QuotedCredits <= 0 || QuotedCredits != Shortfall(Id) || Owns(Id))
    {
        return EResult::Invalid;
    }
    return Submit({EOperation::TopUp, Id, QuotedCredits, QuotedCredits, QuotedCredits});
}

EResult FCommerce::Gift(int32 Id) { return Submit({EOperation::Gift, Id}); }

void FCommerce::SetNextPayment(EResult Result)
{
    NextPayment = Result == EResult::Pending || Result == EResult::Failed ? Result : EResult::Ok;
}

EResult FCommerce::Submit(const FPayment& Payment)
{
    if (HasPending())
    {
        return EResult::Pending;
    }
    FState Next = State;
    const EResult Result = Apply(Next, Payment);
    if (Result != EResult::Ok)
    {
        return Result;
    }
    if (NextPayment == EResult::Failed)
    {
        NextPayment = EResult::Ok;
        return EResult::Failed;
    }
    if (NextPayment == EResult::Pending)
    {
        Next = State;
        Next.Pending = Payment;
        const EResult Saved = Commit(MoveTemp(Next));
        if (Saved == EResult::Ok)
        {
            NextPayment = EResult::Ok;
            return EResult::Pending;
        }
        return Saved;
    }
    return Commit(MoveTemp(Next));
}

EResult FCommerce::ResolvePending(bool bApprove)
{
    if (!HasPending())
    {
        return EResult::Invalid;
    }
    FState Next = State;
    const FPayment Payment = Next.Pending;
    Next.Pending = {};
    const EResult Result = bApprove ? Apply(Next, Payment) : EResult::Failed;
    const EResult Saved = Commit(MoveTemp(Next));
    return Saved == EResult::Ok ? Result : Saved;
}

EResult FCommerce::Apply(FState& Next, const FPayment& Payment) const
{
    const int32 Id = Payment.Id;
    if (Payment.Type == EOperation::TopUp)
    {
        if (Payment.BaseCredits <= 0 || Payment.Credits < Payment.BaseCredits ||
            Payment.Credits > CreditPacks[UE_ARRAY_COUNT(CreditPacks) - 1].Credits ||
            Total(Next) > MaxBalance - Payment.Credits)
        {
            return EResult::Invalid;
        }
        Next.Lots[PaidLot] += Payment.BaseCredits;
        Next.Lots[BonusLot] += Payment.Credits - Payment.BaseCredits;
        Record(Next, EReceipt::TopUp, Id, Payment.Credits, Payment.PriceCents);
        return EResult::Ok;
    }
    if (!IsProduct(Id))
    {
        return EResult::Invalid;
    }

    const int32 Price = Catalog[Id].PriceSC;
    const FDateTime Now = FDateTime::UtcNow();
    if (Payment.Type == EOperation::Gift)
    {
        // The local fixture is a single test account with an established friendship.
        if (!IsCosmetic(Id))
        {
            return EResult::Ineligible;
        }
        if (Next.RecipientOwned & Bit(Id))
        {
            return EResult::Owned;
        }
        int32 GiftsToday = 0;
        for (const FReceipt& Receipt : Next.History)
        {
            GiftsToday += Receipt.Kind == EReceipt::Gift && Receipt.TimeUtc.GetDate() == Now.GetDate();
        }
        if (GiftsToday >= 5)
        {
            return EResult::Ineligible;
        }
        if (Next.Lots[PaidLot] < Price)
        {
            return EResult::Insufficient;
        }
        Next.Lots[PaidLot] -= Price;
        Next.RecipientOwned |= Bit(Id);
        Record(Next, EReceipt::Gift, Id, -Price);
        return EResult::Ok;
    }
    if (Payment.Type != EOperation::Buy)
    {
        return EResult::Invalid;
    }
    if (Owns(Id))
    {
        return EResult::Owned;
    }
    if (Id == ClubId || Id == FounderId)
    {
        const bool bClub = Id == ClubId;
        const EOrigin Origin = bClub ? EOrigin::Club : EOrigin::Founder;
        const int32 Credits = bClub ? 1000 : 1500;
        if (Total(Next) > MaxBalance - Credits)
        {
            return EResult::Unavailable;
        }
        if (bClub)
        {
            Next.ClubUntilTicks = (Now + FTimespan::FromDays(30)).GetTicks();
        }
        Next.Owned |= Bit(Id);
        Next.Lots[static_cast<int32>(Origin)] += Credits;
        Record(Next, bClub ? EReceipt::Club : EReceipt::Founder, Id, Credits, Catalog[Id].PriceCents);
        return EResult::Ok;
    }
    if (Total(Next) < Price)
    {
        return EResult::Insufficient;
    }

    int32 Left = Price;
    FPurchase Purchase;
    Purchase.BoughtAtTicks = Now.GetTicks();
    for (const int32 Lot : SpendOrder)
    {
        const int32 Debit = FMath::Min(Next.Lots[Lot], Left);
        Next.Lots[Lot] -= Debit;
        Purchase.Spent[Lot] = Debit;
        Left -= Debit;
    }
    Next.Purchases[Id] = Purchase;
    Next.Owned |= Bit(Id);
    Record(Next, EReceipt::Purchase, Id, -Price);
    return EResult::Ok;
}

EResult FCommerce::SetEquipped(int32 Id, bool bEquip)
{
    if (!IsCosmetic(Id) || !Owns(Id))
    {
        return EResult::Ineligible;
    }
    const uint32 BitMask = Bit(Id);
    const uint32 Manual = State.Outfits.Current().LastManualMask;
    return SetEquippedMask(bEquip ? Manual | BitMask : Manual & ~BitMask);
}

EResult FCommerce::SetEquippedMask(uint32 Mask)
{
    if (Mask & ~(State.Owned & CosmeticMask))
    {
        return EResult::Ineligible;
    }
    if (Mask == State.Equipped && Mask == State.Outfits.Current().LastManualMask)
    {
        return EResult::Ok;
    }
    FState Next = State;
    Next.Equipped = Mask;
    Next.Outfits.Current().LastManualMask = Mask;
    return Commit(MoveTemp(Next));
}

EResult FCommerce::ToggleFavorite(int32 Id)
{
    if (!IsCosmetic(Id))
    {
        return EResult::Invalid;
    }
    FState Next = State;
    Next.Favorites ^= Bit(Id);
    return Commit(MoveTemp(Next));
}

FDateTime FCommerce::BoughtAt(int32 Id) const
{
    return FDateTime(IsProduct(Id) && ValidTime(State.Purchases[Id].BoughtAtTicks) ? State.Purchases[Id].BoughtAtTicks : 0);
}

bool FCommerce::CanRefund(int32 Id) const
{
    if (!IsCosmetic(Id) || !Owns(Id))
    {
        return false;
    }
    const FDateTime Bought = BoughtAt(Id), Now = FDateTime::UtcNow();
    if (!Bought.GetTicks() || Now - Bought > FTimespan::FromDays(7))
    {
        return false;
    }
    int32 Refunds = 0;
    for (const FReceipt& Receipt : State.History)
    {
        Refunds += Receipt.Kind == EReceipt::Refund && Receipt.TimeUtc.GetYear() == Now.GetYear();
    }
    return Refunds < 3;
}

int32 FCommerce::PassReward() const
{
    if (State.Level < PassLevels)
    {
        return 0;
    }
    return (State.bClaimedFree ? 0 : 100) + (Owns(PassId) && !State.bClaimedPremium ? 600 : 0);
}

EResult FCommerce::Refund(int32 Id)
{
    if (HasPending())
    {
        return EResult::Pending;
    }
    if (!CanRefund(Id))
    {
        return EResult::Ineligible;
    }
    const FPurchase& Purchase = State.Purchases[Id];

    FState Next = State;
    for (int32 Lot = 0; Lot < OriginCount; ++Lot)
    {
        Next.Lots[Lot] += Purchase.Spent[Lot];
    }
    Next.Owned &= ~Bit(Id);
    Next.Equipped &= ~Bit(Id);
    Next.Outfits.RemoveCosmetic(Bit(Id));
    Next.Purchases[Id] = {};
    Record(Next, EReceipt::Refund, Id, Total(Next) - Balance());
    return Commit(MoveTemp(Next));
}

EResult FCommerce::SetBalance(int32 Credits)
{
    if (HasPending())
    {
        return EResult::Pending;
    }
    if (Credits < 0 || Credits > MaxBalance)
    {
        return EResult::Invalid;
    }
    const int32 Difference = Credits - Balance();
    FState Next = State;
    if (Difference >= 0)
    {
        Next.Lots[TestLot] += Difference;
    }
    else
    {
        int32 Left = -Difference;
        for (const int32 Lot : SpendOrder)
        {
            const int32 Debit = FMath::Min(Next.Lots[Lot], Left);
            Next.Lots[Lot] -= Debit;
            Left -= Debit;
        }
    }
    Record(Next, EReceipt::Adjustment, INDEX_NONE, Difference);
    return Commit(MoveTemp(Next));
}

EResult FCommerce::AddCredits(int32 Credits)
{
    const int64 NewTotal = static_cast<int64>(Balance()) + Credits;
    return NewTotal >= 0 && NewTotal <= MaxBalance ? SetBalance(static_cast<int32>(NewTotal)) : EResult::Invalid;
}

EResult FCommerce::Unlock(int32 Id)
{
    if (HasPending())
    {
        return EResult::Pending;
    }
    if (!IsProduct(Id))
    {
        return EResult::Invalid;
    }
    if (Owns(Id))
    {
        return EResult::Owned;
    }
    FState Next = State;
    Next.Owned |= Bit(Id);
    if (Id == ClubId)
    {
        Next.ClubUntilTicks = (FDateTime::UtcNow() + FTimespan::FromDays(30)).GetTicks();
    }
    Record(Next, EReceipt::Adjustment, Id, 0);
    return Commit(MoveTemp(Next));
}

EResult FCommerce::Reset()
{
    const EResult Result = Commit(FState());
    if (Result == EResult::Ok)
    {
        NextPayment = EResult::Ok;
    }
    return Result;
}

EResult FCommerce::UnlockAll()
{
    if (HasPending())
    {
        return EResult::Pending;
    }
    FState Next = State;
    for (int32 Id = 0; Id < CosmeticCount; ++Id)
    {
        if ((Next.Owned & Bit(Id)) == 0)
        {
            Next.Owned |= Bit(Id);
            Record(Next, EReceipt::Adjustment, Id, 0);
        }
    }
    return Commit(MoveTemp(Next));
}

EResult FCommerce::AdvancePass()
{
    if (State.Level >= PassLevels)
    {
        return EResult::Ineligible;
    }
    FState Next = State;
    ++Next.Level;
    return Commit(MoveTemp(Next));
}

EResult FCommerce::ClaimPass()
{
    if (State.Level < PassLevels || HasPending())
    {
        return HasPending() ? EResult::Pending : EResult::Ineligible;
    }
    FState Next = State;
    int32 Reward = 0;
    if (!Next.bClaimedFree)
    {
        Next.bClaimedFree = true;
        Reward += 100;
    }
    if (Owns(PassId) && !Next.bClaimedPremium)
    {
        Next.bClaimedPremium = true;
        Reward += 600;
    }
    if (Reward == 0)
    {
        return EResult::Ineligible;
    }
    Next.Lots[static_cast<int32>(EOrigin::Pass)] += Reward;
    Record(Next, EReceipt::Reward, PassId, Reward);
    return Commit(MoveTemp(Next));
}
}
