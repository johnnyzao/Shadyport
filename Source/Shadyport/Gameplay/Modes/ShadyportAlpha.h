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
    // Four spare plates, two bandages, one medkit, two syringes, two cocaine bags and three repair kits on every life.
    inline constexpr int32 Plates=4, Bandages=2, Kits=1, Syringes=2, Cocaines=2, RepairKits=3;
    // Two spare weapons travel in the backpack, so the repair kits fit in the field grid.
    inline constexpr int32 ReserveWeapons=2;
    inline constexpr int32 EntryCount=6;

    bool Active(const UWorld* World);
    bool IsPracticeTarget(const AShadyportCharacter& Runner);
    // The room, or a solo test zone opened with the Kit option. Both hand out free equipment.
    bool Equips(const UWorld* World);
    // The smaller side takes the newcomer, so the first two players are always opponents.
    void AssignSide(const UWorld& World,AShadyportPlayerState& Player);
    FTransform Entry(bool bEast,int32 Index);
    void Step(AShadyportGameMode& Game);

    // Private and local IPv4 addresses of this computer, with the private network first.
    const TArray<FString>& HostAddresses();
    FString LoadAddress(const FString& Fallback);
    void SaveAddress(const FString& Address);
}
