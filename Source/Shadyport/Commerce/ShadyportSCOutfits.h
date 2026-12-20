#pragma once

#include "CoreMinimal.h"

class FArchive;

namespace ShadyportSC
{
    class FCommerce;
    enum class EResult : uint8;

    enum class EProfession : uint8 { Thief, Police, Civil, Count };
    constexpr int32 ProfessionCount = static_cast<int32>(EProfession::Count);
    constexpr int32 OutfitsPerProfession = 20;
    constexpr int32 OutfitNameLimit = 24;

    struct FOutfit
    {
        int32 Id = INDEX_NONE;
        FString Name;
        uint32 EquippedMask = 0;
    };

    struct FOutfitProfile
    {
        TArray<FOutfit> Saved;
        uint32 LastManualMask = 0;
        uint32 FavoriteMask = 0;
        bool bRotate = false;
    };

    struct FOutfitState
    {
        FOutfitProfile Profiles[ProfessionCount];
        EProfession Selected = EProfession::Thief;
        int32 NextId = 1;

        void Serialize(FArchive& Ar);
        bool IsValid(uint32 OwnedCosmetics) const;
        void RemoveCosmetic(uint32 Bit);
        FOutfitProfile& Current() { return Profiles[static_cast<int32>(Selected)]; }
        const FOutfitProfile& Current() const { return Profiles[static_cast<int32>(Selected)]; }
    };

    class FOutfits
    {
    public:
        explicit FOutfits(FCommerce& InWallet) : Wallet(InWallet) {}

        EProfession CurrentProfession() const;
        TConstArrayView<FOutfit> List(EProfession Profile) const;
        uint32 ActiveMask(EProfession Profile) const;
        uint32 RotationMask(EProfession Profile) const;
        bool RotationEnabled(EProfession Profile) const;

        EResult Capture(EProfession Profile, const FString& Name);
        EResult Rename(EProfession Profile, int32 Id, const FString& Name);
        EResult Update(EProfession Profile, int32 Id);
        EResult Duplicate(EProfession Profile, int32 Id);
        EResult Remove(EProfession Profile, int32 Id);
        EResult Apply(EProfession Profile, int32 Id);
        EResult Restore(EProfession Profile);
        EResult Select(EProfession Profile) { return Restore(Profile); }
        EResult Remember(EProfession Profile);
        EResult SetEquipped(EProfession Profile, int32 Id, bool bEquip);
        EResult SetRotationEnabled(EProfession Profile, bool bEnabled);
        EResult ToggleRotationFavorite(EProfession Profile, int32 Id);
        EResult Rotate(EProfession Profile);
        EResult Reset();

    private:
        FCommerce& Wallet;
    };

    FOutfits& Outfits();
}
