#pragma once
#include "CoreMinimal.h"

class AShadyportGameMode;
class AShadyportCharacter;
class AShadyportPlayerState;
class UWorld;

// Alpha-Tester: an open duel in TestZone. The host opens a listen room, the server equips everyone.
namespace ShadyportAlpha
{
    inline constexpr TCHAR Room[]=TEXT("listen?Alpha?MaxPlayers=4");
    inline constexpr TCHAR WrongRoom[]=TEXT("There is no TESTZONE room at this address.");
    // One full stack of each supply on every life: five plates, three medkits, three repair kits,
    // ten cocaine bags and one syringe. The solo TestZone hands out the same kit.
    inline constexpr int32 Plates=5, Kits=3, Syringes=1, Cocaines=10, RepairKits=3;
    // Each team has its own ring facing the delivery bays.
    inline constexpr int32 EntryCount=6;
    inline constexpr double EntryRadius=330;
    // Local to the town. Each painted square is three metres wide.
    inline const FVector SalePoints[]={{-8800,2100,0},{-4060,1600,0},{2510,2000,0}};
    inline constexpr double SaleRadius=150;
    // Four named teams. From FirstSolo on, each id is a team with a single player.
    enum ETeam : int32 { NoTeam, FirstTeam, FirstSolo=5 };
    inline constexpr int32 TeamCount=FirstSolo-FirstTeam;
    // Row of the team list that always makes a team for that player alone.
    inline constexpr int32 SoloChoice=TeamCount;
    // Players in a row of the team list, in the same order on every machine.
    TArray<const AShadyportPlayerState*> Members(const UWorld* World,int32 Choice);
    FVector EntryCentre(bool bEast);
    // Every new life gets time to choose a weapon and a car. Attacking ends it.
    inline constexpr double EntryProtection=10;

    bool Active(const UWorld* World);
    bool IsPracticeTarget(const AShadyportCharacter& Runner);
    // The room, or a solo TestZone opened with the Kit option. Both hand out free equipment.
    bool Equips(const UWorld* World);
    // Server only. Choice is a row of the team list.
    void JoinTeam(const UWorld& World,AShadyportPlayerState& Player,int32 Choice);
    // Room teams inside a room, otherwise West against East. In a room a bot only sides with its squad.
    bool SameTeam(const AShadyportCharacter& A,const AShadyportCharacter& B);
    FTransform Entry(const AShadyportPlayerState& Player,int32 Index);
    void Step(AShadyportGameMode& Game);

    // Private and local IPv4 addresses of this computer, with the private network first.
    const TArray<FString>& HostAddresses();
    FString LoadAddress(const FString& Fallback);
    void SaveAddress(const FString& Address);
}
