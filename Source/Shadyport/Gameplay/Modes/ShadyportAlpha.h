#pragma once
#include "CoreMinimal.h"

class AShadyportGameMode;
class AShadyportCharacter;
class AShadyportPlayerState;
class UWorld;

// Alpha-Tester: an open duel in Pátio da Foz. The host opens a listen room, the server equips everyone.
namespace ShadyportAlpha
{
    inline constexpr TCHAR Room[]=TEXT("listen?Alpha?MaxPlayers=4");
    inline constexpr TCHAR WrongRoom[]=TEXT("There is no Alpha-Tester room at this address.");
    // One full stack of each supply on every life: five plates, five bandages, three medkits, three repair kits,
    // ten cocaine bags and one syringe. The solo test zone hands out the same kit.
    inline constexpr int32 Plates=5, Bandages=5, Kits=3, Syringes=1, Cocaines=10, RepairKits=3;
    // Two spare weapons travel in the backpack, so the repair kits fit in the field grid.
    inline constexpr int32 ReserveWeapons=2;
    // Everyone starts and returns inside one circle between the car and equipment counters, facing the delivery bays.
    inline constexpr int32 EntryCount=6;
    inline constexpr double EntryRadius=330;
    FVector EntryCentre();
    // Opponents share the circle: every new life gets time to choose a weapon and a car. Attacking ends it.
    inline constexpr double EntryProtection=10;

    bool Active(const UWorld* World);
    bool IsPracticeTarget(const AShadyportCharacter& Runner);
    // The room, or a solo test zone opened with the Kit option. Both hand out free equipment.
    bool Equips(const UWorld* World);
    // The smaller side takes the newcomer, so the first two players are always opponents.
    void AssignSide(const UWorld& World,AShadyportPlayerState& Player);
    FTransform Entry(int32 Index);
    void Step(AShadyportGameMode& Game);

    // Private and local IPv4 addresses of this computer, with the private network first.
    const TArray<FString>& HostAddresses();
    FString LoadAddress(const FString& Fallback);
    void SaveAddress(const FString& Address);
}
