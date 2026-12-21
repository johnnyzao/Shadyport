#pragma once

#include "CoreMinimal.h"

class AShadyportCharacter;
class AShadyportPlayerState;

// Civilian, bandit and police in one place. Owner: B1. The role stays in AShadyportPlayerState::Profile:
// Civil without the mask, Thief with it, Police on duty. A change is made on the server only.
namespace ShadyportRoles
{
    inline constexpr double MaskSeconds=2.;
    inline constexpr int32 ArrestPay=450, PlayersPerOfficer=4, SalaryPay=5000, SalarySeconds=1800, IdleSeconds=300;
    inline constexpr int32 HarmPenalty=5, KillPenalty=25, HarmCooldown=60;

    // Most officers for this many players in the city, officers included: one in four, never less than one.
    constexpr int32 PoliceSlots(int32 Players) { return Players > 0 ? Players : 1; }
    // Fixed payment per arrest.
    constexpr int32 ArrestReward(int64 Seized) { return ArrestPay; }
    // Local choice made at the police station of the lobby. The server decides on arrival whether there is a place.
    bool Enlisted();
    void SetEnlisted(bool bEnlisted);

    // The TestZone and the Alpha-Tester rooms: full kit, no mask needed, nothing saved.
    bool FreeRules(const UWorld* World);
    // Firing, throwing, robbing shops and opening loot containers. Always true under free rules.
    bool CanUseWeapons(const AShadyportCharacter& Runner);
    bool CanRob(const AShadyportCharacter& Runner);
    bool Masked(const AShadyportPlayerState& State);
    // Server. False when the runner is police, already masked or outside the Bay.
    bool PutMask(AShadyportCharacter& Runner);
    // Server. A player hurt or knocked out another one. Takes reputation when the victim is a civilian.
    void Harmed(AShadyportCharacter& Attacker,AShadyportCharacter& Victim,bool bKilled);
}
