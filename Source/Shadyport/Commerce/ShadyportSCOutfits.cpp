#include "ShadyportSCOutfits.h"

#include "ShadyportLocalCommerce.h"
#include "Serialization/Archive.h"

namespace ShadyportSC
{
namespace
{
    constexpr uint32 OutfitMask = (1u << CosmeticCount) - 1;

    bool ValidProfile(EProfession Profile)
    {
        return static_cast<int32>(Profile) < ProfessionCount;
    }

    bool ValidName(const FString& Name)
    {
        if (Name.IsEmpty() || Name.Len() > OutfitNameLimit || Name != Name.TrimStartAndEnd())
        {
            return false;
        }
        for (const TCHAR Char : Name)
        {
            if (Char < TEXT(' ') || Char == 0x7f || Char == 0x2028 || Char == 0x2029)
            {
                return false;
            }
        }
        return true;
    }

    bool ContainsName(const FOutfitProfile& Profile, const FString& Name, int32 ExceptId = INDEX_NONE)
    {
        return Profile.Saved.ContainsByPredicate([&](const FOutfit& Outfit)
        {
            return Outfit.Id != ExceptId && Outfit.Name.Equals(Name, ESearchCase::IgnoreCase);
        });
    }

    int32 IndexOf(const FOutfitProfile& Profile, int32 Id)
    {
        return Profile.Saved.IndexOfByPredicate([Id](const FOutfit& Outfit) { return Outfit.Id == Id; });
    }
}

void FOutfitState::Serialize(FArchive& Ar)
{
    uint8 Profession = static_cast<uint8>(Selected);
    Ar << Profession << NextId;
    Selected = static_cast<EProfession>(Profession);
    for (FOutfitProfile& Profile : Profiles)
    {
        int32 Count = Profile.Saved.Num();
        Ar << Profile.LastManualMask << Profile.FavoriteMask << Profile.bRotate << Count;
        if (Ar.IsError() || Count < 0 || Count > OutfitsPerProfession)
        {
            Ar.SetError();
            return;
        }
        if (Ar.IsLoading())
        {
            Profile.Saved.SetNum(Count);
        }
        for (FOutfit& Outfit : Profile.Saved)
        {
            Ar << Outfit.Id << Outfit.Name << Outfit.EquippedMask;
        }
    }
}

bool FOutfitState::IsValid(uint32 OwnedCosmetics) const
{
    if (!ValidProfile(Selected) || NextId < 1)
    {
        return false;
    }
    const uint32 Eligible = OwnedCosmetics & OutfitMask;
    TSet<int32> Ids;
    for (const FOutfitProfile& Profile : Profiles)
    {
        if (Profile.Saved.Num() > OutfitsPerProfession ||
            ((Profile.LastManualMask | Profile.FavoriteMask) & ~Eligible) != 0)
        {
            return false;
        }
        for (const FOutfit& Outfit : Profile.Saved)
        {
            if (!ValidName(Outfit.Name) || ContainsName(Profile, Outfit.Name, Outfit.Id) ||
                Outfit.Id < 1 || Outfit.Id >= NextId || Ids.Contains(Outfit.Id) ||
                (Outfit.EquippedMask & ~Eligible) != 0)
            {
                return false;
            }
            Ids.Add(Outfit.Id);
        }
    }
    return true;
}

void FOutfitState::RemoveCosmetic(uint32 Bit)
{
    for (FOutfitProfile& Profile : Profiles)
    {
        Profile.LastManualMask &= ~Bit;
        Profile.FavoriteMask &= ~Bit;
        for (FOutfit& Outfit : Profile.Saved)
        {
            Outfit.EquippedMask &= ~Bit;
        }
    }
}

FOutfits& Outfits()
{
    static FOutfits Service(Get());
    return Service;
}

EProfession FOutfits::CurrentProfession() const
{
    return Wallet.State.Outfits.Selected;
}

TConstArrayView<FOutfit> FOutfits::List(EProfession Profile) const
{
    return ValidProfile(Profile) ? TConstArrayView<FOutfit>(Wallet.State.Outfits.Profiles[static_cast<int32>(Profile)].Saved)
                                 : TConstArrayView<FOutfit>();
}

uint32 FOutfits::ActiveMask(EProfession Profile) const
{
    return ValidProfile(Profile) ? Wallet.State.Outfits.Profiles[static_cast<int32>(Profile)].LastManualMask : 0;
}

uint32 FOutfits::RotationMask(EProfession Profile) const
{
    return ValidProfile(Profile) ? Wallet.State.Outfits.Profiles[static_cast<int32>(Profile)].FavoriteMask : 0;
}

bool FOutfits::RotationEnabled(EProfession Profile) const
{
    return ValidProfile(Profile) && Wallet.State.Outfits.Profiles[static_cast<int32>(Profile)].bRotate;
}

EResult FOutfits::Capture(EProfession Profile, const FString& Name)
{
    const FString Trimmed = Name.TrimStartAndEnd();
    if (!ValidProfile(Profile) || !ValidName(Trimmed))
    {
        return EResult::Invalid;
    }
    FCommerce::FState Next = Wallet.State;
    FOutfitProfile& Prefs = Next.Outfits.Profiles[static_cast<int32>(Profile)];
    if (Prefs.Saved.Num() >= OutfitsPerProfession || Next.Outfits.NextId == MAX_int32)
    {
        return EResult::Ineligible;
    }
    if (ContainsName(Prefs, Trimmed))
    {
        return EResult::Owned;
    }
    Prefs.Saved.Add({Next.Outfits.NextId++, Trimmed, Prefs.LastManualMask});
    return Wallet.Commit(MoveTemp(Next));
}

EResult FOutfits::Rename(EProfession Profile, int32 Id, const FString& Name)
{
    const FString Trimmed = Name.TrimStartAndEnd();
    if (!ValidProfile(Profile) || !ValidName(Trimmed))
    {
        return EResult::Invalid;
    }
    FCommerce::FState Next = Wallet.State;
    FOutfitProfile& Prefs = Next.Outfits.Profiles[static_cast<int32>(Profile)];
    const int32 Index = IndexOf(Prefs, Id);
    if (!Prefs.Saved.IsValidIndex(Index))
    {
        return EResult::Invalid;
    }
    if (ContainsName(Prefs, Trimmed, Id))
    {
        return EResult::Owned;
    }
    Prefs.Saved[Index].Name = Trimmed;
    return Wallet.Commit(MoveTemp(Next));
}

EResult FOutfits::Duplicate(EProfession Profile, int32 Id)
{
    if (!ValidProfile(Profile))
    {
        return EResult::Invalid;
    }
    FCommerce::FState Next = Wallet.State;
    FOutfitProfile& Prefs = Next.Outfits.Profiles[static_cast<int32>(Profile)];
    const int32 Index = IndexOf(Prefs, Id);
    if (!Prefs.Saved.IsValidIndex(Index))
    {
        return EResult::Invalid;
    }
    if (Prefs.Saved.Num() >= OutfitsPerProfession || Next.Outfits.NextId == MAX_int32)
    {
        return EResult::Ineligible;
    }
    const FOutfit& Original = Prefs.Saved[Index];
    for (int32 Copy = 2; Copy <= OutfitsPerProfession + 1; ++Copy)
    {
        const FString Suffix = FString::Printf(TEXT(" (%d)"), Copy);
        FString Name = Original.Name.Left(OutfitNameLimit - Suffix.Len()).TrimEnd() + Suffix;
        if (!ContainsName(Prefs, Name))
        {
            const uint32 Mask = Original.EquippedMask;
            Prefs.Saved.Add({Next.Outfits.NextId++, MoveTemp(Name), Mask});
            return Wallet.Commit(MoveTemp(Next));
        }
    }
    return EResult::Ineligible;
}

EResult FOutfits::Update(EProfession Profile, int32 Id)
{
    if (!ValidProfile(Profile))
    {
        return EResult::Invalid;
    }
    FCommerce::FState Next = Wallet.State;
    FOutfitProfile& Prefs = Next.Outfits.Profiles[static_cast<int32>(Profile)];
    const int32 Index = IndexOf(Prefs, Id);
    if (!Prefs.Saved.IsValidIndex(Index))
    {
        return EResult::Invalid;
    }
    Prefs.Saved[Index].EquippedMask = Prefs.LastManualMask;
    return Wallet.Commit(MoveTemp(Next));
}

EResult FOutfits::Remove(EProfession Profile, int32 Id)
{
    if (!ValidProfile(Profile))
    {
        return EResult::Invalid;
    }
    FCommerce::FState Next = Wallet.State;
    FOutfitProfile& Prefs = Next.Outfits.Profiles[static_cast<int32>(Profile)];
    const int32 Index = IndexOf(Prefs, Id);
    if (!Prefs.Saved.IsValidIndex(Index))
    {
        return EResult::Invalid;
    }
    Prefs.Saved.RemoveAt(Index);
    return Wallet.Commit(MoveTemp(Next));
}

EResult FOutfits::Apply(EProfession Profile, int32 Id)
{
    if (!ValidProfile(Profile))
    {
        return EResult::Invalid;
    }
    FCommerce::FState Next = Wallet.State;
    Next.Outfits.Selected = Profile;
    FOutfitProfile& Prefs = Next.Outfits.Current();
    const int32 Index = IndexOf(Prefs, Id);
    if (!Prefs.Saved.IsValidIndex(Index))
    {
        return EResult::Invalid;
    }
    Prefs.LastManualMask = Prefs.Saved[Index].EquippedMask & Next.Owned;
    Next.Equipped = Prefs.LastManualMask;
    return Wallet.Commit(MoveTemp(Next));
}

EResult FOutfits::Restore(EProfession Profile)
{
    if (!ValidProfile(Profile))
    {
        return EResult::Invalid;
    }
    const uint32 Mask = ActiveMask(Profile) & Wallet.State.Owned;
    if (CurrentProfession() == Profile && Wallet.State.Equipped == Mask)
    {
        return EResult::Ok;
    }
    FCommerce::FState Next = Wallet.State;
    Next.Outfits.Selected = Profile;
    Next.Equipped = Mask;
    return Wallet.Commit(MoveTemp(Next));
}

EResult FOutfits::Remember(EProfession Profile)
{
    // Wallet.SetEquipped saves manual changes for the selected profession in the same commit.
    return CurrentProfession() == Profile ? EResult::Ok : EResult::Ineligible;
}

EResult FOutfits::SetEquipped(EProfession Profile, int32 Id, bool bEquip)
{
    if (!ValidProfile(Profile) || Id < 0 || Id >= CosmeticCount || !Wallet.Owns(Id))
    {
        return EResult::Ineligible;
    }
    if (Profile == CurrentProfession())
    {
        return Wallet.SetEquipped(Id, bEquip);
    }
    FCommerce::FState Next = Wallet.State;
    uint32& Mask = Next.Outfits.Profiles[static_cast<int32>(Profile)].LastManualMask;
    const uint32 Bit = 1u << Id;
    Mask = bEquip ? Mask | Bit : Mask & ~Bit;
    return Wallet.Commit(MoveTemp(Next));
}

EResult FOutfits::SetRotationEnabled(EProfession Profile, bool bEnabled)
{
    if (!ValidProfile(Profile))
    {
        return EResult::Invalid;
    }
    FCommerce::FState Next = Wallet.State;
    Next.Outfits.Profiles[static_cast<int32>(Profile)].bRotate = bEnabled;
    return Wallet.Commit(MoveTemp(Next));
}

EResult FOutfits::ToggleRotationFavorite(EProfession Profile, int32 Id)
{
    if (!ValidProfile(Profile) || Id < 0 || Id >= CosmeticCount || !Wallet.Owns(Id))
    {
        return EResult::Ineligible;
    }
    FCommerce::FState Next = Wallet.State;
    Next.Outfits.Profiles[static_cast<int32>(Profile)].FavoriteMask ^= 1u << Id;
    return Wallet.Commit(MoveTemp(Next));
}

EResult FOutfits::Rotate(EProfession Profile)
{
    if (!ValidProfile(Profile))
    {
        return EResult::Invalid;
    }
    const uint32 Candidates = RotationEnabled(Profile) ? RotationMask(Profile) & Wallet.State.Owned : 0;
    if (!Candidates)
    {
        return Restore(Profile);
    }
    TArray<uint32, TInlineAllocator<CosmeticCount>> Choices;
    for (int32 Id = 0; Id < CosmeticCount; ++Id)
    {
        if (Candidates & (1u << Id))
        {
            Choices.Add(1u << Id);
        }
    }
    FCommerce::FState Next = Wallet.State;
    Next.Outfits.Selected = Profile;
    // Keep the manual appearance intact so returning from a match restores it.
    Next.Equipped = (Next.Outfits.Current().LastManualMask & ~Candidates) |
        Choices[FMath::RandRange(0, Choices.Num() - 1)];
    return Wallet.Commit(MoveTemp(Next));
}

EResult FOutfits::Reset()
{
    FCommerce::FState Next = Wallet.State;
    Next.Outfits = {};
    Next.Equipped = 0;
    return Wallet.Commit(MoveTemp(Next));
}
}
